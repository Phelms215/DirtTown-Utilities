// Data cable: 150 m on a reel one carries, from a box to another box or to a building. On its way it is hung in brackets on poles and towers.
// Between two that are high up it hangs free; between two on the ground it lies the way one walked, also down in a trench, and stays there when
// dirt goes over it
#pragma once
#include "goods.h"
#include "net/rope.h"
#include "net/splices.h"
#include <cstdint>
#include <string>
#include <vector>

namespace cables {
constexpr int METERS = 150;                                        // on one reel
struct Stop { uint32_t id = 0; int slot = 0; };                    // what holds it, and in which place there
struct Stretch { double meters = 0; std::vector<rope::V> lies, shape; };      // lies: the way on the ground. Empty: it hangs. shape: as it is drawn
struct Cable {
    uint32_t id = 0;
    std::vector<Stop> stops;                                       // the first is the box it was begun at. The last is where it ends, when it is up
    std::vector<Stretch> stretches;                                // from each stop to the next
    bool up = false;
    rope::Line tail;                                               // while its reel is being walked: from the last stop to that
    std::vector<rope::V> loose;                                    // and how that lies
    unsigned gone = 0;                                             // ticks one of its stops has not been there
    double Meters() const { double m = 0; for (const Stretch& s : stretches) m += s.meters; return m; }
};
void Open(std::vector<Cable> was, std::vector<splices::Joined> joined, uint32_t next);
uint32_t Next();
const std::vector<Cable>& All();
splices::Book& Net();                                              // who is joined to whom, and who has data
void Joined();                                                     // something in Net was changed
unsigned Changes();                                                // goes up with every change of what has data, too
void Tick();
void Draw();
bool Held(goods::Kind k, HandHeld* h);
bool Empty(bool held);                                             // empty hands, at the data box of a building
std::string Unhook(uint32_t bracket, bool now);                    // one cable, the one that is looked at, out of a bracket: it stays in the others. Why it cannot be, or "". now: do it
int On(uint32_t id);                                               // how many cables are tied to that, or run through it
bool Wind(uint32_t cable);                                         // off, all of it, back on its reel: into the hands or down at the feet
void Lost(uint32_t id);                                            // that is not there any more: its cables come down
std::string Reaches(uint32_t cable, uint32_t from);                // where it goes from there, for the player
}
