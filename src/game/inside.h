// What the files of src/game share among themselves
#pragma once
#include "build.h"
#include "game.h"
#include <windows.h>

namespace game {
struct Text { const char* p; uint64_t n; char buf[16]; };          // the game's std::string
inline Text Str(const char* s) { return Text{ s, strlen(s), {} }; }

extern const MLApi* ml;
extern const char* mod;
extern const GameBuild* B;                                         // null while we are off
template <class F> F Fn(const Routine& r) { return reinterpret_cast<F>(ml->game + r.rva); }

constexpr size_t MATERIAL = 0x178, ROCK = 0x480, POSE = 0x160;
bool HookPrompt();                                                 // in loose.cpp
bool HookStuck();                                                   // what settled into loose ground can be lifted
}
