// A small network that has played a great many games against rivals without it, and adds what it learned to how much a
// city wants each kind of thing. It knows only what its player does. tools/learn.py trains it and writes its numbers.
#pragma once
#include "types.h"

#define MIND_FACTS 72               // what it looks at
#define MIND_CELLS 32               // in between
// What it has a say in: one for each building and each unit, and for all wonders, the parts of a ship, and making gold.
// What came after it learned goes last, and it says nothing about it. Move all in before it is trained again.
enum { MIND_UNITS = B_LIGHTHOUSE, MIND_WONDER = MIND_UNITS + UNIT_TYPES, MIND_PART, MIND_WEALTH, MIND_TAUGHT, MIND_LATE = MIND_TAUGHT, MIND_KINDS = MIND_LATE + BUILDING_TYPES - MIND_UNITS };

typedef struct { int workers, settlers, soldiers, shooters, boats, warships, caravans, planes; } MindStock;

extern bool mind_silent;            // for tests of the rules beneath it

int  mind_kind(int item);
// Each fact as a whole number, 64 to a one, so that learning and playing see the same.
void mind_facts(const Game *g, int city, const MindStock *have, uint8_t out[MIND_FACTS]);
// How much more or less each kind is wanted, in the points of ai_pick_item.
#ifdef LEARN
void mind_wishes(const uint8_t facts[MIND_FACTS], float out[MIND_KINDS]);
#else
void mind_wishes(const uint8_t facts[MIND_FACTS], int out[MIND_KINDS]);
#endif
