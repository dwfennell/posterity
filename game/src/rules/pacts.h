// Agreements between two peoples at peace: one trade of goods, and open borders. War ends both.
// Also the warning that someone close to winning gets before others go to war over it.
#ifndef PACTS_H
#define PACTS_H

#include "types.h"

// What `a` would give `b` and get for it. With only one of the two, gold makes up for the other.
typedef struct { uint8_t gives, gets; } Trade;

Trade pact_trade_for(const Game *g, int a, int b);              // the best there is between them now; both GOOD_NONE if nothing
Trade pact_trade_now(const Game *g, int a, int b);              // the one they have
bool  pact_trading(const Game *g, int a, int b);
bool  pact_allowed(const Game *g, int a, int b);                // at peace, and not soon after they ended one
void  pact_trade(Game *g, int a, int b);
void  pact_trade_end(Game *g, int by, int with);
int   pact_income(const Game *g, int player);                   // gold a turn

bool  pact_lets_in(const Game *g, int host, int guest);         // the host has opened its land to them
void  pact_borders(Game *g, int a, int b);                      // each opens to the other. Between people, only `a` does
void  pact_borders_end(Game *g, int by, int with);

void  pacts_end(Game *g, int a, int b);                         // all of it, without a word: there is war
void  pacts_take_turn(Game *g);                                 // once a round, after the goods are counted

bool  pact_warned(Game *g, int rival, int about);               // long enough ago? If it has said nothing yet, it does so now

// A rival may ask a person for either. There is no answer but yes, and no, which ends the asking for a while.
typedef enum { ASK_NOTHING, ASK_TRADE, ASK_BORDERS } Ask;
void  pact_ask(Game *g, int rival, int person, Ask what);
Ask   pact_asked(const Game *g, int rival, int person);

#endif
