// A number for each machine we have to do with that stays with it, also over a save: vans, traffic boxes, mains, houses and steel. All else
// we know about them goes by that number
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace tags {
constexpr uint32_t MOST = 1000000;                                 // what hangs on poles, and what other mods bring, is numbered from there on: see ends.h
struct Thing { uintptr_t m = 0; uint32_t id = 0; std::string item; double at[3] = {}; };
struct Saved { std::string item; uint32_t id = 0; double at[3] = {}, within = 1.2; };      // within: m it may be from there and still be the same
void Watch(const std::string& item);                               // machines of this sort get a number
void Open(const std::vector<Saved>& was, uint32_t next);           // next: numbers below it were given before, also to what waits for its item pack
uint32_t Next();
void Tick();                                                       // before anything else of ours
const std::vector<Thing>& All();
const Thing* Of(uint32_t id);                                      // null: it is gone
const Thing* OfMachine(uintptr_t m);
std::vector<Saved> Keep();
size_t Place(uintptr_t m);                                         // which of the game's machines it is, or -1
}
