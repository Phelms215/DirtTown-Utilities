// The two off-map boxes. The source brings power, data, water and gas onto the map and takes sewer in for it to go somewhere; the receiver stands
// for whoever is served beyond the edge. Data and pipes come from dirttown_utilities.places.toml like all else; here are power, the lamps and the card
#pragma once
#include <cstdint>
#include <set>
namespace offmap {
void Open(std::set<uint32_t> off);                                 // those that are switched off, by their tags. A new one is on
const std::set<uint32_t>& Off();
void Tick();
void Draw();
bool Empty(bool pressed);                                          // with nothing in the hands. True: its card is up
}
