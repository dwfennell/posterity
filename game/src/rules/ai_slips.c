// How rivals are easier on Gentle and Fair. They earn what a person would from the same land, but judge
// worse. They never just sit there: a city always makes something, and settles where there is land. A slip
// hangs on the game, the turn and what it is about, so nothing has to be saved. People's own automatic
// cities and workers never slip. tools/levels.sh tells how much easier each level is.
#include "ai_parts.h"

// Gentle and Fair; on Hard they do their best.
typedef struct { uint8_t gentle, fair; } Slip;

// How far off it rates a choice, up or down.
static const Slip MISJUDGES[SLIPS] = {
    [SLIP_ITEM] = {80, 40},         // what a city makes, where most choices are worth 40 to 100
    [SLIP_TECH] = {80, 40},         // what to learn, in percent
};

// Percent of the times that it does not think of something.
static const Slip FORGETS[SLIPS] = {
    [SLIP_GOLD] = {40, 20},         // to buy, this turn
    [SLIP_WORK] = {60, 20},         // to find a worker something to do, this turn
    [SLIP_BATTLE] = {90, 30},       // to attack together, this turn
    [SLIP_PLAN] = {100, 40},        // to look for a way to win
};

#ifndef LEVEL_OF                    // tools/levels.c has rivals of two levels meet
#define LEVEL_OF(g, player) ((g)->difficulty)
#endif

static int strength(const Game *g, int player, Slip s)
{
    int level = LEVEL_OF(g, player);
    return g->players[player].human || level > 1 ? 0 : level ? s.fair : s.gentle;
}

static uint32_t mix(const Game *g, int player, SlipKind kind, int about)
{
    uint32_t h = g->seed * 2654435761u ^ (uint32_t)g->turn * 40503u ^ (uint32_t)(player * 64 + kind) * 2246822519u ^ (uint32_t)about * 3266489917u;
    h ^= h >> 15; h *= 2246822519u; h ^= h >> 13; h *= 3266489917u;
    return h ^ h >> 16;
}

int ai_misjudges(const Game *g, int player, SlipKind kind, int about)
{
    int off = strength(g, player, MISJUDGES[kind]);
    return off ? (int)(mix(g, player, kind, about) % (off * 2 + 1)) - off : 0;
}

bool ai_forgets(const Game *g, int player, SlipKind kind, int about)
{
    int percent = strength(g, player, FORGETS[kind]);
    return percent && (int)(mix(g, player, kind, about) % 100) < percent;
}
