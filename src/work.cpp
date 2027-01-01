#include "work.h"
#include "cables.h"
#include "hung.h"
#include "lines.h"
#include "offmap.h"
#include "splice.h"
#include "van.h"
#include <algorithm>

using namespace host;
namespace work {
constexpr unsigned MOMENT = 12;                                    // ticks
static unsigned since = 0, last = 0, touched = 0;
static int held_kind = -1;
static uint32_t spot = 0;
static double done = 0;
static bool spent = false;                                         // the key is still down from what it did last: it does nothing more until it was let go

static bool Ready() { return ticks - since >= MOMENT; }            // the hands have been as they are for a moment
void Changed() { since = ticks; done = 0; }
void Open() { since = last = touched = 0; held_kind = -1; spot = 0; done = 0; spent = false; }
void LetGo() { since = ticks; done = 0; }
bool Takes(uint32_t what, double seconds, bool held) {
    if (what != spot) { spot = what; done = 0; }
    touched = ticks;
    done = held && !spent ? done + 1 / (60 * seconds) : std::max(0., done - 1 / 30.);
    if (done < 1) return false;
    done = 0; since = ticks; spent = true;
    return true;
}
double Share() { return done; }
const char* ClimbWord() { return van::Aboard() ? "Climb out" : van::Near() ? "Climb into the bucket" : nullptr; }

void Held(goods::Kind k, HandHeld* h) {
    if (ticks - last > 2 || k != held_kind) since = ticks;
    last = ticks; held_kind = k;
    if (window) return;
    if (!Ready()) h->work_pressed = h->work_held = 0;
    if (smooth_pressed && Ready() && ClimbWord()) { van::Climb(); return; }
    if (hung::Held(k, h) || cables::Held(k, h)) return;
    lines::Held(k, h);
}
void Tick() {
    if (!work_held) spent = false;
    if (ticks - touched > 1) done = std::max(0., done - 1 / 30.);
    static bool full = false;
    if (full != (carried >= 0)) since = ticks;
    full = carried >= 0;
    if (!foot || full || window) return;
    const bool pressed = work_pressed && Ready(), held = work_held && Ready();
    if (smooth_pressed && Ready() && (van::Aboard() || van::Near())) { van::Climb(); return; }
    if (hung::Empty(pressed, held) || offmap::Empty(pressed) || cables::Empty(held) || splice::Empty(pressed) || lines::Empty(pressed, held)) return;
    van::Tells();
}
}
