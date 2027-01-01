// How deep the game's water is on each cell of the ground, and changing it
#pragma once
#include "game.h"
#include "../net/drain.h"

namespace game {
void ForgetWater();                                                // another map was opened
bool WaterFits(uintptr_t site);                                    // is all of it where this version of the game should have it? Looked at once for each map. The log says what does not fit
bool WaterCells(uintptr_t site, drain::Grid* out);
bool Deep(uintptr_t site, uint32_t cell, float* meters);           // with a change that still waits
bool SetDeep(uintptr_t site, uint32_t cell, float meters);         // and reads it back. The game takes it over a few ticks later, and lets it flow from there

// The first change of a session is a tiny one, and it is watched until the game has taken it over. Call it with a cell that has water, and from then
// on each tick, until it is no longer TRYING
enum Proof { TRYING, PROVEN, BROKEN };
Proof ProveWater(uintptr_t site, uint32_t cell);
}
