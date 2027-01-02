#include "book_pages.h"

#include <stdio.h>
#include "city_card.h"
#include "names.h"
#include "say.h"
#include "../rules/city.h"
#include "../rules/government.h"
#include "../rules/league.h"
#include "../rules/map.h"
#include "../rules/players.h"
#include "../rules/space.h"

void rule_page(const Game *g, int chosen, RulePage *out)
{
    const Player_State *p = &g->players[g->now];
    *out = (RulePage){0};
    for (int i = 0; i < GOVERNMENTS; i++) {
        RuleRow *r = &out->rows[i];
        for (int e = 0; e < EFFECTS; e++) r->percent[e] = government_percent_under(g, g->now, i, e);
        r->free_units = government_free_units_under(g, g->now, i);
        r->state = p->changing && i == p->becoming ? RULE_COMING : i == p->government ? RULE_NOW : i == GOV_CHIEFDOM || tech_known(g, g->now, GOVERNMENT[i].tech) ? RULE_OPEN : RULE_LOCKED;
        if (r->state == RULE_COMING) SAY(r->tag, "in %d turn%s", p->changing, p->changing == 1 ? "" : "s");
        else if (r->state == RULE_NOW) SAY(r->tag, government_unrest(g, g->now) ? "ending" : "now");
        else if (r->state == RULE_LOCKED) SAY(r->tag, "%s", TECHNOLOGIES[GOVERNMENT[i].tech].name);
    }
    out->same = chosen == p->government;
    player_income_under(g, g->now, p->government, &out->gold[0], &out->science[0]);
    player_income_under(g, g->now, chosen, &out->gold[1], &out->science[1]);
}

void city_row(const Game *g, int city, CityRow *out)
{
    const City *c = &g->cities[city];
    CityCard card;
    city_card(g, city, &card);
    *out = (CityRow){.people = c->population, .food = card.food, .production = card.production, .trade = card.trade, .made = card.made, .idle = c->item == ITEM_NONE};
    if (out->idle) SAY(out->making, "Idle");
    else if (c->item == ITEM_WEALTH) SAY(out->making, "%s", item_name(g, c->owner, c->item));
    else SAY(out->making, "%s (%d)", item_name(g, c->owner, c->item), city_turns_to_make(g, city, c->item));
}

void wonder_card(const Game *g, int wonder, WonderCard *out)
{
    const BuildingInfo *b = &WONDERS_OF_THE_WORLD[wonder];
    int who = wonder_holder(g, wonder);
    *out = (WonderCard){.holder = who, .met = who == g->now || (who != NOBODY && g->players[g->now].relation[who] != UNMET), .open = tech_known(g, g->now, b->tech)};
    if (who == g->now) SAY(out->state, "Yours");
    else if (who != NOBODY) SAY(out->state, "%s", out->met ? player_name(g, who) : "Someone");
    else if (out->open) SAY(out->state, "Not built yet");
    else SAY(out->state, "Needs %s", TECHNOLOGIES[b->tech].name);
    SAY(out->help, "%s.", b->help);
}

static int share(int part, int whole) { return whole <= 0 || part <= 0 ? 0 : part >= whole ? 100 : part * 100 / whole; }

void win_bars(const Game *g, WinBar out[WAYS_TO_WIN])
{
    enum { LAND, CAPITALS, SPACE, LEAGUE, SCORE };
    const int me = g->now, need = players_dominion(g), land = g->land ? g->land : 1;
    int most = 1, place = 1;
    for (int p = 0; p < g->player_count; p++) {
        if (g->players[p].alive && g->players[p].score > most) most = g->players[p].score;
        place += p != me && g->players[p].alive && g->players[p].score > g->players[me].score;
    }
    for (int w = 0; w < WAYS_TO_WIN; w++) out[w] = (WinBar){.rival = NOBODY};
    for (int p = 0; p < g->player_count; p++) {
        if (!g->players[p].alive || (p != me && g->players[me].relation[p] == UNMET)) continue;
        const int far[WAYS_TO_WIN] = {
            [LAND] = share(g->players[p].land * 100 / land, need), [CAPITALS] = share(player_capitals(g, p), g->player_count), [SPACE] = share(space_count(g, p), SHIP_PARTS),
            [LEAGUE] = share(league_offices(g, p), league_needed(g, p)), [SCORE] = share(g->players[p].score, most)};
        for (int w = 0; w < WAYS_TO_WIN; w++) {
            if (p == me) out[w].percent = far[w];
            else if (far[w] > out[w].best) out[w].best = far[w], out[w].rival = p;
        }
    }
    out[LAND].name = "Dominion", out[CAPITALS].name = "Conquest", out[SPACE].name = "Space", out[LEAGUE].name = "Trade League", out[SCORE].name = "Score";
    SAY(out[LAND].mine, "%d%% of %d%%", g->players[me].land * 100 / land, need);
    SAY(out[CAPITALS].mine, "%d of %d", player_capitals(g, me), g->player_count);
    SAY(out[SPACE].mine, "%d of %d", space_count(g, me), SHIP_PARTS);
    SAY(out[LEAGUE].mine, "%d of %d", league_offices(g, me), league_needed(g, me));
    SAY(out[SCORE].mine, "place %d", place);
    SAY(out[LAND].how[0], "Hold that much land for %d turns.", DOMINION_TURNS);
    SAY(out[CAPITALS].how[0], "Take every capital. They have a star.");
    SAY(out[SPACE].how[0], "A Launch Site and %d ship parts.", SHIP_PARTS);
    SAY(out[SPACE].how[1], "Then hold that city for %d turns.", SHIP_TURNS);
    SAY(out[LEAGUE].how[0], "An office in %d%% of foreign cities, some with all.", LEAGUE_PERCENT);
    SAY(out[LEAGUE].how[1], "Needs %s. Keep them for %d turns.", TECHNOLOGIES[LEAGUE_TECH].name, LEAGUE_TURNS);
    SAY(out[SCORE].how[0], "The best on turn %d wins.", LAST_TURN);
}
