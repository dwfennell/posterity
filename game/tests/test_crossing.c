// Caravans and workers that cross the sea by themselves, and what can happen to them there.
#include "world.h"
#include "../src/rules/caravan.h"
#include "../src/view/menu.h"
#include "../src/view/player.h"

static int home, across;

// A strait from north to south, with a city of ours on one side and one of theirs on the other.
static void strait(bool know)
{
    world();
    g.players[0].relation[1] = g.players[1].relation[0] = PEACE;
    for (int y = 0; y < MAP_SIZE; y++) for (int x = 16; x < 22; x++) g.tiles[y][x].terrain = T_OCEAN, g.tiles[y][x].sea = 1;
    home = settle_at(0, 10, 20), across = settle_at(1, 28, 20);
    if (know) g.players[0].late_techs |= PORT_TECH >= 32 ? 1u << (PORT_TECH & 31) : 0, g.players[0].techs |= PORT_TECH < 32 ? 1u << (PORT_TECH & 31) : 0;
    for (int y = 0; y < MAP_SIZE; y++) for (int x = 0; x < MAP_SIZE; x++) g.tiles[y][x].seen = 3;
}

static int at_shore(int type)
{
    int u = put(type, 0, 15, 20);
    g.units[u].home = 1 + home, g.units[u].moves = 2;
    return u;
}

static void they_cross_once_they_know_how(void)
{
    static const uint8_t TYPES[] = {U_CARAVAN, U_WORKER, U_SETTLER, U_SWORDSMAN};
    for (int know = 0; know < 2; know++) for (int i = 0; i < 4; i++) {
        strait(know);
        int u = at_shore(TYPES[i]);
        CHECK_MSG(unit_move(&g, u, 1, 0) == (know && i < 2), "%d %d", know, i);
        if (!know || i >= 2) continue;
        CHECK(g.units[u].moves == 1 && g.units[u].afloat && !unit_aboard(&g, u) && unit_civilian_at(&g, g.units[u].at) == u);
        CHECK(!unit_can_road(&g, u) && !unit_can_improve(&g, u) && !unit_can_fort(&g, u));
        for (int step = 0; step < 6; step++) { g.units[u].moves = 2; CHECK(unit_move(&g, u, 1, 0)); }
        CHECK(g.units[u].at.x == 22 && !g.units[u].afloat);
    }
}

static void a_caravan_finds_its_way_over(void)
{
    strait(true);
    int u = at_shore(U_CARAVAN), turns = 0;
    Trip trips[4];
    CHECK(caravan_trips(&g, u, trips, 4) == 1 && trips[0].city == across && trips[0].turns > 2);
    for (caravan_send(&g, u, across, false); g.units[u].active && turns < 20; turns++) g.units[u].moves = 2, caravan_go(&g, u);
    CHECK_MSG(!g.units[u].active && turns <= trips[0].turns + 1, "%d", turns);
    strait(false);
    CHECK(!caravan_trips(&g, at_shore(U_CARAVAN), trips, 4));
}

static void enemy_ships_catch_them(void)
{
    for (int i = 0; i < 2; i++) {
        strait(true);
        int u = at_shore(U_CARAVAN), ship = put(i ? U_GALLEY : U_FRIGATE, 1, 18, 20);
        CHECK(unit_move(&g, u, 1, 0) && unit_move(&g, u, 0, 1));
        g.units[ship].moves = 2;
        CHECK(unit_move(&g, ship, -1, 0));
        g.units[ship].moves = 2;
        CHECK(!unit_move(&g, ship, -1, 1));                                     // at peace
        g.players[0].relation[1] = g.players[1].relation[0] = WAR;
        CHECK(unit_move(&g, ship, -1, 1));
        CHECK(g.units[u].active == i);                                          // a galley has room
        if (i) CHECK(g.units[u].owner == 1 && unit_aboard(&g, u) && unit_cargo_count(&g, ship) == 1);
    }
}

// Their own boat picks up whoever walks onto it, and sails around the others.
static void boats_and_swimmers_keep_apart(void)
{
    strait(true);
    int u = at_shore(U_WORKER), boat = put(U_GALLEY, 0, 17, 20);
    CHECK(unit_move(&g, u, 1, 0));
    g.units[boat].moves = 3;
    CHECK(!unit_can_step(&g, boat, (Point){16, 20}) && unit_cargo_count(&g, boat) == 0);
    CHECK(unit_move(&g, u, 1, 0) && unit_aboard(&g, u) && !g.units[u].afloat && unit_cargo_count(&g, boat) == 1);
    CHECK(unit_move(&g, boat, 1, 0) && g.units[u].at.x == 18);
}

static void the_orders_fit_the_sea(void)
{
    static Player p;
    strait(true);
    int u = at_shore(U_WORKER);
    unit_move(&g, u, 1, 0);
    g.units[u].moves = 2;
    player_start(&p, &g);
    p.selected = u;
    player_update(&p, &g, (Input){.a = true}, 0.02f);
    CHECK(p.screen == SCREEN_ORDERS);
    for (int i = 0; i < p.menu.count; i++) CHECK_MSG(!strstr(p.menu.lines[i].text, "road") && !strstr(p.menu.lines[i].text, "themselves"), "%s", p.menu.lines[i].text);
}

int main(void)
{
    RUN(they_cross_once_they_know_how); RUN(a_caravan_finds_its_way_over); RUN(enemy_ships_catch_them); RUN(boats_and_swimmers_keep_apart); RUN(the_orders_fit_the_sea);
    return FINISH();
}
