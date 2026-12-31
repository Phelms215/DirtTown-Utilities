// Holding a body of a machine where it is, and letting it go again with all it had. A pole that stands firm is held.
#pragma once
#include <cstdint>
namespace game {
// at: about where the body's middle is; kg and damp: what its item's file says, so that no other is taken for it. false: not found
bool Hold(uintptr_t site, uintptr_t machine, const double at[3], float kg, float damp);
bool Held(uintptr_t machine);
void LetGo(uintptr_t machine);
void KeepHeld(uintptr_t site);                                     // each tick: a new machine gets its weight in its first step
// A body that is free to move, found the same way: its speeds, in m/s and rad/s, and a push of so many N at a place and Nm about the upright.
// The push lasts for one step. Ask for the speeds first, each tick
bool Speed(uintptr_t site, uintptr_t machine, const double at[3], float kg, float damp, double speed[3], double spin[3]);
bool Push(uintptr_t site, uintptr_t machine, const double force[3], const double place[3], double turn);
// The same body: how it lies, and to lay it that way again, at rest
struct Lying { double at[3] = {}; float turned[4] = { 0, 0, 0, 1 }; };
bool Lies(uintptr_t site, uintptr_t machine, const double at[3], float kg, float damp, Lying* l);
bool Stir(uintptr_t site, uintptr_t machine, const double at[3], float kg, float damp);      // wakes it when it lies asleep, in the air too. true: it did
bool Lay(uintptr_t site, uintptr_t machine, const double at[3], float kg, float damp, const Lying& l);
// The player on foot stands there then, turned that way. What they carry falls down where they were. false: not on foot
bool SetPlayer(uintptr_t site, const double feet[3], float yaw);
int NearBodies(uintptr_t site, const double at[3], double within, char* out, int n);
void ForgetHeld();                                                 // the map was closed
}
