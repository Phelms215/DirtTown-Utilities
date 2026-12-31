// The van's boom, with rams that do as they are asked: whatever one holds, it keeps clear of its own van, and it always gets home
#include "../src/base/figures.h"
#include "../src/base/file.h"
#include "../src/line/boom.h"
#include "check.h"
#include <algorithm>
#include <cmath>
#include <random>
using namespace boom;
#define CHECK(x) Check(#x, x)
constexpr double DT = 1 / 60.;
static Guard Real() {                                              // as the van is now: [service_van.guard] in figures.toml
    std::string text, why;
    base::Figures f;
    Guard g;
    Check("figures.toml", base::ReadFile("build/dirttown_utilities/utilities_models/figures.toml", &text) && base::ReadFigures(text, &f, &why));
    const std::string w = "service_van.guard";
    g.lead_max = f.Number(w, "lead_max", 0); g.lead_min_beside = f.Number(w, "lead_min_beside", 0); g.low_max = f.Number(w, "low_max", 0);
    const auto list = [&](const char* n, double* to, size_t k) { const auto& v = f.lists[w + "." + n]; Check(n, v.size() == k); for (size_t i = 0; i < k && i < v.size(); i++) to[i] = v[i]; };
    list("beside", g.beside, 2); list("arms", g.arms, 2); list("rise_min", g.rise_min, 3);
    return g;
}
static const Guard REAL = Real();
struct Van {
    Van() { b.guard = REAL; }
    Read n; Boom b; std::string said; double ground[LEGS] = { .53, .53, .53, .53 }, worst = 0, wall = 180; bool bad = false;
    void Go(Wish w, double seconds) {
        for (int i = 0; i < seconds * 60; i++) {
            const Ask a = b.Step(n, w, DT);
            if (!a.says.empty()) said = a.says;
            w.fine = w.stow = false;
            const auto move = [&](double& at, double ask, double rate, double lo, double hi) { bad |= !(std::fabs(ask) <= 1); at = std::clamp(at + ask * rate * DT, lo, hi); };
            for (int k = 0; k < LEGS; k++) { move(n.leg[k], a.legs[k], .25, 0, ground[k]); n.corner[k] = 1 + n.leg[k]; }
            const double l = n.lower, u = n.upper;
            move(n.slew, a.slew, 16, -175, std::min(175., wall)); move(n.lower, a.lower, 11, 0, 85); move(n.upper, a.upper, 15, 0, 165); move(n.reach, a.reach, .5, 0, 1.9);
            n.nod += (n.upper - u) - (n.lower - l);
            move(n.nod, a.level, 60, -95, 95);
            const double v = b.guard.Bad(n.slew, n.lower, n.upper, n.reach);
            if (v > worst) worst = v;
        }
    }
    void Home() { Wish w; w.stow = true; Go(w, 90); }
};
int main() {
    {
        Van v; Wish w; w.lower = 1; v.Go(w, 2); CHECK(v.n.lower == 0 && v.said == "Set the legs down first");
        w = {}; w.legs = 1; v.Go(w, 5); CHECK(v.b.Bears());
        w = {}; w.slew = 1; v.Go(w, 2); CHECK(v.n.slew == 0 && v.said == "Lift the boom clear of the van first");
        w = {}; w.lower = 1; w.upper = 1; v.Go(w, 5); CHECK(v.n.lower > 30 && v.n.upper > v.n.lower);
        w = {}; w.slew = 1; v.Go(w, 7); CHECK(v.n.slew > 80);
        w = {}; w.upper = -1; v.Go(w, 8); v.Go({}, 1); CHECK(v.n.upper < v.n.lower && std::fabs(v.n.nod) < 1);      // down to the ground beside the van
        w = {}; w.legs = -1; v.Go(w, 1); CHECK(v.b.Bears() && v.said == "Stow the boom before you lift the legs");
        w = {}; w.reach = 1; v.Go(w, 5); CHECK(v.n.reach > 1.8);
        v.Home(); CHECK(v.b.Stowed(v.n) && v.said == "All stowed. The legs can come up"); CHECK(v.worst < 1e-6 && !v.bad);
        if (v.worst >= 1e-6) printf("  worst %.3f\n", v.worst);
        w = {}; w.legs = -1; v.Go(w, 4); CHECK(!v.b.Bears());
    }
    {   // it runs into a wall: it stops, and goes the other way
        Van v; Wish w; w.legs = 1; v.Go(w, 5); w = {}; w.lower = 1; w.upper = 1; v.Go(w, 4); v.wall = 30; w = {}; w.slew = 1; v.Go(w, 6);
        CHECK(v.said == "The boom is up against something"); v.wall = 180; w.slew = -1; v.Go(w, 3); CHECK(v.n.slew < 20);
    }
    {   // the rider comes close to something
        Van v; Wish w; w.legs = 1; v.Go(w, 5); w = {}; w.lower = 1; w.upper = 1; v.Go(w, 3); v.n.room = .1; v.Go(w, .1); const double at = v.n.lower; v.Go(w, 2);
        CHECK(v.n.lower < at + .5 && v.said == "You would bump into something: the boom stops"); w.lower = w.upper = -1; v.Go(w, 1); CHECK(v.n.lower < at - 1);
    }
    std::mt19937 r(5);
    int home = 0;
    double worst = 0;
    for (int go = 0; go < 60; go++) {                              // anybody at the levers
        Van v; Wish w; w.legs = 1; v.Go(w, 5);
        for (int i = 0; i < 25; i++) { w = {}; const auto pick = [&] { return (int)(r() % 3) - 1.; }; w.slew = pick(); w.lower = pick(); w.upper = pick(); w.reach = pick(); v.Go(w, .3 + r() % 40 / 10.); }
        v.Home(); v.Home();
        if (!v.b.Stowed(v.n)) printf("  not home: slew %.1f lower %.1f upper %.1f reach %.2f, %s\n", v.n.slew, v.n.lower, v.n.upper, v.n.reach, v.said.c_str()); else home++;
        worst = std::max(worst, v.worst);
    }
    Check("it always gets home", home == 60);
    printf("  the nearest it came to its van: %.2f over\n", worst);
    Check("it keeps clear of its van", worst < 1.2);              // 30 a meter: 4 cm
    return Done();
}
