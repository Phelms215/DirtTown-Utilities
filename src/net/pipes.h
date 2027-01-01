// Water, sewer and gas: pipes of three meters from joint to joint. The first joint is a stub that comes out of a building or of the town's
// main. A building has water when pipe leads from its stub to a main, and all of that lies under the ground. No game calls: test/pipes.cpp tries it.
#pragma once
#include "rope.h"
#include <cstdint>
#include <functional>
#include <set>
#include <string>
#include <vector>

namespace pipes {
using rope::V;
enum Kind { WATER, SEWER, GAS, KINDS };
struct Sort { const char *id, *name; uint32_t rgb; double wide; }; // wide: across, m
extern const Sort SORTS[KINDS];
constexpr double PIECE = 3, FITS = 3.2, STUMP = .35;                // m of one piece; the last one of a run may be pulled that far, or cut that short
constexpr double COVER = .3;                                       // m of ground there have to be over it
constexpr double STEEP = 45, BEND = 95;                            // degrees off level; from one piece to the next

// on: the building or main it is a stub of. gives: of a main. side: 1 for the second stub of a station. through: what comes in at one of its two goes on at the other
struct Joint { uint32_t id = 0; Kind kind = WATER; V at{}; uint32_t on = 0; bool gives = false; int side = 0; bool through = false; };
struct Pipe { uint32_t id = 0, end[2] = {}; Kind kind = WATER; };
enum Fitting { CAP, COUPLING, ELBOW, TEE };
struct Valve { uint32_t id = 0, pipe = 0; double along = 0, top = 0; bool shut = false; };      // along: m from the pipe's first end. top: how high its lid is, while the trench is open
struct Meter { uint32_t id = 0, on = 0; Kind kind = WATER; };      // at the stub of that building
constexpr double ENDS = .3, APART = .5;                            // m a valve stays off the ends of its pipe, and off the next valve

struct Book {
    std::vector<Joint> joints;
    std::vector<Pipe> pipes;
    std::vector<Valve> valves;
    std::vector<Meter> meters;
    uint32_t next = 1;
    std::set<uint32_t> off;                                        // buildings and mains that are switched off

    const Joint* Of(uint32_t id) const;
    const Pipe* Find(uint32_t id) const;
    std::vector<const Pipe*> At(uint32_t joint) const;             // those that end there
    V Other(const Pipe& p, uint32_t joint) const;                  // the far end of it
    // A stub of a building or a main is there now. The one it had stays when it has not moved; else its pipes come off, and it is a new one. Its joint
    // keeps: up to that many meters off, a stub with pipe on it does not come off: it goes along when the pipe reaches, else it stays where it is
    uint32_t Stub(Kind kind, uint32_t on, const V& at, bool gives, int side = 0, bool through = false, double keeps = 0);
    void Off(uint32_t on, Kind kind);                              // that building takes none of this any more
    void Gone(uint32_t on);                                        // that building or main is away: its stubs are plain ends of pipe now
    std::string No(Kind kind, uint32_t from, const V& to, const std::function<double(double, double)>& ground) const;      // why no piece goes there. "": it does
    uint32_t Lay(Kind kind, uint32_t from, const V& to);           // the pipe
    uint32_t Close(Kind kind, uint32_t from, uint32_t to);         // from one joint to another. 0: there is one already, or they are not of that kind
    bool Take(uint32_t pipe);                                      // with a joint nothing else is on. false: a valve sits on it
    const Valve* On(uint32_t pipe) const;                          // the first valve there
    V Place(const Valve& v) const;                                 // on the pipe's middle line
    std::string NoValve(uint32_t pipe, double* along) const;       // moves it off the ends and off other valves. Why it does not go there, or ""
    uint32_t SetValve(uint32_t pipe, double along, double top);
    bool Turn(uint32_t valve);                                     // open or shut. true: it is shut now
    bool TakeValve(uint32_t valve);
    const Meter* MeterOn(uint32_t on, Kind kind) const;
    uint32_t SetMeter(uint32_t on, Kind kind);                     // 0: it has one
    bool TakeMeter(uint32_t meter);
    Fitting What(uint32_t joint) const;                            // what sits there
    bool Covered(const Pipe& p, const std::function<double(double, double)>& ground) const;
    struct State { bool has = false, joined = false; int open = 0; bool shut = false, valve = false, station = false; };      // joined: it leads to a main; open: pieces of the way that are not covered; shut: all it leads to is switched off; valve: it would, but for a shut valve; station: it gets as far as a station
    State Works(uint32_t stub, const std::function<double(double, double)>& ground) const;
    std::string Why(uint32_t stub, const State& s) const;
private:
    State Way(uint32_t stub, const std::function<double(double, double)>& ground, bool valves) const;
public:
    void Tidy();                                                   // after loading: what does not fit together goes
};
// How high the ground beside a trench is, for the lid of a valve down in it: the lower of the two sides, as the dirt out of the trench lies on one of them
double Beside(const V& at, double along_x, double along_z, const std::function<double(double, double)>& ground);
}
