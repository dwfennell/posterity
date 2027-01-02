// Nukes: one flight that ruins a city and everyone beside it, and that nobody forgives. And modern armor.
#include "world.h"
#include "../src/rules/ai.h"
#include "../src/rules/air.h"
#include "../src/rules/nuke.h"
#include "../src/rules/space.h"
#include "../src/view/player.h"

static int base, town;

static void ready(void)
{
    world();
    g.player_count = 3;
    g.players[2] = (Player_State){.alive = 1, .researching = NO_TECH, .target_city = NO_CITY, .gold = 100};
    for (int o = 0; o < 2; o++) g.players[2].relation[o] = g.players[o].relation[2] = PEACE;
    base = settle_at(0, 20, 34);
    town = settle_at(1, 20, 20);
    crowd(town, 12);
    settle_at(2, 40, 40);
    for (int y = 0; y < MAP_SIZE; y++) for (int x = 0; x < MAP_SIZE; x++) g.tiles[y][x].seen = 15, g.tiles[y][x].visible = 15;
}

static int drop(void)
{
    int nuke = put(U_NUKE, 0, 20, 34);
    g.units[nuke].moves = 1;
    return nuke;
}

static void a_nuke_ruins_a_city(void)
{
    ready();
    Point at = g.cities[town].center;
    int in = put(U_RIFLEMAN, 1, at.x, at.y), beside = put(U_TANK, 1, at.x + 1, at.y), away = put(U_TANK, 1, at.x + 3, at.y);
    int plane = put(U_FIGHTER, 1, at.x, at.y), own = put(U_TANK, 0, at.x, at.y + 1), people = g.cities[town].population;
    g.cities[town].buildings |= 1 << B_WALLS;
    int nuke = drop();
    CHECK(air_trip(&g, nuke, at) == AIR_STRIKE && air_fly(&g, nuke, at) == FIGHT_SHOT);
    CHECK(!g.units[in].active && !g.units[beside].active && !g.units[plane].active && !g.units[own].active && g.units[away].active);
    CHECK(!g.units[nuke].active);                                               // it does not come back
    CHECK_MSG(g.cities[town].population == people - people / 2, "%d of %d", g.cities[town].population, people);
    CHECK(g.cities[town].owner == 1 && g.cities[town].damage == HEALTH - 1);    // someone still has to walk in
    CHECK(!city_has(&g.cities[town], B_WALLS));
    bool told = false;
    for (int i = 0; i < g.event_count; i++) told |= g.events[i].kind == EVENT_NUKE && g.events[i].who == 0 && g.events[i].other == 1 && g.events[i].what == town;
    CHECK(told);
}

// It shows what is there, but only once a turn, like any plane that looks around.
static void a_nuke_is_no_free_scout(void)
{
    ready();
    int nuke = drop();
    CHECK(air_trip(&g, nuke, (Point){30, 30}) == AIR_LOOK);
    air_fly(&g, nuke, (Point){30, 30});
    CHECK(g.units[nuke].active && !g.units[nuke].moves);
}

static bool news_has(const Player *p, const char *text)
{
    for (int i = 0; i < p->news_count; i++) if (strstr(p->news[i], text)) return true;
    return false;
}

static void everyone_hears_of_a_nuke(void)
{
    for (int who = 0; who < 3; who++) {
        ready();
        static Player p;
        player_start(&p, &g);
        int nuke = drop();
        if (!who) {                                                             // whoever drops it reads what it does first
            p.selected = nuke;
            char info[64];
            p.plan.step[0] = (Point){g.cities[town].center.x - 20, g.cities[town].center.y - 34}, p.plan.count = 1;
            player_info(&p, &g, info, sizeof info);
            CHECK_MSG(strstr(info, "ruins") && !strstr(info, "of 10"), "%s", info);
        }
        air_fly(&g, nuke, g.cities[town].center);
        g.now = who;
        p.heard_count = 0;
        if (!who) continue;
        player_news(&p, &g);
        CHECK_MSG(news_has(&p, "nuke"), "player %d: %s", who, p.news[0]);
    }
}

static void nobody_forgives_a_nuke(void)
{
    ready();
    ties_ally_make(&g, 0, 2);
    CHECK(ties_allied(&g, 0, 2));
    int before = ties_feeling(&g, 2, 0);
    air_fly(&g, drop(), g.cities[town].center);
    CHECK_MSG(!ties_allied(&g, 0, 2) && ties_feeling(&g, 2, 0) <= before - NUKE_GRUDGE / 2, "%d, was %d", ties_feeling(&g, 2, 0), before);
    CHECK(ties_mood(&g, 2, 0) == MOOD_HOSTILE);
}

static void a_ship_waits_after_a_nuke(void)
{
    ready();
    city_add(&g.cities[town], B_LAUNCH);
    for (int i = 0; i < SHIP_PARTS; i++) space_add(&g, 1, i);
    for (int i = 0; i < SHIP_TURNS - 1; i++) player_take_turn(&g, 1);
    int left = space_turns(&g, 1);
    air_fly(&g, drop(), g.cities[town].center);
    CHECK_MSG(space_turns(&g, 1) == left + NUKE_SET_BACK && city_has(&g.cities[town], B_LAUNCH), "%d turns, were %d", space_turns(&g, 1), left);
}

static void nukes_take_work_not_gold(void)
{
    ready();
    g.players[0].techs = g.players[0].late_techs = ~0u;
    g.players[0].gold = 30000;
    city_set_item(&g, base, ITEM_UNIT(U_NUKE));
    CHECK(g.cities[base].item == ITEM_UNIT(U_NUKE) && city_item_cost(&g, base, ITEM_UNIT(U_NUKE)) > 1000 && !city_buy(&g, base));
}

// How many of 200 nukes get through to a city of theirs.
static int through(Point off, bool shield, int commander)
{
    int hits = 0;
    for (int i = 0; i < 200; i++) {
        ready();
        g.rng = 1000 + i * 7919;
        Point at = {g.cities[town].center.x + off.x, g.cities[town].center.y + off.y};
        int guard = put(U_TANK, 1, at.x, at.y), nuke = drop();
        if (shield) city_add(&g.cities[town], B_SHIELD);
        if (commander >= 0) wonder_place(&g, W_COMMAND, commander ? town : base);
        int people = g.cities[town].population;
        air_fly(&g, nuke, at);
        CHECK(!g.units[nuke].active && ties_mood(&g, 2, 0) == MOOD_HOSTILE);       // spent, and hated, either way
        hits += !g.units[guard].active;
        if (!off.x) CHECK(g.units[guard].active == (g.cities[town].population == people));
    }
    return hits;
}

static void shields_stop_nukes(void)
{
    Point center = {0, 0}, near = {FLAK_REACH, 0}, past = {FLAK_REACH + 1, 0};
    int half = through(center, true, -1), most = through(center, true, 1);
    CHECK_MSG(abs(half - 2 * (100 - SHIELD_PERCENT)) <= 25, "%d of 200", half);
    CHECK_MSG(abs(most - 2 * (100 - COMMAND_PERCENT)) <= 15, "%d of 200", most);
    CHECK(through(center, false, -1) == 200 && through(center, false, 1) == 200);   // the wonder alone does nothing
    CHECK(abs(through(center, true, 0) - half) <= 25);                              // nor does someone else's
    CHECK(through(near, true, -1) < 140 && through(past, true, -1) == 200);
}

static void you_are_told_of_a_shield(void)
{
    ready();
    city_add(&g.cities[town], B_SHIELD);
    static Player p;
    player_start(&p, &g);
    p.selected = drop();
    char info[64], odds[8];
    p.plan.step[0] = (Point){g.cities[town].center.x - 20, g.cities[town].center.y - 34}, p.plan.count = 1;
    player_info(&p, &g, info, sizeof info);
    snprintf(odds, sizeof odds, "%d%%", SHIELD_PERCENT);
    CHECK_MSG(strstr(info, odds) && strstr(info, "stop"), "%s", info);
}

static void rivals_build_shields_when_they_must(void)
{
    for (int foe = 0; foe < 2; foe++) {
        ready();
        g.players[1].techs = g.players[1].late_techs = ~0u;
        g.players[0].techs = g.players[0].late_techs = foe ? ~0u : 0;
        City *c = &g.cities[town];
        for (int b = 0; b < BUILDING_TYPES; b++) if (b != B_SHIELD) city_add(c, b);
        int shielded = 0;
        for (int i = 0; i < 40 && !shielded; i++) {
            c->item = ITEM_NONE;
            ai_start(&g, 1);
            while (ai_step(&g)) {}
            shielded = c->item == ITEM_BUILDING(B_SHIELD);
        }
        CHECK_MSG(shielded == foe, "foe with%s nukes: item %d", foe ? "" : "out", c->item);
    }
}

static void rivals_keep_nukes_for_ships(void)
{
    for (int ship = 0; ship < 2; ship++) {
        ready();
        g.players[0].techs = g.players[0].late_techs = 0;
        if (ship) city_add(&g.cities[base], B_LAUNCH);
        for (int i = 0; ship && i < SHIP_PARTS; i++) space_add(&g, 0, i);
        for (int i = 0; i < 6; i++) player_take_turn(&g, 0);
        int nuke = put(U_NUKE, 1, 20, 20);
        put(U_RIFLEMAN, 1, 20, 20);
        units_see(&g);
        ai_start(&g, 1);
        while (ai_step(&g)) {}
        CHECK_MSG(g.units[nuke].active == !ship, "with%s a ship", ship ? "" : "out");
    }
}

static void modern_armor_is_a_better_tank(void)
{
    const UnitInfo *t = &UNITS[U_TANK], *m = &UNITS[U_ARMOR];
    CHECK(m->attack > t->attack && m->defense > t->defense && m->moves > t->moves && t->becomes == U_ARMOR);
    CHECK(unit_is_soldier(U_ARMOR) && !unit_is_plane(U_ARMOR) && !unit_is_boat(U_ARMOR) && unit_needs(U_ARMOR) == GOOD_OIL);
    CHECK(unit_is_plane(U_NUKE) && !unit_is_soldier(U_NUKE));
    ready();
    Point at = {25, 25};
    int shooter, armor = put(U_ARMOR, 0, 25, 25);
    CHECK(air_guns(&g, U_BOMBER, 0, at, &shooter) == FIELD_GUNS && shooter == armor);
    g.players[0].techs = g.players[0].late_techs = ~0u;
    CHECK(city_can_make(&g, base, ITEM_UNIT(U_ARMOR)) && !city_can_make(&g, base, ITEM_UNIT(U_TANK)));
}

int main(void)
{
    RUN(a_nuke_ruins_a_city); RUN(a_nuke_is_no_free_scout); RUN(everyone_hears_of_a_nuke); RUN(nobody_forgives_a_nuke); RUN(a_ship_waits_after_a_nuke); RUN(nukes_take_work_not_gold);
    RUN(shields_stop_nukes); RUN(you_are_told_of_a_shield); RUN(rivals_build_shields_when_they_must);
    RUN(rivals_keep_nukes_for_ships); RUN(modern_armor_is_a_better_tank);
    return FINISH();
}
