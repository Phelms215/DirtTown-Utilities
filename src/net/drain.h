// Water that runs into the grate of a catch basin: which cells of the ground it comes from, and how much from each. And whether a routine of the
// game looks like the one that sets how deep the water is. No game calls: test/drain.cpp tries it
#pragma once
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace drain {
constexpr double LITERS = 40;                                      // a second, for each basin
constexpr double TOUCH = .75, REACH = 1.5;                         // m from the middle of the grate: water that near touches it, and that far around it sinks
constexpr double LIP = .10;                                        // m the water may stand lower than the top of the grate and still runs in: nobody sets it to the millimeter
constexpr double FILM = .002;                                      // a cell with less is as good as dry

struct Grid { uint32_t w = 0, h = 0; double cell = .25; int ox = 0, oz = 0; };
// The water of the map: how deep it is on a cell, setting that, and how high the ground is there. The first two say false when it cannot be done
struct Water { Grid grid; std::function<bool(uint32_t cell, float* deep)> deep; std::function<bool(uint32_t cell, float deep)> set; std::function<double(uint32_t cell)> bed; };
struct Basin { double x = 0, z = 0, top = 0; };                    // the middle of its grate

std::vector<uint32_t> Round(const Grid& g, double x, double z, double within);      // the cells whose middle is that near
double Over(const Water& w, const Basin& b, uint32_t cell);        // m of water there that stand high enough to run in
std::vector<uint32_t> Pool(const Water& w, const Basin& b);        // the cells with such water that hang together with the grate
bool Low(const Water& w, const Basin& b);                          // water stands around it, but lower than the grate
// From each as much, and from none more than stands high enough. Each depth is read again right before it is set: a pump may work in the same pool.
// Returns the m3 that were taken
double Take(const Water& w, const Basin& b, const std::vector<uint32_t>& cells, double m3);

// Is this the routine void SetDepth(grid, uint32_t cell, float meters)? It is told by what it reaches for, not by its bytes. why: all that is missing
bool SetsDepth(const uint8_t* code, size_t n, std::string* why);
}
