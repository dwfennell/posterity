// The small network that has a say in what cities make: see ai_mind.h and tools/learn.py.
#include "world.h"
#include "../src/rules/ai_parts.h"

// In real games its say stays a say: it never outweighs a city in danger, and it does have an opinion.
static void it_advises_but_does_not_rule(void)
{
    int most = 0, asked = 0, strong = 0;
    for (int seed = 1; seed <= 3; seed++) {
        game_setup_with(&g, &(GameSetup){.seed = seed, .players = 4, .difficulty = 2, .world = seed % WORLDS, .size = MAP_SIZE, .people = {ANYONE, ANYONE, ANYONE, ANYONE}});
        g.players[0].human = 0;
        for (int turn = 0; turn < 90 && !g.win_kind; turn++) {
            game_end_turn(&g);
            if (turn % 15) continue;
            for (int i = 0; i < g.city_count; i++) {
                uint8_t facts[MIND_FACTS];
                int wishes[MIND_KINDS];
                if (g.cities[i].owner != ai.player) continue;
                mind_facts(&g, i, &(MindStock){.workers = 4, .soldiers = 6}, facts);
                mind_wishes(facts, wishes);
                for (int k = 0; k < MIND_KINDS; k++) { asked++; strong += abs(wishes[k]) > 3; if (abs(wishes[k]) > most) most = abs(wishes[k]); }
            }
        }
    }
    CHECK_MSG(asked && strong * 20 > asked && most < WANT_GUARD_NOW, "%d of %d, up to %d points", strong, asked, most);
}

static void each_thing_has_its_kind(void)
{
    bool used[MIND_KINDS] = {0};
    for (int b = 0; b < BUILDING_TYPES; b++) used[mind_kind(ITEM_BUILDING(b))] = true;
    for (int u = 0; u < UNIT_TYPES; u++) { CHECK(!used[mind_kind(ITEM_UNIT(u))]); used[mind_kind(ITEM_UNIT(u))] = true; }
    CHECK(mind_kind(ITEM_WONDER(0)) == MIND_WONDER && mind_kind(ITEM_WONDER(WONDERS - 1)) == MIND_WONDER && mind_kind(ITEM_PART(0)) == MIND_PART && mind_kind(ITEM_WEALTH) == MIND_WEALTH);
}

int main(void) { RUN(it_advises_but_does_not_rule); RUN(each_thing_has_its_kind); return FINISH(); }
