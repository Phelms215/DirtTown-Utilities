// The splicing van: its legs, its boom, and whoever stands in its bucket
#pragma once
#include "line/boom.h"
#include "game/machine.h"
#include <cstdint>
#include <string>
#include <vector>

namespace van {
struct Van {
    uintptr_t m = 0;
    uint32_t id = 0;
    double at[3] = {};
    boom::Boom boom;
    boom::Read read;
    boom::Ask ask;
    bool sat = false, fresh = true;                                // the player sits in it; it was only just found
};
void Open();
void Tick();
bool Close(const double at[3], double within);                     // one is parked that near
bool Aboard();                                                     // the player stands in the bucket of one
bool Near();                                                       // or before a bucket that is low enough to climb into
void Climb();                                                      // in or out
bool InBucket();                                                   // in any bucket, also of a truck of Lines & Power
bool Tells();                                                      // empty hands: the bucket's card. true: it was shown
}
