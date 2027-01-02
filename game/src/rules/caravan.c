#include "caravan.h"

#include <stdlib.h>
#include "city.h"
#include "league.h"
#include "map.h"
#include "path.h"
#include "players.h"
#include "rules.h"
#include "units.h"

#define TRIP_LIMIT 100              // moves
#define GOLD_FOR_MADE 2             // what a unit of production is worth in gold, to compare trips
#define SETTING_OUT 4               // turns added to each trip, so that a tiny one next door is not the best

static bool is_caravan(const Unit *u) { return u->active && u->type == U_CARAVAN; }

// Before an office there takes its share.
static int full_price(const Game *g, int player, int home, int city)
{
    const City *c = &g->cities[city];
    bool abroad = c->owner != player;
    if (home == city) return 0;
    if (abroad && (c->owner >= MAX_PLAYERS || g->players[player].relation[c->owner] != PEACE)) return 0;
    int distance = 0;
    if (home >= 0) {
        Point from = g->cities[home].center;
        int dx = abs(c->center.x - from.x), dy = abs(c->center.y - from.y);
        distance = dx > dy ? dx : dy;
    }
    if (distance > TRADE_FAR) distance = TRADE_FAR;
    int gold = (TRADE_BASE + distance * TRADE_STEP) * (100 + (abroad ? TRADE_ABROAD : 0)) / 100 * (wonder_holder(g, W_EXHIBITION) == player ? FAIR_TIMES : 1);
    return gold * (100 + unit_more(g, player, U_CARAVAN)) / 100;
}

int caravan_pays(const Game *g, int player, int home, int city)
{
    int gold = full_price(g, player, home, city);
    return g->cities[city].owner != player && league_office(g, player, city) ? gold * OFFICE_AGAIN / 100 : gold;
}

bool caravan_can_repeat(const Game *g, int unit)
{
    const Unit *u = &g->units[unit];
    return is_caravan(u) && u->home && u->home <= g->city_count && g->cities[u->home - 1].owner == u->owner;
}

bool caravan_repeats(const Game *g, int unit) { return g->units[unit].automatic && caravan_can_repeat(g, unit); }

int caravan_gold(const Game *g, int unit, int city)
{
    const Unit *u = &g->units[unit];
    if (!is_caravan(u)) return 0;
    return caravan_repeats(g, unit) ? full_price(g, u->owner, u->home - 1, city) * TRIP_PAYS / 100 : caravan_pays(g, u->owner, u->home - 1, city);
}

bool caravan_knows(const Game *g, int player, int city)
{
    const City *c = &g->cities[city];
    Point dock;
    if (g->tiles[c->center.y][c->center.x].seen >> player & 1) return true;
    return c->owner < MAX_PLAYERS && g->players[player].relation[c->owner] != UNMET && tech_known(g, player, PORT_TECH) && city_dock(g, city, false, &dock);
}

bool caravan_sails(const Game *g, int player, Point from, int city)
{
    const Tile *t = &g->tiles[from.y][from.x];
    Point dock;
    return tech_known(g, player, PORT_TECH) && t->density && t->city != city && g->cities[t->city].owner == player && city_dock(g, t->city, false, &dock) && city_dock(g, city, false, &dock);
}

int caravan_help(const Game *g, int unit, int city)
{
    const Unit *u = &g->units[unit];
    const City *c = &g->cities[city];
    return is_caravan(u) && c->owner == u->owner && ITEM_IS_WONDER(c->item) && city_can_make(g, city, c->item) ? CARAVAN_COST : 0;
}

static bool houses_of(const Game *g, int city, int x, int y)
{
    return map_inside(x, y) && g->tiles[y][x].density && g->tiles[y][x].city == city;
}

static bool beside(const Game *g, int city, Point at)
{
    for (int y = at.y - 1; y <= at.y + 1; y++)
        for (int x = at.x - 1; x <= at.x + 1; x++) if (houses_of(g, city, x, y)) return true;
    return false;
}

bool caravan_there(const Game *g, int unit, int city)
{
    return !unit_aboard(g, unit) && beside(g, city, g->units[unit].at);
}

// --- Choosing where to go ---

// Half moves to the edge of a city, or PATH_FAR.
static int way_to(const Game *g, int city, PathField field)
{
    const City *c = &g->cities[city];
    int best = PATH_FAR;
    for (int y = c->low.y - 1; y <= c->high.y + 1; y++)
        for (int x = c->low.x - 1; x <= c->high.x + 1; x++)
            if (map_inside(x, y) && field[y][x] < best && beside(g, city, (Point){x, y})) best = field[y][x];
    return best;
}

#define OFFICE_WORTH 80             // in gold, for one more office
static int trip_worth(Trip t) { return (t.amount * (t.help ? GOLD_FOR_MADE : 1) + t.office * OFFICE_WORTH) * 100 / (t.turns + SETTING_OUT); }

static int insert(Trip *out, int count, int room, Trip t)
{
    int at = count;
    while (at > 0 && trip_worth(out[at - 1]) < trip_worth(t)) at--;
    if (at >= room) return count;
    if (count < room) count++;
    for (int i = count - 1; i > at; i--) out[i] = out[i - 1];
    out[at] = t;
    return count;
}

// The cities where others of theirs will have opened an office first, as bits.
static uint64_t offices_to_come(const Game *g, int unit)
{
    uint64_t cities = 0;
    for (int i = 0; i < g->unit_count; i++) {
        const Unit *u = &g->units[i];
        if (i == unit || !is_caravan(u) || u->owner != g->units[unit].owner || u->order != ORDER_TRADE) continue;
        const Tile *t = &g->tiles[u->goal.y][u->goal.x];
        if (t->density) cities |= 1ull << t->city;
    }
    return cities;
}

int caravan_trips(const Game *g, int unit, Trip *out, int room)
{
    static PathField field;
    const Unit *u = &g->units[unit];
    int count = 0, turn = unit_of(g, u)->moves * PATH_MOVE;
    if (!is_caravan(u) || unit_aboard(g, unit)) return 0;
    uint64_t to_come = offices_to_come(g, unit);
    Trip best_help = {0};
    bool looked = false;                            // the way is only worth asking for if somewhere wants the caravan
    for (int i = 0; i < g->city_count; i++) {
        int gold = caravan_gold(g, unit, i), help = caravan_help(g, unit, i);
        if ((!gold && !help) || !caravan_knows(g, u->owner, i)) continue;
        bool sails = gold && caravan_sails(g, u->owner, u->at, i);
        if (!looked) path_trade(g, u->owner, &u->at, 1, TRIP_LIMIT, field);
        looked = true;
        int way = way_to(g, i, field);
        if (way == PATH_FAR && !sails) continue;
        Trip t = {.city = i, .turns = sails ? 0 : (way + turn - 1) / turn};
        if (help && way != PATH_FAR) {
            t.help = true;
            t.amount = help;
            count = insert(out, count, room, t);
            if (!best_help.help || trip_worth(t) > trip_worth(best_help)) best_help = t;
        }
        if (gold) t.help = false, t.office = g->cities[i].owner != u->owner && !league_office(g, u->owner, i) && !(to_come >> i & 1) ? 1 + league_lacks(g, u->owner, g->cities[i].owner) : 0, t.amount = gold, count = insert(out, count, room, t);
    }
    bool helps = false;
    for (int i = 0; i < count; i++) helps |= out[i].help;
    if (best_help.help && !helps && room > 1) out[count - 1] = best_help;       // a list always has one wonder to help
    return count;
}

// --- Going there ---

static void arrive(Game *g, int unit, int city, int amount)
{
    Unit *u = &g->units[unit];
    City *c = &g->cities[city];
    bool help = u->order == ORDER_SUPPLY;
    if (help) c->build_store += amount;
    else g->players[u->owner].gold += amount;
    event_add(g, (Event){.kind = EVENT_CARAVAN, .who = u->owner, .other = NOBODY, .what = city, .extra = amount, .foe = help ? c->item : NOBODY, .from = u->at, .at = u->at});
    if (!help) {
        g->tiles[c->center.y][c->center.x].seen |= 1 << u->owner;
        if (league_welcome(g, u->owner, city)) event_add(g, (Event){.kind = EVENT_OFFICE, .who = u->owner, .other = c->owner, .what = city, .at = c->center});
    }
    if (!help && caravan_repeats(g, unit)) u->order = ORDER_HOME, u->moves = 0;
    else u->active = false;
}

// True once it is beside the city.
static bool walk_to(Game *g, int unit, int city)
{
    static PathField field;
    static Point goals[MAP_MAX * MAP_MAX];
    Unit *u = &g->units[unit];
    const City *c = &g->cities[city];
    int count = 0;
    if (caravan_there(g, unit, city)) return true;
    // Any house will do, and the middle of a town at peace is closed.
    for (int y = c->low.y; y <= c->high.y; y++) for (int x = c->low.x; x <= c->high.x; x++) if (houses_of(g, city, x, y)) goals[count++] = (Point){x, y};
    path_for(g, unit, goals, count, TRIP_LIMIT, field);
    if (field[u->at.y][u->at.x] == PATH_FAR) { u->order = ORDER_NONE; return false; }
    while (u->moves && unit_walk(g, unit, field)) if (caravan_there(g, unit, city)) return true;
    return false;
}

void caravan_go(Game *g, int unit)
{
    Unit *u = &g->units[unit];
    if (u->order == ORDER_HOME) {
        if (!caravan_repeats(g, unit)) { u->order = ORDER_NONE; return; }
        if (!walk_to(g, unit, u->home - 1) || !u->moves || (g->turn + u->home) % TRIP_EVERY) return;
        u->order = ORDER_TRADE;
    }
    int city = g->tiles[u->goal.y][u->goal.x].city;
    int amount = city >= g->city_count ? 0 : u->order == ORDER_SUPPLY ? caravan_help(g, unit, city) : caravan_gold(g, unit, city);
    if (!amount) { u->order = ORDER_NONE; return; }         // a war, or the wonder is finished: ask again
    bool sails = u->moves && u->order == ORDER_TRADE && caravan_sails(g, u->owner, u->at, city);
    if (sails || walk_to(g, unit, city)) arrive(g, unit, city, amount);
}

void caravan_send(Game *g, int unit, int city, bool help)
{
    g->units[unit].goal = g->cities[city].center;
    g->units[unit].order = help ? ORDER_SUPPLY : ORDER_TRADE;
    caravan_go(g, unit);
}
