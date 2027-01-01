#include "hung.h"
#include "base/ground.h"
#include "cables.h"
#include "ends.h"
#include "splice.h"
#include "tags.h"
#include "work.h"
#include <algorithm>
#include <cmath>
#include <cstring>

using namespace host;
namespace hung {
constexpr double ARM = 2.4;                                        // m one reaches to the place on the pole
constexpr unsigned RETURNS = 1500;                                 // ticks a pole may take to come back after loading
struct Sort { const char *title, *model, *steel; double tall; int slots; goods::Kind good; double front; };      // front: m from the pole to where one works on it
static const Sort SORTS[KINDS] = {
    { "Data bracket", "util_pole_bracket_piece.mesh", "util_tower_bracket_piece.mesh", .25, 6, goods::BRACKET, .15 },
    { "Service loop", "util_pole_loop_piece.mesh", "util_tower_loop_piece.mesh", .6, 6, goods::LOOP, .35 },
    { "Pole box", "util_pole_box_piece.mesh", nullptr, 1.16, 8, goods::POLE_BOX, .5 },
    { "Street light", "util_street_light_piece.mesh", nullptr, .73, 0, goods::LIGHT, .15 },
};
constexpr double LEG = .135;                                       // on a steel leg the models have their origin this much further in: in its middle
constexpr double DROP = .36;                                       // m the cable's place is under the beam: tools/fittings.py hanger
static std::vector<Thing> all;
static uint32_t next = FIRST;
static unsigned changes = 0, opened = 0;
static int models[KINDS], steel[KINDS], glow = -1, open_box = -1, hanger = -1;
static Thing ghost;                                                // the one in the hands, where it would go
static unsigned ghost_at = 0;

const std::vector<Thing>& All() { return all; }
const Thing* Of(uint32_t id) { for (const Thing& t : all) if (id && t.id == id) return &t; return nullptr; }
bool Boxed(const Thing& t) { return t.kind == LOOP || t.kind == POLE_BOX; }
const char* Title(Kind k) { return SORTS[k].title; }
int Slots(Kind k) { return SORTS[k].slots; }
unsigned Changes() { return changes; }
static double Tall(Kind k) { return SORTS[k].tall; }
void Front(const Thing& t, double out[3]) { const double in[3] = { 0, t.beam ? -DROP : 0, t.beam ? .3 : SORTS[t.kind].front }; Local(t.at, in, out); }
uint32_t Next() { return next; }
void Open(std::vector<Thing> was, uint32_t from) {
    all = std::move(was); next = std::max(FIRST, from); opened = 0; ghost_at = 0; changes++;
    for (Thing& t : all) { next = std::max(next, t.id + 1); t.clamp = 0; t.here = t.firm = t.lit = false; }
    for (int k = 0; k < KINDS; k++) { models[k] = Model(SORTS[k].model); steel[k] = SORTS[k].steel ? Model(SORTS[k].steel) : -1; }
    glow = Model("util_street_light_glow_piece.mesh"); open_box = Model("util_pole_box_open_piece.mesh"); hanger = Model("util_tower_hanger_piece.mesh");
}
rope::V Tie(const Thing& t, int slot) {
    static const double BRACKETS[6][3] = { { 0, .03, .285 }, { 0, -.125, .176 }, { 0, -.125, .076 }, { 0, .055, .25 }, { 0, .055, .31 }, { 0, .085, .28 } };      // over its arm, and in its two hooks
    const double off = t.tower ? LEG : 0, side = slot & 1 ? -1 : 1;
    const double in[3] = { t.kind == BRACKET ? 0 : t.kind == LOOP ? 1.5 * side : .12 * side + .02 * (slot / 2) * -side, t.kind == LOOP ? -.02 - .035 * (slot / 2) : -.53, t.kind == LOOP ? .285 + off : .2 };
    const double* b = BRACKETS[std::clamp(slot, 0, 5)];
    const double on[3] = { b[0], b[1] - (t.beam ? DROP : 0), b[2] + off };
    double p[3];
    Local(t.at, t.kind == BRACKET ? on : in, p);
    return { p[0], p[1], p[2] };
}

// ---- on a pole
static uint32_t Clamp(const Thing& t) {
    const std::string key = Says("hung_%u", t.id);
    PowerClamp c{};
    c.mod = MOD; c.key = key.c_str(); c.pole = t.pole; c.up = t.up; c.tall = Tall(t.kind); c.turn = t.turn;
    return power->Clamp(site, &c);
}
static double Dot(const double a[3], const double b[3]) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
static double SideOf(const PowerPole& p, const double d[3]) {      // which side of the pole looks that way
    const double left[3] = { p.up[1] * p.front[2] - p.up[2] * p.front[1], p.up[2] * p.front[0] - p.up[0] * p.front[2], p.up[0] * p.front[1] - p.up[1] * p.front[0] };
    return std::atan2(Dot(d, left), Dot(d, p.front));
}
// ---- on steel
static const places::Place* Steel(const tags::Thing& g) { const places::Place* p = ends::PlaceOf(g.item); return p && !p->legs.empty() ? p : nullptr; }
static bool OnLeg(const tags::Thing& g, const places::Place& p, int leg, double up, Pose* out, double* length) {
    machine::Part b;
    if (leg < 0 || leg >= (int)p.legs.size() || !machine::Body(g.m, "thing", &b)) return false;
    const places::Leg& l = p.legs[(size_t)leg];
    double a[3], e[3], o[3], q[3], look_out[3], along[3];
    machine::Place(b, l.from, a); machine::Place(b, l.to, e);
    for (int k = 0; k < 3; k++) o[k] = l.from[k] + l.out[k];
    machine::Place(b, o, q);
    const double L = std::hypot(e[0] - a[0], e[1] - a[1], e[2] - a[2]);
    if (L < .5) return false;
    for (int k = 0; k < 3; k++) { along[k] = (e[k] - a[k]) / L; look_out[k] = q[k] - a[k]; }
    if (l.beam ? std::fabs(along[1]) > .3 || look_out[1] < .9 : along[1] < .9) return false;      // it lies, or hangs askew on a crane
    const double d = Dot(look_out, along);
    for (int k = 0; k < 3; k++) look_out[k] -= along[k] * d;
    const double n = std::hypot(look_out[0], look_out[1], look_out[2]);
    if (n < .1) return false;
    double at[3];
    for (int k = 0; k < 3; k++) { look_out[k] /= n; at[k] = a[k] + along[k] * up; }
    *out = l.beam ? Along(at, along, look_out) : Along(at, look_out, along);
    if (length) *length = L;
    return true;
}

static void Place(Thing& t) {                                      // where it is just now
    const bool was = t.here && t.firm;
    t.here = t.firm = false;
    if (t.pole && power) {
        PowerSpot s;
        if (!t.clamp && ticks >= t.tried) { t.tried = ticks + 30; t.clamp = Clamp(t); }
        if (t.clamp && power->Spot(t.clamp, &s)) { t.at = Along(s.at, s.out, s.up); t.here = true; t.firm = s.firm != 0; }
        else t.clamp = 0;
    } else if (t.tower) {
        const tags::Thing* g = tags::Of(t.tower);
        const places::Place* p = g ? Steel(*g) : nullptr;
        if (p && OnLeg(*g, *p, t.leg, t.up, &t.at, nullptr)) { t.here = t.firm = true; t.beam = p->legs[(size_t)t.leg].beam; }
    }
    if (was != (t.here && t.firm)) changes++;
}
static bool Stands(uint32_t pole) { PowerPole p; return power->Pole(pole, &p) != 0; }
void Tick() {
    if (power && power->Opened() != opened) { opened = power->Opened(); for (Thing& t : all) { t.clamp = 0; t.tried = 0; } }
    const bool other = power && ticks % 30 == 0;
    for (Thing& t : all) {
        const bool close = std::hypot(t.at.at[0] - me[0], t.at.at[2] - me[2]) < 60;
        if (!t.here || (close ? ticks % 6 == t.id % 6 : ticks % 60 == t.id % 60)) Place(t);
        if (other && t.kind == LIGHT) { PowerPole p; t.lit = t.here && t.firm && t.pole && power->Pole(t.pole, &p) && p.live; }
    }
    if (power && power->version >= 3 && ticks % 30 == 0) {          // it keeps the list of all lamps that are on, and where they shine
        static std::vector<PowerLamp> on;
        on.clear();
        for (const Thing& t : all) if (t.kind == LIGHT && t.lit) {
            PowerLamp l{};
            l.id = t.id; snprintf(l.kind, sizeof l.kind, "street_light"); l.reach = 22; l.wide = 120;
            const double lamp[3] = { 0, .395, 1.85 };
            Local(t.at, lamp, l.at);
            for (int k = 0; k < 3; k++) l.to[k] = -t.at.y[k];
            on.push_back(l);
        }
        power->Shine(site, MOD, on.data(), (int)on.size());
    }
    // its pole did not come back, or was taken off the map: it lies on the ground there. Without Lines & Power it waits for that mod
    if (power && power->Settled() && ticks > RETURNS && ticks % 60 == 7) for (size_t i = 0; i < all.size(); i++) if (const Thing t = all[i]; !t.here && (t.tower ? !tags::Of(t.tower) : !Stands(t.pole))) {
        all.erase(all.begin() + (ptrdiff_t)i);
        cables::Lost(t.id);
        if (t.at.at[1] != 0) { const double low[3] = { t.at.at[0], High(t.at.at[0], t.at.at[2]) + .05, t.at.at[2] }; goods::Put(SORTS[t.kind].good, low, 0); }
        changes++;
        break;
    }
}
void Draw() {
    if (ghost_at && ticks - ghost_at < 2) game::Draw(site, ghost.beam ? hanger : ghost.tower && steel[ghost.kind] >= 0 ? steel[ghost.kind] : models[ghost.kind], ghost.at);
    for (const Thing& t : all) {
        if (!t.here || std::hypot(t.at.at[0] - me[0], t.at.at[2] - me[2]) > 260) continue;
        game::Draw(site, t.kind == POLE_BOX && splice::Which() == t.id && open_box >= 0 ? open_box : t.beam ? hanger : t.tower && steel[t.kind] >= 0 ? steel[t.kind] : models[t.kind], t.at);
        if (t.kind == LIGHT && t.lit) game::Draw(site, glow, t.at);
    }
}

// ---- by hand
struct Aim { bool found = false; Thing t; std::string no; };
static void LookBeams(Kind kind, Aim* a) {                         // under the crossarm of a tower: where one looks along it. It goes before a leg when one looks rather at it
    const double eye[3] = { me[0], me[1] + .55, me[2] }, ray[3] = { ahead[0] * std::cos(look), std::sin(look), ahead[1] * std::cos(look) };
    double best = a->found ? std::min(.3, host::Off(a->t.at.at)) : .3;
    for (const tags::Thing& g : tags::All()) if (const places::Place* s = Steel(g); s && std::hypot(g.at[0] - me[0], g.at[2] - me[2]) < 12) for (int i = 0; i < (int)s->legs.size(); i++) {
        Pose heel, at;
        double L = 0;
        if (!s->legs[(size_t)i].beam || !OnLeg(g, *s, i, 0, &heel, &L)) continue;
        double way[3], from[3];
        for (int k = 0; k < 3; k++) { way[k] = heel.z[k]; from[k] = heel.at[k] - eye[k]; }
        const double c = Dot(way, ray), up = std::clamp((c * Dot(ray, from) - Dot(way, from)) / std::max(.02, 1 - c * c), .1, L - .5);      // the place on it that is nearest to the ray
        if (!OnLeg(g, *s, i, up, &at, nullptr)) continue;
        const double off = host::Off(at.at);
        if (off >= best || Far(at.at) > 3.2) continue;
        best = off;
        *a = {};
        a->found = true;
        a->t.kind = kind; a->t.tower = g.id; a->t.leg = i; a->t.up = up; a->t.at = at; a->t.beam = true;
        double low[3];
        Front(a->t, low);
        a->no = kind == LOOP ? "A service loop goes on a leg of the tower, not on its crossarm" : low[1] - High(low[0], low[2]) < 2.5 ? "The crossarm has to be up on its tower first" : Far(at.at) > ARM ? me[1] + 1 < at.at[1] ? "It is too high to reach. Go up in a bucket" : "Get closer" : "";
        if (a->no.empty()) for (const Thing& o : all) if (o.tower == g.id && o.beam && std::hypot(o.at.at[0] - at.at[0], o.at.at[1] - at.at[1], o.at.at[2] - at.at[2]) < .75) a->no = "Something is there already. Look a little to the side";
    }
}
static Aim Look(Kind kind) {                                       // where it would go: the pole or leg one stands at, on the side towards one, as high as one looks
    Aim a;
    a.t.kind = kind;
    const double tall = Tall(kind), eye = me[1] + .55;
    double best = 3.2;
    PowerPole p;
    if (power && power->Nearest(me[0], me[2], best, &p) && p.up[1] > .9) {
        const double y = me[1] - p.at[1], on[3] = { p.at[0] + p.up[0] * y, 0, p.at[2] + p.up[2] * y };
        const double d[3] = { me[0] - on[0], 0, me[2] - on[2] }, flat = std::max(.1, std::hypot(d[0], d[2]));
        best = flat;
        a.found = true;
        a.t.pole = p.id; a.t.turn = SideOf(p, d);
        a.t.up = std::clamp((eye + std::tan(std::clamp((double)look, -1.2, 1.2)) * std::max(.2, flat - .15) - p.at[1]) / p.up[1], p.low + tall / 2 + .01, p.high - tall / 2 - .01);
        const double r = .15, u[3] = { d[0] / flat, 0, d[2] / flat };
        double at[3];
        for (int k = 0; k < 3; k++) at[k] = p.at[k] + p.up[k] * a.t.up + u[k] * r;
        a.t.at = Along(at, u, p.up); a.t.at.y[0] = 0; a.t.at.y[1] = 1; a.t.at.y[2] = 0;
        a.no = !p.firm ? "The pole does not stand firm" : !power->Room(p.id, a.t.up, tall, 0) ? "Something is there already. Look a little higher or lower" : Far(at) > ARM ? me[1] + 1 < at[1] ? "It is too high to reach. Go up in a bucket" : "Get closer" : "";
    }
    if (kind != BRACKET && kind != LOOP) return a;                 // no pole box and no street light on steel
    for (const tags::Thing& g : tags::All()) if (const places::Place* s = Steel(g); s && std::hypot(g.at[0] - me[0], g.at[2] - me[2]) < 12) for (int i = 0; i < (int)s->legs.size(); i++) {
        Pose heel, at;
        double L = 0;
        if (s->legs[(size_t)i].beam || !OnLeg(g, *s, i, 0, &heel, &L)) continue;
        const double y = (me[1] - heel.at[1]) / heel.y[1], x = heel.at[0] + heel.y[0] * y, z = heel.at[2] + heel.y[2] * y, flat = std::hypot(me[0] - x, me[2] - z) + std::max({ 0., -y, y - L });      // of two sections, the one one is beside
        if (flat >= best || y < -1 || y > L + 2) continue;
        best = flat;
        const double up = std::clamp((eye + std::tan(std::clamp((double)look, -1.2, 1.2)) * flat - heel.at[1]) / heel.y[1], tall / 2 + .1, L - tall / 2 - .1);
        if (!OnLeg(g, *s, i, up, &at, nullptr)) continue;
        a = {};
        a.found = true;
        a.t.kind = kind; a.t.tower = g.id; a.t.leg = i; a.t.up = up; a.t.at = at;
        a.no = Far(at.at) > ARM ? me[1] + 1 < at.at[1] ? "It is too high to reach. Go up in a bucket" : "Get closer" : "";
        for (const Thing& o : all) if (o.tower == g.id && o.leg == i && std::fabs(o.up - up) < (tall + Tall(o.kind)) / 2 + .05) a.no = "Something is there already. Look a little higher or lower";
    }
    LookBeams(kind, &a);
    return a;
}
bool Held(goods::Kind k, HandHeld* h) {
    int kind = 0;
    while (kind < KINDS && SORTS[kind].good != k) kind++;
    if (kind == KINDS) return false;
    const char* up = work::ClimbWord();
    const char* const HINT[KINDS] = { "Data cable runs through it from pole to pole, and to a house", "Every data cable ends in its splice box, where their lines are joined", "Data cables end in it, and their lines are joined there", "It takes its power from the wires of its pole" };
    const Aim a = Look((Kind)kind);
    if (!a.found) { Card(goods::Title(k), power ? "Take it to a pole that stands" : "It goes on a pole. Those come with the mod Lines & Power", nullptr, up, HINT[kind]); return true; }
    const std::string where = Says("%.1f m over the ground", a.t.at.at[1] - High(a.t.at.at[0], a.t.at.at[2]));
    Card(goods::Title(k), work::Share() > 0 ? Says("Bolting it on, %.0f%%", work::Share() * 100) : a.no.empty() ? where : a.no, a.no.empty() ? "Hold to bolt it on" : nullptr, up, HINT[kind]);
    if (!a.no.empty()) return true;
    ghost = a.t; ghost_at = ticks;
    if (!work::Takes(0xA0000 + a.t.pole + a.t.tower * 7, 1.8, h->work_held != 0)) return true;
    Thing t = a.t;
    t.id = next++;
    if (t.pole) { t.clamp = Clamp(t); if (!t.clamp) { ml->Toast(power->Why()); return true; } }
    t.here = t.firm = true;
    all.push_back(t);
    Place(all.back());
    goods::UseUp(); work::Changed();
    changes++;
    ml->Toast(Says("%s: bolted on, %s", SORTS[kind].title, where.c_str()).c_str());
    return true;
}
bool Remove(uint32_t id) {
    const Thing* t = Of(id);
    if (!t || cables::On(id)) return false;
    if (t->clamp && power) power->Remove(t->clamp);
    const goods::Kind k = SORTS[t->kind].good;
    std::erase_if(all, [&](const Thing& o) { return o.id == id; });
    goods::Give(k); work::Changed();
    changes++;
    return true;
}
bool Empty(bool pressed, bool held) {
    const Thing* t = nullptr;
    double best = .5;
    for (const Thing& o : all) {
        if (!o.here || Far(o.at.at) > ARM + .3) continue;
        double front[3];
        Front(o, front);
        if (const double a = Off(front); a < best) { best = a; t = &o; }
    }
    if (!t) return false;
    if (Boxed(*t)) return splice::Box(t->id, SORTS[t->kind].title, pressed);
    const int n = cables::On(t->id);
    const std::string state = t->kind == LIGHT ? !t->firm ? "Its pole does not stand firm" : t->lit ? "It is on" : "It is dark: there is no power on the wires of this pole" : n == 0 ? "No cable runs through it" : n == 1 ? "One cable runs through it" : Says("%d cables run through it", n);
    const std::string stays = n ? cables::Unhook(t->id, false) : "";
    Card(SORTS[t->kind].title, work::Share() > 0 ? Says("%.0f%%", work::Share() * 100) : state, !n ? "Hold to take it down" : !stays.empty() ? nullptr : n == 1 ? "Hold to take the cable out" : "Hold to take one cable out", work::ClimbWord(),
        !n ? nullptr : !stays.empty() ? stays.c_str() : n == 1 ? "It stays in the others, and hangs from those" : "The one you look at. It stays in the other brackets, and hangs from those");
    if (n) { if (stays.empty() && work::Takes(0x40000000 + t->id, 1.4, held)) { cables::Unhook(t->id, true); work::Changed(); changes++; ml->Toast("The cable is out of this bracket"); } return true; }
    if (!n && work::Takes(0xB0000 + t->id, 1.4, held)) Remove(t->id);
    return true;
}
}
