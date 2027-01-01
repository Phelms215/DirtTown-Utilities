#include "drains.h"
#include "ends.h"
#include "game/water.h"
#include "host.h"
#include "lines.h"
#include <algorithm>
#include <map>

using namespace host;
namespace drains {
constexpr unsigned EACH = 15, LAST = 90;                           // ticks from one look to the next; the last of a puddle comes in gulps
struct Kit { unsigned ran = 0; bool low = false; };
static std::map<uint32_t, Kit> kits;
static bool refused = false, trying = false;                       // the game did not take the first change; it is being watched

void Open() { kits.clear(); refused = trying = false; game::ForgetWater(); }
State Of(uint32_t id) { const auto i = kits.find(id); return i == kits.end() || refused ? NOTHING : i->second.ran && ticks - i->second.ran < LAST ? RUNS : i->second.low ? LOW : NOTHING; }
static void Prove(uint32_t cell) {
    const game::Proof p = game::ProveWater(site, cell);
    trying = p == game::TRYING; refused = p == game::BROKEN;
}
static void Step(const ends::End& e) {
    if (!lines::Works(e.id, pipes::SEWER, nullptr).has) { kits.erase(e.id); return; }
    drain::Water w;
    if (!game::WaterCells(site, &w.grid)) { refused = !game::WaterFits(site); return; }
    w.deep = [](uint32_t c, float* d) { return game::Deep(site, c, d); };
    w.set = [](uint32_t c, float d) { return game::SetDeep(site, c, d); };
    w.bed = [&w](uint32_t c) { return (double)game::Ground(site, ((double)(c % w.grid.w) + w.grid.ox + .5) * w.grid.cell, ((double)(c / w.grid.w) + w.grid.oz + .5) * w.grid.cell); };
    const drain::Basin b{ e.at[0], e.at[2], e.at[1] + e.high };
    const std::vector<uint32_t> pool = drain::Pool(w, b);
    Kit& k = kits[e.id];
    k.low = pool.empty() && drain::Low(w, b);
    if (pool.empty()) return;
    Prove(*std::max_element(pool.begin(), pool.end(), [&](uint32_t p, uint32_t q) { return drain::Over(w, b, p) < drain::Over(w, b, q); }));
    if (!trying && !refused && drain::Take(w, b, pool, drain::LITERS / 1000 * EACH / 60) > 0) k.ran = ticks;
}
void Tick() {
    if (refused || ticks < 300) return;
    if (trying) { Prove(UINT32_MAX); return; }                     // the first change is watched tick by tick. That cell is known there
    for (const ends::End& e : ends::All()) if (e.what == places::BASIN && (ticks + e.id * 7) % EACH == 0 && !refused && !trying) Step(e);
}
}
