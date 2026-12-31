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
uint32_t Book::Stub(Kind kind, uint32_t on, const V& at, bool gives) {
    for (Joint& j : joints) if (j.on == on && j.kind == kind) {
        if (rope::Far(j.at, at) < .25) { j.gives = gives; if (At(j.id).empty()) j.at = at; return j.id; }
        if (At(j.id).empty()) { j.at = at; j.gives = gives; return j.id; }
        j.on = 0; j.gives = false;                                 // it was moved away from its pipes
        break;
    }
    joints.push_back({ next++, kind, at, on, gives });
    return joints.back().id;
}
void Book::Gone(uint32_t on) {
    for (Joint& j : joints) if (on && j.on == on) { j.on = 0; j.gives = false; }
    std::erase_if(joints, [&](const Joint& j) { return !j.on && At(j.id).empty(); });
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
void Book::Take(uint32_t pipe) {
    const Pipe* p = Find(pipe);
    if (!p) return;
    const uint32_t end[2] = { p->end[0], p->end[1] };
    std::erase_if(pipes, [&](const Pipe& q) { return q.id == pipe; });
    for (const uint32_t e : end) if (At(e).empty()) std::erase_if(joints, [&](const Joint& j) { return j.id == e && !j.on; });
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
    // the way with the fewest open pieces, so that one open branch beside a good way does no harm
    std::map<uint32_t, int> open = { { stub, 0 } };
    std::set<std::pair<int, uint32_t>> todo = { { 0, stub } };
    const Joint* from = Of(stub);
    if (!from || off.count(from->on)) return {};
    bool shut = false;
    while (!todo.empty()) {
        const auto [n, at] = *todo.begin();
        todo.erase(todo.begin());
        if (const Joint* j = Of(at); j && j->gives && at != stub) { if (!off.count(j->on)) return { n == 0, true, n }; shut = true; }
        for (const Pipe* p : At(at)) {
            const uint32_t to = p->end[p->end[0] == at];
            const int m = n + !Covered(*p, ground);
            const auto was = open.find(to);
            if (was != open.end() && was->second <= m) continue;
            if (was != open.end()) todo.erase({ was->second, to });
            open[to] = m; todo.insert({ m, to });
        }
    }
    return { false, false, 0, shut };
}
std::string Book::Why(uint32_t stub, const State& s) const {
    const Joint* j = Of(stub);
    if (s.has) return "";
    if (!j || At(stub).empty()) return "No pipe is connected to it";
    if (off.count(j->on)) return "It is switched off";
    if (s.shut) return "What it leads to is switched off";
    if (!s.joined) return "Its pipe does not lead to a main yet";
    return s.open == 1 ? "One pipe is not covered: fill in the trench" : std::to_string(s.open) + " pipes are not covered: fill in the trench";
}
void Book::Tidy() {
    std::erase_if(pipes, [&](const Pipe& p) { const Joint *a = Of(p.end[0]), *b = Of(p.end[1]); return !a || !b || a == b || a->kind != p.kind || b->kind != p.kind || rope::Far(a->at, b->at) > FITS + .1; });
    std::erase_if(joints, [&](const Joint& j) { return !j.on && At(j.id).empty(); });
    for (const Joint& j : joints) next = std::max(next, j.id + 1);
    for (const Pipe& p : pipes) next = std::max(next, p.id + 1);
}
}
