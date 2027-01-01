// Says to Economy what stands on the map is worth: once all has settled, and again after something changed. Economy need not be there, and one older than
// version 5 is not asked. No game calls
#pragma once
#include "../../third_party/economy/economy.h"

class Teller {
public:
    static constexpr unsigned EVERY = 240, AGAIN = 60;             // ticks, 60 a second: from one count to the next, and until it is said again to one who was not ready
    void Open() { *this = {}; }                                    // another map
    // Each tick. changes: another number when there is something to count anew. sum() is dollars, below 0: it cannot tell yet, and is asked again
    template <class F> void Tick(const EconomyApi* economy, uintptr_t site, const char* mod, unsigned now, bool settled, unsigned changes, F sum) {
        if (!economy || economy->version < 5 || now < next) return;
        if (settled && (!counted || changes != seen)) {
            const double v = sum();
            counted = v >= 0; seen = changes; next = now + EVERY;
            if (v != value) { value = v; said = false; }
        }
        if (said) return;
        if (economy->Worth(site, mod, value, nullptr)) said = true; else if (next < now + AGAIN) next = now + AGAIN;
    }
private:
    unsigned next = 0, seen = 0;
    double value = -1;                                             // nobody can tell before the first count
    bool counted = false, said = false;
};
