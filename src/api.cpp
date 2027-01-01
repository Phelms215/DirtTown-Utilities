#include "api.h"
#include "base/ground.h"
#include "cables.h"
#include "ends.h"
#include "host.h"
#include "lines.h"
#include "../sdk/utilities.h"
#include <cmath>
#include <cstring>
#include <map>

using namespace host;
namespace api {
using Told = void (*)(uintptr_t site, const UtilNews* news);
static bool offered = false;
static unsigned opened = 0, brought = 0;
static std::string why;
static std::map<std::string, Told> told;
static std::map<std::pair<uint32_t, int>, bool> had;               // by building and kind

void Offer(bool on) { offered = on; }
void Open() { static unsigned n = 0; opened = ++n; had.clear(); }
static void Copy(char* to, size_t n, const std::string& s) {
    size_t k = std::min(n - 1, s.size());
    while (k < s.size() && k && ((unsigned char)s[k] & 0xC0) == 0x80) k--;      // not in the middle of a letter
    memcpy(to, s.data(), k);
    to[k] = 0;
}
static int No(const std::string& s) { why = s; return 0; }
static int Yes(int v = 1) { why.clear(); return v; }
static bool Takes(const ends::End& e, int kind) { return kind == UTIL_DATA ? e.sort == splices::BUILDING : kind > 0 && kind < UTIL_KINDS && !e.what && e.stub[kind - 1].there && !e.stub[kind - 1].gives; }      // a catch basin is no building
static bool Any(const ends::End& e) { for (int k = 0; k < UTIL_KINDS; k++) if (Takes(e, k)) return true; return false; }
static bool Has(const ends::End& e, int kind, std::string* what) {
    if (kind == UTIL_DATA) { if (what) *what = cables::Net().Why(e.id); return cables::Net().Has(e.id); }
    return lines::Works(e.id, (pipes::Kind)(kind - 1), what).has;
}

static unsigned Opened() { return site ? opened : 0; }
static unsigned Changes() { return cables::Changes() + lines::Changes() + brought; }
static const char* Why() { return why.c_str(); }
static uint32_t Bring(uintptr_t s, const UtilBuilding* b, bool shown) {
    if (!site || s != site) return (uint32_t)No("This map is not open yet. Try again in the next tick");
    if (!b || !b->mod || !*b->mod || !b->key || !*b->key) return (uint32_t)No("A building needs the name of its mod and a key");
    double sum = b->yaw;
    for (const double* p : { b->at, b->size, b->data, b->cable, b->pipe[0], b->pipe[1], b->pipe[2] }) for (int k = 0; k < 3; k++) sum += p[k];
    if (!std::isfinite(sum)) return (uint32_t)No("One of its numbers is none");
    ends::Guest g;
    g.mod = b->mod; g.key = b->key; g.shown = shown;
    ends::End& e = g.end;
    e.title = b->title && *b->title ? b->title : b->key;
    const double c = std::cos(b->yaw), n = std::sin(b->yaw);
    const auto there = [](const double p[3]) { return p[0] != 0 || p[1] != 0 || p[2] != 0; };
    const auto put = [&](const double p[3], double to[3]) { to[0] = b->at[0] + p[0] * c + p[2] * n; to[1] = b->at[1] + p[1]; to[2] = b->at[2] - p[0] * n + p[2] * c; };
    memcpy(e.at, b->at, sizeof e.at);
    e.axis[0][0] = c; e.axis[0][2] = -n; e.axis[1][0] = n; e.axis[1][2] = c;
    e.half[0] = b->size[0] / 2; e.half[1] = b->size[2] / 2; e.high = b->size[1];
    if (there(b->data)) {
        e.sort = splices::BUILDING;
        put(b->data, e.hand); put(there(b->cable) ? b->cable : b->data, e.tie);
        const double x = b->data[0] / std::max(.1, e.half[0]), z = b->data[2] / std::max(.1, e.half[1]);      // the wall it hangs on
        const int w = std::fabs(x) >= std::fabs(z) ? 0 : 1;
        const double side = (w ? z : x) < 0 ? -1 : 1;
        for (int k = 0; k < 3; k++) e.out[k] = e.axis[w][k] * side;
    }
    for (int k = 0; k < pipes::KINDS; k++) if (there(b->pipe[k])) { e.stub[k].there = true; put(b->pipe[k], e.stub[k].at); }
    if (!Any(e)) return (uint32_t)No("It takes nothing: give it a place for data or for a pipe");
    brought++;
    why.clear();
    return ends::Bring(g);
}
static uint32_t Building(uintptr_t s, const UtilBuilding* b) { return Bring(s, b, false); }
static uint32_t Building1(uintptr_t s, const UtilBuilding* b) { return Bring(s, b, true); }
static int Show(uint32_t id, int on) { return ends::Show(id, on != 0) ? Yes() : No("There is no such building of another mod"); }
static uint32_t Id(const char* mod, const char* key) {
    if (mod && key) for (const ends::Guest& g : ends::Guests()) if (g.mod == mod && g.key == key) { why.clear(); return g.end.id; }
    return (uint32_t)No("There is no such building");
}
static int Remove(uint32_t id) {
    if (!ends::Away(id)) return No("There is no such building of another mod");
    cables::Lost(id);
    brought++;
    return Yes();
}
static int Buildings(UtilPlace* out, int most) {
    int n = 0;
    if (site) for (const ends::End& e : ends::All()) if (Any(e)) {
        if (out && n < most) {
            UtilPlace p{};
            p.id = e.id;
            Copy(p.title, sizeof p.title, e.title);
            memcpy(p.at, e.at, sizeof p.at);
            for (int k = 0; k < UTIL_KINDS; k++) p.takes[k] = Takes(e, k);
            out[n] = p;
        }
        n++;
    }
    return n;
}
static int State(uint32_t id, int kind, UtilState* out) {
    const ends::End* e = site ? ends::Of(id) : nullptr;
    if (!e || !Takes(*e, kind)) return No("There is no such building, or it does not take that");
    if (out) {
        std::string what;
        UtilState s{};
        s.has = Has(*e, kind, &what);
        s.connected = kind == UTIL_DATA ? cables::On(id) != 0 : what.rfind("No pipe", 0) != 0;
        Copy(s.title, sizeof s.title, e->title); Copy(s.why, sizeof s.why, what);
        *out = s;
    }
    return Yes();
}
static int Tell(const char* mod, void (*fn)(uintptr_t, const UtilNews*)) {
    if (!mod || !*mod) return No("Say which mod it is for");
    if (fn) told[mod] = fn; else told.erase(mod);
    return Yes();
}
static void Safely(const char* who, Told fn, const UtilNews* n) {  // a mod that fails is named in the log
#ifdef _MSC_VER
    __try { fn(site, n); } __except (EXCEPTION_EXECUTE_HANDLER) { ml->Log(MOD, "the mod %s failed when it was told something", who); }
#else                                                              // test/world
    (void)who; fn(site, n);
#endif
}
void Tick() {
    if (ticks < 300 || ticks % 15 != 3) return;                    // by then everything is as it was saved
    struct News { UtilNews n; std::string key; };
    std::vector<News> news;
    std::map<std::pair<uint32_t, int>, bool> now;
    for (const ends::End& e : ends::All()) for (int k = 0; k < UTIL_KINDS; k++) if (Takes(e, k)) {
        const bool has = Has(e, k, nullptr), was = had.count({ e.id, k }) && had[{ e.id, k }];
        now[{ e.id, k }] = has;
        if (has == was) continue;
        News n{ { has ? UTIL_ON : UTIL_OFF, k, e.id, "" }, "" };
        for (const ends::Guest& g : ends::Guests()) if (g.end.id == e.id) n.key = g.key;
        news.push_back(n);
    }
    had = std::move(now);
    const auto all = told;
    for (const News& n : news) { UtilNews out = n.n; out.key = n.key.c_str(); for (const auto& [mod, fn] : all) Safely(mod.c_str(), fn, &out); }
}
static const UtilitiesApi TABLE = { UTILITIES_API, Opened, Changes, Why, Building, Id, Remove, Buildings, State, Tell, Show };
static const UtilitiesApi TABLE1 = { 1, Opened, Changes, Why, Building1, Id, Remove, Buildings, State, Tell, Show };      // for mods built with version 1, whose buildings always had their box and stubs drawn
}
extern "C" __declspec(dllexport) const UtilitiesApi* UtilitiesGet(int version) { return version >= 1 && version <= UTILITIES_API && api::offered ? version == 1 ? &api::TABLE1 : &api::TABLE : nullptr; }
