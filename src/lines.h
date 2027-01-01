// Water, sewer and gas in the game: pipes one lays by hand in a trench, from the stub of a building to that of a main, and covers with dirt. And
// what goes on them: shutoff valves, meters, the catch basin and the regulator station
#pragma once
#include "goods.h"
#include "net/pipes.h"

namespace lines {
void Open(pipes::Book was);
const pipes::Book& Book();
pipes::Book::State Works(uint32_t on, pipes::Kind k, std::string* why);      // of a building
void Switched();                                                   // something was switched on or off
void Tick();
void Draw();
bool Held(goods::Kind k, HandHeld* h);
bool Empty(bool pressed, bool held);                               // empty hands at a stub, a valve, a meter, a basin, a station or a pipe. true: it has shown its card
struct Fitted { const char* plan; pipes::V at; };                  // a valve or a meter that is in: what the plan calls it
std::vector<Fitted> In();
unsigned Changes();
}
