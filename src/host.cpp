#include "host.h"
#include "base/file.h"
#include "base/ground.h"
#include "company.h"
#include "splice.h"
#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstring>
#include <set>
#include <windows.h>

namespace host {
const char* const MOD = "dirttown_utilities";
const MLApi* ml = nullptr;
const HandToolsApi* hands = nullptr;
const PlannerApi* planner = nullptr;
const PowerApi* power = nullptr;
std::string folder;
uintptr_t site = 0;
unsigned ticks = 0;
double me[3] = {}, ahead[2] = { 0, 1 };
float look = 0, yaw = 0;
bool foot = false, work_pressed = false, work_held = false, smooth_pressed = false, smooth_held = false;
int carried = -1;

// ---- the figures
static base::Figures figures;
static void ReadFigures() {
    std::string text, why;
    const std::string file = folder + "utilities_models/figures.toml";
    if (!base::ReadFile(file, &text) || !base::ReadFigures(text, &figures, &why)) ml->Log(MOD, "utilities_models/figures.toml could not be read. Unpack the mod again. %s", why.c_str());
}
const Point& At(const char* what, const char* name) { return figures.At(what, name); }
const std::vector<Point>& Row(const char* what, const char* name) { static const std::vector<Point> none; const auto i = figures.rows.find(std::string(what) + "." + name); return i == figures.rows.end() ? none : i->second; }
double Number(const char* what, const char* name, double otherwise) { return figures.Number(what, name, otherwise); }
std::vector<double> Numbers(const char* what, const char* name) { const auto i = figures.lists.find(std::string(what) + "." + name); return i == figures.lists.end() ? std::vector<double>{} : i->second; }
bool World(uintptr_t m, const Point& p, double out[3], machine::Part* part) {
    machine::Part b;
    if (p.body.empty() || !machine::Body(m, p.body.c_str(), &b)) return false;
    machine::Place(b, p.at, out);
    if (part) *part = b;
    return true;
}

bool Join() {
    hands = HandToolsBind();
    planner = PlannerBind();
    power = PowerBind();
    ReadFigures();
    return hands != nullptr;
}
bool window = false, slow_pressed = false, stow_pressed = false;
void Look() {
    static bool worked = false, turned = false;
    ml->PlayerPos(site, me);
    float heading, turn;
    foot = game::Look(site, &heading, &turn, &look);
    if (foot) { yaw = (float)std::remainder(-turn - base::PI, 2 * base::PI); ahead[0] = std::sin(yaw); ahead[1] = std::cos(yaw); }
    carried = foot ? game::Carried(site) : -1;
    work_held = ml->KeyHeld("dirttown_hand_tools", "work") != 0;
    smooth_held = ml->KeyHeld("dirttown_hand_tools", "smooth") != 0;
    work_pressed = work_held && !worked;
    smooth_pressed = smooth_held && !turned;
    worked = work_held; turned = smooth_held;
    slow_pressed = ml->KeyPressed(MOD, "slow and careful") != 0;      // asked always, or one pressed long ago counts when one climbs into a bucket
    stow_pressed = ml->KeyPressed(MOD, "stow everything") != 0;
    window = (planner && planner->IsOpen()) || company::WindowOpen() || splice::IsOpen();
    if (window || !foot) slow_pressed = stow_pressed = false;
    if (window || !foot) work_pressed = work_held = smooth_pressed = smooth_held = false;
}

std::string Says(const char* format, ...) {
    char s[256];
    va_list a;
    va_start(a, format);
    vsnprintf(s, sizeof s, format, a);
    va_end(a);
    return s;
}
std::string Key(const char* name) { char s[24] = ""; ml->KeyName(MOD, name, s, sizeof s); return s; }
void Card(const char* title, const std::string& state, const char* work, const char* smooth, const char* hint) { hands->Card(title, state.c_str(), work, smooth, hint); }
void SayNear(const double at[3], const std::string& what, double within) { if (std::hypot(at[0] - me[0], at[2] - me[2]) < within) ml->Toast(what.c_str()); }

int Model(const char* file) {
    static std::set<std::string> said;
    const int m = game::LoadModel(site, (folder + "utilities_models/" + file).c_str());
    if (m < 0 && said.insert(file).second) ml->Log(MOD, "the model %s did not load", file);
    return m;
}
double High(double x, double z) { const double g = game::Ground(site, x, z); return std::isfinite(g) ? g : 0; }
double Far(const double p[3]) { return std::hypot(p[0] - me[0], p[1] - me[1] - .35, p[2] - me[2]); }
double Off(const double p[3]) {
    const double d[3] = { p[0] - me[0], p[1] - me[1] - .55, p[2] - me[2] }, l = std::max(.05, std::hypot(d[0], d[1], d[2])), c = std::cos(look);
    return std::acos(std::clamp((d[0] * ahead[0] * c + d[1] * std::sin(look) + d[2] * ahead[1] * c) / l, -1., 1.));
}
Pose Upright(double x, double y, double z, double turn) {
    const float s = (float)std::sin(turn), c = (float)std::cos(turn);
    Pose p{};
    p.x[0] = c; p.x[2] = -s; p.y[1] = 1; p.z[0] = s; p.z[2] = c;
    p.at[0] = x; p.at[1] = y; p.at[2] = p.at[3] = z;
    return p;
}
Pose Along(const double at[3], const double out[3], const double up[3]) {
    Pose p{};
    p.x[0] = (float)(up[1] * out[2] - up[2] * out[1]); p.x[1] = (float)(up[2] * out[0] - up[0] * out[2]); p.x[2] = (float)(up[0] * out[1] - up[1] * out[0]);
    for (int k = 0; k < 3; k++) { p.y[k] = (float)up[k]; p.z[k] = (float)out[k]; p.at[k] = at[k]; }
    p.at[3] = at[2];
    return p;
}
void Local(const Pose& p, const double in[3], double out[3]) { for (int k = 0; k < 3; k++) out[k] = p.at[k] + p.x[k] * in[0] + p.y[k] * in[1] + p.z[k] * in[2]; }
void DrawBar(int model, const double a[3], const double b[3], double wide) {
    const double dx = b[0] - a[0], dy = b[1] - a[1], dz = b[2] - a[2], flat = std::hypot(dx, dz), l = std::hypot(flat, dy);
    if (l < .001 || model < 0) return;
    const double fx = flat > 1e-6 ? dx / flat : 0, fz = flat > 1e-6 ? dz / flat : 1;
    Pose p{};
    p.x[0] = (float)(fz * wide); p.x[2] = (float)(-fx * wide);
    p.z[0] = (float)dx; p.z[1] = (float)dy; p.z[2] = (float)dz;
    p.y[0] = (float)(-dy * fx / l * wide); p.y[1] = (float)(flat / l * wide); p.y[2] = (float)(-dy * fz / l * wide);
    for (int i = 0; i < 3; i++) p.at[i] = (a[i] + b[i]) / 2;
    p.at[3] = p.at[2];
    game::Draw(site, model, p);
}
}
