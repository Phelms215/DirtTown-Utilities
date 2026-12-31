// The game's own tow chains: is one on a hook, how hard does it pull there, and taking it off
#pragma once
#include <cstdint>
namespace game {
struct Chain { uint32_t id = 0; double pull = 0, other[3] = {}; };      // N, at the end that is there; where its other end is
bool ChainAt(uintptr_t site, const double at[3], double within, Chain* c);      // the nearest that has an end there
bool ChainOn(uintptr_t site, size_t from, int eye, size_t to, int other, double length);      // from one machine's eye to another's: its [[recovery]] points, counted from 0; m
bool ChainOff(uintptr_t site, uint32_t id);                        // put away, as the player's own key does it
}
