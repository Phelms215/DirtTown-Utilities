// Moves the splicing van's folding boom, with its guards, whoever asks: the driver, or somebody in the bucket. No calls into the game:
// test/boom.cpp tries it.
//
// Stowed, the first arm lies ahead over the cab and the second one back over the first. `lead` is upper - lower: how far the second arm points up
// from level. Degrees, meters and seconds. What it answers are shares of each ram's own rate, -1 to 1.
#pragma once
#include <string>

namespace boom {
constexpr int LEGS = 4;
struct Guard {                                                     // where the boom would hit its own van: [service_van.guard] in figures.toml
    double lead_max = 80, beside[2] = { 80, 110 }, lead_min_beside = -50;      // beside: turned this far, either way, the bucket is out beside the van and may go down there
    double arms[2] = { 2.5, 3.6 }, rise_min[3] = { 0, .05, .45 };  // how long the arms are; how far the boom's end has to be over where it lies stowed: as it is, turned, longer
    double low_max = 10;                                           // only with the first arm this low may it be as low as the first two say
    double Rise(double lower, double lead, double reach) const;
    double Bad(double slew, double lower, double upper, double reach) const;      // 0: allowed. Else how far off it is
};
struct Rates { double slew = 16, lower = 11, upper = 15, reach = .5, out = 1.9; };      // of the rams, a second; how far it slides out

struct Read {                                                      // what the joints say
    double slew = 0, lower = 0, upper = 0, reach = 0;
    double leg[LEGS] = {}, high[LEGS] = {};                        // m it is out; how much higher this corner is than the van's middle, as a slope
    double corner[LEGS] = {};                                      // m, how high the van is there
    double gap[LEGS] = {};                                         // m of air under this foot
    double nod = 0, off = 0, speed = 0;                            // degrees the bucket is tipped, more than 0: back; degrees the van is off level; m/s it rolls
    double room = 9;                                               // m of air between whoever stands in the bucket and the nearest thing that is not this van
};
struct Wish { double legs = 0, slew = 0, lower = 0, upper = 0, reach = 0; bool fine = false, stow = false; };      // -1 to 1, and pressed just now
struct Ask { double legs[LEGS] = {}, slew = 0, lower = 0, upper = 0, reach = 0, level = 0; std::string says; };

class Boom {
public:
    Guard guard;
    Rates rates;
    Ask Step(const Read& now, const Wish& w, double dt);
    bool Bears() const { return bears == LEGS; }                   // the van stands on all its legs
    bool Stowed(const Read& now) const;
    bool Slow() const { return slow; }
    bool Stowing() const { return stowing; }
private:
    void Say(Ask& a, const char* what);
    double Ease(double& has, double wants, double dt);
    struct Drive { double at = 0, short_of = 0, asked = 0, backs = 0; int shut = 0, hit = 0; bool known = false; };
    double Blocked(Drive& d, double at, double eased, double wants, double rate, double most, double dt, bool* hits);
    Drive turns, lifts, opens, longer;
    double slew = 0, lower = 0, upper = 0, reach = 0;              // what is asked just now, eased
    double was[LEGS] = { -1, -1, -1, -1 }, stand[LEGS] = {}, quiet = 0, had_room = 9, waits = 0, stood[4] = {};
    int still_leg[LEGS] = {}, bears = 0, no[4] = {};
    bool set = false, stands[LEGS] = {}, slow = false, stowing = false, fresh = true;
};
}
