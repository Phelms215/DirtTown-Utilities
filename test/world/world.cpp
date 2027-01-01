#include "world.h"
#include "../../src/game/hold.h"
#include "../../src/game/water.h"
#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <filesystem>

std::wstring fake_dll, fake_roaming;
int DllMain(HINSTANCE, DWORD, LPVOID);
int GetImGui(MLImGui*);
namespace world {
std::vector<Machine*> machines;
std::vector<Rock> rocks;
std::vector<Pole> poles;
int carried = -1;
double me[3] = { 0, .95, 0 }, yaw = 0, look = 0;
bool work = false, smooth = false, frames = false;
std::map<std::string, bool> keys;
std::string card, state, does, other, hint, toast, home, save_file;
std::vector<std::string> missing; std::vector<std::string> notes;
std::map<std::string, int> drawn;
static std::map<std::pair<int, int>, double> dug;
static std::vector<std::string> models;
static std::vector<HandTool> tools;
static void (*on_draw)(uintptr_t) = nullptr;
static std::vector<void (*)(uintptr_t)> on_tick, on_frame;
static uintptr_t site = 0;
static unsigned opened = 1, clock_ = 0;
struct Clamp { uint32_t id; std::string key; PowerClamp c; };
static std::vector<Clamp> clamps;
static uint32_t next_clamp = 500;
std::map<uint32_t, Tied> tied;
static uint32_t Bring(const char* key, bool source, bool on, const double at[3]) { for (auto& [id, t] : tied) if (t.key == key) { memcpy(t.at, at, sizeof t.at); return id; } const uint32_t id = 900 + (uint32_t)tied.size(); tied[id] = { key, source, on, false, { at[0], at[1], at[2] } }; return id; }

double Ground(double x, double z) { const auto i = dug.find({ (int)std::floor(x / .25), (int)std::floor(z / .25) }); return i == dug.end() ? 0 : i->second; }
void Dig(double x0, double z0, double x1, double z1, double wide, double deep) {
    const double l = std::hypot(x1 - x0, z1 - z0);
    for (double x = std::min(x0, x1) - wide; x <= std::max(x0, x1) + wide; x += .125) for (double z = std::min(z0, z1) - wide; z <= std::max(z0, z1) + wide; z += .125) {
        const double t = l > 0 ? std::clamp(((x - x0) * (x1 - x0) + (z - z0) * (z1 - z0)) / (l * l), 0., 1.) : 0;
        if (std::hypot(x - x0 - (x1 - x0) * t, z - z0 - (z1 - z0) * t) < wide) dug[{ (int)std::floor(x / .25), (int)std::floor(z / .25) }] = -deep;
    }
}
void Fill() { dug.clear(); }
bool water_fits = true; int water_sets = 0, water_reads = 0;
static std::map<std::pair<int, int>, float> water;
float& Water(double x, double z) { return water[{ (int)std::floor(x / .25), (int)std::floor(z / .25) }]; }
void Pour(double x0, double z0, double x1, double z1, double level) { for (double x = x0 + .125; x < x1; x += .25) for (double z = z0 + .125; z < z1; z += .25) if (const double d = level - Ground(x, z); d > 0) Water(x, z) = (float)d; }
void Settle() { for (auto& [at, d] : water) for (int k = 0; k < 2; k++) { const auto o = water.find({ at.first + !k, at.second + k }); if (o == water.end()) continue; const double a = Ground(at.first * .25 + .1, at.second * .25 + .1) + d, b = Ground(o->first.first * .25 + .1, o->first.second * .25 + .1) + o->second; const float m = (float)std::clamp((a - b) / 2.5, -(double)o->second, (double)d); d -= m; o->second += m; } }
double Liters(double x, double z, double within) { double v = 0; for (const auto& [at, d] : water) if (std::hypot(at.first * .25 + .125 - x, at.second * .25 + .125 - z) < within) v += d * 62.5; return v; }
Machine* Add(const char* item, double x, double z, double turn) { auto* m = new Machine; m->item = item; m->at[0] = x; m->at[2] = z; m->yaw = turn; machines.push_back(m); return m; }
void Stand(double x, double z, double feet) { me[0] = x; me[2] = z; me[1] = (feet < -1e8 ? Ground(x, z) : feet) + .95; }
void LookAt(double x, double y, double z) { yaw = std::atan2(x - me[0], z - me[2]); look = std::atan2(y - me[1] - .55, std::hypot(x - me[0], z - me[2])); }
static const HandTool* ToolOf(int rock) {
    if (rock >= 0) for (const HandTool& t : tools) if (std::fabs(t.half.x - rocks[(size_t)rock].half.x) + std::fabs(t.half.y - rocks[(size_t)rock].half.y) + std::fabs(t.half.z - rocks[(size_t)rock].half.z) < 1e-5) return &t;
    return nullptr;
}
std::string Holding() { const HandTool* t = ToolOf(carried); return t ? t->id : ""; }
static int TakeUp(uintptr_t, const char* id) {
    if (carried >= 0) return 0;
    for (const HandTool& t : tools) if (!strcmp(t.id, id)) { rocks.push_back({ { t.half.x, t.half.y, t.half.z }, { me[0], me[1], me[2] }, 0 }); carried = (int)rocks.size() - 1; return 1; }
    return 0;
}
bool Give(const char* tool) { return TakeUp(site, tool) != 0; }
static void Step() {
    clock_++;
    card.clear(); state.clear(); does.clear(); other.clear(); hint.clear();
    if (carried >= 0) { Rock& r = rocks[(size_t)carried]; r.at[0] = me[0] + std::sin(yaw) * .5; r.at[1] = me[1]; r.at[2] = me[2] + std::cos(yaw) * .5; }
    if (const HandTool* t = ToolOf(carried); t && site) {
        static bool worked = false;
        HandGrip g = t->grip;
        HandHeld h{};
        h.site = site; memcpy(h.me, me, sizeof me); h.look = (float)look; h.work_held = work; h.work_pressed = work && !worked; h.grip = &g;
        worked = work;
        t->held(&h);
    }
    for (Machine* m : machines) for (auto& [name, ask] : m->asks) {      // the rams do as they are asked
        const std::string j = name.substr(0, name.size() - 4);
        const double rate = j == "slew" ? 16 : j == "lower" ? 11 : j == "upper" ? 15 : j == "reach" ? .5 : j == "level" ? 60 : .25;
        const double most = j == "lower" ? 85 : j == "upper" ? 165 : j == "reach" ? 1.9 : j == "slew" ? 175 : j == "level" ? 90 : .5338, least = j == "slew" ? -175 : j == "level" ? -95 : 0;
        m->joints[j] = std::clamp(m->joints[j] + std::clamp(ask, -1., 1.) * rate / 60, least, most);
        ask = 0;
    }
    for (const auto fn : on_tick) fn(site);
    drawn.clear();
    if (on_draw && site) on_draw(site);
    if (frames && site) for (const auto fn : on_frame) fn(site);
}
void Run(double seconds) { for (int i = 0; i < seconds * 60; i++) Step(); }
void Hold(double seconds) { work = true; Run(seconds); work = false; Run(.1); }
void Open(uintptr_t s) { site = 0; Run(.1); site = s; opened++; clamps.clear(); toast.clear(); Run(6); }

// ---- the loader
static void Log(const char*, const char* f, ...) { char s[512]; va_list v; va_start(v, f); vsnprintf(s, sizeof s, f, v); va_end(v); notes.push_back(s); }
static const MLApi* Api() {
    static MLApi a{};
    a.version = 5; a.game_id = "fake";
    a.Log = Log;
    a.Subscribe = [](const char*, int event, void* fn) { (event == ML_TICK ? on_tick : on_frame).push_back((void (*)(uintptr_t))fn); return 1; };
    a.KeyHeld = [](const char* mod, const char* name) { return (int)(!strcmp(mod, "dirttown_hand_tools") ? !strcmp(name, "work") ? work : smooth : keys[name]); };
    a.KeyPressed = [](const char*, const char* name) { static std::map<std::string, bool> was; const bool now = keys[name], p = now && !was[name]; was[name] = now; return (int)p; };
    a.KeyName = [](const char*, const char* name, char* out, int n) { snprintf(out, (size_t)n, "%c", name[0]); return 1; };
    a.Toast = [](const char* t) { toast = t; };
    a.FreeMouse = [](const char*, int) {};
    a.ImGui = GetImGui;
    a.PlayerPos = [](uintptr_t, double* xyz) { memcpy(xyz, me, sizeof me); return 1; };
    a.Session = [](int*) { return 0; };
    return &a;
}
static const HandToolsApi* Hands() {
    static HandToolsApi h{};
    h.version = 2;
    h.AddTool = [](const HandTool* t) { tools.push_back(*t); return 1; };
    h.TakeUp = TakeUp;
    h.Card = [](const char* t, const char* s, const char* w, const char* o, const char* n) { card = t; state = s; does = w ? w : ""; other = o ? o : ""; hint = n ? n : ""; };
    h.Rest = [] {};
    return &h;
}
// ---- poles: 10 m over the ground, their front along z
static void Tell(const Pole& p, PowerPole* o) { *o = {}; o->id = p.id; memcpy(o->at, p.at, sizeof p.at); o->up[1] = 1; o->front[2] = 1; o->firm = p.firm; o->ready = p.firm; o->live = p.live; o->low = .1; o->high = 10; }
static const Pole* PoleOf(uint32_t id) { for (const Pole& p : poles) if (p.there && p.id == id) return &p; return nullptr; }
static const PowerApi* Power() {
    static PowerApi p{};
    p.version = 1;
    p.Opened = [] { return site ? opened : 0u; };
    p.Settled = [] { return 1; };
    p.Why = [] { return "why"; };
    p.Pole = [](uint32_t id, PowerPole* o) { const Pole* q = PoleOf(id); if (q) Tell(*q, o); return (int)(q != nullptr); };
    p.Nearest = [](double x, double z, double within, PowerPole* o) { const Pole* b = nullptr; for (const Pole& q : poles) if (const double d = std::hypot(q.at[0] - x, q.at[2] - z); q.there && d < within) { within = d; b = &q; } if (b) Tell(*b, o); return (int)(b != nullptr); };
    p.Room = [](uint32_t pole, double up, double tall, uint32_t besides) { for (const Clamp& c : clamps) if (c.id != besides && c.c.pole == pole && std::fabs(c.c.up - up) < (c.c.tall + tall) / 2) return 0; return 1; };
    p.Clamp = [](uintptr_t, const PowerClamp* c) {
        if (!PoleOf(c->pole)) return 0u;
        for (Clamp& o : clamps) if (o.key == c->key) { o.c = *c; return o.id; }
        clamps.push_back({ next_clamp++, c->key, *c });
        return clamps.back().id;
    };
    p.Spot = [](uint32_t id, PowerSpot* o) {
        for (const Clamp& c : clamps) if (c.id == id) if (const Pole* q = PoleOf(c.c.pole)) {
            *o = {};
            o->pole = q->id; o->firm = q->firm; o->up[1] = 1;
            // front is z, and up x front is its left: x
            o->out[0] = std::sin(c.c.turn); o->out[2] = std::cos(c.c.turn);
            o->at[0] = q->at[0] + o->out[0] * .135; o->at[1] = q->at[1] + c.c.up; o->at[2] = q->at[2] + o->out[2] * .135;
            return 1;
        }
        return 0;
    };
    p.Source = [](uintptr_t, const PowerSource* s) { return Bring(s->key, true, s->on != 0, s->at); };
    p.Building = [](uintptr_t, const PowerBuilding* s) { return Bring(s->key, false, !s->off, s->at); };
    p.Id = [](const char*, const char* key) { for (const auto& [id, t] : tied) if (t.key == key) return id; return 0u; };
    p.Switch = [](uint32_t id, int on) { if (!tied.count(id)) return 0; tied[id].on = on != 0; return 1; };
    p.State = [](uint32_t id, PowerState* o) { if (!tied.count(id)) return 0; *o = {}; const Tied& t = tied[id]; o->on = t.on; o->live = t.fed; o->has = t.on && (t.source || t.fed); return 1; };
    p.Remove = [](uint32_t id) { if (tied.erase(id)) return 1; return (int)std::erase_if(clamps, [&](const Clamp& c) { return c.id == id; }); };
    return &p;
}
std::vector<PlanPiece> plan; std::map<std::string, PlanKind> kinds; std::map<std::string, std::string> under; int warned = 0; static unsigned planned = 1;
uint32_t Plan(const char* type, double x, double z, uint32_t a, uint32_t b) { PlanPiece p{}; snprintf(p.type, sizeof p.type, "%s", type); p.id = (uint32_t)plan.size() + 1; p.at[0] = x; p.at[1] = a ? 0 : Ground(x, z); p.at[2] = z; p.ends[0] = a; p.ends[1] = b; plan.push_back(p); planned++; return p.id; }
static PlannerApi PlannerTable() {
    PlannerApi p{}; p.version = 4;
    p.Section = [](const PlanSection*) { return 1; };
    p.Tell = [](const PlanKind* k) { static std::vector<std::string> keep; keep.reserve(99); keep.push_back(k->type); PlanKind q = *k; q.type = keep.back().c_str(); kinds[k->type] = q; return 1; };
    p.Kinds = [](PlanKind* out, int most) { int n = 0; for (const auto& [t, k] : kinds) if (n++ < most) out[n - 1] = k; return n; };
    p.Map = [] { return "map"; };
    p.Pieces = [](const char* type, PlanPiece* out, int most) { int n = 0; for (const PlanPiece& q : plan) if (!strncmp(q.type, type, strlen(type))) if (n++ < most && out) out[n - 1] = q; return n; };
    p.Piece = [](uint32_t id, PlanPiece* out) { if (!id || id > plan.size()) return 0; *out = plan[id - 1]; return 1; };
    p.SetState = [](uint32_t id, int s) { if (!id || id > plan.size()) return 0; plan[id - 1].state = s; planned++; return 1; };
    p.Built = [](const char* type, double x, double z, double within) { uint32_t best = 0; for (const PlanPiece& q : plan) if (!strcmp(q.type, type) && q.state == PLAN_PLANNED) if (const double d = std::hypot(q.at[0] - x, q.at[2] - z); d <= within) { within = d; best = q.id; } if (best) { plan[best - 1].state = PLAN_BUILT; planned++; } return (int)best; };
    p.Changes = [] { return planned; }; p.Ground = [](double x, double z) { return Ground(x, z); }; p.Warn = [](uint32_t, const char*) { warned++; };
    p.IsOpen = [] { return 0; }; p.Building = [] { return 0; }; p.Form = [](const PlanForm*) { return 1; }; p.Tab = [](const char*, const char*, int) { return 1; };
    p.Under = [](const char* t, const char* paths) { if (!kinds.count(t)) return 0; under[t] = paths; return 1; };
    return p;
}
void Boot() { fake_dll = std::filesystem::absolute("build/dirttown_utilities").wstring() + L"\\dirttown_utilities.dll"; DllMain(nullptr, DLL_PROCESS_ATTACH, nullptr); }
}
using namespace world;
const MLApi* MLBind() { return Api(); }
EconomyApi world::economy{};
std::vector<double> world::worths;
std::map<std::string, double> world::prices;
const EconomyApi* EconomyBind() {
    economy.version = 4;                                           // it has no Worth: a call would crash
    economy.IsOpen = [] { return 0; };
    economy.Price = [](const char* item) { return prices.try_emplace(item, -1.).first->second; };
    return &economy;
}
const HandToolsApi* HandToolsBind() { return Hands(); }
const PowerApi* PowerBind() { return Power(); }
const PlannerApi* PlannerBind() { static const PlannerApi p = PlannerTable(); return &p; }

// ---- the game
namespace game {
bool Known(const MLApi*, const char* item) { for (const std::string& m : world::missing) if (std::string(item).rfind(m, 0) == 0) return false; return true; }
bool Init(const MLApi*, const char*, void (*d)(uintptr_t)) { on_draw = d; return true; }
bool SiteFiles(uintptr_t s, std::string* f, std::string* save, std::string* title) { *f = "map" + std::to_string(s); *save = save_file; *title = "Map"; return s != 0; }
bool Look(uintptr_t, float* h, float* y, float* p) { *h = 0; *y = (float)(-world::yaw - 3.14159265358979); *p = (float)world::look; return true; }
int LoadModel(uintptr_t, const char* path) {
    if (!std::filesystem::exists(path)) return -1;
    const std::string n = std::filesystem::path(path).filename().string();
    for (size_t i = 0; i < models.size(); i++) if (models[i] == n) return (int)i;
    models.push_back(n);
    return (int)models.size() - 1;
}
void Draw(uintptr_t, int m, const Pose& p) {
    if (m < 0) { notes.push_back("DRAWN: a model that is not there"); return; }
    drawn[models[(size_t)m]]++;
    for (int k = 0; k < 3; k++) if (!std::isfinite(p.x[k] + p.y[k] + p.z[k] + p.at[k])) notes.push_back("DRAWN: not a number, " + models[(size_t)m]);
}
constexpr int WX = -400, WZ = -400; constexpr uint32_t WW = 8000, WH = 1600; static int trial = 0;
void ForgetWater() {}
bool WaterFits(uintptr_t) { return water_fits; }
bool WaterCells(uintptr_t, drain::Grid* g) { *g = { WW, WH, .25, WX, WZ }; return water_fits; }
static std::pair<int, int> CellOf(uint32_t c) { return { (int)(c % WW) + WX, (int)(c / WW) + WZ }; }
bool Deep(uintptr_t, uint32_t c, float* d) { water_reads++; const auto i = world::water.find(CellOf(c)); *d = i == world::water.end() ? 0 : i->second; return true; }
bool SetDeep(uintptr_t, uint32_t c, float d) { if (!(d >= 0)) { notes.push_back("DRAWN: water set below nothing"); return false; } water_sets++; world::water[CellOf(c)] = d; return true; }
Proof ProveWater(uintptr_t, uint32_t) { return trial > 5 ? PROVEN : (trial++, TRYING); }
float Ground(uintptr_t, double x, double z) { return (float)world::Ground(x, z); }
bool AddPiece(uintptr_t, const Half& h, float, const double at[3], float y) { rocks.push_back({ h, { at[0], world::Ground(at[0], at[2]) + h.y, at[2] }, y }); return true; }
bool IsPiece(uintptr_t, size_t i, const Half& h) { const Half& r = rocks[i].half; return std::fabs(r.x - h.x) + std::fabs(r.y - h.y) + std::fabs(r.z - h.z) < 1e-5; }
void Pieces(uintptr_t, std::vector<size_t>* out) { out->clear(); for (size_t i = 0; i < rocks.size(); i++) out->push_back(i); }
size_t Rocks(uintptr_t) { return rocks.size(); }
bool RockAt(uintptr_t, size_t i, Pose* p) { if (i >= rocks.size()) return false; *p = {}; p->x[0] = p->y[1] = p->z[2] = 1; for (int k = 0; k < 3; k++) p->at[k] = rocks[i].at[k]; p->at[3] = p->at[2]; return true; }
bool RockGo(uintptr_t, size_t, const float*) { return true; }
bool RemoveRock(uintptr_t, size_t i) { if (i >= rocks.size()) return false; if ((int)i == world::carried) world::carried = -1; else if ((int)i < world::carried) world::carried--; rocks.erase(rocks.begin() + (ptrdiff_t)i); return true; }
int Carried(uintptr_t) { return world::carried; }
size_t Machines(uintptr_t) { return machines.size(); }
uintptr_t Machine(uintptr_t, size_t i) { return (uintptr_t)machines[i]; }
bool Where(uintptr_t m, double at[3]) { const auto* o = (const world::Machine*)m; memcpy(at, o->at, 24); return true; }
bool Yaw(uintptr_t, size_t i, float* y) { *y = (float)machines[i]->yaw; return true; }
bool Footprint(uintptr_t, size_t, float out[4]) { out[0] = out[2] = -1; out[1] = out[3] = 1; return true; }
bool SendBack(uintptr_t, size_t i) { machines.erase(machines.begin() + (ptrdiff_t)i); return true; }
bool SetPlayer(uintptr_t, const double f[3], float y) { world::me[0] = f[0]; world::me[1] = f[1] + .95; world::me[2] = f[2]; world::yaw = y; if (world::carried >= 0) world::carried = -1; return true; }
}
namespace machine {
bool Init(const MLApi*, const char*) { return true; }
size_t Count(uintptr_t) { return machines.size(); }
uintptr_t Get(uintptr_t, size_t i) { return (uintptr_t)machines[i]; }
bool Is(uintptr_t m, const char* item) { return ((const world::Machine*)m)->item == item; }
uintptr_t Find(uintptr_t, const char* item, int nth) { for (const world::Machine* m : machines) if (m->item == item && !nth--) return (uintptr_t)m; return 0; }
uintptr_t Driven(uintptr_t) { return 0; }
bool Joint(uintptr_t m, const char* n, double* d) { auto* o = (world::Machine*)m; if (o->item != "util_service_van") return false; *d = o->joints[n]; return true; }
bool Body(uintptr_t m, const char* name, Part* p) {                // of the van only the bucket moves, straight up and out to its side
    const auto* o = (const world::Machine*)m;
    const double c = std::cos(o->yaw), s = std::sin(o->yaw);
    memcpy(p->at, o->at, sizeof p->at);
    p->left[0] = (float)c; p->left[1] = 0; p->left[2] = (float)-s;
    p->up[0] = 0; p->up[1] = 1; p->up[2] = 0;
    p->forward[0] = (float)s; p->forward[1] = 0; p->forward[2] = (float)c;
    if (o->lies) { for (int k = 0; k < 3; k++) { const float u = p->up[k]; p->up[k] = -p->forward[k]; p->forward[k] = u; } }
    if (!strcmp(name, "basket")) { auto* w = (world::Machine*)m; p->at[1] += 4 * std::sin(w->joints["upper"] / 57.3); }
    return true;
}
void Place(const Part& p, const double q[3], double out[3]) { for (int k = 0; k < 3; k++) out[k] = p.at[k] + p.left[k] * q[0] + p.up[k] * q[1] + p.forward[k] * q[2]; }
bool Lever(uintptr_t, const char*, double*) { return false; }
bool Occupied(uintptr_t) { return false; }
bool Pressed(uintptr_t, const char*) { return false; }
double Speed(uintptr_t) { return 0; }
bool Ram(uintptr_t m, const char* n, float ask, float) { ((world::Machine*)m)->asks[n] = ask; return true; }
}
namespace escape { static bool pressed; void Hold(bool, bool) { pressed = false; } bool Pressed() { const bool p = pressed; pressed = false; return p; } void Press() { pressed = true; } int Number() { return -1; } }
