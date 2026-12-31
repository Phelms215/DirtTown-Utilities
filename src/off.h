// When the mod cannot run, the player is told so on the screen. The log says why, but few look there
#pragma once
#include "../third_party/modloader/modloader.h"
#include <cstdio>
#include <cstdlib>
#include <windows.h>

namespace off {
inline const MLApi* ml = nullptr;
inline char text[200] = "";
inline unsigned at = 0;

// Several of our mods can be off at once. Each takes the next turn, so that their notes do not cover each other
inline unsigned Turn() {
    char s[16] = "";
    GetEnvironmentVariableA("PHELMS215_NOTES", s, sizeof s);
    const unsigned turn = (unsigned)atoi(s);
    snprintf(s, sizeof s, "%u", turn + 1);
    SetEnvironmentVariableA("PHELMS215_NOTES", s);
    return turn;
}
inline void Tick(uintptr_t site) {
    static unsigned n = 0;
    if (site && n <= at && n++ == at) ml->Toast(text);
}
// known: is this version of the game one the mod has the addresses for
inline void Say(const MLApi* api, const char* mod, const char* title, bool known) {
    ml = api;
    snprintf(text, sizeof text, known ? "%s is off. mods\\modloader.log says why" : "%s is off: it does not work on this version of the game yet", title);
    at = 180 + Turn() * 300;
    ml->Subscribe(mod, ML_TICK, (void*)&Tick);
}
}
