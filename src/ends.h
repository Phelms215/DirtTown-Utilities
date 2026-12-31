// Everything a data cable can end at: splice boxes on poles, traffic boxes on the ground, buildings of the data files and of other mods. And
// where on those water, sewer and gas are joined
#pragma once
#include "net/places.h"
#include "net/splices.h"
#include <cstdint>
#include <string>
#include <vector>

namespace ends {
constexpr uint32_t GUESTS = 2000000;                               // the numbers of what other mods bring begin here
struct End {
    uint32_t id = 0;
    splices::Sort sort = splices::NONE;
    std::string title;
    double hand[3] = {}, tie[3] = {}, out[3] = {};                 // where one stands to do something to it; where a cable is tied; away from its wall
    double at[3] = {}, axis[2][3] = {}, half[2] = {}, high = 0;    // a building: the middle of its floor, its left and its front, half of its size, and to its eaves
    struct Stub { bool there = false, gives = false; double at[3] = {}; } stub[pipes::KINDS];
};
void Join();                                                       // reads the data files. Once
void Open();
void Tick();
void Draw();
const std::vector<End>& All();
const End* Of(uint32_t id);
const places::Place* PlaceOf(const std::string& item);
bool Through(const std::vector<rope::V>& line, std::string* what); // a cable there would run through a building

// buildings of other mods, by their mod and their own word for it
struct Guest { std::string mod, key; End end; bool here = false; };
uint32_t Bring(const Guest& g);                                    // adds or moves one. Its number
bool Away(uint32_t id);
std::vector<Guest>& Guests();                                      // here is false for one that is known from the save and whose mod has not brought it yet
void OpenGuests(std::vector<Guest> was);
}
