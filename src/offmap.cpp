#include "offmap.h"
#include "cables.h"
#include "ends.h"
#include "game/machine.h"
#include "host.h"
#include "lines.h"
#include "tags.h"
#include <cmath>
#include <cstring>
#include <map>
#include <string>
#include <vector>

using namespace host;
namespace offmap {
static const char* const SOURCE = "util_offmap_source", * const RECEIVER = "util_offmap_receiver";
constexpr double SIZE[3] = { 1.6, 2, 1.2 }, SIGN[3] = { 0, 1.55, .6 };      // m; the middle of its front: pieces/pieces.py makes both boxes
constexpr double METER[3] = { -.55, 1.2, .62 }, MAST[3] = { -.55, 3.1, 0 }, PINS[3][3] = { { -.45, 2.78, 0 }, { 0, 2.78, 0 }, { .45, 2.78, 0 } };
constexpr double LAMPS[4][3] = { { -.24, 1.72, .625 }, { -.08, 1.72, .625 }, { .08, 1.72, .625 }, { .24, 1.72, .625 } };
static const char* const WHAT[] = { "power", "data", "water", "gas" };
struct Fed { double at[3] = {}, yaw = 0; bool here = false; };      // as Lines & Power knows it
static std::map<uint32_t, Fed> fed;                                // by its tag
static std::set<uint32_t> off;
static unsigned opened = 0;
static int lamp[2] = { -1, -1 };

void Open(std::set<uint32_t> was) { off = std::move(was); fed.clear(); opened = 0; lamp[0] = Model("util_lamp_off.mesh"); lamp[1] = Model("util_lamp_on.mesh"); }
const std::set<uint32_t>& Off() { return off; }
static bool Source(const tags::Thing& t) { return t.item == SOURCE; }
static bool Ours(const tags::Thing& t) { return Source(t) || t.item == RECEIVER; }
static std::string Key(uint32_t id) { return "offmap_" + std::to_string(id); }
static bool Stands(const tags::Thing& t, machine::Part* b) { return machine::Body(t.m, "thing", b) && b->up[1] > .9f; }

void Tick() {
    if (ticks > 900 && ticks % 60 == 9) std::erase_if(off, [](uint32_t id) { return !tags::Of(id); });      // taken off the map
    if (!power || ticks % 15 != 4) return;
    if (power->Opened() != opened) { opened = power->Opened(); fed.clear(); }
    if (!opened) return;
    for (const tags::Thing& t : tags::All()) {
        machine::Part b;
        if (!Ours(t) || !Stands(t, &b)) continue;
        const double at[3] = { b.at[0], b.at[1], b.at[2] }, turn = std::atan2(b.forward[0], b.forward[2]);
        Fed& f = fed[t.id];
        if (f.here && std::hypot(at[0] - f.at[0], at[1] - f.at[1], at[2] - f.at[2]) < .02 && std::fabs(std::remainder(turn - f.yaw, 6.283185307179586)) < .01) continue;
        const std::string key = Key(t.id);
        uint32_t id = 0;
        if (Source(t)) {
            PowerSource s{};
            s.mod = MOD; s.key = key.c_str(); s.title = "Off-map source"; s.yaw = (float)turn; s.line = 1; s.end_count = 3; s.on = !off.count(t.id); s.no_card = 1;
            memcpy(s.at, at, sizeof at); memcpy(s.size, SIZE, sizeof SIZE); memcpy(s.ends, PINS, sizeof PINS); memcpy(s.hand, METER, sizeof METER);
            id = power->Source(site, &s);
        } else {
            PowerBuilding s{};
            s.mod = MOD; s.key = key.c_str(); s.title = "Off-map receiver"; s.yaw = (float)turn; s.off = (int)off.count(t.id); s.no_card = 1;
            memcpy(s.at, at, sizeof at); memcpy(s.size, SIZE, sizeof SIZE); memcpy(s.cable, MAST, sizeof MAST); memcpy(s.hand, METER, sizeof METER);
            id = power->Building(site, &s);
        }
        if (!id) continue;                                         // its map is not open yet, or it is carried where that cannot be: again in a moment
        power->Switch(id, !off.count(t.id));
        f.here = true; f.yaw = turn; memcpy(f.at, at, sizeof at);
    }
    std::erase_if(fed, [](const auto& p) {
        if (tags::Of(p.first)) return false;
        if (const uint32_t id = power->Id(MOD, Key(p.first).c_str())) power->Remove(id);
        return true;
    });
}
static bool Power(uint32_t id) { PowerState s{}; const uint32_t p = power ? power->Id(MOD, Key(id).c_str()) : 0; return p && power->State(p, &s) && s.has; }
static bool Has(uint32_t id, int what) {                           // whether that of WHAT has come to a receiver
    if (off.count(id)) return false;
    return what == 0 ? Power(id) : what == 1 ? cables::Net().Has(id) : lines::Works(id, what == 2 ? pipes::WATER : pipes::GAS, nullptr).has;
}
void Draw() {
    const double up[3] = { 0, 1, 0 };
    for (const tags::Thing& t : tags::All()) {
        machine::Part b;
        if (t.item != RECEIVER || std::hypot(t.at[0] - me[0], t.at[2] - me[2]) > 150 || !Stands(t, &b)) continue;
        const double out[3] = { b.forward[0], b.forward[1], b.forward[2] };
        for (int i = 0; i < 4; i++) { double at[3]; machine::Place(b, LAMPS[i], at); game::Draw(site, lamp[Has(t.id, i)], Along(at, out, up)); }
    }
}
static std::string List(const std::vector<std::string>& v) {
    std::string s;
    for (size_t i = 0; i < v.size(); i++) s += (i == 0 ? "" : i + 1 == v.size() ? " and " : ", ") + v[i];
    return s;
}
static void Switch(uint32_t id) {
    const bool on = off.erase(id) != 0;
    if (!on) off.insert(id);
    if (const uint32_t p = power ? power->Id(MOD, Key(id).c_str()) : 0) power->Switch(p, on);
    cables::Joined(); lines::Switched();
}
bool Empty(bool pressed) {
    for (const tags::Thing& t : tags::All()) {
        machine::Part b;
        double at[3];
        if (!Ours(t) || !Stands(t, &b)) continue;
        machine::Place(b, SIGN, at);
        if (Far(at) > 3 || host::Off(at) > .2) continue;
        const bool on = !off.count(t.id);
        std::vector<std::string> no;
        if (on && !Source(t)) for (int i = power ? 0 : 1; i < 4; i++) if (!Has(t.id, i)) no.push_back(WHAT[i]);
        Card(Source(t) ? "Off-map source" : "Off-map receiver", !on ? "Off" : no.empty() ? "On" : "On. Missing: " + List(no), on ? "Switch it off" : "Switch it on");
        if (pressed) Switch(t.id);
        return true;
    }
    return false;
}
}
