// What one carries for all this: brackets, the service loop, pole boxes, street lights, reels of data cable, lengths of pipe, valves and meters. Each is a tool of
// Hand Tools, so it is lifted, put down, laid on a truck and saved like any other
#pragma once
#include "host.h"

namespace goods {
enum Kind { BRACKET, LOOP, POLE_BOX, LIGHT, REEL, REEL_OUT, WATER, SEWER, GAS, WATER_VALVE, GAS_VALVE, WATER_METER, GAS_METER, KINDS };      // REEL_OUT: a reel whose cable is tied somewhere
void Join();                                                       // once
void Open();
void Tick();                                                       // unpacks what was delivered
bool Held(Kind* out);                                              // what the player has in the hands
bool TakeUp(Kind k);                                               // a new one into empty hands
void Give(Kind k);                                                 // the same, or down at their feet when the hands are full
void UseUp();                                                      // the one in the hands is gone
void Swap(Kind k);                                                 // in its place comes this
bool Swapping();                                                   // it is on its way into the hands
bool Go(const double feet[3]);                                     // the player stands there then, and still has what they carried. false: not on foot
bool Put(Kind k, const double at[3], double yaw);                  // lies there. at: the middle of its lower side
struct Lying { size_t rock; double at[3]; float yaw; };
std::vector<Lying> All(Kind k);                                    // those that lie on the map, the last one first: so each can be removed in turn
void Take(size_t rock);                                            // away with it
const char* Title(Kind k);
const char* Id(Kind k);                                            // "utilities.bracket"
}
