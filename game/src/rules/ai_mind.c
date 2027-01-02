#include "ai_mind.h"

#include "ai_parts.h"
#include "city.h"
#include "ties.h"

bool mind_silent;

int mind_kind(int item)
{
    if (ITEM_IS_BUILDING(item)) return BUILDING_OF(item) < MIND_UNITS ? BUILDING_OF(item) : MIND_LATE + BUILDING_OF(item) - MIND_UNITS;
    if (ITEM_IS_UNIT(item)) return MIND_UNITS + UNIT_OF(item);
    if (ITEM_IS_PART(item)) return MIND_PART;
    return item == ITEM_WEALTH ? MIND_WEALTH : MIND_WONDER;
}

void mind_facts(const Game *g, int city, const MindStock *have, uint8_t out[MIND_FACTS])
{
    const City *c = &g->cities[city];
    const int me = c->owner;              // what others know, make or have saved is not for it to see
    const Player_State *p = &g->players[me];
    int n = 0, cities = 0, made = 0, built = 0, wars = 0, techs = 0, land = g->land ? g->land : 1, best = 0, met = 0;
    for (int i = 0; i < g->city_count; i++) if (g->cities[i].owner == me) cities++, made += g->cities[i].production;
    for (int b = 0; b < MIND_UNITS; b++) built += city_has(c, b);
    for (int t = 0; t < TECHS; t++) techs += tech_known(g, me, t);
    for (int o = 0; o < g->player_count; o++) {
        if (o == me || !g->players[o].alive || p->relation[o] == UNMET) continue;
        met++, wars += at_war(g, me, o);
        if (g->players[o].land > best) best = g->players[o].land;
    }
    // `amount` out of `whole` is a one; no more than four.
#define FACT(amount, whole) do { int v_ = (int)(amount) * 64 / (whole); out[n++] = v_ < 0 ? 0 : v_ > 255 ? 255 : v_; } while (0)
    FACT(g->turn, 60); FACT(c->population, 15); FACT(c->food + 8, 16); FACT(c->production, 20); FACT(c->trade, 25);
    FACT(city_room(g, c) - c->population, 8); FACT(c->tiles, 12); FACT(built, 6);
    FACT(ai.guards[city], 2); FACT(ai.danger[c->center.y][c->center.x] > 0, 1); FACT(ai.worry[city] > 0, 1); FACT(ai.threatened == city, 1);
    FACT(c->production * cities, made + 1);
    FACT(cities, 6); FACT(ai.sites > 0, 1); FACT(ai.rooms, 4); FACT(ai.far_sites > 0, 1); FACT(ai.chores, cities * CHORES + 1);
    FACT(have->workers, cities + 1); FACT(have->settlers, 3); FACT(have->soldiers, cities * 2 + 1); FACT(have->shooters * 2, have->soldiers + 1);
    FACT(have->boats, 3); FACT(have->warships, 4); FACT(have->caravans, 3); FACT(have->planes, 3); FACT(ai.travelers, 8);
    for (int s = STANCE_EXPAND; s <= STANCE_DEFEND; s++) FACT(p->stance == s, 1);
    for (int w = WAY_LAND; w < WAYS; w++) FACT(p->aim == w, 1);
    FACT(p->gold, 150); FACT(p->gold_rate + 10, 20); FACT(p->science_rate, 60); FACT(made, 60);
    FACT(techs, 10); FACT(1, 1); FACT(met, 2); FACT(wars, 1);
    FACT(ai.outarmed, 1); FACT(ai.overseas, 1); FACT(ai.sea_foes, 1); FACT(ai.foe_boats, 4); FACT(ai.foe_planes, 3); FACT(ai.rider_share, 40); FACT(ai.charge, 1);
    for (int w = 0; w < WORLDS; w++) FACT(g->world == w, 1);
    FACT(map_size > MAP_SIZE, 1);
    FACT(p->land * 5, land); FACT(best * 5, land);
    for (int t = 0; t < TRAITS; t++) FACT(has_way(g, me, t), 1);
#undef FACT
    while (n < MIND_FACTS) out[n++] = 0;
}

#ifdef LEARN                        // tools/learn.c brings numbers of its own
extern float learn_in[MIND_CELLS][MIND_FACTS + 1], learn_out[MIND_TAUGHT][MIND_CELLS + 1];
void mind_wishes(const uint8_t facts[MIND_FACTS], float out[MIND_KINDS])
{
    float cells[MIND_CELLS];
    for (int i = 0; i < MIND_CELLS; i++) {
        float sum = learn_in[i][MIND_FACTS];
        for (int f = 0; f < MIND_FACTS; f++) sum += learn_in[i][f] * (facts[f] / 64.f);
        cells[i] = sum > 0 ? sum : 0;
    }
    for (int k = 0; k < MIND_KINDS; k++) out[k] = 0;
    for (int k = 0; k < MIND_TAUGHT; k++) {
        out[k] = learn_out[k][MIND_CELLS];
        for (int i = 0; i < MIND_CELLS; i++) out[k] += learn_out[k][i] * cells[i];
        out[k] *= 10;
    }
}
#else
#include "ai_mind_numbers.h"

// The same in whole numbers. Facts are 64 to a one, what was learned 1024, the cells 256.
void mind_wishes(const uint8_t facts[MIND_FACTS], int out[MIND_KINDS])
{
    int cells[MIND_CELLS];
    for (int i = 0; i < MIND_CELLS; i++) {
        int sum = MIND_IN[i][MIND_FACTS] * 64;
        for (int f = 0; f < MIND_FACTS; f++) sum += MIND_IN[i][f] * facts[f];
        cells[i] = sum > 0 ? sum >> 8 : 0;
    }
    for (int k = 0; k < MIND_KINDS; k++) out[k] = 0;
    for (int k = 0; k < MIND_TAUGHT; k++) {
        int64_t sum = MIND_OUT[k][MIND_CELLS] * 256;
        for (int i = 0; i < MIND_CELLS; i++) sum += MIND_OUT[k][i] * cells[i];
        out[k] = sum * 10 >> 18;
    }
}
#endif
