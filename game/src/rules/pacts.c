#include "pacts.h"

#include "players.h"
#include "rules.h"
#include "ties.h"
#include "units.h"

#define WARN_FORGET 10
enum { PACT_PAYS = 1, PACT_OPEN = 2, PACT_ASKS = 4 };     // from PACT_ASKS on: an Ask

static Pact *pact(Game *g, int a, int b) { return &g->deals[a].with[b]; }
static const Pact *pact_of(const Game *g, int a, int b) { return &g->deals[a].with[b]; }
static bool both_play(int a, int b) { return a != b && a >= 0 && b >= 0 && a < MAX_PLAYERS && b < MAX_PLAYERS; }

// --- Trades ---

// The last of them is worth most: it is for the newest units.
static int can_give(const Game *g, int from, int to)
{
    for (int good = GOOD_SEA - 1; good >= GOOD_HORSES; good--)
        if (g->deals[from].spare >> good & 1 && !player_holds(g, to, good) && tech_known(g, to, good_tech(good))) return good;
    return GOOD_NONE;
}

Trade pact_trade_for(const Game *g, int a, int b) { return both_play(a, b) ? (Trade){can_give(g, a, b), can_give(g, b, a)} : (Trade){0}; }

Trade pact_trade_now(const Game *g, int a, int b) { return both_play(a, b) ? (Trade){pact_of(g, a, b)->sends, pact_of(g, b, a)->sends} : (Trade){0}; }

bool pact_trading(const Game *g, int a, int b)
{
    Trade t = pact_trade_now(g, a, b);
    return t.gives || t.gets;
}

bool pact_allowed(const Game *g, int a, int b)
{
    return both_play(a, b) && g->players[a].alive && g->players[b].alive && g->players[a].relation[b] == PEACE && !pact_of(g, a, b)->rest;
}

void pact_trade(Game *g, int a, int b)
{
    Trade t = pact_trade_for(g, a, b);
    if (!pact_allowed(g, a, b) || pact_trading(g, a, b) || (!t.gives && !t.gets)) return;
    pact(g, a, b)->sends = t.gives, pact(g, b, a)->sends = t.gets;
    if (!t.gives) pact(g, a, b)->flags |= PACT_PAYS;
    if (!t.gets) pact(g, b, a)->flags |= PACT_PAYS;
    event_add(g, (Event){.kind = EVENT_TRADE, .who = a, .other = b, .what = t.gives, .extra = t.gets});
}

static void stop_trade(Game *g, int a, int b)
{
    pact(g, a, b)->sends = pact(g, b, a)->sends = GOOD_NONE;
    pact(g, a, b)->flags &= ~PACT_PAYS, pact(g, b, a)->flags &= ~PACT_PAYS;
}

static void rest(Game *g, int a, int b) { pact(g, a, b)->rest = pact(g, b, a)->rest = PACT_REST; }

void pact_trade_end(Game *g, int by, int with)
{
    if (!pact_trading(g, by, with)) return;
    stop_trade(g, by, with);
    rest(g, by, with);
    event_add(g, (Event){.kind = EVENT_TRADE_END, .who = by, .other = with});
}

int pact_income(const Game *g, int player)
{
    int gold = 0;
    for (int o = 0; o < MAX_PLAYERS && player < MAX_PLAYERS; o++)
        if (o != player) gold += ((pact_of(g, o, player)->flags & PACT_PAYS) != 0) * TRADE_GOLD - ((pact_of(g, player, o)->flags & PACT_PAYS) != 0) * TRADE_GOLD;
    return gold;
}

// --- Borders ---

bool pact_lets_in(const Game *g, int host, int guest) { return both_play(host, guest) && pact_of(g, host, guest)->flags & PACT_OPEN; }

void pact_borders(Game *g, int a, int b)
{
    if (!pact_allowed(g, a, b)) return;
    pact(g, a, b)->flags |= PACT_OPEN;
    if (!g->players[a].human || !g->players[b].human) pact(g, b, a)->flags |= PACT_OPEN;
    event_add(g, (Event){.kind = EVENT_BORDERS, .who = a, .other = b});
}

void pact_borders_end(Game *g, int by, int with)
{
    if (!pact_lets_in(g, by, with)) return;
    pact(g, by, with)->flags &= ~PACT_OPEN;
    if (!g->players[by].human || !g->players[with].human) pact(g, with, by)->flags &= ~PACT_OPEN;
    rest(g, by, with);
    units_leave_shut_land(g);
    event_add(g, (Event){.kind = EVENT_BORDERS_END, .who = by, .other = with});
}

// --- Asking ---

void pact_ask(Game *g, int rival, int person, Ask what)
{
    Pact *p = pact(g, rival, person);
    p->flags = (p->flags & (PACT_ASKS - 1)) | what * PACT_ASKS;
}

Ask pact_asked(const Game *g, int rival, int person) { return pact_of(g, rival, person)->flags / PACT_ASKS; }

// --- All of them ---

// Whoever walked in as a guest walks out again before the first blow.
void pacts_end(Game *g, int a, int b)
{
    if (!both_play(a, b)) return;
    bool open = pact_lets_in(g, a, b) || pact_lets_in(g, b, a);
    stop_trade(g, a, b);
    pact(g, a, b)->flags = pact(g, b, a)->flags = 0;
    if (open) units_leave_shut_land(g);
}

void pacts_take_turn(Game *g)
{
    for (int a = 0; a < g->player_count; a++)
        for (int b = 0; b < g->player_count; b++) {
            if (a == b) continue;
            Pact *p = pact(g, a, b);
            if (p->rest) p->rest--;
            if (p->warned > 1) p->warned--;
            if (at_war(g, a, b) || (g->turn % WARN_FORGET == 0 && !ties_feared(g, b))) p->warned = 0;      // a lead may come and go
            if (!g->players[a].alive || !g->players[b].alive) { stop_trade(g, a, b); p->flags = 0; continue; }
            bool gone = p->sends && !(g->players[a].goods >> p->sends & 1);         // only what it holds itself can go on
            if (gone || (p->flags & PACT_PAYS && g->players[a].gold < TRADE_GOLD && g->players[a].gold_rate < 0)) pact_trade_end(g, a, b);
        }
}

// --- Warnings ---

bool pact_warned(Game *g, int rival, int about)
{
    Pact *p = pact(g, rival, about);
    if (p->warned == 1) return true;
    if (!p->warned) {
        p->warned = WARN_TURNS + 1;
        event_add(g, (Event){.kind = EVENT_WARNED, .who = rival, .other = about});
    }
    return false;
}
