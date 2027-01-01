#include "lines.h"
#include "offmap.h"
#include "drains.h"
#include "ends.h"
#include "plan.h"
#include "work.h"
#include <algorithm>
#include <cmath>
#include <map>

using namespace host;
using namespace pipes;
namespace lines {
constexpr double ARM = 3.4, BY = .9;                             // m one reaches down into a trench; a joint that near to the free end is meant
constexpr double RISER = .35;                                      // m a stub stands out of the ground, so that one finds it
constexpr double KEEPS = 12;                                       // m the stub of a building of another mod may move without coming off its pipe
constexpr double HALF[KINDS] = { .15, .195, .1125 };              // m, half of a coupling's length
static pipes::Book book;
static unsigned changes = 0;
static int pipe[KINDS], coupling[KINDS], elbow[KINDS], tee[KINDS], bar[KINDS];
static int body[KINDS] = { -1, -1, -1 }, cap[KINDS] = { -1, -1, -1 }, meter[KINDS] = { -1, -1, -1 }, stem = -1;
static const char* const VALVE[KINDS] = { "Water shutoff valve", "", "Gas shutoff valve" }, * const METER[KINDS] = { "Water meter", "", "Gas meter" };
static std::map<uint32_t, pipes::Book::State> state;               // by a building's stub
static struct { unsigned at = 0; Kind kind = WATER; double a[3] = {}, b[3] = {}; } ghost;      // the pipe in the hands, where it would go
static struct { unsigned at = 0; Valve v; } ghost_valve;
static struct { unsigned at = 0; uint32_t on = 0; Kind kind = WATER; } ghost_meter;

const pipes::Book& Book() { return book; }
unsigned Changes() { return changes; }
void Open(pipes::Book was) {
    book = std::move(was); book.Tidy(); state.clear(); ghost.at = ghost_valve.at = ghost_meter.at = 0; changes++;
    for (int k = 0; k < KINDS; k++) {
        const std::string s = std::string("util_") + SORTS[k].id;
        pipe[k] = Model((s + "_pipe_piece.mesh").c_str()); coupling[k] = Model((s + "_coupling_piece.mesh").c_str()); elbow[k] = Model((s + "_elbow_piece.mesh").c_str());
        tee[k] = Model((s + "_tee_piece.mesh").c_str()); bar[k] = Model((s + "_bar.mesh").c_str());
    }
    body[WATER] = Model("util_water_valve_body.mesh"); cap[WATER] = Model("util_water_valve_cap.mesh"); meter[WATER] = Model("util_water_meter_piece.mesh");
    body[GAS] = Model("util_gas_valve_body.mesh"); cap[GAS] = Model("util_gas_valve_cap.mesh"); meter[GAS] = Model("util_gas_meter_piece.mesh");
    stem = Model("util_valve_stem.mesh");
}
static Joint* OfThing(uint32_t on, Kind k) { for (Joint& j : book.joints) if (on && j.on == on && j.kind == k) return &j; return nullptr; }
static bool Under(const V& p, Kind k) { return High(p.x, p.z) > p.y + SORTS[k].wide / 2 + .08; }
static bool Buried(const Joint& j) { return Under(j.at, j.kind); }
static void Work() {                                               // which stubs have it now
    std::map<uint32_t, pipes::Book::State> now;
    book.off = offmap::Off();
    for (const Joint& j : book.joints) if (j.on && !j.gives) now[j.id] = book.Works(j.id, High);
    bool same = now.size() == state.size();
    for (const auto& [id, s] : now) if (const auto was = state.find(id); was == state.end() || was->second.has != s.has) same = false;
    state = std::move(now);
    if (!same) changes++;
}
pipes::Book::State Works(uint32_t on, Kind k, std::string* why) {
    const Joint* j = OfThing(on, k);
    if (!j) { if (why) *why = "It takes none"; return {}; }
    const auto i = state.find(j->id);
    const pipes::Book::State s = i == state.end() ? pipes::Book::State{} : i->second;
    if (why) *why = book.Why(j->id, s);
    return s;
}
void Switched() { Work(); changes++; }
// A building of another mod that is known from the save, and that its mod has not brought today. It may be off for one session only
static bool Awaited(uint32_t id) { const auto& g = ends::Guests(); return id >= ends::GUESTS && std::any_of(g.begin(), g.end(), [&](const ends::Guest& o) { return o.end.id == id && !o.here; }); }
void Tick() {
    if (ticks % 30 == 11 && ticks > 90) {
        for (const ends::End& e : ends::All()) for (int k = 0; k < KINDS; k++) {
            const bool guest = e.id >= ends::GUESTS;
            const auto &s = e.stub[k], &o = e.out_[k];
            if (s.there) book.Stub((Kind)k, e.id, { s.at[0], s.at[1], s.at[2] }, s.gives, 0, o.there, guest ? KEEPS : 0);
            else if (guest && OfThing(e.id, (Kind)k)) { book.Off(e.id, (Kind)k); changes++; }      // its mod has brought it again without this one
            if (o.there) book.Stub((Kind)k, e.id, { o.at[0], o.at[1], o.at[2] }, false, 1, true);
        }
        if (ticks > 900) {                                         // by now everything that was saved has come back
            std::vector<uint32_t> gone;
            for (const Joint& j : book.joints) if (j.on && !ends::Of(j.on) && !Awaited(j.on)) gone.push_back(j.on);
            for (const uint32_t on : gone) {
                for (const Meter& m : book.meters) if (const Joint* j = m.on == on ? OfThing(on, m.kind) : nullptr) { const double low[3] = { j->at.x, std::max(High(j->at.x, j->at.z), j->at.y) + .05, j->at.z }; goods::Put(m.kind == GAS ? goods::GAS_METER : goods::WATER_METER, low, 0); }      // its building is gone: it lies there
                book.Gone(on);
            }
        }
    }
    if (ticks % 60 == 23) Work();
}

// ---- drawn
static void Long(int model, const double a[3], const double b[3], double long_, double wide) {      // a model that lies along z, that long, pulled or cut to fit between the two
    const double d[3] = { b[0] - a[0], b[1] - a[1], b[2] - a[2] }, flat = std::hypot(d[0], d[2]), l = std::hypot(flat, d[1]);
    if (l < .01) return;
    const double fx = flat > 1e-6 ? d[0] / flat : 0, fz = flat > 1e-6 ? d[2] / flat : 1;
    Pose p{};
    p.x[0] = (float)(fz * wide); p.x[2] = (float)(-fx * wide);
    p.z[0] = (float)(d[0] / long_); p.z[1] = (float)(d[1] / long_); p.z[2] = (float)(d[2] / long_);
    p.y[0] = (float)(-d[1] * fx / l * wide); p.y[1] = (float)(flat / l * wide); p.y[2] = (float)(-d[1] * fz / l * wide);
    for (int i = 0; i < 3; i++) p.at[i] = (a[i] + b[i]) / 2;
    p.at[3] = p.at[2];
    game::Draw(site, model, p);
}
static void Fit(const Joint& j) {                                  // what sits on a joint. The models: along z, an elbow from +z to +x, a tee with its branch to +x
    const std::vector<const Pipe*> on = book.At(j.id);
    const Fitting f = book.What(j.id);
    if (on.empty() || f == CAP) return;
    double d[3][3] = {};
    for (size_t i = 0; i < on.size() && i < 3; i++) {
        const V o = book.Other(*on[i], j.id);
        const double l = std::max(1e-6, rope::Far(o, j.at));
        d[i][0] = (o.x - j.at.x) / l; d[i][1] = (o.y - j.at.y) / l; d[i][2] = (o.z - j.at.z) / l;
    }
    const auto dot = [](const double a[3], const double b[3]) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; };
    const auto stub = [&](const double a[3]) {                     // a coupling over that pipe, right at the joint
        const double half = HALF[j.kind], m = f == COUPLING ? half : 2 * half, p[3] = { j.at.x - (f == COUPLING ? a[0] * m : 0), j.at.y - (f == COUPLING ? a[1] * m : 0), j.at.z - (f == COUPLING ? a[2] * m : 0) }, q[3] = { j.at.x + a[0] * m, j.at.y + a[1] * m, j.at.z + a[2] * m };
        Long(coupling[j.kind], p, q, 2 * half, 1);
    };
    const auto put = [&](int model, const double along[3], const double side[3]) {      // its z along that, its x to that side
        double x[3], z[3], y[3];
        const double s = dot(along, side);
        for (int k = 0; k < 3; k++) { z[k] = along[k]; x[k] = side[k] - along[k] * s; }
        const double l = std::hypot(x[0], x[1], x[2]);
        if (l < .1) return false;
        for (double& v : x) v /= l;
        y[0] = z[1] * x[2] - z[2] * x[1]; y[1] = z[2] * x[0] - z[0] * x[2]; y[2] = z[0] * x[1] - z[1] * x[0];
        Pose p{};
        for (int k = 0; k < 3; k++) { p.x[k] = (float)x[k]; p.y[k] = (float)y[k]; p.z[k] = (float)z[k]; }
        p.at[0] = j.at.x; p.at[1] = j.at.y; p.at[2] = p.at[3] = j.at.z;
        game::Draw(site, model, p);
        return true;
    };
    if (f == COUPLING) { stub(d[0]); return; }
    if (f == ELBOW) {
        if (std::fabs(dot(d[0], d[1])) < .17 && put(elbow[j.kind], d[0], d[1])) return;      // as good as square: the elbow fits
        stub(d[0]); stub(d[1]);                                    // else it is bent out of two halves
        return;
    }
    for (int a = 0; a < 3; a++) {                                  // two of the three go straight on
        const int b = (a + 1) % 3, c = (a + 2) % 3;
        if (dot(d[a], d[b]) < -.95 && std::fabs(dot(d[a], d[c])) < .26 && put(tee[j.kind], d[a], d[c])) return;
    }
    for (const auto& v : d) stub(v);
}
// ---- valves and meters
static bool Way(const Valve& v, double d[3]) {                     // along its pipe
    const Pipe* p = book.Find(v.pipe);
    const Joint *a = p ? book.Of(p->end[0]) : nullptr, *b = p ? book.Of(p->end[1]) : nullptr;
    if (!a || !b) return false;
    const double l = std::max(1e-6, rope::Far(a->at, b->at));
    d[0] = (b->at.x - a->at.x) / l; d[1] = (b->at.y - a->at.y) / l; d[2] = (b->at.z - a->at.z) / l;
    return true;
}
static double Top(const Valve& v, const V& at, Kind k) { return Under(at, k) ? High(at.x, at.z) : v.top; }      // level with the ground once the trench is filled
static void DrawValve(const Valve& v, Kind k) {
    double d[3];
    if (!Way(v, d)) return;
    const V at = book.Place(v);
    const double top = Top(v, at, k), flat = std::max(1e-6, std::hypot(d[0], d[2])), mid[3] = { at.x, at.y, at.z }, up[3] = { -d[1] * d[0] / flat, flat, -d[1] * d[2] / flat };
    game::Draw(site, cap[k], Upright(at.x, top + .015, at.z, std::atan2(d[0], d[2]) + (v.shut ? 1.5707963 : 0)));
    if (Under(at, k)) return;
    game::Draw(site, body[k], Along(mid, d, up));
    const double low[3] = { at.x, at.y + .12, at.z }, high[3] = { at.x, top - .17, at.z };
    if (high[1] > low[1]) DrawBar(stem, low, high, .08);
}
static bool Metered(uint32_t on, Kind k, Pose* p) {                // it stands over the stub, its face away from the building
    const Joint* j = OfThing(on, k);
    const ends::End* e = ends::Of(on);
    if (!j || !e) return false;
    const double d[2] = { j->at.x - e->at[0], j->at.z - e->at[2] };
    double s[2], out[2] = { d[0], d[1] };
    for (int i = 0; i < 2; i++) s[i] = d[0] * e->axis[i][0] + d[1] * e->axis[i][2];
    const int w = std::fabs(s[0]) - e->half[0] >= std::fabs(s[1]) - e->half[1] ? 0 : 1;
    if (std::hypot(e->axis[w][0], e->axis[w][2]) > .5) for (int i = 0; i < 2; i++) out[i] = e->axis[w][i * 2] * (s[w] < 0 ? -1 : 1);
    double way[2] = { out[0], out[1] };
    if (const auto on_it = book.At(j->id); !on_it.empty()) { const V o = book.Other(*on_it[0], j->id); way[0] = o.x - j->at.x; way[1] = o.z - j->at.z; }
    *p = Upright(j->at.x, Buried(*j) ? High(j->at.x, j->at.z) : Beside(j->at, way[0], way[1], High), j->at.z, std::atan2(out[0], out[1]));
    return true;
}
static Kind KindOf(const Valve& v) { const Pipe* p = book.Find(v.pipe); return p ? p->kind : WATER; }
std::vector<Fitted> In() {
    std::vector<Fitted> out;
    for (const Valve& v : book.valves) out.push_back({ KindOf(v) == GAS ? "util.gas_valve" : "util.water_valve", book.Place(v) });
    for (const Meter& m : book.meters) if (const Joint* j = OfThing(m.on, m.kind)) out.push_back({ m.kind == GAS ? "util.gas_meter" : "util.water_meter", j->at });
    return out;
}
void Draw() {
    const auto seen = [](const V& p) { return std::hypot(p.x - me[0], p.z - me[2]) < 160; };
    for (const Pipe& p : book.pipes) {
        const Joint *a = book.Of(p.end[0]), *b = book.Of(p.end[1]);
        if (!a || !b || !seen(a->at) || (Buried(*a) && Buried(*b) && book.Covered(p, High))) continue;
        const double from[3] = { a->at.x, a->at.y, a->at.z }, to[3] = { b->at.x, b->at.y, b->at.z };
        Long(pipe[p.kind], from, to, PIECE, 1);
    }
    for (const Joint& j : book.joints) {
        if (!seen(j.at)) continue;
        if (j.on) {                                                // the stub, and a riser of its color that stands out of the ground over it
            const ends::End* e = ends::Of(j.on);
            const bool metered = book.MeterOn(j.on, j.kind) != nullptr;
            Pose m;
            double top = std::max(High(j.at.x, j.at.z), j.at.y) + RISER;
            if (metered && Metered(j.on, j.kind, &m)) { top = m.at[1]; game::Draw(site, meter[j.kind], m); }
            const double a[3] = { j.at.x, j.at.y, j.at.z }, b[3] = { j.at.x, top, j.at.z };
            if (!e || metered || (e->drawn && e->what != places::BASIN)) DrawBar(bar[j.kind], a, b, SORTS[j.kind].wide * (metered ? .3 : .8));
        }
        if (!Buried(j)) Fit(j);
    }
    for (const Valve& v : book.valves) if (seen(book.Place(v))) DrawValve(v, KindOf(v));
    if (Pose m; ghost_meter.at && ticks - ghost_meter.at < 2 && Metered(ghost_meter.on, ghost_meter.kind, &m)) game::Draw(site, meter[ghost_meter.kind], m);
    if (ghost_valve.at && ticks - ghost_valve.at < 2) DrawValve(ghost_valve.v, KindOf(ghost_valve.v));
    if (ghost.at && ticks - ghost.at < 2) Long(pipe[ghost.kind], ghost.a, ghost.b, PIECE, 1);
}

// ---- by hand
static bool Reaches(const Joint& j) { const double p[3] = { j.at.x, j.at.y, j.at.z }; return Far(p) < ARM; }
static double Aside(const V& v) { const double p[3] = { v.x, v.y, v.z }; return Off(p); }
struct Plan { const Joint *from = nullptr, *other = nullptr; V to{}; std::string no; };
static Plan From(const Joint& f, Kind k) {                         // a piece from that end to where one looks, three meters on, or to another end near there
    Plan p;
    p.from = &f;
    const double eye[3] = { me[0], me[1] + .55, me[2] }, down = std::tan(std::clamp((double)look, -1.5, -.05));
    const double off = std::clamp((f.at.y - eye[1]) / down, .3, 12.);
    double way[2] = { eye[0] + ahead[0] * off - f.at.x, eye[2] + ahead[1] * off - f.at.z }, l = std::hypot(way[0], way[1]);
    if (l < .3) { way[0] = ahead[0]; way[1] = ahead[1]; l = 1; }
    way[0] /= l; way[1] /= l;
    for (const Pipe* q : book.At(f.id)) {                          // nearly straight on is straight on, and nearly square is square
        const V o = book.Other(*q, f.id);
        const double m = std::max(1e-6, rope::Flat(o, f.at)), s[2] = { (f.at.x - o.x) / m, (f.at.z - o.z) / m }, side[2] = { -s[1], s[0] };
        const double c = way[0] * s[0] + way[1] * s[1], w = way[0] * side[0] + way[1] * side[1];
        if (c > .97) { way[0] = s[0]; way[1] = s[1]; }
        else if (std::fabs(c) < .2) { const double t = w > 0 ? 1 : -1; way[0] = side[0] * t; way[1] = side[1] * t; }
    }
    double piece = PIECE, nearest = 9;
    for (const Joint& j : book.joints) {
        if (j.kind != k || j.id == f.id || Buried(j) || book.At(j.id).size() >= (j.on ? 1u : 3u)) continue;
        const double a = (j.at.x - f.at.x) * way[0] + (j.at.z - f.at.z) * way[1], aside = std::hypot(j.at.x - f.at.x - way[0] * a, j.at.z - f.at.z - way[1] * a), d = rope::Far(j.at, f.at);
        if (a <= 0 || aside >= BY) continue;
        if (d >= STUMP && d <= FITS && aside < nearest) { nearest = aside; p.other = &j; }
        else if (d > FITS && a < PIECE + STUMP + .1) piece = PIECE - .5;      // it is so near behind a whole piece that nothing would fit between: so this one is cut
    }
    if (p.other) p.to = p.other->at;
    else {
        p.to = { f.at.x + way[0] * piece, 0, f.at.z + way[1] * piece };
        p.to.y = High(p.to.x, p.to.z) + SORTS[k].wide / 2 + .02;
        if (const double drop = p.to.y - f.at.y, flat = std::sqrt(std::max(.1, piece * piece - drop * drop)); std::fabs(drop) < 2) { p.to.x = f.at.x + way[0] * flat; p.to.z = f.at.z + way[1] * flat; }
    }
    p.no = book.No(k, f.id, p.to, High);
    if (p.no.empty() && p.other && !book.No(k, p.other->id, f.at, High).empty()) p.no = "It does not go on well from there: try another way";
    return p;
}
static bool HeldValve(goods::Kind g, HandHeld* h) {
    const Kind k = g == goods::GAS_VALVE ? GAS : WATER;
    const char* up = work::ClimbWord();
    uint32_t pipe_ = 0;
    double best = .6, along = 0, l = 0;
    bool deep = false;
    const Joint *a = nullptr, *b = nullptr;
    for (const Pipe& p : book.pipes) if (p.kind == k) {
        const Joint *u = book.Of(p.end[0]), *v = book.Of(p.end[1]);
        if (!u || !v) continue;
        const double m = rope::Far(u->at, v->at);
        for (double t = 0; t <= m; t += .1) {
            const V q{ u->at.x + (v->at.x - u->at.x) * t / m, u->at.y + (v->at.y - u->at.y) * t / m, u->at.z + (v->at.z - u->at.z) * t / m };
            const double w[3] = { q.x, q.y, q.z };
            if (Far(w) >= ARM) continue;
            if (Under(q, k)) { deep = true; continue; }
            if (const double o = Aside(q); o < best) { best = o; pipe_ = p.id; along = t; l = m; a = u; b = v; }
        }
    }
    const char* const HINT = "It goes into the pipe. Its lid comes level with the ground, and there you open and shut it";
    if (!pipe_) { Card(goods::Title(g), deep ? "The pipe is under the ground here. Dig it free first" : Says("Take it to a %s pipe that lies open in its trench", SORTS[k].id), nullptr, up, HINT); return true; }
    const double x = a->at.x + (b->at.x - a->at.x) * along / l, z = a->at.z + (b->at.z - a->at.z) * along / l;
    if (double w[2]; plan::Wanted(k == GAS ? "util.gas_valve" : "util.water_valve", x, z, 1, w)) {      // it goes where the plan has it
        const double flat = std::max(1e-6, rope::Flat(a->at, b->at)), t = ((w[0] - a->at.x) * (b->at.x - a->at.x) + (w[1] - a->at.z) * (b->at.z - a->at.z)) / flat / flat * l;
        if (t >= 0 && t <= l) along = t;
    }
    Valve v{ 0, pipe_, along, 0, false };
    std::string no = book.NoValve(pipe_, &v.along);
    const V at = book.Place(v);
    if (no.empty() && Under(at, k)) no = "The pipe is under the ground here. Dig it free first";
    v.top = Beside(at, b->at.x - a->at.x, b->at.z - a->at.z, High);
    if (no.empty()) { ghost_valve.at = ticks; ghost_valve.v = v; }
    Card(goods::Title(g), work::Share() > 0 ? Says("Putting it in, %.0f%%", work::Share() * 100) : no.empty() ? "It goes into the pipe here" : no, no.empty() ? "Hold to put it in" : nullptr, up, HINT);
    if (!no.empty() || !work::Takes(0x50000000 + pipe_, 1.6, h->work_held != 0) || !book.SetValve(pipe_, v.along, v.top)) return true;
    goods::UseUp(); work::Changed();
    changes++; Work();
    return true;
}
static bool HeldMeter(goods::Kind g, HandHeld* h) {
    const Kind k = g == goods::GAS_METER ? GAS : WATER;
    const char* up = work::ClimbWord();
    const Joint* at = nullptr;
    double best = .6;
    for (const Joint& j : book.joints) if (j.on && j.kind == k && !j.gives) {
        const ends::End* e = ends::Of(j.on);
        const V top{ j.at.x, std::max(High(j.at.x, j.at.z), j.at.y) + RISER, j.at.z };
        const double p[3] = { top.x, top.y, top.z };
        if (e && !e->what && Far(p) < ARM && Aside(top) < best) { best = Aside(top); at = &j; }
    }
    const char* const HINT = "It shows whether it runs. A building works without one as well";
    if (!at) { Card(goods::Title(g), Says("Take it to where the %s pipe comes to a building", SORTS[k].id), nullptr, up, HINT); return true; }
    const bool has = book.MeterOn(at->on, k) != nullptr;
    const uint32_t on = at->on;
    if (!has) { ghost_meter.at = ticks; ghost_meter.on = on; ghost_meter.kind = k; }
    Card(goods::Title(g), work::Share() > 0 ? Says("Putting it on, %.0f%%", work::Share() * 100) : has ? "There is one already" : ends::Of(on)->title, has ? nullptr : "Hold to put it on", up, HINT);
    if (has || !work::Takes(0x60000000 + at->id, 1.6, h->work_held != 0) || !book.SetMeter(on, k)) return true;
    goods::UseUp(); work::Changed();
    changes++;
    return true;
}
bool Held(goods::Kind g, HandHeld* h) {
    if (g == goods::WATER_VALVE || g == goods::GAS_VALVE) return HeldValve(g, h);
    if (g == goods::WATER_METER || g == goods::GAS_METER) return HeldMeter(g, h);
    const Kind k = g == goods::WATER ? WATER : g == goods::SEWER ? SEWER : GAS;
    if (g != goods::WATER && g != goods::SEWER && g != goods::GAS) return false;
    const char* up = work::ClimbWord();
    // the free end it goes on from: the nearest one that is not under the ground. But one from which it closes a gap goes before that
    const Joint* deep = nullptr;
    Plan p;
    double best = 1e9;
    for (const Joint& j : book.joints) {
        if (j.kind != k || !Reaches(j)) continue;
        const size_t n = book.At(j.id).size();
        if (j.on ? n > 0 : n > 2) continue;
        if (Buried(j)) { deep = &j; continue; }
        Plan q = From(j, k);
        const double at[3] = { j.at.x, j.at.y, j.at.z }, d = Far(at) + (double)n * .4 - (q.other && q.no.empty() ? 5 : 0);      // rather an end than a joint in the middle
        if (d < best) { best = d; p = std::move(q); }
    }
    const Joint* from = p.from;
    if (!from) {
        Card(goods::Title(g), deep ? Says("The stub is %.1f m under the ground here. Dig it free first", High(deep->at.x, deep->at.z) - deep->at.y) : "Take it to a stub, or to the end of a pipe of the same sort", nullptr, up, "Stubs stand out of the ground at buildings and mains, in the color of the pipe");
        return true;
    }
    const V to = p.to;
    ghost.at = p.no.empty() ? ticks : 0; ghost.kind = k;
    const double a[3] = { from->at.x, from->at.y, from->at.z }, b[3] = { to.x, to.y, to.z };
    std::copy(a, a + 3, ghost.a); std::copy(b, b + 3, ghost.b);
    Card(goods::Title(g), work::Share() > 0 ? Says("Pushing it into the coupling, %.0f%%", work::Share() * 100) : !p.no.empty() ? p.no : p.other ? Says("Cut to %.1f m, it closes the gap", rope::Far(from->at, to)) : "It goes on from this end", p.no.empty() ? "Hold to lay it here" : nullptr, up, "It points to where you look");
    if (!p.no.empty() || !work::Takes(0xE0000 + from->id * 2 + (p.other != nullptr), 1.2, h->work_held != 0)) return true;
    const uint32_t id = from->id, to_id = p.other ? p.other->id : 0;
    if (!(to_id ? book.Close(k, id, to_id) : book.Lay(k, id, to))) return true;
    goods::UseUp(); work::Changed();
    changes++; Work();
    return true;
}
static pipes::Book::State StateOf(uint32_t joint) { const auto i = state.find(joint); return i == state.end() ? pipes::Book::State{} : i->second; }
// The catch basin and the regulator station have a card of their own
static bool AtFixture(double best) {
    const ends::End* e = nullptr;
    for (const ends::End& o : ends::All()) if (o.what == places::BASIN || o.what == places::STATION) {
        const double p[3] = { o.at[0], o.at[1] + (o.what == places::BASIN ? o.high : .6), o.at[2] };
        if (Far(p) < 3 && host::Off(p) < best) { best = host::Off(p); e = &o; }
    }
    if (!e) return false;
    Kind k = SEWER;                                                // a station of another mod may be one for water
    if (e->what == places::STATION) for (int i = 0; i < KINDS; i++) if (e->out_[i].there) k = (Kind)i;
    const Joint *j = nullptr, *bare = nullptr;                     // one with pipe on it goes first
    for (const Joint& o : book.joints) if (o.on == e->id && o.kind == k) { if (book.At(o.id).empty()) bare = &o; else if (!j || StateOf(o.id).has) j = &o; }
    if (!j && !bare) return false;
    const pipes::Book::State s = j ? StateOf(j->id) : pipes::Book::State{};
    std::string says, hint;
    if (bare) if (const double deep = High(bare->at.x, bare->at.z) - bare->at.y; deep > .15) hint = Says("Pipe is joined %.1f m under the ground: dig it free there", deep);
    if (e->what == places::BASIN) {
        const drains::State water = drains::Of(e->id);
        says = s.has ? water == drains::RUNS ? "Water runs in" : water == drains::LOW ? "It is connected to the sewer, but the water stands lower than its grate" : "It is connected to the sewer" : "Not connected. " + book.Why((j ? j : bare)->id, s);
        if (!j && hint.empty()) hint = "Sewer pipe goes on at its green outlet";
    } else says = !j ? Says("No pipe is connected to it. One side goes to the %s main, the other to the street", SORTS[k].id) : !s.has ? book.Why(j->id, s) : bare ? "It works. No pipe goes on from its other side yet" : k == GAS ? "Gas goes through it" : "It works";
    Card(e->title.c_str(), says, nullptr, nullptr, hint.empty() ? nullptr : hint.c_str());
    return true;
}
static bool AtValve(double best, bool pressed) {                   // its lid
    const Valve* v = nullptr;
    for (const Valve& o : book.valves) {
        const V p = book.Place(o), top{ p.x, Top(o, p, KindOf(o)), p.z };
        const double w[3] = { top.x, top.y, top.z };
        if (!Under(p, KindOf(o)) && Aside(p) < Aside(top)) continue;      // one looks at its body down in the trench
        if (Far(w) < 3 && Aside(top) < best) { best = Aside(top); v = &o; }
    }
    if (!v) return false;
    const Kind k = KindOf(*v);
    Card(VALVE[k], v->shut ? "It is shut. Nothing comes through" : "It is open", v->shut ? "Open it" : "Shut it", work::ClimbWord());
    if (!pressed) return true;
    book.Turn(v->id); work::Changed();
    Switched();
    return true;
}
static bool AtMeter(double best, bool held) {
    const Meter* m = nullptr;
    for (const Meter& o : book.meters) if (Pose p; Metered(o.on, o.kind, &p)) {
        double w[3];
        const double face[3] = { .19, o.kind == GAS ? .5 : .46, .05 };
        Local(p, face, w);
        if (Far(w) < 3 && host::Off(w) < best) { best = host::Off(w); m = &o; }
    }
    if (!m) return false;
    const uint32_t id = m->id;
    const Kind k = m->kind;
    std::string why;
    const bool runs = Works(m->on, k, &why).has;
    const ends::End* e = ends::Of(m->on);
    Card((std::string(METER[k]) + (e ? ": " + e->title : "")).c_str(), work::Share() > 0 ? Says("%.0f%%", work::Share() * 100) : runs ? "It runs" : "It does not run", "Hold to take it off", work::ClimbWord(), runs ? nullptr : why.c_str());
    if (!work::Takes(0x70000000 + id, 1.4, held) || !book.TakeMeter(id)) return true;
    goods::Give(k == GAS ? goods::GAS_METER : goods::WATER_METER); work::Changed();
    changes++;
    return true;
}
static bool AtBody(bool held) {                                    // a valve whose pipe lies open: it can be taken out again
    const Valve* v = nullptr;
    double best = .22;
    for (const Valve& o : book.valves) {
        const V p = book.Place(o);
        const double w[3] = { p.x, p.y, p.z };
        if (!Under(p, KindOf(o)) && Far(w) < ARM && Aside(p) < best) { best = Aside(p); v = &o; }
    }
    if (!v) return false;
    const uint32_t id = v->id;
    const Kind k = KindOf(*v);
    Card(VALVE[k], work::Share() > 0 ? Says("%.0f%%", work::Share() * 100) : "It sits in the pipe. Its lid on top opens and shuts it", "Hold to take it out", work::ClimbWord());
    if (!work::Takes(0x58000000 + id, 1.4, held) || !book.TakeValve(id)) return true;
    goods::Give(k == GAS ? goods::GAS_VALVE : goods::WATER_VALVE); work::Changed();
    changes++; Work();
    return true;
}
bool Empty(bool pressed, bool held) {
    if (AtValve(.25, pressed) || AtMeter(.35, held) || AtFixture(.4)) return true;
    // a stub: how it is with that
    const Joint* at = nullptr;
    double best = .35;
    for (const Joint& j : book.joints) if (j.on && !book.MeterOn(j.on, j.kind)) {
        if (const ends::End* e = ends::Of(j.on); e && e->what == places::BASIN) continue;
        const V top{ j.at.x, std::max(High(j.at.x, j.at.z), j.at.y) + RISER * .6, j.at.z };
        const double p[3] = { top.x, top.y, top.z };
        if (Far(p) < 3 && Aside(top) < best) { best = Aside(top); at = &j; }
    }
    if (at) {
        const ends::End* e = ends::Of(at->on);
        const std::string title = (e ? e->title : std::string("Stub")) + ": " + (at->kind == WATER ? "water" : at->kind == SEWER ? "sewer" : "gas");
        const double deep = High(at->at.x, at->at.z) - at->at.y;
        const std::string hint = deep > .15 && book.At(at->id).empty() ? Says("Its stub lies %.1f m under the ground: dig it free", deep) : "";
        if (at->gives) { Card(title.c_str(), book.At(at->id).empty() ? "The main. Lay pipe from here to a building" : "The main. A pipe leads away from it", nullptr, nullptr, hint.empty() ? nullptr : hint.c_str()); return true; }
        const pipes::Book::State s = StateOf(at->id);
        Card(title.c_str(), s.has ? "It works" : book.Why(at->id, s), nullptr, nullptr, hint.empty() ? nullptr : hint.c_str());
        return true;
    }
    if (AtBody(held)) return true;
    // a pipe that lies open: it can be taken up again, from an end of the run
    const Pipe* p = nullptr;
    best = .22;
    for (const Pipe& q : book.pipes) {
        const Joint *a = book.Of(q.end[0]), *b = book.Of(q.end[1]);
        if (!a || !b || Buried(*a) || Buried(*b)) continue;
        for (const double t : { .25, .5, .75 }) {
            const V v{ a->at.x + (b->at.x - a->at.x) * t, a->at.y + (b->at.y - a->at.y) * t, a->at.z + (b->at.z - a->at.z) * t };
            const double w[3] = { v.x, v.y, v.z };
            if (Far(w) < ARM && Off(w) < best) { best = Off(w); p = &q; }
        }
    }
    if (!p) return false;
    const uint32_t id = p->id;
    const Kind k = p->kind;
    if (book.On(id)) { Card((std::string(SORTS[k].name) + " pipe").c_str(), "A valve sits in it. Take that out first, then the pipe comes up", nullptr, work::ClimbWord()); return true; }
    Card((std::string(SORTS[k].name) + " pipe").c_str(), work::Share() > 0 ? Says("%.0f%%", work::Share() * 100) : "It lies open. It works once there are 30 cm of ground over it", "Hold to take it up", work::ClimbWord());
    if (!work::Takes(0xF0000 + id, 1.2, held)) return true;
    book.Take(id);
    goods::Give(k == WATER ? goods::WATER : k == SEWER ? goods::SEWER : goods::GAS); work::Changed();
    changes++; Work();
    return true;
}
}
