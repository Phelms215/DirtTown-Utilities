// A machine's joints, bodies, levers and rams, without its script and without the loader's "extended luau". Any machine, also one of
// another mod: everything goes by the names in its item's file.
//
// Put machine.h, machine.cpp and machine_build.h into a mod's src/game (and build.h, if it has none). Then:
//     DllMain:   machine::Init(ml, "my_mod");
//     each tick: if (const uintptr_t m = machine::Find(site, "my_truck")) machine::Ram(m, "slew_ram", .5f);
//
// Call all of it from the tick, on the game's main thread. Ask for the machine anew each tick: it may have been sold since.
// Everything is guarded. A name the machine does not have: the call returns false, and nothing in the game is changed.
#pragma once
#include <cstddef>
#include <cstdint>

struct MLApi;

namespace machine {
// false: this version of the game is not known, or the call could not be hooked. Nothing here does anything then. The log says so
bool Init(const MLApi* api, const char* mod);

// ---- which one
size_t Count(uintptr_t site);
uintptr_t Get(uintptr_t site, size_t i);
bool Is(uintptr_t m, const char* item);                           // "my_truck" is the machine "my_truck_2" and "delivered_my_truck", but not "my_truck_long_2"
uintptr_t Find(uintptr_t site, const char* item, int nth = 0);    // 0: there is none
uintptr_t Driven(uintptr_t site);                                 // the one the player sits in. 0: on foot

// ---- what its item's file names. The game allows 32 controls with input and 32 moving joint axes on one machine
enum Kind { BODY, JOINT, LEVER, RAM };                            // [[body]], [[joint]], [[control]], [[ram]]
bool NameOf(uintptr_t m, Kind kind, int i, char* out, int n);     // the i-th. false: there are no more
bool Has(uintptr_t m, Kind kind, const char* name);

// ---- reading. The same values its script gets. Joints and bodies need no driver, no seat and no engine
bool Joint(uintptr_t m, const char* name, double* out);           // degrees of a hinge, metres of a slider
struct Part { double at[3]; float left[3], up[3], forward[3]; };  // at: where the model's origin would be if it moved with this part
bool Body(uintptr_t m, const char* name, Part* out);
void Place(const Part& p, const double model[3], double out[3]);  // a point of the model (+x left, +y up, +z forward), in the world
bool Lever(uintptr_t m, const char* name, double* out);           // a toggle: 1 or 0. An axis: -1 to 1, or 0 to 1
bool Occupied(uintptr_t m);                                       // of a hitched trailer: does its tow vehicle have a driver

// These two are read while the machine takes its step, so they start with the first time they are asked for
// On the staging5 game a press is only seen on a machine that has a ram
bool Pressed(uintptr_t m, const char* name);                      // a control of kind "press": true once for each press
double Speed(uintptr_t m);                                        // m/s forward, less than 0 backwards

// ---- driving
// ask: -1 to 1 of the ram's own rate; rate: a share of that, 0 to 1, or -1 for all of it. Call it every tick: soon after the last
// call the ram is its script's again. While it is called it goes before what the script asks, also when it asks 0.
// A ram with pump = "hand" always moves. One on an engine's pump needs the engine and a driver, as it does for a script.
// false: no such ram, one without a pump, or a machine that another player's game runs
bool Ram(uintptr_t m, const char* name, float ask, float rate = -1);

// A toggle that we can put out as well. The game keeps the player's own latch where only a script gets at it, so this one follows the
// presses: each turns the latch over, whichever way it stands. Read it every tick, and only one Switch for each toggle
struct Switch {
    bool on = false;
    bool Read(uintptr_t m, const char* name);
    void Off() { on = false; wait = 0; }
private:
    int latch = -1, wait = 0;
};
inline bool Switch::Read(uintptr_t m, const char* name) {
    double v;
    if (!Lever(m, name, &v)) return on;
    const int now = v > .5;
    if (latch < 0) on = now != 0;
    else if (now != latch) {
        if (on) Off(); else if (now) on = true; else wait = 6;     // it fell: a press, or the driver got out
    }
    latch = now;
    if (wait && !--wait && Occupied(m)) on = true;
    return on;
}

int Steps(uintptr_t m);                                           // how many steps it took since it was first asked something. For tests
}
