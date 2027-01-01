// What stands on the map and takes part: buildings, traffic boxes, mains, and steel one can hang something on. It comes from data files, so
// another mod's house needs no code here. No game calls: test/places.cpp tries it.
#pragma once
#include "../base/data.h"
#include "pipes.h"
#include <string>
#include <vector>

namespace places {
struct Leg { double from[3], to[3], out[3]; bool beam = false; };  // its middle line, in the model, from below up; which way its outside looks. beam: it lies level when it stands, out is up
enum What { PLAIN, HANDHOLE, BASIN, STATION };                     // HANDHOLE: cables end in it. BASIN: it wants a sewer. STATION: pipe goes in at one stub and out at the other
struct Place {
    std::string item, title;
    bool cabinet = false;                                          // a traffic box: the town's data comes up in it
    bool building = false;
    What what = PLAIN;
    double half[2] = {}, high = 0;                                 // of a building, across and along, and to its eaves. No cable is led through it
    bool data = false;
    double box[3] = {}, hook[3] = {}, out[3] = { 1, 0, 0 };        // building: where its data box hangs, and where a cable is tied over that. Cabinet: where one stands to open it, and where cables go in
    struct Stub { bool there = false, gives = false; double at[3] = {}; } stub[pipes::KINDS], out_[pipes::KINDS];      // where pipe is joined. gives: a main, or named in `gives`. out_: the other side of a station
    std::vector<Leg> legs;                                         // steel that stands upright when `up` does. After those the beams
    double up[3] = { 0, 1, 0 };                                    // which way of the model looks up when it stands
    double top = 0;                                                // m of the leg that can be used
};
bool Read(const std::string& text, std::vector<Place>* out, std::string* why);      // adds to what is there. A later one of the same item goes over it
}
