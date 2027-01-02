// What some pages of the book show beside their lists: tables, bars and cards instead of sentences.
// Only the words and numbers; hud.c draws them. No N64 calls here.
#ifndef BOOK_PAGES_H
#define BOOK_PAGES_H

#include "menu.h"
#include "../rules/rules.h"

// How each government would change things, and what the chosen one would do to gold and science.
typedef enum { RULE_LOCKED, RULE_OPEN, RULE_COMING, RULE_NOW } RuleState;
typedef struct {
    uint8_t state;                              // a RuleState
    int8_t percent[EFFECTS], free_units;        // free_units: soldiers each city keeps for nothing
    char tag[16];                               // "now", or the idea it needs
} RuleRow;
typedef struct { RuleRow rows[GOVERNMENTS]; int gold[2], science[2]; bool same; } RulePage;          // now, and then

void rule_page(const Game *g, int chosen, RulePage *out);

typedef struct { int people, food, production, trade, made; char making[28]; bool idle; } CityRow;      // made: percent
void city_row(const Game *g, int city, CityRow *out);

typedef struct { int holder; bool met, open; char state[40], help[MENU_WIDTH * 2]; } WonderCard;     // holder: a player, or NOBODY
void wonder_card(const Game *g, int wonder, WonderCard *out);

// How far along the one at the controller is, and the best of the others as far as anybody can see.
#define WAYS_TO_WIN 5
typedef struct { const char *name; char mine[12], how[2][56]; int percent, best, rival; } WinBar;     // percents of what it takes; rival: who is the best, or NOBODY
void win_bars(const Game *g, WinBar out[WAYS_TO_WIN]);

#endif
