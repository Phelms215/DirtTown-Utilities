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
