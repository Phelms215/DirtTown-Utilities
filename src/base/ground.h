// The ground, as cells of a quarter metre with four layers each from the bottom up, and what lies where on it.
// Nothing in src/mix knows of the game or of Windows, so test/run.sh can try all of it alone.
#pragma once
#include <cmath>
#include <cstdint>
#include <limits>
#include <string>

namespace base {
constexpr double NONE = std::numeric_limits<double>::quiet_NaN();
constexpr double PI = 3.14159265358979;

struct At {                                                        // a cell, counted from the middle of the map
    int x = 0, z = 0;
    friend bool operator==(const At& a, const At& b) { return a.x == b.x && a.z == b.z; }
};
using Key = uint64_t;
inline Key KeyOf(At a) { return (Key)(uint32_t)a.x << 32 | (uint32_t)a.z; }
inline At CellOf(Key k) { return { (int)(uint32_t)(k >> 32), (int)(uint32_t)k }; }
struct Hash { size_t operator()(Key k) const { k = (k ^ k >> 29) * 0x9E3779B97F4A7C15ull; return (size_t)(k ^ k >> 32); } };
constexpr At STEP[4] = { { 1, 0 }, { 0, 1 }, { -1, 0 }, { 0, -1 } };
inline At Next(At a, int way) { return { a.x + STEP[way].x, a.z + STEP[way].z }; }

struct Layer { int material = 0, extra = 0; float thick = 0; };
struct Land {
    double cell = .25;
    int concrete = -1, asphalt = -1;                               // their numbers on this map. -1: it has none
    virtual ~Land() = default;
    virtual bool Get(double x, double z, Layer out[4], float* base) = 0;      // false off the map
    virtual bool Set(double x, double z, const Layer in[4]) = 0;

    At Cell(double x, double z) const { return { (int)std::floor(x / cell), (int)std::floor(z / cell) }; }
    double X(At a) const { return (a.x + .5) * cell; }
    double Z(At a) const { return (a.z + .5) * cell; }
};
double High(Land& land, At a);                                     // not a number off the map
bool Raise(Land& land, At a, double by, int material);             // lays that much on top
int On(Land& land, At a, double* thick = nullptr);                 // what lies on top, and how thick. -1: nothing, or off the map

// A rectangle on the map. Yaw 0 looks along z
struct Rect { double x = 0, z = 0, yaw = 0, half_w = 0, half_l = 0; };
double Depth(const Rect& a, const Rect& b);                        // how far they reach into each other. 0 or less: there is room between them
bool Covers(const Rect& r, double x, double z);
}
