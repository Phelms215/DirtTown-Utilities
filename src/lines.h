// Water, sewer and gas in the game: pipes one lays by hand in a trench, from the stub of a building to that of a main, and covers with dirt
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
bool Empty(bool held);                                             // empty hands at a stub or a pipe. true: it has shown its card
unsigned Changes();
}
