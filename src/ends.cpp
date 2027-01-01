#include "ends.h"
#include "base/file.h"
#include "host.h"
#include "hung.h"
#include "tags.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <filesystem>

using namespace host;
namespace ends {
static std::vector<places::Place> known;
static std::vector<End> all;
static std::vector<Guest> guests;
static uint32_t next = GUESTS;

const std::vector<End>& All() { return all; }
const End* Of(uint32_t id) { for (const End& e : all) if (id && e.id == id) return &e; return nullptr; }
const places::Place* PlaceOf(const std::string& item) { for (const places::Place& p : known) if (p.item == item) return &p; return nullptr; }

// dirttown_utilities.places.toml is ours. Any other mod may have a <its name>.places.toml in its own folder, beside ours
void Join() {
    namespace fs = std::filesystem;
    const auto read = [](const std::string& file) {
        std::string text, why;
        if (!base::ReadFile(file, &text) || !places::Read(text, &known, &why)) ml->Log(MOD, "%s could not be read. %s", file.c_str(), why.c_str());
    };
    read(folder + "dirttown_utilities.places.toml");
    std::error_code e;
    const fs::path mods = fs::path(std::u8string(folder.begin(), folder.end())).parent_path().parent_path();
    for (const auto& d : fs::directory_iterator(mods, e)) {
        std::error_code in;
        if (!d.is_directory(in)) continue;
        for (const auto& f : fs::directory_iterator(d.path(), in)) {
            const auto u = f.path().generic_u8string();
            const std::string name(u.begin(), u.end());
            if (name.ends_with(".places.toml") && !name.ends_with("/dirttown_utilities.places.toml")) read(name);
        }
    }
    for (const places::Place& p : known) tags::Watch(p.item);
    ml->Log(MOD, "%d sorts of buildings, boxes, mains and steel known", (int)known.size());
}
static int wall_box = -1, wall_hook = -1;
void Open() { all.clear(); wall_box = Model("util_wall_box.mesh"); wall_hook = Model("util_wall_hook.mesh"); }
uint32_t Next() { return next; }
void OpenGuests(std::vector<Guest> was, uint32_t from) { guests = std::move(was); next = std::max(GUESTS, from); for (Guest& g : guests) { next = std::max(next, g.end.id + 1); g.here = false; } }
std::vector<Guest>& Guests() { return guests; }
uint32_t Bring(const Guest& g) {
    for (Guest& o : guests) if (o.mod == g.mod && o.key == g.key) {
        const uint32_t id = o.end.id;
        const bool asked = o.asked, shown = asked ? o.shown : g.shown;
        o = g; o.end.id = id; o.here = true; o.asked = asked; o.shown = o.end.drawn = shown;
        for (End& e : all) if (e.id == id) e = o.end;              // at once, or a cable would be measured to where it was
        return id;
    }
    guests.push_back(g);
    guests.back().end.id = next++; guests.back().here = true; guests.back().end.drawn = g.shown;
    return guests.back().end.id;
}
bool Show(uint32_t id, bool on) {
    for (Guest& g : guests) if (g.end.id == id) { g.asked = true; g.shown = g.end.drawn = on; for (End& e : all) if (e.id == id) e.drawn = on; return true; }
    return false;
}
bool Away(uint32_t id) { return std::erase_if(guests, [&](const Guest& g) { return g.end.id == id; }) != 0; }

static bool Make(const tags::Thing& t, End* e) {
    const places::Place* p = PlaceOf(t.item);
    machine::Part b;
    if (!p || !machine::Body(t.m, "thing", &b)) return false;
    if (b.up[1] < .9f && p->legs.empty()) return false;            // it lies on its side, or hangs askew
    const bool stands = b.at[1] - High(b.at[0], b.at[2]) < .35;    // a main hangs on no crane, and a manhole's second ring stands on the first
    e->id = t.id; e->title = p->title; e->what = p->what;
    e->sort = p->cabinet ? splices::FED : p->what == places::HANDHOLE ? splices::BOX : p->building && p->data ? splices::BUILDING : splices::NONE;
    machine::Place(b, p->box, e->hand); machine::Place(b, p->hook, e->tie);
    for (int k = 0; k < 3; k++) {
        e->out[k] = b.left[k] * p->out[0] + b.up[k] * p->out[1] + b.forward[k] * p->out[2];
        e->at[k] = b.at[k]; e->axis[0][k] = b.left[k]; e->axis[1][k] = b.forward[k];
    }
    e->half[0] = p->building ? p->half[0] : 0; e->half[1] = p->building ? p->half[1] : 0; e->high = p->high;
    for (int k = 0; k < pipes::KINDS; k++) if (p->stub[k].there && (stands || !p->stub[k].gives)) { e->stub[k].there = true; e->stub[k].gives = p->stub[k].gives; machine::Place(b, p->stub[k].at, e->stub[k].at); }
    for (int k = 0; k < pipes::KINDS; k++) if (p->out_[k].there) { e->out_[k].there = true; machine::Place(b, p->out_[k].at, e->out_[k].at); }
    return true;
}
void Tick() {
    if (ticks % 15 && ticks > 60) return;
    all.clear();
    for (const tags::Thing& t : tags::All()) if (End e; Make(t, &e)) all.push_back(e);
    for (const Guest& g : guests) if (g.here) all.push_back(g.end);
    for (const hung::Thing& t : hung::All()) if (hung::Boxed(t) && t.here) {
        End e;
        e.id = t.id; e.sort = splices::BOX; e.title = hung::Title(t.kind);
        hung::Front(t, e.hand);
        const rope::V v = hung::Tie(t, 0);
        e.tie[0] = v.x; e.tie[1] = v.y; e.tie[2] = v.z;
        for (int k = 0; k < 3; k++) { e.out[k] = t.at.z[k]; e.at[k] = t.at.at[k]; }
        all.push_back(e);
    }
}
void Draw() {                                                      // the data box on each building, and the hook over it
    const double up[3] = { 0, 1, 0 };
    for (const End& e : all) if (e.sort == splices::BUILDING && e.drawn && std::hypot(e.at[0] - me[0], e.at[2] - me[2]) < 200) {
        const double l = std::hypot(e.out[0], e.out[2]), out[3] = { e.out[0] / std::max(l, 1e-6), 0, e.out[2] / std::max(l, 1e-6) };
        if (l < .5) continue;
        game::Draw(site, wall_box, Along(e.hand, out, up));
        if (e.tie[1] - e.hand[1] > .3) game::Draw(site, wall_hook, Along(e.tie, out, up));
    }
}
bool Through(const std::vector<rope::V>& line, std::string* what) {
    for (const End& e : all) {
        if (!(e.half[0] > 0)) continue;
        for (size_t i = 0; i + 1 < line.size(); i++) for (int k = 0; k < 8; k++) {
            const double m = k / 8., d[3] = { line[i].x + (line[i + 1].x - line[i].x) * m - e.at[0], line[i].y + (line[i + 1].y - line[i].y) * m - e.at[1], line[i].z + (line[i + 1].z - line[i].z) * m - e.at[2] };
            const double x = std::fabs(d[0] * e.axis[0][0] + d[1] * e.axis[0][1] + d[2] * e.axis[0][2]), z = std::fabs(d[0] * e.axis[1][0] + d[1] * e.axis[1][1] + d[2] * e.axis[1][2]);
            if (x < e.half[0] - .02 && z < e.half[1] - .02 && d[1] > 0 && d[1] < e.high) { *what = e.title; return true; }
        }
    }
    return false;
}
}
