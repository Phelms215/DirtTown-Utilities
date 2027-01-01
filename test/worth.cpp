// What a pipe run and what goes with it is worth in the prices of the shops, and how Economy hears of it
#include "../src/net/worth.h"
#include "../src/base/teller.h"
#include "check.h"
#include <cmath>
#include <cstring>
#define CHECK(x) Check(#x, x)
using namespace worth;
static std::map<std::string, double> prices{ { "util_water_pipe", 95 }, { "util_gas_pipe", 60 }, { "util_sewer_pipe", 70 }, { "util_water_valve", 240 }, { "util_gas_valve", 260 }, { "util_water_meter", 310 }, { "util_gas_meter", 340 }, { "util_fire_hydrant", 3400 },
    { "util_data_reel", 1450 }, { "util_pole_bracket", 85 }, { "util_manhole_ring", 980 }, { "util_manhole_top", 760 }, { "util_manhole_cover", 340 } };
static double Costs(const char* item) { const auto p = prices.find(item); return p == prices.end() ? -1 : p->second; }
static bool Is(double a, double b) { return std::fabs(a - b) < .005; }

static void Sums() {
    CHECK(Sum({}, Costs) == 0); { pipes::Book none; Goods g; Pipes(none, &g); Cable(0, &g); CHECK(g.empty() && Sum(g, Costs) == 0); }      // nothing is laid
    pipes::Book b; const double y = -.7; const uint32_t main_ = b.Stub(pipes::WATER, 1, { 0, y, 0 }, true); uint32_t at = main_; double z = 0;
    while (z < 99.9) { const double to = std::min(100., z + 3); CHECK(b.Lay(pipes::WATER, at, { 0, y, to })); at = b.pipes.back().end[1]; z = to; }
    Goods g; Pipes(b, &g); CHECK(b.pipes.size() == 34 && g.size() == 1 && Is(Sum(g, Costs), 34 * 95));      // 100 m are 33 pieces of 3 m and one that is cut
    CHECK(b.SetValve(b.pipes[5].id, 1.5, 0) && b.SetMeter(9, pipes::WATER)); g = Standing({ { "util_fire_hydrant", { 0, 0, 0 } } }); Pipes(b, &g);
    CHECK(Is(Sum(g, Costs), 34 * 95 + 240 + 310 + 3400)); printf("  100 m of water pipe $%.0f, with a hydrant, a valve and a meter $%.0f\n", 34 * 95., Sum(g, Costs));
    pipes::Book gas; const uint32_t m = gas.Stub(pipes::GAS, 1, { 0, y, 0 }, true); CHECK(gas.Lay(pipes::GAS, m, { 0, y, 3 }) && gas.SetValve(gas.pipes[0].id, 1.5, 0) && gas.SetMeter(3, pipes::GAS)); g.clear(); Pipes(gas, &g); CHECK(Is(Sum(g, Costs), 60 + 260 + 340));
    g.clear(); Cable(150, &g); Hung("util.bracket", &g); CHECK(Is(Sum(g, Costs), 1450. / 4 + 85));      // one reel of four
    g["util_gas_main"] = 1; CHECK(Is(Sum(g, Costs), 1450. / 4 + 85));      // nobody knows what that costs
    CHECK(Sum({ { "util_gas_main", 1 } }, Costs) < 0);             // and alone it cannot be told
}
static void Stands() {
    const auto Count = [](const std::vector<Seen>& v) { double n = 0; for (const auto& [i, k] : Standing(v)) n += k; return (int)n; };
    const Seen hydrant{ "util_fire_hydrant", { 5, 0, 5 } }; Seen truck = hydrant, lies = hydrant; truck.at.y = 1.1; lies.upright = false; CHECK(Count({ hydrant }) == 1 && Count({ truck }) == 0 && Count({ lies }) == 0);
    Seen handhole{ "util_handhole", { 0, -.42, 0 } }; CHECK(Count({ handhole }) == 1);
    // a manhole 2 m deep, dug free and filled again
    std::vector<Seen> v{ { "util_manhole_cover", { 0, .25 - .6, 0 } }, { "util_manhole_top", { 0, -.8, 0 } }, { "util_manhole_ring", { 0, -1.4, 0 } }, { "util_manhole_ring", { .02, -2, 0 } } };
    for (const double ground : { -2., 0. }) { for (Seen& s : v) s.ground = ground; CHECK(Count(v) == 4); }
    v[2].at.x = 4; v[2].ground = -2; v[3].ground = v[1].ground = v[0].ground = -2; CHECK(Count(v) == 1);      // without the ring between them nothing carries the top
    CHECK(Count({ { "util_manhole_top", { 0, 0, 0 } }, { "util_manhole_cover", { 2, 0, 0 } } }) == 0);      // they only lie there
}
// ---- Economy, as the mod sees it
static std::vector<double> heard;
static int ready = 1;
static void Tells() {
    EconomyApi old{}, e{}; old.version = 4; e.version = 5; e.Worth = [](uintptr_t site, const char* mod, double dollars, const char* includes) { CHECK(site == 7 && !strcmp(mod, "m") && !includes); if (ready) heard.push_back(dollars); return ready; };
    int sums = 0; double value = 100; const auto sum = [&] { sums++; return value; };
    Teller t; unsigned now = 0, changes = 0; const auto Run = [&](const EconomyApi* a, int n, bool settled = true) { while (n--) t.Tick(a, 7, "m", ++now, settled, changes, sum); };
    Run(nullptr, 1000); Run(&old, 1000); CHECK(!sums && heard.empty());      // no Economy, and an old one
    Run(&e, 400, false); CHECK(!sums && heard == std::vector<double>{ -1 });
    ready = 0; Run(&e, 200); CHECK(sums == 1 && heard.size() == 1); ready = 1; Run(&e, 60); CHECK(sums == 1 && heard.size() == 2 && heard.back() == 100);
    Run(&e, 5000); CHECK(sums == 1 && heard.size() == 2); for (int i = 0; i < 1200; i++) { value++; changes++; Run(&e, 1); } CHECK(sums == 6 && heard.size() == 7); Run(&e, 300); CHECK(heard.back() == value);
}
int main() { Sums(); Stands(); Tells(); return Done(); }
