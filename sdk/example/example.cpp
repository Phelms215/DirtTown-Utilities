// An example of a mod that works with Utilities: a wash house that takes data and water, and says whether it has them. The house is not
// drawn: what your things look like is up to your mod. Its data box and the stubs of its pipes are drawn by Utilities, as it asks for that. Without Utilities the mod still loads, and says so.
#include "../utilities.h"
#include "modloader.h"
#include <cstdio>
#include <cstring>
#include <initializer_list>

static const char* const MOD = "utilities_example";
static const MLApi* ml;
static const UtilitiesApi* utilities;
static uint32_t house = 0;
static const char* const WORDS[UTIL_KINDS] = { "data", "water", "a sewer", "gas" };

static void Place(uintptr_t site, const double at[3]) {
    UtilBuilding b{};
    b.mod = MOD; b.key = "wash_house"; b.title = "Wash house";
    memcpy(b.at, at, sizeof b.at);
    b.size[0] = 4; b.size[1] = 2.6; b.size[2] = 3;
    b.data[0] = 2; b.data[1] = 1.4;                                // on its left wall
    b.cable[0] = 2; b.cable[1] = 2.5;
    b.pipe[UTIL_WATER - 1][1] = -.6; b.pipe[UTIL_WATER - 1][2] = -2.5;      // a meter behind it, 60 cm down
    house = utilities->Building(site, &b);                         // the same key again moves it
    if (house) utilities->Show(house, 1);
    ml->Toast(house ? "The wash house stands here. Lead a data cable and a water pipe to it" : utilities->Why());
}
// Called when a building got something or lost it. Anything may be called from here
static void Told(uintptr_t, const UtilNews* n) {
    if (n->id != house || !house || n->kind < 0 || n->kind >= UTIL_KINDS) return;
    char t[96];
    snprintf(t, sizeof t, "The wash house %s %s", n->what == UTIL_ON ? "has" : "has lost", WORDS[n->kind]);
    ml->Toast(t);
}
static void Tick(uintptr_t site) {
    static bool asked = false;
    static unsigned opened = 0;
    if (!asked) {                                                  // from the first tick, so it does not matter which mod loads first
        asked = true;
        utilities = UtilitiesBind();
        if (utilities) utilities->Tell(MOD, Told); else ml->Log(MOD, "Utilities is not installed: nothing to do");
    }
    if (!utilities) return;
    if (const unsigned now = utilities->Opened(); now != opened) { opened = now; house = 0; }      // a mod with real buildings adds them again here: their cables wait for them
    double me[3];
    if (!opened || !ml->PlayerPos(site, me)) return;
    if (ml->KeyPressed(MOD, "wash house")) { const double at[3] = { me[0], me[1] - .95, me[2] }; Place(site, at); }      // PlayerPos is at chest height
    if (house && ml->KeyPressed(MOD, "ask")) for (const int kind : { UTIL_DATA, UTIL_WATER }) {
        UtilState s;
        char t[160];
        if (!utilities->State(house, kind, &s)) continue;
        snprintf(t, sizeof t, "Wash house, %s: %s", WORDS[kind], s.has ? "it has it" : s.why);
        ml->Toast(t);
    }
    if (ml->KeyPressed(MOD, "clear")) { utilities->Remove(house); house = 0; }
}
BOOL WINAPI DllMain(HINSTANCE h, DWORD why, LPVOID) {
    if (why != DLL_PROCESS_ATTACH || (ml = MLBind()) == nullptr) return TRUE;
    DisableThreadLibraryCalls(h);
    ml->Subscribe(MOD, ML_TICK, (void*)&Tick);
    return TRUE;
}
