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

struct Joint { uint32_t id = 0; Kind kind = WATER; V at{}; uint32_t on = 0; bool gives = false; };      // on: the building or main it is a stub of. gives: of a main
struct Pipe { uint32_t id = 0, end[2] = {}; Kind kind = WATER; };
enum Fitting { CAP, COUPLING, ELBOW, TEE };

struct Book {
    std::vector<Joint> joints;
    std::vector<Pipe> pipes;
    uint32_t next = 1;
    std::set<uint32_t> off;                                        // buildings and mains that are switched off

    const Joint* Of(uint32_t id) const;
    const Pipe* Find(uint32_t id) const;
    std::vector<const Pipe*> At(uint32_t joint) const;             // those that end there
    V Other(const Pipe& p, uint32_t joint) const;                  // the far end of it
    // A stub of a building or a main is there now. The one it had stays when it has not moved; else its pipes come off, and it is a new one. Its joint
    uint32_t Stub(Kind kind, uint32_t on, const V& at, bool gives);
    void Gone(uint32_t on);                                        // that building or main is away: its stubs are plain ends of pipe now
    std::string No(Kind kind, uint32_t from, const V& to, const std::function<double(double, double)>& ground) const;      // why no piece goes there. "": it does
    uint32_t Lay(Kind kind, uint32_t from, const V& to);           // the pipe
    uint32_t Close(Kind kind, uint32_t from, uint32_t to);         // from one joint to another. 0: there is one already, or they are not of that kind
    void Take(uint32_t pipe);                                      // with a joint nothing else is on
    Fitting What(uint32_t joint) const;                            // what sits there
    bool Covered(const Pipe& p, const std::function<double(double, double)>& ground) const;
    struct State { bool has = false, joined = false; int open = 0; bool shut = false; };      // joined: it leads to a main; open: pieces of the way that are not covered; shut: all it leads to is switched off
    State Works(uint32_t stub, const std::function<double(double, double)>& ground) const;
    std::string Why(uint32_t stub, const State& s) const;
    void Tidy();                                                   // after loading: what does not fit together goes
};
}
