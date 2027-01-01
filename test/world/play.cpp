// The whole mod, played through in a made-up world: only the game itself, the loader and the other mods are stood in for (world.cpp)
#include "../../src/cables.h"
#include "../../src/ends.h"
#include "../../src/hung.h"
#include "../../src/lines.h"
#include "../../src/splice.h"
#include "../../src/tags.h"
#include "../../src/van.h"
#include "../../sdk/utilities.h"
#include "../check.h"
#include "world.h"
#include "../../src/net/plans.h"
#include "../../src/base/data.h"
#include "../../src/base/file.h"
#include <chrono>
#include <cmath>
#include <filesystem>
using namespace world;
extern "C" const UtilitiesApi* UtilitiesGet(int version);
#define CHECK(x) Check(#x, x)
static void Drop() { if (carried >= 0) { rocks[(size_t)carried].at[1] = Ground(me[0], me[2]) + .2; carried = -1; } Run(.4); }
static void Clear() { rocks.clear(); carried = -1; Run(.4); }
static void Say(const char* what) { printf("  %-34s card '%s' / '%s' / '%s'   toast '%s'\n", what, card.c_str(), state.c_str(), does.c_str(), toast.c_str()); }
static void Save() {                                               // the game writes its save
    static int minute = 0;
    std::filesystem::last_write_time(save_file, std::filesystem::file_time_type::clock::now() + std::chrono::minutes(++minute));
    Run(3);
}
static int Reels() { int n = 0; for (const Rock& r : rocks) n += std::fabs(r.half.z - .1713) < 1e-4 && std::fabs(r.half.x - .2613) < 1e-4; return n; }
static uint32_t Hung(hung::Kind k, int nth = 0) { for (const hung::Thing& t : hung::All()) if (t.kind == k && !nth--) return t.id; return 0; }
static const ends::End* End(const char* title) { for (const ends::End& e : ends::All()) if (e.title == title) return &e; return nullptr; }
static void Bolt(const char* tool, double x, double z, double feet) { Clear(); Give(tool); Stand(x, z - 1, feet); LookAt(x, feet + 1.5, z); Run(.4); Hold(2.4); }
static std::string Why(const char* title, int kind) { UtilState s{}; const ends::End* e = End(title); return e && UtilitiesGet(1)->State(e->id, kind, &s) ? s.has ? "yes" : s.why : "none"; }
static std::vector<std::string> news;
struct P { double x, z; };
static P Go(P a, P d, double m, double side = 0) { return { a.x + d.x * m + d.z * side, a.z + d.z * m - d.x * side }; }
static void Lay(const char* tool, P a, P b) {                      // pipe from a to b in a trench that is dug already
    const double l = std::hypot(b.x - a.x, b.z - a.z); const P d{ (b.x - a.x) / l, (b.z - a.z) / l };
    for (double m = 0; m < l - .2;) { const double on = std::min(l, m + 3); Clear(); Give(tool); const P s = Go(a, d, m + .4, .7), t = Go(a, d, on); Stand(s.x, s.z); LookAt(t.x, -.6, t.z); Run(.4); if (does.empty()) Say(tool); Hold(1.6); m = on; }
    Clear();
}
static void Reel(P box, double high, P from, std::vector<P> way) { // a reel from a box, walked along there
    Clear(); Give("utilities.reel"); Stand(from.x, from.z); LookAt(box.x, high, box.z); Run(.4); if (does.empty()) Say("reel"); Hold(1.8);
    P at = from;
    for (const P& p : way) { const double l = std::hypot(p.x - at.x, p.z - at.z); for (double m = 0; m < l; m += .2) { Stand(at.x + (p.x - at.x) * m / l, at.z + (p.z - at.z) * m / l); Run(.05); } at = p; }
    Stand(at.x, at.z);
}
static const pipes::Valve* TheValve() { return lines::Book().valves.empty() ? nullptr : &lines::Book().valves.back(); }

// Gas from a main through a regulator station to a house, along a street turned 30 degrees, with a valve and a meter
static void Gas() {
    const double turn = .5236; const P o{ 500, 0 }, d{ -std::sin(turn), -std::cos(turn) };
    Add("util_gas_main", o.x, o.z, turn);
    const P s = Go(o, d, 8.5), stub = Go(o, d, 16); Machine* station = Add("util_gas_regulator", s.x, s.z, turn);
    const double back = turn + 3.14159265358979; const P left{ std::cos(back), -std::sin(back) }; Add("lp_house", stub.x - left.x * 2.5 + d.x * 4, stub.z - left.z * 2.5 + d.z * 4, back);
    Run(3); const ends::End* house = nullptr; for (const ends::End& e : ends::All()) if (e.title == "House" && e.at[0] > 400) house = &e; CHECK(house != nullptr); if (!house) return;
    const uint32_t id = house->id; const auto why = [&] { UtilState u{}; UtilitiesGet(1)->State(id, UTIL_GAS, &u); return u.has ? std::string("yes") : std::string(u.why); };
    { UtilPlace all[64]; const int n = UtilitiesGet(1)->Buildings(all, 64); bool there = false; for (int i = 0; i < n; i++) there |= !strcmp(all[i].title, "Regulator station"); CHECK(!there); }
    const auto at_station = [&] { const P w = Go(s, d, 0, 1.6); Stand(w.x, w.z); LookAt(s.x, .6, s.z); Run(.4); };
    at_station(); Say("the station"); CHECK(card == "Regulator station" && state.find("No pipe") == 0);
    const P a = Go(o, d, 1), b = Go(o, d, 7), c = Go(o, d, 10);
    Dig(a.x, a.z, b.x, b.z, .6, .75); Dig(c.x, c.z, stub.x, stub.z, .6, .75);
    Lay("utilities.gas", c, stub); Run(1); CHECK(why().find("regulator station") != std::string::npos); printf("  %s\n", why().c_str());
    Lay("utilities.gas", a, b); Run(1); CHECK(why().find("not covered") != std::string::npos); CHECK(lines::Book().valves.empty());
    // the plan has a valve 2.2 m from the main: it goes there, though one looks a little beside it
    const P want = Go(o, d, 3.2), look_ = Go(o, d, 3.6), by = Go(o, d, 3.4, 1.2); const uint32_t pv = Plan("util.gas_valve", want.x, want.z), pm = Plan("util.gas_meter", stub.x, stub.z);
    Give("utilities.water_valve"); Stand(by.x, by.z); LookAt(look_.x, -.6, look_.z); Run(.4); Say("the wrong valve"); CHECK(does.empty()); Clear();
    Give("utilities.gas_valve"); Stand(by.x, by.z); LookAt(look_.x, -.6, look_.z); Run(.4); Say("a valve"); CHECK(does == "Hold to put it in" && drawn["util_gas_valve_body.mesh"] == 1); Hold(2);
    CHECK(Holding().empty() && TheValve()); if (!TheValve()) return;
    { const pipes::V v = lines::Book().Place(*TheValve()); CHECK(std::hypot(v.x - want.x, v.z - want.z) < .05); CHECK(std::fabs(TheValve()->top) < .01); }
    // the pipe does not come up while it is in there; the valve does, and goes in again
    { const P p = Go(o, d, 2.0); LookAt(p.x, -.6, p.z); Run(.4); Say("the pipe under it"); CHECK(does.empty() && state.find("valve") != std::string::npos); }
    LookAt(want.x, -.62, want.z); Run(.4); Say("its body"); CHECK(does == "Hold to take it out"); Hold(1.7); CHECK(Holding() == "utilities.gas_valve" && lines::Book().valves.empty()); LookAt(look_.x, -.6, look_.z); Run(.4); Hold(2); CHECK(TheValve() != nullptr);
    // the meter, while the trench is open: it stands level with the ground beside it
    Give("utilities.gas_meter"); { const P p = Go(stub, d, -1, 1); Stand(p.x, p.z); LookAt(stub.x, -.3, stub.z); } Run(.4); Say("a meter"); CHECK(does == "Hold to put it on"); Hold(2); CHECK(lines::Book().meters.size() == 1 && Holding().empty()); Run(.1); CHECK(drawn["util_gas_meter_piece.mesh"] == 1);
    Fill(); Run(2); CHECK(why() == "yes"); if (why() != "yes") printf("  %s\n", why().c_str());
    CHECK(plan[pv - 1].state == PLAN_BUILT && plan[pm - 1].state == PLAN_BUILT);
    at_station(); Say("the station"); CHECK(state == "Gas goes through it");
    const auto at_meter = [&] { const P p = Go(stub, d, -1.6, 0); Stand(p.x, p.z); LookAt(stub.x + left.x * .19, .5, stub.z + left.z * .19); Run(.4); };
    at_meter(); Say("the meter"); CHECK(card == "Gas meter: House" && state == "It runs");
    const auto lid = [&] { Stand(by.x, by.z); LookAt(want.x, 0, want.z); Run(.4); };
    lid(); Say("the lid"); CHECK(card == "Gas shutoff valve" && does == "Shut it" && drawn["util_gas_valve_body.mesh"] == 0); Hold(.2); Run(.4); CHECK(does == "Open it"); CHECK(why() == "The gas shutoff valve on its pipe is shut");
    at_meter(); Say("the meter"); CHECK(state == "It does not run" && hint.find("valve") != std::string::npos);
    at_station(); Say("the station"); CHECK(state.find("valve") != std::string::npos);
    Clear(); Save(); Open(); Run(8); CHECK(why() == "The gas shutoff valve on its pipe is shut" && lines::Book().meters.size() == 1 && lines::Book().joints.size() == lines::Book().joints.size());
    { int n = 0; for (const pipes::Joint& j : lines::Book().joints) n += j.through; CHECK(n == 2); }      // the station's two stubs, not four
    lid(); Hold(.2); Run(.5); CHECK(why() == "yes");
    at_meter(); Hold(1.7); CHECK(Holding() == "utilities.gas_meter" && lines::Book().meters.empty() && why() == "yes"); Clear();      // it works without one
    std::erase(machines, station); Run(20); CHECK(why() == "Its pipe does not lead to a main yet");
}
static void Basin() {
    Machine* ring = Add("util_manhole_ring", 600, 0, 3.14159265358979); (void)ring;      // its stub at z -1.4
    Dig(600, -10, 600, -8, 1.4, .8); Machine* b = Add("util_catch_basin", 600, -9); b->at[1] = -.8; const uint32_t p = Plan("util.catch_basin", 600.3, -9);
    Run(3); const auto look_ = [&] { Stand(601.5, -9, 0); LookAt(600, 0, -9); Run(.4); };
    look_(); Say("the basin"); CHECK(card == "Catch basin" && state.find("Not connected") == 0 && plan[p - 1].state == PLAN_BUILT);
    Dig(600, -8.55, 600, -1.4, .6, .75); Lay("utilities.sewer", { 600, -8.55 }, { 600, -1.4 }); look_(); Say("pipe, not covered"); CHECK(state.find("not covered") != std::string::npos);
    Pour(598, -11, 602, -7, .05); Run(2); CHECK(water_sets == 0 && Liters(600, -9, 3) > 100); Fill(); for (double x = 597; x < 603; x += .25) for (double z = -12; z < -6; z += .25) Water(x, z) = 0;      // not connected: it took nothing
    Pour(598, -11, 602, -7, .05); Run(2.5); look_(); Say("covered");
    CHECK(water_sets > 0 && state == "Water runs in"); for (int i = 0; i < 60; i++) { Run(.5); Settle(); } look_(); Say("later"); printf("  %.1f liters are left there\n", Liters(600, -9, 1.4)); CHECK(Liters(600, -9, 1.4) < 20 && state == "It is connected to the sewer");      // of 300. A thin film still creeps in from further out
    // the hole is still open under the box: what stands down there is not touched, and what stands lower than the grate does not run in
    Dig(600, -9, 600, -9, .5, .8); Pour(599.5, -9.5, 600.5, -8.5, -.3); const int sets = water_sets; Run(2); CHECK(water_sets == sets); Dig(600, -9, 600, -9, 1.2, .15); Pour(599, -10, 601, -8, -.12); Run(2); look_(); Say("too low"); CHECK(water_sets == sets && state.find("lower than its grate") != std::string::npos); Fill();
    // no water: a look at the cells around it four times a second, and nothing else
    for (double x = 597; x < 603; x += .25) for (double z = -12; z < -6; z += .25) Water(x, z) = 0;
    const int reads = water_reads; Run(10); printf("  %d looks at a cell in 10 s\n", water_reads - reads); CHECK(water_reads - reads < 10 * 4 * 250 && water_sets == sets);
    // a version of the game it does not fit: as if there were no water
    water_fits = false; Clear(); Save(); Open(); Pour(598, -11, 602, -7, .05); Run(8); look_(); Say("it does not fit"); CHECK(water_sets == sets && state == "It is connected to the sewer"); water_fits = true; Open(); Run(8); look_(); CHECK(state == "Water runs in");
}
static uint32_t HoleId() { for (const ends::End& e : ends::All()) if (e.what == places::HANDHOLE) return e.id; return 0; }
static void Handhole(Machine* van_) {
    Add("util_traffic_cabinet", 700, 0); Add("lp_house", 726, 0, 3.14159265358979);      // its data wall looks to -x
    Dig(702, 3, 721, 3, .6, .45); Machine* h = Add("util_handhole", 711, 3); h->at[1] = -.42; const uint32_t p = Plan("util.handhole", 711, 3.4); Run(3); const uint32_t hole = HoleId(); CHECK(hole && plan[p - 1].state == PLAN_BUILT);
    const size_t had = cables::All().size();
    Reel({ 700, .55 }, .8, { 700, 2 }, { { 700, 3 }, { 710.2, 3 } }); LookAt(711, -.1, 3); Run(.4); Say("reel at the handhole"); CHECK(does == "Hold to lead it in here"); Hold(1.8); CHECK(cables::All().size() == had + 1 && cables::All().back().up);
    const uint32_t first = cables::All().back().id;
    Reel({ 711, 3 }, -.1, { 711.8, 3 }, { { 721, 3 }, { 721, -1.2 } }); LookAt(722, 1.4, -1.2); Run(.4); Say("reel at the house"); Hold(1.8); CHECK(cables::All().size() == had + 2 && cables::All().back().up);
    const uint32_t second = cables::All().back().id; const cables::Stretch s = cables::All().back().stretches[0]; double low = 9; for (const rope::V& v : s.shape) low = std::min(low, v.y); CHECK(low < -.3); for (const rope::V& v : s.shape) printf("  %.1f %.2f %.1f", v.x, v.y, v.z); printf("\n");
    Clear(); Fill(); van_->at[0] = 900; Stand(711, 4.2); LookAt(711, 0, 3); Run(.5); Say("no van"); CHECK(card == "Handhole" && does.empty()); van_->at[0] = 711; van_->at[2] = 12; Run(.5); CHECK(does == "Open it"); Hold(.2); CHECK(splice::IsOpen() && splice::Which() == hole);
    CHECK(cables::Net().Match(hole, first, second) == 6); const ends::End* box = nullptr; for (const ends::End& e : ends::All()) if (e.title == "Traffic box" && e.at[0] == 700) box = &e; CHECK(box && cables::Net().Match(box->id, splices::TOWN, first) == 6); cables::Joined(); Run(.2); Escape(); Mouse(5, 5); CHECK(!splice::IsOpen());
    const auto has = [] { for (const ends::End& e : ends::All()) if (e.title == "House" && e.at[0] > 700) return cables::Net().Has(e.id); return false; }; Run(1); CHECK(has()); Save(); Open(); Run(8); CHECK(has() && HoleId() == hole);
}
static void Tower() {                                              // the whole tower, turned 30 degrees: base, middle, top and crossarm; and one crossarm on the ground
    const double t = .5236; const P o{ 800, 0 }; const char* const SECTION[3] = { "lp_tower_base", "lp_tower_middle", "lp_tower_top" }; const double foot[3] = { 2.4, 9, 14.5 };
    for (int i = 0; i < 3; i++) { Machine* m = Add(SECTION[i], o.x, o.z, t); m->lies = true; m->at[1] = foot[i]; const double y = i == 0 ? 1.29 : i == 1 ? 1.04 : .78; m->at[0] += std::sin(t) * y; m->at[2] += std::cos(t) * y; }
    Machine* arm = Add("lp_tower_arm", o.x, o.z, t); arm->at[1] = 17; Machine* flat = Add("lp_tower_arm", 830, 0, 0); (void)flat; Run(2); Clear();
    const P f{ std::sin(t), std::cos(t) }, l{ std::cos(t), -std::sin(t) }; const auto at = [&](double x, double z) { return P{ o.x + l.x * x + f.x * z, o.z + l.z * x + f.z * z }; };
    const size_t n = hung::All().size();
    { const P s = at(1.7, 1.7), q = at(.53, .53); Give("utilities.bracket"); Stand(s.x, s.z, 13); LookAt(q.x, 14.5, q.z); Run(.4); Say("the top section"); Hold(2.4); CHECK(hung::All().size() == n + 1); if (hung::All().size() == n + 1) { const hung::Thing& b = hung::All().back(); CHECK(tags::Of(b.tower)->item == "lp_tower_top" && !b.beam && b.at.at[1] > 13.5 && b.at.at[1] < 15.5 && std::hypot(b.at.at[0] - o.x, b.at.at[2] - o.z) < .95); } }
    Clear(); { const P s = at(1.6, 3), q = at(.3, 3); Give("utilities.bracket"); Stand(s.x, s.z, 15.6); LookAt(q.x, 17.3, q.z); Run(.4); Say("the crossarm"); Hold(2.4); CHECK(hung::All().size() == n + 2 && hung::All().back().beam); Run(.2); CHECK(drawn["util_tower_hanger_piece.mesh"] == 1);
      const hung::Thing& b = hung::All().back(); const rope::V v = hung::Tie(b, 0); CHECK(v.y < 17.1 && v.y > 16.7); const P z = at(b.at.at[0], 0); (void)z; CHECK(std::hypot(v.x - o.x, v.z - o.z) > 2.5 && std::hypot(v.x - o.x, v.z - o.z) < 4.8);
      Give("utilities.loop"); Run(.4); Say("a loop on the crossarm"); CHECK(does.empty()); Clear(); Give("utilities.bracket"); Run(.4); Say("the same place"); CHECK(does.empty()); Clear(); }
    { Give("utilities.bracket"); Stand(831.4, 3); LookAt(830.3, .4, 3); Run(.4); Say("a crossarm on the ground"); CHECK(does.empty()); Clear(); }
    Save(); Open(); Run(8); CHECK(hung::All().size() == n + 2 && hung::All().back().beam && hung::All().back().here);
    std::erase(machines, arm); Run(30); CHECK(hung::All().size() == n + 1);
}
static void Brackets(const UtilitiesApi* u) {                      // four poles along x with a bracket on each of the middle two; a building of another mod at the far end
    Clear(); const uint32_t first = (uint32_t)poles.size() + 1; for (int i = 0; i < 3; i++) poles.push_back({ first + (uint32_t)i, { 1015. + 18 * i, 0, i == 1 ? 6. : 0. }, false, true, true });
    Add("util_traffic_cabinet", 1000, 0);
    UtilBuilding b{}; b.mod = "builder"; b.key = "barn"; b.title = "Barn"; b.at[0] = 1066; b.size[0] = 4; b.size[1] = 3; b.size[2] = 4; b.data[0] = -2; b.data[1] = 1.4; b.cable[0] = -2; b.cable[1] = 2.6; b.pipe[0][1] = -.6; b.pipe[0][2] = -3;
    const uint32_t id = u->Building(SITE, &b); CHECK(id != 0); Run(2); Stand(1060, 0); Run(.1); CHECK(!drawn.count("util_wall_box.mesh")); const int bars = drawn["util_water_bar.mesh"];
    CHECK(u->Show(id, 1) == 1 && !u->Show(4711, 1)); Run(.1); CHECK(drawn["util_wall_box.mesh"] == 1 && drawn["util_wall_hook.mesh"] == 1 && drawn["util_water_bar.mesh"] == bars + 1); u->Building(SITE, &b); Run(.5); CHECK(drawn["util_wall_box.mesh"] == 1);
    for (int i = 0; i < 3; i++) Bolt("utilities.bracket", 1015 + 18 * i, i == 1 ? 6 : 0, 6);
    Reel({ 1000, .55 }, .8, { 1000, 2 }, { { 1014, -1 } }); const auto hook = [&](int i) { const double z = i == 1 ? 6 : 0; Stand(1015 + 18 * i, z - 1, 6); LookAt(1015 + 18 * i, 7.5, z); Run(.4); if (does.empty()) Say("hook"); };
    hook(0); Hold(1.2); for (double x = 1015; x < 1033; x += .3) { Stand(x, 2); Run(.05); } hook(1); Hold(1.2); CHECK(cables::All().back().stops.size() == 3);
    // out of the second one while its reel lies there: it is walked on from the first
    Drop(); hook(1); Say("a bracket, the reel below"); CHECK(does == "Hold to take the cable out"); Hold(1.7); CHECK(cables::All().back().stops.size() == 2 && !cables::All().back().up); Run(.5); Say("after"); CHECK(does == "Hold to take it down");
    carried = -1; for (size_t i = 0; i < rocks.size(); i++) carried = (int)i; Run(.3); CHECK(Holding() == "utilities.reel_out"); hook(1); Hold(1.2); CHECK(cables::All().back().stops.size() == 3);
    for (double x = 1033; x < 1051; x += .3) { Stand(x, 2); Run(.05); } hook(2); Hold(1.2); for (double x = 1051; x < 1063; x += .3) { Stand(x, -1); Run(.05); } Stand(1063, 0); LookAt(1064, 1.4, 0); Run(.4); Say("the barn"); Hold(2); CHECK(cables::All().back().up && cables::All().back().stops.size() == 5);
    const uint32_t line = cables::All().back().id; const auto c = [&]() -> const cables::Cable* { for (const cables::Cable& k : cables::All()) if (k.id == line) return &k; return nullptr; };
    const double before = c()->Meters(); hook(1); Say("a cable through it"); Hold(1.7); CHECK(c() && c()->stops.size() == 4 && c()->Meters() < before && c()->Meters() > before - 6);
    { double low = 9, straight = 0; for (const rope::V& v : c()->stretches[1].shape) low = std::min(low, v.y); straight = rope::Far(c()->stretches[1].shape.front(), c()->stretches[1].shape.back()); CHECK(std::fabs(straight - 36) < .5 && low > 4.5 && low < 7); printf("  it hangs down to %.1f m between the two\n", low); }
    // water to it, and then the barn grows by 2 m to that side and to the back
    Add("util_fire_hydrant", 1066, -12, 3.14159265358979); Run(2); Dig(1066, -11, 1066, -3, .6, .75); Lay("utilities.water", { 1066, -11 }, { 1066, -3 }); Fill(); Run(2); const auto why = [&](int kind) { UtilState s{}; return !u->State(id, kind, &s) ? std::string("none") : s.has ? std::string("yes") : std::string(s.why); }; CHECK(why(UTIL_WATER) == "yes"); if (why(UTIL_WATER) != "yes") printf("  %s\n", why(UTIL_WATER).c_str());
    b.size[0] = 8; b.size[2] = 6; b.data[0] = b.cable[0] = -4; b.cable[1] = 5.4; b.pipe[0][2] = -4; CHECK(u->Building(SITE, &b) == id); Run(4); CHECK(c() && c()->up && cables::On(id) == 1 && why(UTIL_WATER) == "yes" && toast.find("came") == std::string::npos);
    { const rope::V e = c()->stretches.back().shape.back(); CHECK(std::fabs(e.x - 1062) < .1 && std::fabs(e.y - 5.4) < .01); } Stand(1058, 0); Run(.2); CHECK(drawn["util_wall_box.mesh"] == 1);
    Clear(); Save(); Open(); Run(.5); CHECK(u->Id("builder", "barn") == id && u->Building(SITE, &b) == id); u->Show(id, 1); Run(12); CHECK(c() && c()->up && c()->stops.size() == 4 && why(UTIL_WATER) == "yes");
    b.yaw = .5236f; u->Building(SITE, &b); Run(4); CHECK(c() && c()->up && why(UTIL_WATER) == "yes"); CHECK(u->Show(id, 0) == 1); Run(.2); CHECK(!drawn.count("util_wall_box.mesh"));      // turned
    memset(b.pipe, 0, sizeof b.pipe); u->Building(SITE, &b); Run(2); CHECK(why(UTIL_WATER) == "none" && c()); for (const pipes::Joint& j : lines::Book().joints) CHECK(j.on != id);
    b.at[0] += 400; u->Building(SITE, &b); Run(3); CHECK(!c()); CHECK(u->Remove(id) == 1);      // beyond what the reel has
    UtilBuilding old{}; old.mod = "old"; old.key = "shed"; old.at[0] = 1060; old.at[2] = 20; old.data[0] = 1; old.data[1] = 1.4; const uint32_t shed = UtilitiesGet(1)->Building(SITE, &old); Stand(1060, 10); Run(.5); CHECK(shed && drawn["util_wall_box.mesh"] == 1 && UtilitiesGet(1)->version == 1 && u->version == 2 && !UtilitiesGet(3)); UtilitiesGet(1)->Remove(shed);
}
static void Delivered() {
    Clear(); const struct { const char *item, *tool; } NEW[] = { { "util_water_valve", "utilities.water_valve" }, { "util_gas_valve", "utilities.gas_valve" }, { "util_water_meter", "utilities.water_meter" }, { "util_gas_meter", "utilities.gas_meter" } };
    for (const auto& k : NEW) { const size_t n = machines.size(); Add(k.item, 1200, 0); Stand(1203, 0); Run(4); CHECK(machines.size() == n && rocks.size() == 1); carried = 0; Run(.2); CHECK(Holding() == k.tool); Clear(); }
}

// What all of it is worth to Economy, in the mod's own prices
static void Land() {
    std::string text, why; base::Data d; CHECK(base::ReadFile("mod/dirttown_utilities.prices.toml", &text) && base::Parse(text, &d, &why) && d.One("goods")); if (!d.One("goods")) return;
    CHECK(worths.empty() && prices.empty());                       // it was an old one all the time
    for (const auto& [k, x] : d.One("goods")->keys) prices[k] = d.One("goods")->Number(k); const auto all = prices;
    economy.version = 5; economy.Worth = [](uintptr_t s, const char* mod, double dollars, const char* includes) { CHECK(s == SITE && !strcmp(mod, "dirttown_utilities") && !includes); worths.push_back(dollars); return 1; };
    Clear(); Stand(400, 400); Run(9); CHECK(worths.size() == 1); const double before = worths.empty() ? 0 : worths.back(); Save(); worths.clear(); Open(); CHECK(worths == std::vector<double>{ -1 }); Run(30);
    const auto sum = [] {                                          // added up once more, by other means
        double v = 0; for (const cables::Cable& c : cables::All()) if (c.up) v += c.Meters() * 1450 / 600;
        for (const pipes::Pipe& p : lines::Book().pipes) v += p.kind == pipes::WATER ? 95 : p.kind == pipes::SEWER ? 70 : 60;
        for (const pipes::Valve& o : lines::Book().valves) v += lines::Book().Find(o.pipe)->kind == pipes::GAS ? 260 : 240;
        for (const pipes::Meter& o : lines::Book().meters) v += o.kind == pipes::GAS ? 340 : 310;
        for (const hung::Thing& t : hung::All()) if (t.here && t.firm) v += t.kind == hung::BRACKET ? 85 : t.kind == hung::LOOP ? 640 : t.kind == hung::LIGHT ? 780 : 2900;
        static const std::map<std::string, double> M{ { "util_traffic_cabinet", 9800 }, { "util_fire_hydrant", 3400 }, { "util_gas_main", 450 }, { "util_handhole", 380 }, { "util_catch_basin", 720 }, { "util_gas_regulator", 8400 }, { "util_manhole_ring", 980 } };
        for (const Machine* m : machines) if (const auto i = M.find(m->item); i != M.end() && m->there) v += i->second;
        return v; };
    const double v = worths.back(); printf("  all of it is worth $%.0f, by hand $%.0f, said %d times\n", v, sum(), (int)worths.size()); CHECK(v > 20000 && std::fabs(v - sum()) < .01 && std::fabs(v - before) < .01 && worths.size() == 2);
    const size_t n = worths.size(); Run(60); CHECK(worths.size() == n);      // nothing changes: nothing is said
    Machine* hydrant = Add("util_fire_hydrant", 420, 400); Add("util_trench_box", 424, 400); Add("util_service_van", 430, 400); Add("util_offmap_source", 436, 400); Run(9); CHECK(worths.size() == n + 1 && std::fabs(worths.back() - v - 3400) < .01);
    hydrant->at[1] = 1.1; Run(9); CHECK(std::fabs(worths.back() - v) < .01);      // on a truck
    Machine *ring = Add("util_manhole_ring", 440, 400), *two = Add("util_manhole_ring", 440, 400), *top = Add("util_manhole_top", 440, 400); two->at[1] = .6; top->at[1] = 1.2; (void)ring; Run(9); CHECK(std::fabs(worths.back() - v - 2720) < .01);
    for (const auto& [k, x] : prices) { CHECK(all.count(k) && x > 0); if (!all.count(k)) printf("  no price for %s\n", k.c_str()); }
    std::erase_if(machines, [](const Machine* m) { return m->at[0] > 410 && m->at[0] < 450 && m->at[2] == 400; }); Run(9); CHECK(std::fabs(worths.back() - v) < .01);
}
int main(int, char** v) {
    setvbuf(stdout, nullptr, _IONBF, 0);
    home = std::filesystem::temp_directory_path() / "utilities_play";
    std::filesystem::remove_all(home);
    std::filesystem::create_directories(home + "/saves");
    save_file = home + "/saves/one.save";
    fclose(fopen(save_file.c_str(), "w"));
    Machine* box = Add("util_traffic_cabinet", 0, 0);
    Add("lp_house", 44, 10);
    for (int i = 0; i < 3; i++) poles.push_back({ (uint32_t)i + 1, { 15. + 18 * i, 0, 0 }, false, true, true });
    Boot(); Open();
    for (const std::string& l : notes) printf("  log: %s\n", l.c_str());
    CHECK(End("Traffic box") && End("House"));
    CHECK(Why("House", UTIL_DATA) == "No data cable is connected to it"); if (Why("House", UTIL_DATA) != "No data cable is connected to it") printf("  %s\n", Why("House", UTIL_DATA).c_str());
    CHECK(UtilitiesGet(1)->Tell("test", [](uintptr_t, const UtilNews* n) { news.push_back(std::to_string(n->what) + " " + std::to_string(n->kind)); }) == 1);

    // ---- delivered
    Machine* crate = Add("util_data_reel", 5, 5);
    Run(4); CHECK(Reels() == 4); (void)crate;
    CHECK(machines.size() == 2);

    // ---- things on the poles. The house stands at x 44, its data wall looks along x
    Bolt("utilities.bracket", 15, 0, 6); Say("bracket"); CHECK(Hung(hung::BRACKET) != 0 && Holding().empty());
    Bolt("utilities.loop", 33, 0, 6); CHECK(Hung(hung::LOOP) != 0);
    Bolt("utilities.bracket", 51, 0, 6); CHECK(Hung(hung::BRACKET, 1) != 0);
    Bolt("utilities.light", 15, 0, 7.6); Say("light"); CHECK(Hung(hung::LIGHT) != 0);
    Bolt("utilities.bracket", 15, 0, 6); Say("same place again"); CHECK(!Hung(hung::BRACKET, 2)); Drop(); Clear();
    Give("utilities.pole_box"); Stand(15, -1, 0); LookAt(15, 1.4, 0); Run(.3); Hold(2.4); Say("pole box"); CHECK(Hung(hung::POLE_BOX) != 0);
    Run(1); CHECK(drawn["util_street_light_piece.mesh"] == 1 && !drawn.count("util_street_light_glow_piece.mesh"));
    poles[0].live = true; Run(1); CHECK(drawn["util_street_light_glow_piece.mesh"] == 1);

    // ---- a cable from the traffic box over the bracket into the loop
    Clear(); Give("utilities.reel"); Stand(0, 2); LookAt(0, .6, .6); Run(.4); Say("reel at the box"); Hold(1.8); CHECK(Holding() == "utilities.reel_out" && cables::All().size() == 1);
    for (double x = 0; x < 14.2; x += .3) { Stand(x, 2 - x * .2); Run(.05); }
    Stand(15, -1, 6); LookAt(15, 7.5, 0); Run(.4); Say("reel at the bracket"); Hold(1.2); CHECK(cables::All()[0].stops.size() == 2 && Holding() == "utilities.reel_out");
    for (double x = 15; x < 32.5; x += .3) { Stand(x, -1.5); Run(.05); }
    Stand(33, -1.3, 6); LookAt(33, 7.3, -.4); Run(.4); Say("reel at the loop"); Hold(2); CHECK(cables::All()[0].up && Holding().empty());
    const uint32_t loop = Hung(hung::LOOP);

    // ---- a second one from the loop over a bracket to the house
    Clear(); Give("utilities.reel"); Stand(33, -1.3, 6); LookAt(33, 7.3, -.4); Run(.4); Hold(1.8); CHECK(cables::All().size() == 2);
    for (double x = 33; x < 50.5; x += .3) { Stand(x, -1.5); Run(.05); }
    Stand(51, -1, 6); LookAt(51, 7.5, 0); Run(.4); Hold(1.2); CHECK(cables::All()[1].stops.size() == 2);
    for (double z = -1.5; z < 11; z += .3) { Stand(51, z); Run(.05); }
    Stand(49.2, 11.2); LookAt(48, 1.4, 11.2); Run(.4); Say("reel at the house"); Hold(2); CHECK(cables::All()[1].up); Say("after");
    Run(1);
    CHECK(Why("House", UTIL_DATA) != "yes"); printf("  why: %s\n", Why("House", UTIL_DATA).c_str());

    // ---- on the plan: its things hang on poles, and what is set is built there as well
    CHECK(kinds.size() == plans::All().size() && under["util.hydrant"] == "water/equipment"); Run(6);
    { const uint32_t p1 = Plan("power.pole", 15.3, 0), p2 = Plan("power.pole", 33, .2); PlanPiece h{}; snprintf(h.type, sizeof h.type, "util.bracket"); h.at[0] = 17; h.at[2] = 1; char why[128] = "";
      CHECK(kinds["util.bracket"].place(&h, why, 128) == 1 && h.at[0] == 15.3 && std::fabs(h.at[1] - 6.2) < .01); const uint32_t b = Plan("util.bracket", 15.3, 0); PlanPiece g = h; g.id = 0; CHECK(!kinds["util.bracket"].place(&g, why, 128) && strstr(why, "already")); g.at[0] = 90; CHECK(!kinds["util.bracket"].place(&g, why, 128) && strstr(why, "wood pole"));
      CHECK(kinds["util.data_span"].join("util.data_span", &plan[p1 - 1], &plan[p2 - 1], why, 128) == 1); PlanPiece far_ = plan[p2 - 1]; far_.at[0] = 200; CHECK(!kinds["util.data_span"].join("util.data_span", &plan[p1 - 1], &far_, why, 128) && strstr(why, "80 m"));
      const uint32_t s1 = Plan("util.data_span", 0, 0, p1, p2), s2 = Plan("util.data_span", 0, 0, p2, Plan("power.pole", 90, 0)), l = Plan("util.street_light", 33, 0); PlanPoint q[32]; CHECK(kinds["util.data_span"].path(&plan[s1 - 1], 0, q, 32) == 13 && q[6].y < 6.1 && q[6].y > 5); PlanNeed n[4]; CHECK(kinds["util.data_span"].needs(&plan[s1 - 1], n, 4) == 1 && !strcmp(n[0].item, "util_data_reel"));
      Run(3); CHECK(plan[b - 1].state == PLAN_BUILT && plan[s1 - 1].state == PLAN_BUILT && plan[s2 - 1].state == PLAN_PLANNED && plan[l - 1].state == PLAN_PLANNED); }

    // ---- the splicing. First without the van
    Clear();
    Stand(33, -1.3, 6); LookAt(33, 7.3, -.4); Run(.4); Say("at the loop, no van"); CHECK(does.empty()); Hold(.2); CHECK(!splice::IsOpen());
    Machine* van_ = Add("util_service_van", 30, -6); Run(1); Say("with the van"); CHECK(does == "Open it"); Hold(.2); CHECK(splice::IsOpen() && splice::Which() == loop);
    Mouse(5, 5); Picture((std::string(v[0]) + "_loop.ppm").c_str());
    CHECK(cables::Net().Match(loop, cables::All()[0].id, cables::All()[1].id) == 6); cables::Joined(); Mouse(5, 5);
    Escape(); Mouse(5, 5); CHECK(!splice::IsOpen());
    Run(1); CHECK(Why("House", UTIL_DATA) != "yes"); printf("  why: %s\n", Why("House", UTIL_DATA).c_str());
    Stand(0, 2); LookAt(0, 1, .5); Run(.4); Say("at the traffic box"); CHECK(does.empty()); van_->at[0] = 6; Run(.5); Hold(.2); CHECK(splice::IsOpen());
    // clicks: the town's blue line, then the cable's
    Mouse(5, 5); Picture((std::string(v[0]) + "_box.ppm").c_str());
    const ends::End* cabinet = End("Traffic box");
    int found = 0;
    for (float y = 60; y < 900 && !found; y += 10) { Mouse(300, y, 0); Mouse(980, y, 0); found = (int)cables::Net().joined.size() - 6; }
    CHECK(found == 1); printf("  joined in the traffic box: %d\n", found);
    Picture((std::string(v[0]) + "_joined.ppm").c_str());
    Escape(); Mouse(5, 5); Escape(); Mouse(5, 5); CHECK(!splice::IsOpen());
    Run(1); printf("  house: %s\n", Why("House", UTIL_DATA).c_str()); CHECK(Why("House", UTIL_DATA) == "yes");
    CHECK(news.size() == 1 && news[0] == "1 0"); (void)cabinet;
    Stand(49.2, 11.2); LookAt(48, 1.4, 11.2); Run(.4); Say("at the house"); CHECK(state == "It has data");

    // ---- saved and opened again
    Save(); const size_t joined = cables::Net().joined.size(); const double meters = cables::All()[1].Meters();
    Open(); Run(8);
    CHECK(cables::All().size() == 2 && cables::Net().joined.size() == joined && std::fabs(cables::All()[1].Meters() - meters) < 1e-6 && hung::All().size() == 5);
    CHECK(Why("House", UTIL_DATA) == "yes");
    printf("  drawn: "); for (const auto& [n, k] : drawn) printf("%s %d, ", n.c_str(), k); printf("\n");

    // ---- a pole goes: what hung there comes down, and the house is dark
    poles[2].there = false; Run(30); CHECK(cables::All().size() == 1 && hung::All().size() == 4); CHECK(Why("House", UTIL_DATA) != "yes"); CHECK(Reels() == 1);
    Clear();

    // ---- on the ground, down in a trench, and covered
    Dig(1, 3, 13, 3, .6, .8);
    Give("utilities.reel"); Stand(0, 2); LookAt(0, .6, .6); Run(.4); Hold(1.8); CHECK(cables::All().size() == 2 && Holding() == "utilities.reel_out");
    for (double z = 2; z < 3; z += .2) { Stand(0, z); Run(.05); }
    for (double x = 0; x < 14; x += .2) { Stand(x, 3); Run(.05); }
    for (double z = 3; z > -1; z -= .2) { Stand(14, z); Run(.05); }
    // put down half way, and picked up again
    Drop(); CHECK(cables::All().size() == 2 && !cables::All()[1].up); Run(2); carried = (int)rocks.size() - 1; Run(.2); CHECK(Holding() == "utilities.reel_out" && cables::All().size() == 2);
    { const hung::Thing* t = hung::Of(Hung(hung::POLE_BOX)); double f[3]; hung::Front(*t, f); Stand(15, -1.4); LookAt(f[0], f[1], f[2]); }
    Run(.4); Say("reel at the pole box"); Hold(1.8); CHECK(cables::All().size() == 2 && cables::All()[1].up && Holding().empty());
    const auto low = [] { double y = 9; for (const rope::V& p : cables::All()[1].stretches[0].shape) y = std::min(y, p.y); return y; };
    CHECK(low() < -.7); Fill(); Run(2); CHECK(low() < -.7); Save(); Open(); Run(8); CHECK(cables::All().size() == 2 && low() < -.7);
    // taken out in the box, on the screen: twice on its button
    Clear(); Stand(0, 2); LookAt(0, 1, .5); van_->at[0] = 6; Run(.5); Hold(.2); CHECK(splice::IsOpen()); Mouse(5, 5); Picture((std::string(v[0]) + "_three.ppm").c_str());
    { const size_t n = cables::All().size(); for (float y = 200; y < 520 && cables::All().size() == n; y += 12) { Mouse(465, y, 0); Mouse(465, y, 0); } CHECK(cables::All().size() == n - 1); }
    Escape(); Mouse(5, 5); Escape(); Mouse(5, 5); CHECK(!splice::IsOpen()); Run(.5); CHECK(Holding() == "utilities.reel"); Clear();
    // ---- the tower
    Machine* t = Add("lp_tower_base", 0, -40); t->lies = true; t->at[1] = 2.4; Run(1);
    Give("utilities.bracket"); { Stand(2.2, -42.6); LookAt(1.1, 1.5, -42.3); } Run(.5); Say("at a tower leg");
    const size_t n = hung::All().size(); Hold(2.4); CHECK(hung::All().size() == n + 1); Run(1); CHECK(drawn["util_tower_bracket_piece.mesh"] >= 1);
    Clear();

    // ---- water: the main at (100, 0), the house behind it
    machines.push_back(new Machine{ "util_fire_hydrant", { 100, 0, 0 }, 0, { 0, 1, 0 }, false, {}, {}, true });
    machines.push_back(new Machine{ "lp_workshop", { 104, 0, 14 }, 0, { 0, 1, 0 }, false, {}, {}, true });
    Run(2); CHECK(End("Water main") && End("Workshop")); CHECK(Why("Workshop", UTIL_WATER) == "No pipe is connected to it");
    // the stubs: main (100, -1), workshop water (100, 8.5)
    Give("utilities.water"); Stand(101, -1); LookAt(100, -.5, -1); Run(.4); Say("pipe, stub under the ground"); CHECK(does.empty());
    Dig(100, 8.5, 100, -1, .6, .75);
    for (int i = 0; i < 6 && Why("Workshop", UTIL_WATER) == "No pipe is connected to it"; i++) {
        if (Holding().empty()) Give("utilities.water");
        const double z = 8.5 - 3 * i; Stand(101, z - .5); LookAt(100, -.6, z - 3); Run(.4); if (does.empty()) Say("pipe"); Hold(1.6);
    }
    printf("  pipes %zu, %s\n", lines::Book().pipes.size(), Why("Workshop", UTIL_WATER).c_str());
    for (int i = 1; i < 5; i++) { if (Holding().empty()) Give("utilities.water"); const double z = 8.5 - 3 * i;  Stand(101, z - .5); LookAt(100, -.6, z - 3); Run(.4); if (does.empty()) Say("pipe"); Hold(1.6); }
    Run(2); printf("  pipes %zu, %s\n", lines::Book().pipes.size(), Why("Workshop", UTIL_WATER).c_str());
    CHECK(Why("Workshop", UTIL_WATER).find("not covered") != std::string::npos);
    Clear(); const int seen = drawn["util_water_pipe_piece.mesh"]; CHECK(seen >= 3); Fill(); Run(2); CHECK(Why("Workshop", UTIL_WATER) == "yes"); CHECK(!drawn.count("util_water_pipe_piece.mesh"));
    Save(); Open(); Run(8); CHECK(Why("Workshop", UTIL_WATER) == "yes");

    { const pipes::Book& k = lines::Book(); const pipes::Joint *from = nullptr, *to = nullptr; for (const pipes::Joint& j : k.joints) if (j.kind == pipes::WATER && j.on) (j.gives ? from : to) = &j; CHECK(from && to);
      const uint32_t h = Plan("util.hydrant", 100.6, .4), far_ = Plan("util.hydrant", 120, 0), e1 = Plan("plan.point", from->at.x, from->at.z), e2 = Plan("plan.point", to->at.x, to->at.z), w = Plan("util.water_pipe", 0, 0, e1, e2), sw = Plan("util.sewer_pipe", 0, 0, e1, e2); Run(3);
      CHECK(plan[h - 1].state == PLAN_BUILT && plan[far_ - 1].state == PLAN_PLANNED && plan[sw - 1].state == PLAN_PLANNED); if (std::fabs(from->at.x - to->at.x) < .5) CHECK(plan[w - 1].state == PLAN_BUILT); }
    // ---- a building of another mod
    UtilBuilding b{}; b.mod = "test"; b.key = "shop"; b.title = "Shop"; b.at[0] = 20; b.at[2] = 20; b.size[0] = 4; b.size[1] = 3; b.size[2] = 4; b.data[0] = 2; b.data[1] = 1.4; b.cable[0] = 2; b.cable[1] = 2.6;
    const uint32_t id = UtilitiesGet(1)->Building(SITE, &b); CHECK(id >= 2000000); Run(1); CHECK(Why("Shop", UTIL_DATA) == "No data cable is connected to it" && Why("Shop", UTIL_WATER) == "none"); CHECK(UtilitiesGet(1)->Building(SITE, &b) == id);
    CHECK(UtilitiesGet(1)->Remove(id) == 1); Run(1); CHECK(!End("Shop"));

    // ---- the off-map boxes: the source at (300, 0) looks along +z, the receiver behind it, its back to that one's back
    Machine *from = Add("util_offmap_source", 300, 0), *to = Add("util_offmap_receiver", 300, -12, 3.14159265358979); (void)from;
    Run(3); CHECK(End("Off-map source") && End("Off-map receiver") && tied.size() == 2);
    for (const auto& [i, t] : tied) CHECK(t.on);
    CHECK(Why("Off-map receiver", UTIL_WATER) == "No pipe is connected to it" && Why("Off-map receiver", UTIL_SEWER) == "none");
    const auto front = [&](bool source) { if (source) { Stand(300, 2.2); LookAt(300, 1.55, .6); } else { Stand(300, -14.2); LookAt(300, 1.55, -12.6); } Run(.4); };
    front(false); Say("the receiver"); CHECK(card == "Off-map receiver" && state == "On. Missing: power, data, water and gas" && does == "Switch it off" && drawn["util_lamp_off.mesh"] == 4);
    // water from the one to the other: the source's stub is at (299, -1.6), the receiver's at (301, -10.4)
    Dig(301, -10.4, 299, -1.6, .8, .75);
    { double x = 301, z = -10.4; for (int i = 0; i < 6 && z < -1.7; i++) {
        const double dx = 299 - x, dz = -1.6 - z, l = std::hypot(dx, dz), m = std::min(1., 3 / l); if (Holding().empty()) Give("utilities.water");
        Stand(x + .7, z - .4); LookAt(x + dx * m, -.6, z + dz * m); Run(.4); if (does.empty()) Say("pipe"); Hold(1.6); x += dx * m; z += dz * m; } }
    Clear(); Fill(); Run(2); CHECK(Why("Off-map receiver", UTIL_WATER) == "yes"); if (Why("Off-map receiver", UTIL_WATER) != "yes") printf("  %s\n", Why("Off-map receiver", UTIL_WATER).c_str());
    for (auto& [i, t] : tied) if (!t.source) t.fed = true;
    Run(1); front(false); Say("the receiver"); CHECK(state == "On. Missing: data and gas" && drawn["util_lamp_on.mesh"] == 2 && drawn["util_lamp_off.mesh"] == 2);
    front(true); Say("the source"); CHECK(card == "Off-map source" && state == "On" && does == "Switch it off"); Hold(.2); Run(1.5); Say("switched off"); CHECK(state == "Off" && does == "Switch it on");
    for (const auto& [i, t] : tied) CHECK(t.on == !t.source);
    CHECK(Why("Off-map receiver", UTIL_WATER) == "What it leads to is switched off");
    Stand(400, 400); Save(); tied.clear(); Open(); Run(16); CHECK(tied.size() == 2); for (const auto& [i, t] : tied) CHECK(t.on == !t.source);      // off stays off
    CHECK(Why("Off-map receiver", UTIL_WATER) == "What it leads to is switched off");
    front(true); CHECK(state == "Off"); Hold(.2); Run(1.5); CHECK(state == "On" && Why("Off-map receiver", UTIL_WATER) == "yes");
    front(false); Hold(.2); Run(1.5); CHECK(state == "Off" && drawn["util_lamp_off.mesh"] == 4 && Why("Off-map receiver", UTIL_WATER) == "It is switched off"); Hold(.2); Run(1.5); CHECK(state != "Off");
    to->there = false; std::erase(machines, to); Run(2); CHECK(tied.size() == 1);

    // ---- 0.2.0
    Clear(); Delivered(); Gas(); Basin(); Handhole(van_); Tower(); Brackets(UtilitiesGet(2)); Land();

    // ---- the van's bucket
    van_->at[0] = 200; van_->at[2] = 200; Stand(200, 196.4, 0); Run(1); Say("by the van"); CHECK(other == "Climb in");
    smooth = true; Run(.1); smooth = false; Run(.5); CHECK(van::Aboard()); Say("in the bucket");
    Give("utilities.bracket"); Run(.5); Say("a bracket in the bucket"); CHECK(other == "Climb out");
    smooth = true; Run(.1); smooth = false; Run(.5); CHECK(!van::Aboard() && Holding() == "utilities.bracket");

    // ---- without Lines & Power's poles nothing breaks: all that hung on them comes down, and the save goes on
    Clear(); for (Pole& p : poles) p.there = false;
    Run(60); for (const hung::Thing& t : hung::All()) CHECK(t.tower != 0);
    int wrong = 0;
    for (const std::string& l : notes) if (l.rfind("DRAWN", 0) == 0 || l.find("did not load") != std::string::npos || l.find("could not") != std::string::npos) { if (!wrong++) printf("  %s\n", l.c_str()); }
    CHECK(wrong == 0); (void)box;
    std::filesystem::remove_all(home);
    return Done();
}
