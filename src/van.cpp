#include "van.h"
#include "base/ground.h"
#include "goods.h"
#include "ends.h"
#include "host.h"
#include "line/room.h"
#include "tags.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <map>

using namespace host;
namespace van {
static const char* const ITEM = "util_service_van";
static const char* const FIGURES = "service_van";
constexpr double CHEST = .95, UP = 3.3, DOWN = 3;                  // m the player's place is over the feet; one climbs up over the van's step, and down
// a leg stowed: how far to the side its foot is, how high, and where along the van. It leans out as it goes down. As tools/van.py has it, unless figures.toml says
static double LEG_X = .86, LEG_Y = .50, LEG_LEAN = .35, LEG_Z[2] = { -.22, -2.85 };
static const char* const LEGS[4] = { "leg_fl", "leg_fr", "leg_rl", "leg_rr" };
static std::vector<Van> all;
static uint32_t aboard = 0, near_ = 0, over = 0;
static unsigned moved = 0;

static Van* Of(uint32_t id) { for (Van& v : all) if (id && v.id == id) return &v; return nullptr; }
bool Aboard() { return Of(aboard) != nullptr; }
bool Near() { return Of(near_) != nullptr; }
bool Close(const double at[3], double within) { return std::any_of(all.begin(), all.end(), [&](const Van& v) { return std::hypot(v.at[0] - at[0], v.at[2] - at[2]) < within; }); }
void Open() {
    all.clear(); aboard = near_ = over = 0; moved = 0;
    tags::Watch(ITEM);
    if (const Point& p = host::At(FIGURES, "leg_foot"); p.there) { LEG_X = p.at[0]; LEG_Y = p.at[1]; LEG_Z[0] = p.at[2]; }
}
static boom::Guard Guards() {                                      // [service_van.guard]
    boom::Guard g;
    const std::string what = std::string(FIGURES) + ".guard";
    g.lead_max = Number(what.c_str(), "lead_max", g.lead_max); g.lead_min_beside = Number(what.c_str(), "lead_min_beside", g.lead_min_beside); g.low_max = Number(what.c_str(), "low_max", g.low_max);
    const auto list = [&](const char* name, double* to, size_t n) { const std::vector<double> v = Numbers(what.c_str(), name); if (v.size() == n) std::copy(v.begin(), v.end(), to); };
    list("beside", g.beside, 2); list("arms", g.arms, 2); list("rise_min", g.rise_min, 3);
    return g;
}
static void Find() {
    std::vector<Van> now;
    for (const tags::Thing& t : tags::All()) if (t.item == ITEM) {
        Van v;
        if (const Van* was = Of(t.id)) v = *was; else v.boom.guard = Guards();
        v.m = t.m; v.id = t.id;
        now.push_back(v);
    }
    all = std::move(now);
}

// ---- its bucket
struct Floor { double at[3] = {}, half[2] = {}; machine::Part body; };
static bool FloorOf(const Van& v, Floor* f) {
    if (!World(v.m, host::At(FIGURES, "bucket_floor"), f->at, &f->body)) return false;
    const Point& in = host::At(FIGURES, "bucket_inside");
    f->half[0] = in.there ? in.at[0] / 2 : .38; f->half[1] = in.there ? in.at[2] / 2 : .36;
    return true;
}
static double Dot(const double d[3], const float a[3]) { return d[0] * a[0] + d[1] * a[1] + d[2] * a[2]; }
static bool Inside(const Floor& f) {
    const double d[3] = { me[0] - f.at[0], me[1] - f.at[1], me[2] - f.at[2] };
    return std::fabs(Dot(d, f.body.left)) < f.half[0] + .12 && std::fabs(Dot(d, f.body.forward)) < f.half[1] + .12 && Dot(d, f.body.up) > .3 && Dot(d, f.body.up) < 2.2;
}
static bool OnVan(const Van& v, double x, double z) {
    machine::Part c;
    if (!machine::Body(v.m, "chassis", &c)) return false;
    const double d[3] = { x - c.at[0], 0, z - c.at[2] };
    return std::fabs(Dot(d, c.left)) < 1.7 && Dot(d, c.forward) > -5.2 && Dot(d, c.forward) < 4.1;
}
static bool Out(const Van& v, const Floor& f) {
    double best = 1e9, to[3] = {};
    bool high = false;
    for (const double r : { .95, 1.5, 2.4, 3.2 }) for (int i = 0; i < 12; i++) {
        const double a = i * base::PI / 6, x = f.at[0] + std::sin(a) * r, z = f.at[2] + std::cos(a) * r, g = game::Ground(site, x, z);
        if (!std::isfinite(g) || OnVan(v, x, z)) continue;
        if (f.at[1] - g > DOWN) { high = true; continue; }
        const double d = r - .5 * (std::sin(a) * ahead[0] + std::cos(a) * ahead[1]);      // to the side one looks at, if that is free
        if (d < best) { best = d; to[0] = x; to[1] = g; to[2] = z; }
    }
    if (best > 1e8) { ml->Toast(high ? "It is too high to climb out. Let the bucket down first" : "There is no room to climb out here. Turn the bucket out beside the van"); return false; }
    to[1] += .08;
    return goods::Go(to);
}
void Climb() {
    if (ticks < moved + 20) return;
    Floor f;
    if (const Van* v = Of(aboard)) { if (FloorOf(*v, &f) && Out(*v, f)) moved = ticks; return; }
    const Van* v = Of(near_);
    if (!v && over) ml->Toast("The bucket hangs too high to climb in. Let it down from the cab");
    if (!v || !FloorOf(*v, &f)) return;
    const double feet[3] = { f.at[0], f.at[1] + .06, f.at[2] };
    if (goods::Go(feet)) moved = ticks;
}
bool InBucket() {
    if (Aboard()) return true;
    if (!foot) return false;
    for (size_t i = 0; i < machine::Count(site); i++) {
        const uintptr_t m = machine::Get(site, i);
        double at[3];
        if (!m || !game::Where(m, at) || std::hypot(at[0] - me[0], at[2] - me[2]) > 45) continue;
        for (const char* k : { "lp_bucket_truck", "lp_bucket_crane", "lp_cherry_picker" }) if (machine::Is(m, k)) {      // off the ground there, one stands in its bucket or on the truck itself
            if (me[1] - CHEST - High(me[0], me[2]) > .6) return true;
        }
    }
    return false;
}
static void Riders() {
    aboard = near_ = over = 0;
    if (!foot) return;
    double best = 2.7;
    for (const Van& v : all) {
        Floor f;
        if (!FloorOf(v, &f)) continue;
        if (Inside(f)) { aboard = v.id; near_ = over = 0; return; }
        const double d = std::hypot(f.at[0] - me[0], f.at[2] - me[2]), up = f.at[1] - (me[1] - CHEST);
        if (d < best && up < UP && up > -1) { best = d; near_ = v.id; }
        if (d < 2 && up >= UP && up < 6) over = v.id;
    }
}

// ---- its joints
static double J(const Van& v, const char* name) { double d; return machine::Joint(v.m, name, &d) ? d : 0; }
static double Room(const Van& v) {                                 // the air round the head of whoever stands in its bucket: houses, and what stands beside
    double least = 9;
    if (aboard != v.id) return least;
    const double feet[3] = { me[0], me[1] - CHEST, me[2] };
    for (const tags::Thing& o : tags::All()) {
        if (o.m == v.m || std::hypot(o.at[0] - me[0], o.at[2] - me[2]) > 24) continue;
        machine::Part b;
        const places::Place* p = ends::PlaceOf(o.item);
        if (!p || !p->building || !machine::Body(o.m, "thing", &b)) continue;
        room::Box box;
        const double mid[3] = { 0, p->high / 2, 0 };
        machine::Place(b, mid, box.at);
        box.half[0] = p->half[0]; box.half[1] = p->high / 2; box.half[2] = p->half[1];
        for (int k = 0; k < 3; k++) { box.left[k] = b.left[k]; box.up[k] = b.up[k]; box.front[k] = b.forward[k]; }
        least = std::min(least, room::Left(feet, box));
    }
    return least;
}
static void Read(Van& v) {
    boom::Read& r = v.read;
    machine::Part c, k;
    game::Where(v.m, v.at);
    r.slew = J(v, "slew"); r.lower = J(v, "lower"); r.upper = J(v, "upper"); r.reach = J(v, "reach");
    r.nod = machine::Body(v.m, "basket", &k) ? std::atan2(-k.forward[1], k.up[1]) * 180 / base::PI : 0;
    r.speed = machine::Speed(v.m); r.room = Room(v);
    if (!machine::Body(v.m, "chassis", &c)) return;
    r.off = std::acos(std::clamp((double)c.up[1], -1., 1.)) * 180 / base::PI;
    const double down = std::sqrt(1 - LEG_LEAN * LEG_LEAN), middle = (LEG_Z[0] + LEG_Z[1]) / 2;
    for (int i = 0; i < 4; i++) {
        const double side = i & 1 ? -1 : 1, z = LEG_Z[i >> 1], q[3] = { side * LEG_X, .5, z };
        double w[3];
        machine::Place(c, q, w);
        r.corner[i] = w[1]; r.leg[i] = J(v, LEGS[i]);
        const double pad[3] = { side * (LEG_X + LEG_LEAN * r.leg[i]), LEG_Y - down * r.leg[i], z };
        machine::Place(c, pad, w);
        const double g = game::Ground(site, w[0], w[2]);
        r.gap[i] = std::isfinite(g) ? w[1] - g : 9;
        r.high[i] = (side * LEG_X * c.left[1] + (z - middle) * c.forward[1]) / 1.6;
    }
}
static bool Lever(const char* name) { return !window && ml->KeyHeld(MOD, name) != 0; }
static boom::Wish Levers(const Van& v) {                           // whoever sits in it, or stands in its bucket
    boom::Wish w;
    if (machine::Occupied(v.m)) {
        const auto lever = [&](const char* name) { double d; return machine::Lever(v.m, name, &d) ? d : 0; };
        w.legs = lever("legs"); w.slew = lever("slew"); w.lower = lever("lower"); w.upper = lever("upper"); w.reach = lever("reach");
        w.fine = machine::Pressed(v.m, "fine"); w.stow = machine::Pressed(v.m, "stow");
    } else if (foot && v.id == aboard && !window) {
        const auto axis = [](const char* more, const char* less) { return (double)(Lever(more) - Lever(less)); };
        w.slew = axis("boom left", "boom right"); w.lower = axis("boom up", "boom down"); w.upper = axis("upper boom up", "upper boom down"); w.reach = axis("boom longer", "boom shorter");
        w.fine = slow_pressed; w.stow = stow_pressed;
    }
    return w;
}
static void Moves(const Van& v) {
    const boom::Ask& a = v.ask;
    const auto ram = [&](const char* name, double d) { machine::Ram(v.m, name, (float)d); };
    static const char* const RAMS[4] = { "leg_fl_ram", "leg_fr_ram", "leg_rl_ram", "leg_rr_ram" };
    for (int i = 0; i < 4; i++) ram(RAMS[i], a.legs[i]);
    ram("slew_ram", a.slew); ram("lower_ram", a.lower); ram("upper_ram", a.upper); ram("reach_ram", a.reach); ram("level_ram", a.level);
}
// The game sets whoever gets out down under a van that stands high on its legs, and there they are stuck. They get out at the door
static void GetsOut(Van& v) {
    const bool in = machine::Driven(site) == v.m, out = foot && (v.sat || v.fresh);
    if (foot || in) v.fresh = false;
    v.sat = in || (v.sat && !foot);
    machine::Part c;
    if (!out || !machine::Body(v.m, "chassis", &c)) return;
    const double d[3] = { me[0] - c.at[0], me[1] - c.at[1], me[2] - c.at[2] };
    if (std::fabs(Dot(d, c.left)) > 1.5 || Dot(d, c.forward) > 3.6 || Dot(d, c.forward) < -4.6 || Dot(d, c.up) > 1.6) return;
    for (const double side : { 1.9, -1.9 }) {
        const double door[3] = { side, 0, .9 };
        double p[3];
        machine::Place(c, door, p);
        const double y = game::Ground(site, p[0], p[2]);
        if (!std::isfinite(y) || std::fabs(y - (me[1] - CHEST)) > 1.2) continue;
        const double feet[3] = { p[0], y + .05, p[2] };
        goods::Go(feet);
        return;
    }
}

// What lies in a bucket sleeps there, and the game would leave it hanging in the air when the bucket goes away under it. So it is woken with
// the bucket's own speed: then it comes along
struct Rests { size_t rock; double at[3]; };
static std::map<uint32_t, std::pair<Floor, std::vector<Rests>>> lying;
static void Along() {
    const bool look_again = ticks % 20 == 0;
    std::map<uint32_t, std::pair<Floor, std::vector<Rests>>> now;
    for (const Van& v : all) {
        Floor f;
        if (std::hypot(v.at[0] - me[0], v.at[2] - me[2]) > 100 || !FloorOf(v, &f)) continue;
        const auto in = [&](const double p[3]) {
            const double d[3] = { p[0] - f.at[0], p[1] - f.at[1], p[2] - f.at[2] }, up = Dot(d, f.body.up);
            return std::fabs(Dot(d, f.body.left)) < f.half[0] + .1 && std::fabs(Dot(d, f.body.forward)) < f.half[1] + .1 && up > -.1 && up < 1.6;
        };
        std::vector<Rests> rests;
        if (const auto was = lying.find(v.id); was != lying.end()) {
            const Floor& o = was->second.first;
            const double d[3] = { f.at[0] - o.at[0], f.at[1] - o.at[1], f.at[2] - o.at[2] };
            if (!look_again && std::hypot(d[0], d[1], d[2]) < .008) { now[v.id] = std::move(was->second); continue; }
            for (const Rests& r : was->second.second) {
                Pose p;
                if (!game::RockAt(site, r.rock, &p)) continue;
                if (std::hypot(d[0], d[1], d[2]) >= .004 && std::hypot(p.at[0] - r.at[0], p.at[1] - r.at[1], p.at[2] - r.at[2]) <= .0005) {
                    const float s[3] = { (float)std::clamp(d[0] * 30, -1.5, 1.5), (float)std::clamp(d[1] * 30, -1.5, 1.5) + .02f, (float)std::clamp(d[2] * 30, -1.5, 1.5) };
                    game::RockGo(site, r.rock, s);
                }
                if (!look_again && in(p.at)) rests.push_back({ r.rock, { p.at[0], p.at[1], p.at[2] } });
            }
        }
        if (look_again) for (int k = 0; k < goods::KINDS; k++) for (const goods::Lying& l : goods::All((goods::Kind)k)) if (in(l.at)) rests.push_back({ l.rock, { l.at[0], l.at[1], l.at[2] } });
        now[v.id] = { f, std::move(rests) };
    }
    lying = std::move(now);
}

void Tick() {
    if (ticks % 15 == 0) Find();
    Along();
    Riders();
    for (Van& v : all) {
        Read(v);
        v.ask = v.boom.Step(v.read, Levers(v), 1 / 60.);
        if (!v.ask.says.empty()) SayNear(v.at, v.ask.says);
        Moves(v);
        GetsOut(v);
    }
}
bool Tells() {
    if (const Van* v = Of(aboard)) {
        const auto two = [](const char* a, const char* b, const char* does) { return Key(a) + " " + Key(b) + does; };
        const std::string keys = two("boom left", "boom right", " turn, ") + two("boom up", "boom down", " boom, ") + two("upper boom up", "upper boom down", " upper boom, ") + two("boom longer", "boom shorter", " length, ") + Key("stow everything") + " stows";
        Card("Bucket", v->boom.Bears() ? v->boom.Slow() ? "Its levers work slow and careful now" : "You work its levers from here" : "The van has to stand on its legs before the boom moves", nullptr, "Climb out", keys.c_str());
        return true;
    }
    if (near_) { Card("Bucket", "It is low enough", nullptr, "Climb in"); return true; }
    if (over) { Card("Bucket", "It hangs too high to climb in", nullptr, nullptr, "Let it down from the cab"); return true; }
    return false;
}
}
