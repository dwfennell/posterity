// Cities fish in the water beside land.
#include "world.h"
#include "../src/view/land.h"

static int port;

// Hills that feed nobody, with the sea two tiles to the east of a city.
static void shore(int people)
{
    world();
    for (int y = 0; y < MAP_SIZE; y++) for (int x = 0; x < MAP_SIZE; x++) {
        g.tiles[y][x].terrain = x >= 12 ? T_OCEAN : T_HILLS, g.tiles[y][x].sea = x >= 12, g.tiles[y][x].seen = 1;
    }
    port = settle_at(0, 10, 20);
    g.cities[port].population = people;
    city_assign_workers(&g);
}

static int fished(void)
{
    int n = 0;
    for (int y = 0; y < MAP_SIZE; y++) for (int x = 0; x < MAP_SIZE; x++) n += g.tiles[y][x].terrain == T_OCEAN && g.tiles[y][x].worked;
    return n;
}

static void know_fishing(void) { g.players[0].techs |= 1u << FISHING_TECH; }

static void people_work_the_water_beside_land(void)
{
    shore(3);
    CHECK_MSG(fished() > 0, "%d", fished());
    for (int y = 0; y < MAP_SIZE; y++) for (int x = 13; x < MAP_SIZE; x++) CHECK(!g.tiles[y][x].worked && g.tiles[y][x].city == NO_CITY);
    CHECK(g.tiles[20][12].city == port && city_reaching(&g, 12, 20) == port && city_reaching(&g, 13, 20) == NO_CITY);
}

static void the_water_is_not_land(void)
{
    shore(3);
    players_count_land(&g);
    int land = g.players[0].land;
    CHECK(land > 0);
    for (int y = 0; y < MAP_SIZE; y++) for (int x = 12; x < MAP_SIZE; x++) CHECK(!map_buildable(&g, x, y) && !city_can_build_at(&g, port, (Point){x, y}));
    CHECK(land_holder(&g, 12, 20) == NOBODY);            // its borders still wait for Navigation
}

static void fish_and_pearls_are_better_with_sailing(void)
{
    shore(3);
    Tile *fish = &g.tiles[20][12], *pearls = &g.tiles[21][12], *plain = &g.tiles[19][12];
    fish->good = 1, pearls->good = 2;
    CHECK(good_seen(&g, 0, fish) == GOOD_FISH && good_seen(&g, 0, pearls) == GOOD_PEARLS);
    CHECK(tile_yield(&g, 0, fish).food == tile_yield(&g, 0, plain).food + 1 && tile_yield(&g, 0, pearls).trade == tile_yield(&g, 0, plain).trade + 1);
    know_fishing();
    CHECK(tile_yield(&g, 0, fish).food == tile_yield(&g, 0, plain).food + 3 && tile_yield(&g, 0, pearls).trade == tile_yield(&g, 0, plain).trade + 3);
}

static void nobody_holds_or_trades_fish(void)
{
    shore(4);
    g.tiles[20][12].good = 1, g.tiles[21][12].good = 2;
    city_assign_workers(&g);
    players_count_land(&g);
    CHECK(g.tiles[20][12].worked && !(g.players[0].goods >> 1) && !player_holds(&g, 0, GOOD_FISH) && !player_holds(&g, 0, GOOD_PEARLS));
}

static void a_lighthouse_feeds_the_city_from_the_water(void)
{
    shore(3);
    CHECK(!city_can_make(&g, port, ITEM_BUILDING(B_LIGHTHOUSE)));
    know_fishing();
    CHECK(city_can_make(&g, port, ITEM_BUILDING(B_LIGHTHOUSE)));
    Yield before = city_yield(&g, port, &g.tiles[20][12]), hills = city_yield(&g, port, &g.tiles[20][7]);
    int food = g.cities[port].food;
    city_add(&g.cities[port], B_LIGHTHOUSE);
    city_assign_workers(&g);
    CHECK(city_yield(&g, port, &g.tiles[20][12]).food == before.food + LIGHTHOUSE_FOOD && city_yield(&g, port, &g.tiles[20][7]).food == hills.food);
    CHECK(g.cities[port].food > food && !city_can_make(&g, port, ITEM_BUILDING(B_LIGHTHOUSE)));
}

static void a_city_inland_has_no_use_for_one(void)
{
    shore(3);
    know_fishing();
    int inland = settle_at(0, 3, 30);
    city_assign_workers(&g);
    CHECK(!city_by_water(&g, inland) && !city_can_make(&g, inland, ITEM_BUILDING(B_LIGHTHOUSE)));
}

static void enemy_warships_keep_the_boats_in(void)
{
    shore(4);
    CHECK(g.tiles[20][12].worked);
    g.players[0].relation[1] = g.players[1].relation[0] = WAR;
    put(U_WAR_GALLEY, 1, 12, 20);
    city_assign_workers(&g);
    CHECK(!g.tiles[20][12].worked);
}

static void workers_are_not_sent_there(void)
{
    shore(4);
    CHECK(g.tiles[20][12].worked && !land_needs_work(&g, (Point){12, 20}));
    CHECK(land_mark(&g, (LandView){.mode = LAND_WORK}, 12, 20) == MARK_NONE);
}

static void the_panel_says_what_it_gives(void)
{
    shore(3);
    TileCard out;
    CHECK(land_card(&g, (Point){12, 20}, &out) && out.gives.food == 1 && out.gives.trade == 1);
    CHECK(land_card(&g, (Point){20, 20}, &out) && !out.gives.food && !out.gives.trade);
    CHECK(!land_dots(&g, (LandView){.mode = LAND_SETTLE}, (Point){20, 20}).food);
}

int main(void)
{
    RUN(people_work_the_water_beside_land);
    RUN(the_water_is_not_land);
    RUN(fish_and_pearls_are_better_with_sailing);
    RUN(nobody_holds_or_trades_fish);
    RUN(a_lighthouse_feeds_the_city_from_the_water);
    RUN(a_city_inland_has_no_use_for_one);
    RUN(enemy_warships_keep_the_boats_in);
    RUN(workers_are_not_sent_there);
    RUN(the_panel_says_what_it_gives);
    return FINISH();
}
