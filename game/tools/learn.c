// Plays the games that the small network of ai_mind.c learns from: two rivals with it against two without. See learn.py.
//   learn <numbers> <first map> <games> <mode> <file for what it saw> <games at once>
// Mode: 0 plays as it would in the game, 1 tries things out, and writes them down.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>
#include "rules/ai_mind.h"
#include "rules/ai_parts.h"
#include "rules/city.h"
#include "rules/game.h"
#include "rules/league.h"
#include "rules/space.h"
#include "worlds.h"

#define HEAT 6.f                    // how far apart in points two wishes are, before the lesser one is seldom tried
#define ALL_FACTS 24                // that only the teacher sees: how everybody really does
#define STEPS 6000                  // most choices of one player in one game

float learn_in[MIND_CELLS][MIND_FACTS + 1], learn_out[MIND_TAUGHT][MIND_CELLS + 1];

typedef struct { uint8_t facts[MIND_FACTS], all[ALL_FACTS], wanted[MIND_KINDS], kind, turn, pad; float chance; } Step;     // wanted: 255 is not to be had
typedef struct { int32_t steps, won; } Head;

static Game g;
static Step seen[MAX_PLAYERS][STEPS];
static int count[MAX_PLAYERS], learners, mode;
static uint32_t dice;
static float roll(void) { dice ^= dice << 13; dice ^= dice >> 17; dice ^= dice << 5; return (dice >> 8) / 16777216.f; }

static uint8_t share(int mine, int all) { return all > 0 ? mine * 255.f / all : 0; }

static void look_at_all(const Game *s, int me, uint8_t out[ALL_FACTS])
{
    int sum[7] = {0}, most[7] = {0}, own[7] = {0}, n = 0, far = 0, mine_far = 0;
    for (int p = 0; p < s->player_count; p++) {
        int v[7] = {s->players[p].land, 0, 0, s->players[p].science_rate, 0, player_strength(s, p), 0};
        for (int c = 0; c < s->city_count; c++) if (s->cities[c].owner == p) v[1] += s->cities[c].population, v[2] += s->cities[c].production, v[6]++;
        for (int t = 0; t < TECHS; t++) v[4] += tech_known(s, p, t);
        for (int i = 0; i < 7; i++) { sum[i] += v[i]; if (p == me) own[i] = v[i]; else if (v[i] > most[i]) most[i] = v[i]; }
        int ship = s->players[p].flight ? 200 + 5 * (10 - space_turns(s, p)) : space_count(s, p) * 40, league = league_offices(s, p) * 100 / league_needed(s, p);
        if (p == me) out[14] = ship > 255 ? 255 : ship, out[15] = league > 255 ? 255 : league, mine_far = s->players[p].holds * 40, out[16] = player_capitals(s, p) * 60;
        else { if (ship > out[17]) out[17] = ship; if (league > out[18]) out[18] = league; if (player_capitals(s, p) * 60 > out[19]) out[19] = player_capitals(s, p) * 60; if (s->players[p].holds * 40 > far) far = s->players[p].holds * 40; }
    }
    for (int i = 0; i < 7; i++) out[n++] = share(own[i], sum[i]), out[n++] = share(most[i], sum[i]);
    out[20] = mine_far, out[21] = far, out[22] = s->turn, out[23] = s->players[me].league * 20;
}

int learn_choose(const Game *s, int city, const MindStock *have, const int offered[MIND_KINDS], const int wanted[MIND_KINDS])
{
    int me = s->cities[city].owner;
    if (!(learners >> me & 1)) return -1;
    uint8_t facts[MIND_FACTS];
    float wish[MIND_KINDS], rate[MIND_KINDS], top = -1e9f, sum = 0;
    mind_facts(s, city, have, facts);
    mind_wishes(facts, wish);
    int best = MIND_WEALTH;
    for (int k = 0; k < MIND_KINDS; k++) {
        if (!offered[k]) continue;
        int w = wanted[k] > 254 ? 254 : wanted[k];
        rate[k] = w + wish[k];
        if (rate[k] > top) top = rate[k], best = k;
    }
    if (!mode) return best;
    for (int k = 0; k < MIND_KINDS; k++) if (offered[k]) sum += rate[k] = expf((rate[k] - top) / HEAT);
    float at = roll() * sum;
    for (int k = 0; k < MIND_KINDS; k++) if (offered[k]) { best = k; if ((at -= rate[k]) <= 0) break; }
    if (count[me] < STEPS) {
        Step *o = &seen[me][count[me]++];
        memset(o, 0, sizeof *o);
        memcpy(o->facts, facts, sizeof facts);
        look_at_all(s, me, o->all);
        for (int k = 0; k < MIND_KINDS; k++) o->wanted[k] = offered[k] ? wanted[k] > 254 ? 254 : wanted[k] : 255;
        o->kind = best, o->turn = s->turn, o->chance = logf(rate[best] / sum);
    }
    return best;
}

int main(int argc, char **argv)
{
    static const int SEATINGS[] = {3, 12, 5, 10, 6, 9}, MAPS[] = {0, 1, 4, 0, 1, 4, 0, 1, 4, 2, 3, 5};
    if (argc < 7) { printf("%d %d %d %d %zu\n", MIND_FACTS, MIND_CELLS, MIND_TAUGHT, ALL_FACTS, sizeof(Step)); return 0; }
    FILE *f = fopen(argv[1], "rb");
    if (!f || fread(learn_in, sizeof learn_in, 1, f) != 1 || fread(learn_out, sizeof learn_out, 1, f) != 1) return 1;
    fclose(f);
    int first = atoi(argv[2]), games = atoi(argv[3]), jobs = atoi(argv[6]);
    mode = atoi(argv[4]);
    int *shared = mmap(NULL, 64 * sizeof(int), PROT_READ | PROT_WRITE, MAP_ANON | MAP_SHARED, -1, 0);       // next game, wins, and wins by kind
    for (int j = 0; j < jobs; j++) {
        if (fork()) continue;
        char name[300];
        snprintf(name, sizeof name, "%s.%d", argv[5], j);
        f = mode ? fopen(name, "wb") : NULL;
        for (int i; (i = __sync_fetch_and_add(&shared[0], 1)) < games;) {
            int seed = first + i / 2, place = MAPS[i / 2 % 12];         // each world twice, with the seats changed
            game_setup_with(&g, &(GameSetup){.seed = seed, .players = 4, .difficulty = 2, .world = tool_world(place), .size = tool_size(place), .people = {ANYONE, ANYONE, ANYONE, ANYONE}});
            g.players[0].human = 0;
            learners = i % 2 ? SEATINGS[seed % 6] : 15 & ~SEATINGS[seed % 6];
            dice = (first + i) * 2654435761u | 1;
            memset(count, 0, sizeof count);
            while (!g.win_kind) game_end_turn(&g);
            bool won = learners >> g.winner & 1;
            __sync_fetch_and_add(&shared[1], won);
            __sync_fetch_and_add(&shared[(won ? 10 : 20) + g.win_kind], 1);
            for (int p = 0; p < 4 && f; p++) if (count[p]) {
                Head h = {count[p], g.winner == p};
                fwrite(&h, sizeof h, 1, f);
                fwrite(seen[p], sizeof(Step), count[p], f);
            }
        }
        if (f) fclose(f);
        _exit(0);
    }
    while (wait(NULL) > 0) {}
    printf("%.4f land %d capitals %d score %d space %d league %d against %d %d %d %d %d\n", (double)shared[1] / games, shared[11], shared[12], shared[14], shared[15], shared[16], shared[21], shared[22], shared[24], shared[25], shared[26]);
    return 0;
}
