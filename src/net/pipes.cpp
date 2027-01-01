#include "pipes.h"
#include <algorithm>
#include <map>
#include <set>

namespace pipes {
const Sort SORTS[KINDS] = { { "water", "Water", 0x1C5496, .16 }, { "sewer", "Sewer", 0x348046, .22 }, { "gas", "Gas", 0xE8B424, .11 } };
constexpr double DEG = 180 / 3.14159265358979;

const Joint* Book::Of(uint32_t id) const { for (const Joint& j : joints) if (id && j.id == id) return &j; return nullptr; }
const Pipe* Book::Find(uint32_t id) const { for (const Pipe& p : pipes) if (id && p.id == id) return &p; return nullptr; }
std::vector<const Pipe*> Book::At(uint32_t joint) const {
    std::vector<const Pipe*> v;
    for (const Pipe& p : pipes) if (p.end[0] == joint || p.end[1] == joint) v.push_back(&p);
    return v;
}
V Book::Other(const Pipe& p, uint32_t joint) const { const Joint* j = Of(p.end[p.end[0] == joint]); return j ? j->at : V{}; }
static bool Reaches(const Book& b, const Joint& j, const V& at) {   // its one pipe can be swung over to there
    const std::vector<const Pipe*> p = b.At(j.id);
    if (p.size() != 1 || b.On(p[0]->id)) return false;
    const V o = b.Other(*p[0], j.id);
    const double m = rope::Far(o, at), flat = rope::Flat(o, at);
    if (m < STUMP || m > FITS || std::atan2(std::fabs(at.y - o.y), flat) * DEG > STEEP) return false;
    for (const Pipe* q : b.At(p[0]->end[p[0]->end[0] == j.id])) if (q != p[0]) {
        const V r = b.Other(*q, p[0]->end[p[0]->end[0] == j.id]);
        const double l = std::max(1e-6, rope::Flat(o, r) * flat);
        if (((o.x - r.x) * (at.x - o.x) + (o.z - r.z) * (at.z - o.z)) / l < std::cos(BEND / DEG)) return false;
    }
    return true;
}
uint32_t Book::Stub(Kind kind, uint32_t on, const V& at, bool gives, int side, bool through, double keeps) {
    for (Joint& j : joints) if (j.on == on && j.kind == kind && j.side == side) {
        const double moved = rope::Far(j.at, at);
        const bool bare = At(j.id).empty();
        if (moved < .25 || bare || moved < keeps) {
            if (bare || (moved >= .25 && Reaches(*this, j, at))) j.at = at;
            j.gives = gives; j.through = through;
            return j.id;
        }
        j.on = 0; j.gives = j.through = false; j.side = 0;         // it was moved away from its pipes
        break;
    }
    joints.push_back({ next++, kind, at, on, gives, side, through });
    return joints.back().id;
}
void Book::Off(uint32_t on, Kind kind) {
    for (Joint& j : joints) if (on && j.on == on && j.kind == kind) { j.on = 0; j.gives = j.through = false; j.side = 0; }
    std::erase_if(joints, [&](const Joint& j) { return !j.on && At(j.id).empty(); });
}
void Book::Gone(uint32_t on) {
    for (int k = 0; k < KINDS; k++) Off(on, (Kind)k);
    std::erase_if(meters, [&](const Meter& m) { return m.on == on; });
}
std::string Book::No(Kind kind, uint32_t from, const V& to, const std::function<double(double, double)>& ground) const {
    const Joint* j = Of(from);
    if (!j || j->kind != kind) return "It does not fit there";
    const std::vector<const Pipe*> on = At(from);
    if (j->on && !on.empty()) return "There is a pipe on it already";
    if (on.size() >= 3) return "No more pipes fit on this joint";
    const double flat = rope::Flat(j->at, to), m = rope::Far(j->at, to);
    if (m < STUMP) return "It is too close";
    if (m > FITS) return "One pipe does not reach that far";
    if (std::atan2(std::fabs(to.y - j->at.y), flat) * DEG > STEEP) return "That is too steep";
    for (const Pipe* p : on) {                                     // the angle at which it goes on from that piece. A branch goes off square
        const V o = Other(*p, from);
        const double l = std::max(1e-6, rope::Flat(j->at, o) * flat), c = ((j->at.x - o.x) * (to.x - j->at.x) + (j->at.z - o.z) * (to.z - j->at.z)) / l;
        if (c < -.8) return "There is a pipe that way already";
        if (std::acos(std::clamp(c, -1., 1.)) * DEG > BEND) return "That is too sharp a bend";
    }
    for (int i = 1; i < 8; i++) {
        const double t = i / 8., y = j->at.y + (to.y - j->at.y) * t;
        if (ground(j->at.x + (to.x - j->at.x) * t, j->at.z + (to.z - j->at.z) * t) > y + SORTS[kind].wide / 2 + .06) return "The ground is in the way: dig the trench further";
    }
    return "";
}
uint32_t Book::Lay(Kind kind, uint32_t from, const V& to) {
    const Joint* j = Of(from);
    if (!j || j->kind != kind) return 0;
    joints.push_back({ next++, kind, to, 0, false });
    pipes.push_back({ next++, { from, joints.back().id }, kind });
    return pipes.back().id;
}
uint32_t Book::Close(Kind kind, uint32_t from, uint32_t to) {
    const Joint *a = Of(from), *b = Of(to);
    if (!a || !b || a == b || a->kind != kind || b->kind != kind) return 0;
    for (const Pipe& p : pipes) if ((p.end[0] == from && p.end[1] == to) || (p.end[0] == to && p.end[1] == from)) return 0;
    pipes.push_back({ next++, { from, to }, kind });
    return pipes.back().id;
}
bool Book::Take(uint32_t pipe) {
    const Pipe* p = Find(pipe);
    if (!p || On(pipe)) return false;
    const uint32_t end[2] = { p->end[0], p->end[1] };
    std::erase_if(pipes, [&](const Pipe& q) { return q.id == pipe; });
    for (const uint32_t e : end) if (At(e).empty()) std::erase_if(joints, [&](const Joint& j) { return j.id == e && !j.on; });
    return true;
}
// ---- valves and meters
const Valve* Book::On(uint32_t pipe) const { for (const Valve& v : valves) if (v.pipe == pipe) return &v; return nullptr; }
V Book::Place(const Valve& v) const {
    const Pipe* p = Find(v.pipe);
    const Joint *a = p ? Of(p->end[0]) : nullptr, *b = p ? Of(p->end[1]) : nullptr;
    if (!a || !b) return {};
    const double t = v.along / std::max(1e-6, rope::Far(a->at, b->at));
    return { a->at.x + (b->at.x - a->at.x) * t, a->at.y + (b->at.y - a->at.y) * t, a->at.z + (b->at.z - a->at.z) * t };
}
std::string Book::NoValve(uint32_t pipe, double* along) const {
    const Pipe* p = Find(pipe);
    const Joint *a = p ? Of(p->end[0]) : nullptr, *b = p ? Of(p->end[1]) : nullptr;
    if (!a || !b || p->kind == SEWER) return "It does not fit there";
    const double l = rope::Far(a->at, b->at);
    if (l < 2 * ENDS + .05) return "This piece of pipe is too short for it";
    const auto free = [&](double at) { return std::none_of(valves.begin(), valves.end(), [&](const Valve& v) { return v.pipe == pipe && std::fabs(v.along - at) < APART - 1e-9; }); };
    const double want = std::clamp(*along, ENDS, l - ENDS);
    double best = 1e9, at = want;
    std::vector<double> tries{ want };
    for (const Valve& v : valves) if (v.pipe == pipe) { tries.push_back(v.along - APART); tries.push_back(v.along + APART); }
    for (const double t : tries) if (t >= ENDS - 1e-9 && t <= l - ENDS + 1e-9 && free(t) && std::fabs(t - want) < best) { best = std::fabs(t - want); at = t; }
    if (best > 1e8) return "There is a valve already";
    *along = at;
    return "";
}
uint32_t Book::SetValve(uint32_t pipe, double along, double top) {
    if (!NoValve(pipe, &along).empty()) return 0;
    valves.push_back({ next++, pipe, along, top, false });
    return valves.back().id;
}
bool Book::Turn(uint32_t valve) { for (Valve& v : valves) if (v.id == valve) return v.shut = !v.shut; return false; }
bool Book::TakeValve(uint32_t valve) { return std::erase_if(valves, [&](const Valve& v) { return v.id == valve; }) != 0; }
const Meter* Book::MeterOn(uint32_t on, Kind kind) const { for (const Meter& m : meters) if (on && m.on == on && m.kind == kind) return &m; return nullptr; }
uint32_t Book::SetMeter(uint32_t on, Kind kind) {
    if (!on || kind == SEWER || MeterOn(on, kind)) return 0;
    meters.push_back({ next++, on, kind });
    return meters.back().id;
}
bool Book::TakeMeter(uint32_t meter) { return std::erase_if(meters, [&](const Meter& m) { return m.id == meter; }) != 0; }
double Beside(const V& at, double x, double z, const std::function<double(double, double)>& ground) {
    const double l = std::max(1e-6, std::hypot(x, z)), sx = -z / l, sz = x / l;
    double low = 1e9;
    for (const double side : { -1., 1. }) for (double d = .3; d < 3.6; d += .15) if (ground(at.x + sx * side * d, at.z + sz * side * d) > at.y + .4) {
        low = std::min(low, ground(at.x + sx * side * (d + .3), at.z + sz * side * (d + .3)));      // a step back from its edge
        break;
    }
    return std::clamp(low > 1e8 ? at.y + .7 : low, at.y + .5, at.y + 3);
}
Fitting Book::What(uint32_t joint) const {
    const std::vector<const Pipe*> on = At(joint);
    const Joint* j = Of(joint);
    if (!j || on.empty()) return CAP;
    if (on.size() >= 3) return TEE;
    if (on.size() == 1) return j->on ? COUPLING : CAP;
    const V a = Other(*on[0], joint), b = Other(*on[1], joint);
    const double l = std::max(1e-6, rope::Far(a, j->at) * rope::Far(b, j->at)), c = ((j->at.x - a.x) * (b.x - j->at.x) + (j->at.y - a.y) * (b.y - j->at.y) + (j->at.z - a.z) * (b.z - j->at.z)) / l;
    return std::acos(std::clamp(c, -1., 1.)) * DEG > 12 ? ELBOW : COUPLING;
}
bool Book::Covered(const Pipe& p, const std::function<double(double, double)>& ground) const {
    const Joint *a = Of(p.end[0]), *b = Of(p.end[1]);
    if (!a || !b) return false;
    const int n = std::max(2, (int)std::ceil(rope::Far(a->at, b->at) / .5));
    for (int i = 0; i <= n; i++) {
        const double t = (double)i / n, y = a->at.y + (b->at.y - a->at.y) * t;
        if (!(ground(a->at.x + (b->at.x - a->at.x) * t, a->at.z + (b->at.z - a->at.z) * t) >= y + SORTS[p.kind].wide / 2 + COVER)) return false;
    }
    return true;
}
Book::State Book::Works(uint32_t stub, const std::function<double(double, double)>& ground) const {
    State s = Way(stub, ground, true);
    if (!s.joined && std::any_of(valves.begin(), valves.end(), [](const Valve& v) { return v.shut; })) s.valve = Way(stub, ground, false).joined;
    return s;
}
Book::State Book::Way(uint32_t stub, const std::function<double(double, double)>& ground, bool shuts) const {
    // the way with the fewest open pieces, so that one open branch beside a good way does no harm
    std::map<uint32_t, int> open = { { stub, 0 } };
    std::set<std::pair<int, uint32_t>> todo = { { 0, stub } };
    const Joint* from = Of(stub);
    if (!from || off.count(from->on)) return {};
    bool shut = false, station = false;
    while (!todo.empty()) {
        const auto [n, at] = *todo.begin();
        todo.erase(todo.begin());
        if (const Joint* j = Of(at); j && j->gives && at != stub) { if (!off.count(j->on)) return { n == 0, true, n }; shut = true; }
        std::vector<std::pair<uint32_t, int>> on;                  // where it goes on to, and the open pieces up to there
        for (const Pipe* p : At(at)) if (!shuts || std::none_of(valves.begin(), valves.end(), [&](const Valve& v) { return v.shut && v.pipe == p->id; })) on.push_back({ p->end[p->end[0] == at], n + !Covered(*p, ground) });
        if (const Joint* j = Of(at); j && j->through) for (const Joint& o : joints) if (o.through && o.on == j->on && o.kind == j->kind && o.id != j->id) { on.push_back({ o.id, n }); station = true; }
        for (const auto& [to, m] : on) {
            const auto was = open.find(to);
            if (was != open.end() && was->second <= m) continue;
            if (was != open.end()) todo.erase({ was->second, to });
            open[to] = m; todo.insert({ m, to });
        }
    }
    return { false, false, 0, shut, false, station };
}
std::string Book::Why(uint32_t stub, const State& s) const {
    const Joint* j = Of(stub);
    if (s.has) return "";
    if (!j || At(stub).empty()) return "No pipe is connected to it";
    if (off.count(j->on)) return "It is switched off";
    if (s.valve) return std::string("The ") + SORTS[j->kind].id + " shutoff valve on its pipe is shut";
    if (s.shut) return "What it leads to is switched off";
    if (!s.joined && s.station && !j->through) return std::string("Its pipe comes to a regulator station. From there on, pipe to a ") + SORTS[j->kind].id + " main is missing";
    if (!s.joined) return "Its pipe does not lead to a main yet";
    return s.open == 1 ? "One pipe is not covered: fill in the trench" : std::to_string(s.open) + " pipes are not covered: fill in the trench";
}
void Book::Tidy() {
    std::erase_if(pipes, [&](const Pipe& p) { const Joint *a = Of(p.end[0]), *b = Of(p.end[1]); return !a || !b || a == b || a->kind != p.kind || b->kind != p.kind || rope::Far(a->at, b->at) > FITS + .1; });
    std::erase_if(joints, [&](const Joint& j) { return !j.on && At(j.id).empty(); });
    std::erase_if(valves, [&](const Valve& v) { const Pipe* p = Find(v.pipe); return !p || p->kind == SEWER || !(v.along >= 0 && v.along <= rope::Far(Of(p->end[0])->at, Of(p->end[1])->at)); });
    std::erase_if(meters, [&](const Meter& m) { return !m.on || m.kind == SEWER || MeterOn(m.on, m.kind) != &m; });
    for (const Valve& v : valves) next = std::max(next, v.id + 1);
    for (const Meter& m : meters) next = std::max(next, m.id + 1);
    for (const Joint& j : joints) next = std::max(next, j.id + 1);
    for (const Pipe& p : pipes) next = std::max(next, p.id + 1);
}
}
