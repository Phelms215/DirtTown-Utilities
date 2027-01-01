// The few things we ask of the game itself. All of it runs on the game's main thread and guards what it reads.
//   site.cpp      switching on, the open map and its save, where the player looks
//   draw.cpp      loading models and drawing them in the world
//   ground.cpp    reading and changing the ground
//   loose.cpp     things one lifts, drops and hauls
//   machines.cpp  what stands on the site
//   water.cpp     how deep the water is, in water.h
#pragma once
#include "../../third_party/modloader/modloader.h"
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

struct Pose { float x[4], y[4], z[4], pad[4]; double at[4]; };     // the game's own layout: left, up, forward, place
static_assert(sizeof(Pose) == 0x60);

namespace game {
// false: this version of the game is not known, and nothing here does anything. The log says so
bool Init(const MLApi* api, const char* mod, void (*on_draw)(uintptr_t site));

// ---- the site
bool SiteFiles(uintptr_t site, std::string* file, std::string* save, std::string* title);      // false on the main menu
bool Look(uintptr_t site, float* heading, float* yaw, float* pitch);                           // false when seated

// ---- models
int LoadModel(uintptr_t site, const char* path);                   // -1: it did not load. The game keeps one for each path
void Draw(uintptr_t site, int model, const Pose& at);              // only from on_draw
void Wear(uintptr_t site, size_t rock, int model);                 // only from on_draw: a rock looks like this 1 x 1 x 1 model, stretched to its size

// ---- the ground: cells with four layers each, from the bottom up
struct Layer { int material, extra; float thick; };                // extra: three bits of the game's own. They stay with the cell
float CellSize(uintptr_t site);                                    // 0: there is no ground
float Ground(uintptr_t site, double x, double z);                  // height in metres; not a number off the map
bool Cell(uintptr_t site, double x, double z, Layer out[4], float* base);
bool SetCell(uintptr_t site, double x, double z, const Layer in[4]);      // the game shows it a tick later
size_t Cells(uintptr_t site);                                      // how many the map has
size_t Topped(uintptr_t site, size_t from, size_t many, int material);      // of these, how many have this one on top
int Material(uintptr_t site, const char* name);                    // its number on this map, or -1

// ---- loose pieces. To the game each is a rock with corners of ours, so it carries, stacks, rides in a bed and is saved with
// no code of ours. Its half size tells one kind from another, and from real rocks.
struct Half { float x, y, z; };
struct Grip { float turn[4], hand[2][4], palm[2][4]; };            // how the piece in the arms is held, in its own frame
bool AddPiece(uintptr_t site, const Half& half, float kg, const double at[3], float yaw);
// The same with another cross-section: four corners as shares of the half size, -1 to 1 across and up. A board with its braces is one
bool AddBar(uintptr_t site, const Half& half, const float cross[4][2], float kg, const double at[3], float yaw);
bool IsPiece(uintptr_t site, size_t i, const Half& half);
void Pieces(uintptr_t site, std::vector<size_t>* out);              // all of ours, of any mod, in the order they lie in
void CallPiece(const Half& half, const char* four_letters);        // what the game's prompt says in place of "rock"
size_t Rocks(uintptr_t site);
bool RockAt(uintptr_t site, size_t i, Pose* out);
bool RockHalf(uintptr_t site, size_t i, Half* out);                // of any rock
bool RockGo(uintptr_t site, size_t i, const float speed[3]);       // of any rock: it moves that fast now, in m/s. One that sleeps wakes up, and falls if nothing is under it any more
bool RemoveRock(uintptr_t site, size_t i);                         // let go of first, when it is carried
int Carried(uintptr_t site);                                       // the one in the player's arms, or -1
bool LiftThis(uintptr_t site, size_t i);                           // that one and no other, if it is in reach
Grip& HeldBy(uintptr_t site);
void HandsOnIt(uintptr_t site);                                    // the hands go to the points of the grip, not to the outside of the piece's box
void HoldOn(uintptr_t site, bool on);                              // on: the piece just lifted stays in the hands when one walks off at once, or when something keeps it off them

// ---- machines
size_t Machines(uintptr_t site);
uintptr_t Machine(uintptr_t site, size_t i);
bool Name(uintptr_t machine, char* out, int n);
bool Where(uintptr_t machine, double xyz[3]);
bool Yaw(uintptr_t site, size_t i, float* yaw);
bool Footprint(uintptr_t site, size_t i, float out[4]);            // what it covers, in its own frame: across from, to, along from, to
bool Make(uintptr_t site, const char* item, const double at[3], double yaw, uintptr_t* machine);      // a new one, the player's, there
bool SendBack(uintptr_t site, size_t i);                           // to the station, at no cost
}
