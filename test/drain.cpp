// Water into catch basins, on maps made up here: how much, from where, never below nothing. And how the game's routine is recognized
#include "../src/net/drain.h"
#include "check.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <set>
using namespace drain;
#define CHECK(x) Check(#x, x)
struct Map {
    Grid g{ 80, 80, .25, -40, -40 }; std::vector<float> bed, deep; std::set<uint32_t> refuses; int bad_sets = 0, sets = 0;
    Map(float d = 0) : bed(6400, 0.f), deep(6400, d) {}
    uint32_t At(double x, double z) const { return (uint32_t)(std::floor(z / .25) + 40) * 80 + (uint32_t)(std::floor(x / .25) + 40); }
    double Volume() const { double v = 0; for (float d : deep) v += (double)d * .0625; return v; }
    Water W() { return { g, [this](uint32_t c, float* d) { if (c >= 6400) return false; *d = deep[c]; return true; }, [this](uint32_t c, float d) { if (!(d >= 0) || c >= 6400) { bad_sets++; return false; } if (refuses.count(c)) return false; sets++; deep[c] = d; return true; }, [this](uint32_t c) { return (double)bed[c]; } }; }
    void Flow() { for (int k = 0; k < 8; k++) for (uint32_t c = 0; c < 6400; c++) for (uint32_t o : { c % 80 < 79 ? c + 1 : c, c / 80 < 79 ? c + 80 : c }) { const double d = (double)(bed[c] + deep[c]) - (bed[o] + deep[o]); const float m = (float)std::clamp(d / 2.5, -(double)deep[o], (double)deep[c]); deep[c] -= m; deep[o] += m; } }
};
constexpr double STEP = LITERS / 1000 / 4;
int main() {
    const Basin b{ .1, .1, 0 };
    // evenly out of a pool, and exactly as much as was asked for
    { Map m(.2f); const Water w = m.W(); const auto p = Pool(w, b); CHECK(p.size() > 90 && p.size() < 130); const double was = m.Volume(), t = Take(w, b, p, STEP); CHECK(std::fabs(t - STEP) < 1e-6 && std::fabs(was - m.Volume() - t) < 1e-9); for (uint32_t c : p) CHECK(std::fabs(m.deep[c] - m.deep[p[0]]) < 1e-6); CHECK(m.deep[m.At(3, 3)] == .2f); }
    // shallow cells give what they have, the others the rest; a cell the game refuses is left
    { Map m; m.deep[m.At(0, 0)] = .003f; m.deep[m.At(.25, 0)] = .5f; m.deep[m.At(.5, 0)] = .5f; const Water w = m.W(); const auto p = Pool(w, b); CHECK(p.size() == 3); const double t = Take(w, b, p, .0625 * .3); CHECK(std::fabs(t - .0625 * .3) < 1e-8 && m.deep[m.At(0, 0)] == 0 && std::fabs(m.deep[m.At(.25, 0)] - m.deep[m.At(.5, 0)]) < 1e-6);
      m.refuses.insert(m.At(.25, 0)); const float left = m.deep[m.At(.25, 0)]; CHECK(Take(w, b, p, 9) > 0 && m.deep[m.At(.25, 0)] == left && m.deep[m.At(.5, 0)] == 0 && !m.bad_sets); }
    // two basins in one pool, a pump that takes in between, until it is dry
    { Map m; for (double x = -3; x < 3; x += .25) for (double z = -2; z < 2; z += .25) m.deep[m.At(x, z)] = .1f; for (double x = -3.25; x < 3.25; x += .25) for (double z = -2.25; z < 2.25; z += .25) if (x < -3 || x >= 3 || z < -2 || z >= 2) m.bed[m.At(x, z)] = 1;
      const Basin c{ 1.1, .1, 0 }; const Water w = m.W(); const double was = m.Volume(); double gone = 0, pump = 0; int steps = 0, both = 0;
      for (; steps < 4000 && m.Volume() > was * .03; steps++) { const double p = Take(w, b, Pool(w, b), STEP), q = Take(w, c, Pool(w, c), STEP); gone += p + q; both += p > 0 && q > 0; CHECK(p <= STEP + 1e-6 && q <= STEP + 1e-6); if (steps < 10) { float& d = m.deep[m.At(.5, .5)]; const float t = std::min(d, .02f); d -= t; pump += t * .0625; } m.Flow(); }
      printf("  %.0f liters in %.0f s\n", was * 1000, steps * .25); CHECK(m.Volume() <= was * .03 && both > 10 && steps * .25 < 120); CHECK(std::fabs(was - m.Volume() - gone - pump) < 1e-4 && !m.bad_sets); for (float d : m.deep) if (d < 0) { CHECK(d >= 0); break; } }
    // a cell that has got shallower between the look and the write: only what is there now
    { Map m(.1f); Water w = m.W(); int n = 0; const auto deep = w.deep; w.deep = [&](uint32_t c, float* d) { if (++n > 200) m.deep[c] = std::min(m.deep[c], .001f); return deep(c, d); }; const auto p = Round(m.g, 0, 0, 1.5); const double was = m.Volume(); CHECK(p.size() > 90); Take(w, b, p, 5); CHECK(!m.bad_sets && m.Volume() < was); for (float d : m.deep) if (d < 0) { CHECK(d >= 0); break; } }
    // only down to the grate, and none of what is behind a curb
    { Map m; for (double x = -2; x < 2; x += .25) for (double z = -2; z < 2; z += .25) { m.bed[m.At(x, z)] = -1; m.deep[m.At(x, z)] = 1.05f; } const Water w = m.W(); for (int i = 0; i < 400; i++) Take(w, b, Pool(w, b), STEP); CHECK(std::fabs(m.deep[m.At(0, 0)] - .9f) < .003); CHECK(Pool(w, b).empty()); }
    { Map m; for (double x = -1.5; x < 1.5; x += .25) for (double z = -1; z < 1; z += .25) if (std::fabs(x - 1) > .01) m.deep[m.At(x, z)] = .05f; const auto p = Pool(m.W(), b); CHECK(std::count(p.begin(), p.end(), m.At(.75, 0)) == 1 && !std::count(p.begin(), p.end(), m.At(1.25, 0))); }
    { Map m(.05f); CHECK(Pool(m.W(), { 0, 0, .3 }).empty() && Low(m.W(), { 0, 0, .3 }) && !Low(m.W(), b)); Map dry; CHECK(!Low(dry.W(), b) && Pool(dry.W(), b).empty() && Take(dry.W(), b, Pool(dry.W(), b), STEP) == 0 && !dry.sets); }
    { Map m(.05f); const auto p = Pool(m.W(), { -9.99, -9.99, 0 }); CHECK(!p.empty() && p.size() < 60); CHECK(Pool(m.W(), { -10.3, 0, 0 }).empty() && Pool(m.W(), { NAN, 0, 0 }).empty()); m.bed.assign(6400, NAN); CHECK(Pool(m.W(), b).empty()); m.deep.assign(6400, NAN); CHECK(Pool(m.W(), b).empty()); }

    // the routine: one made up here with all it has to have, then with one thing after the other missing
    { const auto four = [](std::vector<uint8_t>& c, uint32_t n) { for (int i = 0; i < 4; i++) c.push_back((uint8_t)(n >> 8 * i)); };
      const auto make = [&](int without, bool avx) { std::vector<uint8_t> c{ 0x41, 0x56, 0x55, 0x57, 0x56, 0x53, 0x48, 0x83, 0xEC, 0x40 }; if (without == 0) c[0] = 0xCC; const uint32_t all[] = { 0x210, 0x1FFFF, 0x1F8, 0x200, 0x208, 0x1E0, 0x9C, 0xA4 };
          for (int i = 0; i < 8; i++) if (i + 1 != without) { c.insert(c.end(), { 0x48, 0x8B, 0x89 }); four(c, all[i]); }
          if (without != 9) { if (avx) c.insert(c.end(), { 0xC5, 0xFA, 0x11, 0x50, 0x0C }); else c.insert(c.end(), { 0xF3, 0x0F, 0x11, 0x50, 0x0C }); } c.resize(0x440, 0x90); return c; };
      std::string why; for (bool avx : { false, true }) { auto c = make(-1, avx); CHECK(SetsDepth(c.data(), c.size(), &why) && why.empty()); for (int i = 0; i < 10; i++) { c = make(i, avx); CHECK(!SetsDepth(c.data(), c.size(), &why) && !why.empty()); } }
      const std::vector<uint8_t> none(0x440, 0); CHECK(!SetsDepth(none.data(), none.size(), &why)); CHECK(!SetsDepth(none.data(), 0, &why)); }
    if (const char* f = std::getenv("OLD_GAME")) {                 // a dirttown.exe 0.1.0 (6b14b4017d86): there the routine is known to be at 0x91E9C0, and nothing around it may pass for it
        std::ifstream in(f, std::ios::binary); const std::vector<char> exe((std::istreambuf_iterator<char>(in)), {}); const size_t shift = 0x1000 - 0x400; std::string why; CHECK(exe.size() > 0xA00000); if (exe.size() <= 0xA00000) return ::Done();
        const auto at = [&](size_t rva) { return SetsDepth((const uint8_t*)exe.data() + rva - shift, 0x440, &why); }; CHECK(at(0x91E9C0)); if (!why.empty()) puts(why.c_str());
        int others = 0; for (size_t rva = 0x1000; rva < 0x1D00000; rva += 16) if (rva != 0x91E9C0 && at(rva)) { others++; if (others < 9) printf("  also %zx\n", rva); } printf("  %d other places in the old game look like it\n", others); CHECK(others == 0);
    } else puts("  (set OLD_GAME to a dirttown.exe 0.1.0 to try the check on it)");
    return Done();
}
