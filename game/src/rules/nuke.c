#include "nuke.h"

#include <stdlib.h>
#include "city.h"
#include "map.h"
#include "players.h"
#include "rules.h"
#include "space.h"
#include "ties.h"
#include "units.h"

static bool beside(Point a, Point b) { return abs(a.x - b.x) <= 1 && abs(a.y - b.y) <= 1; }

static void ruin(Game *g, int city)
{
    City *c = &g->cities[city];
    for (int lost = c->population / 2; lost > 0; lost--) city_shrink(g, city, true);
    for (int b = 0; b < BUILDING_TYPES; b++) if (b != B_LAUNCH && (b == B_WALLS || rng_next(&g->rng) % 2)) city_lose(c, b);
    c->damage = HEALTH - 1;
}

static int target_of(const Game *g, Point at)
{
    int center = combat_center_at(g, at);
    return center >= 0 ? g->cities[center].owner : g->units[unit_soldier_at(g, at)].owner;
}

int nuke_stopped(const Game *g, int by, Point at)
{
    for (int i = 0; i < g->city_count; i++) {
        const City *c = &g->cities[i];
        if (c->owner == by || !at_war(g, by, c->owner) || !city_has(c, B_SHIELD)) continue;
        if (abs(c->center.x - at.x) <= FLAK_REACH && abs(c->center.y - at.y) <= FLAK_REACH) return wonder_holder(g, W_COMMAND) == c->owner ? COMMAND_PERCENT : SHIELD_PERCENT;
    }
    return 0;
}

static void blast(Game *g, Point at)
{
    for (int i = 0; i < g->unit_count; i++) if (g->units[i].active && beside(g->units[i].at, at)) unit_remove(g, i);
    for (int y = at.y - 1; y <= at.y + 1; y++)
        for (int x = at.x - 1; x <= at.x + 1; x++) {
            if (!map_inside(x, y) || g->tiles[y][x].density) continue;
            Tile *t = &g->tiles[y][x];
            t->improved = t->post = t->road = t->fort = t->castle = t->work = 0;
            if (t->rail) t->rail = 0, t->claimed = 0;
        }
}

FightResult nuke_drop(Game *g, int unit, Point at)
{
    int by = g->units[unit].owner, center = combat_center_at(g, at), other = target_of(g, at);
    bool stopped = (int)(rng_next(&g->rng) % 100) < nuke_stopped(g, by, at);
    Point from = g->units[unit].at;
    unit_remove(g, unit);
    if (!stopped) blast(g, at);
    event_add(g, (Event){.kind = EVENT_NUKE, .who = by, .other = other, .what = center >= 0 ? center : NO_CITY, .extra = stopped, .from = from, .at = at});
    if (center >= 0 && !stopped) {
        ruin(g, center);
        if (city_has(&g->cities[center], B_LAUNCH)) space_hit(g, other, by, NUKE_SET_BACK);
    }
    for (int o = 0; o < g->player_count; o++) {
        if (o == by || !g->players[o].alive) continue;
        ties_ally_end(g, by, o);
        ties_warm(g, o, by, -NUKE_GRUDGE);
    }
    city_assign_workers(g);
    players_check_alive(g);
    return FIGHT_SHOT;
}
