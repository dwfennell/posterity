// Nukes: one flight, and a city is in ruins. Everyone beside it dies, whoever they fight for, and nobody
// forgives whoever sent it. The ground is still the enemy's until a soldier walks in.
#ifndef NUKE_H
#define NUKE_H

#include "combat.h"
#include "types.h"

int nuke_stopped(const Game *g, int by, Point at);      // percent of nukes from this player that a shield stops here
FightResult nuke_drop(Game *g, int unit, Point at);     // where combat_can_attack says it may; the unit is gone

#endif
