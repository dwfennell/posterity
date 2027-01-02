// Two rivals of an easier level against two of a harder one, over many games. See levels.sh, and rule.sh, which has two
// that follow a rule against two that do not. Each world is played twice with the seats changed: some seats are better.
#include <stdio.h>
#include <stdlib.h>
#include "../src/rules/game.h"
#include "../src/rules/city.h"
#include "../src/rules/players.h"
#include "worlds.h"

static Game g;
int level_of(int player);
static int easy, hard, shift;
int level_of(int player) { return (player + shift) % 2 ? hard : easy; }

static void count(long cities[2], long people[2])
{
    for (int i = 0; i < g.city_count; i++) {
        if (g.cities[i].owner >= 4) continue;
        int side = level_of(g.cities[i].owner) == hard;
        cities[side]++, people[side] += g.cities[i].population;
    }
}

int main(int argc, char **argv)
{
    int world = atoi(argv[1]), first = atoi(argv[2]), games = atoi(argv[3]), won = 0;
    long cities[2] = {0}, people[2] = {0};
    easy = atoi(argv[4]), hard = atoi(argv[5]);
    for (int n = 0; n < games; n++) {
        int seed = first + n / 2;
        shift = n % 2;
        game_setup_with(&g, &(GameSetup){.seed = seed, .players = 4, .difficulty = 1, .world = tool_world(world), .size = tool_size(world), .people = {ANYONE, ANYONE, ANYONE, ANYONE}});
        g.players[0].human = 0;
        while (!g.win_kind) {
            game_end_turn(&g);
            if (g.turn == 50) count(cities, people);
        }
        won += g.winner < 4 && level_of(g.winner) == easy;
    }
    printf("%d %d %d %ld %ld %ld %ld \n", world, games, won, cities[0], cities[1], people[0], people[1]);
}
