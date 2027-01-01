// What is bolted on a wood pole of Lines & Power, or on the leg or the crossarm of a steel tower: the bracket data cable runs through, the service loop with its
// splice box, the pole box, and the street light. On a pole it holds its place through that mod's SDK, so nothing else goes there
#pragma once
#include "goods.h"
#include "net/rope.h"
#include <cstdint>
#include <vector>

namespace hung {
enum Kind { BRACKET, LOOP, POLE_BOX, LIGHT, KINDS };
constexpr uint32_t FIRST = 1000000;                                // their numbers begin here
struct Thing {
    uint32_t id = 0;
    Kind kind = BRACKET;
    uint32_t pole = 0;                                             // Lines & Power's number of it, or 0
    uint32_t tower = 0;                                            // else: ours of that piece of steel, see tags.h,
    int leg = 0;                                                   // and which of its legs or beams
    double up = 0, turn = 0;                                       // m from its foot, or along the beam; which side of the pole
    uint32_t clamp = 0;                                            // its place with Lines & Power, while the map is open
    bool here = false, firm = false, lit = false, beam = false;    // it is on something that is there; that stands; a light that is on; it hangs under a crossarm
    unsigned tried = 0;
    Pose at{};                                                     // its model: the origin at the pole, the front away from it
};
void Open(std::vector<Thing> was, uint32_t next);
uint32_t Next();
const std::vector<Thing>& All();
const Thing* Of(uint32_t id);
bool Boxed(const Thing& t);                                        // cables end in it
const char* Title(Kind k);
rope::V Tie(const Thing& t, int slot);                             // where the cable number `slot` is tied to it
int Slots(Kind k);
void Front(const Thing& t, double out[3]);                         // where one works on it
void Tick();
void Draw();
bool Held(goods::Kind k, HandHeld* h);                             // one of them in the hands: true when that was one
bool Empty(bool pressed, bool held);                               // empty hands. true: it has shown its card
bool Remove(uint32_t id);                                          // off the pole, into the hands. false: cables are on it
unsigned Changes();
}
