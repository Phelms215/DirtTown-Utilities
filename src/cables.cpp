#include "cables.h"
#include "offmap.h"
#include "ends.h"
#include "hung.h"
#include "net/spans.h"
#include "work.h"
#include <algorithm>
#include <cmath>

using namespace host;
using rope::V;
namespace cables {
constexpr double ARM = 2.4, THICK = .014;                          // m one reaches
using spans::TIGHT;
constexpr double HIGH = 1.9;                                       // m over the ground: from there on it hangs, and does not lie
static std::vector<Cable> all;
static splices::Book book;
static uint32_t next = 1;
static unsigned changes = 0;
static bool dirty = true;
static int model = -1;

const std::vector<Cable>& All() { return all; }
splices::Book& Net() { return book; }
unsigned Changes() { return changes; }
static V Of(const double p[3]) { return { p[0], p[1], p[2] }; }
static bool Where(const Stop& s, V* at) {                          // false: it is not there just now
    if (const hung::Thing* t = hung::Of(s.id)) { if (!t->here) return false; *at = hung::Tie(*t, s.slot); return true; }
    const ends::End* e = ends::Of(s.id);
    if (!e || e->sort == splices::NONE) return false;              // or its mod has brought it again without a place for data
    const double by = .035 * ((s.slot + 1) / 2) * (s.slot & 1 ? 1 : -1);      // side by side
    *at = { e->tie[0] + e->out[2] * by, e->tie[1], e->tie[2] - e->out[0] * by };
    return true;
}
// High up, so that a cable hangs free from there. The hook on a building is not: from a box in the ground it comes along the ground, and up the wall
static bool Up(uint32_t id, const V& p) { const ends::End* e = ends::Of(id); return p.y - High(p.x, p.z) > HIGH && !(e && e->sort == splices::BUILDING); }
static std::vector<V> Hang(const V& a, const V& b, double meters) {
    const int parts = std::clamp((int)(meters / 1.5), 6, 40);
    const double d = std::max(rope::Flat(a, b), .5), sag = std::sqrt(3 * d * std::max(0., meters - rope::Far(a, b)) / 8);
    std::vector<V> v;
    for (int i = 0; i <= parts; i++) {
        const double t = (double)i / parts;
        V p{ a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t - 4 * sag * t * (1 - t), a.z + (b.z - a.z) * t };
        if (i && i < parts) p.y = std::max(p.y, High(p.x, p.z) + rope::LIES);
        v.push_back(p);
    }
    return v;
}
static void Shape(Cable& c) {
    for (size_t i = 0; i < c.stretches.size(); i++) {
        Stretch& s = c.stretches[i];
        V a, b;
        if (!Where(c.stops[i], &a) || !Where(c.stops[i + 1], &b)) continue;      // as it was
        if (s.lies.empty()) { s.shape = Hang(a, b, std::max(s.meters, rope::Far(a, b))); continue; }
        s.shape = s.lies;
        s.shape.front() = a; s.shape.back() = b;
    }
}
static void Loose(Cable& c, const V* hand) {
    if (c.up || c.tail.n.size() < 2) { c.loose.clear(); return; }
    V a;
    if (Where(c.stops.back(), &a) && !c.tail.holds.empty()) { c.tail.holds[0].at = a; c.tail.n[0] = { a.x, a.z }; }
    rope::Line l = c.tail;
    if (hand) l.holds.push_back({ l.Len(), rope::HAND, 0, *hand });
    c.loose = l.Shape(High);
}

// ---- who has data
static void Flow() {
    book.cables.clear(); book.ends.clear(); book.off = offmap::Off();
    for (const Cable& c : all) book.cables.push_back({ c.id, { c.stops.front().id, c.up ? c.stops.back().id : 0 } });
    for (const ends::End& e : ends::All()) if (e.sort != splices::NONE) book.ends.push_back({ e.id, e.sort });
    book.Flow();
}
void Joined() { dirty = true; changes++; Flow(); }
uint32_t Next() { return next; }
void Open(std::vector<Cable> was, std::vector<splices::Joined> joined, uint32_t from) {
    all = std::move(was); book = {}; book.joined = std::move(joined); next = from; dirty = true; changes++;
    for (const Cable& c : all) next = std::max(next, c.id + 1);
    std::erase_if(book.joined, [](const splices::Joined& j) {
        const auto there = [](uint32_t id) { return id == splices::TOWN || std::any_of(all.begin(), all.end(), [&](const Cable& c) { return c.id == id; }); };
        return !there(j.cable[0]) || !there(j.cable[1]);
    });
    model = Model("util_data_cable.mesh");
}
int On(uint32_t id) { int n = 0; for (const Cable& c : all) n += std::any_of(c.stops.begin(), c.stops.end(), [&](const Stop& s) { return s.id == id; }); return n; }
static int Free(uint32_t id, int most, const V& from) {             // the place there that is nearest to where it comes from and that nothing is in. -1: it is full
    int best = -1;
    double d = 1e18;
    for (int k = 0; k < most; k++) {
        V at;
        if (std::any_of(all.begin(), all.end(), [&](const Cable& c) { return std::any_of(c.stops.begin(), c.stops.end(), [&](const Stop& s) { return s.id == id && s.slot == k; }); }) || !Where({ id, k }, &at)) continue;
        const hung::Thing* t = hung::Of(id);
        const double f = t && t->kind == hung::BRACKET ? k : rope::Far(at, from) + k * .001;      // in a bracket they fill it one after the other
        if (f < d) { d = f; best = k; }
    }
    return best;
}
static int Most(uint32_t id) {
    if (const hung::Thing* t = hung::Of(id)) return hung::Slots(t->kind);
    const ends::End* e = ends::Of(id);
    return !e ? 0 : e->sort == splices::BUILDING ? 1 : 12;
}
static void Reel(const V& at) { const double low[3] = { at.x, High(at.x, at.z) + .05, at.z }; goods::Put(goods::REEL, low, 0); }
static void Drop(size_t i) { book.Drop(all[i].id); all.erase(all.begin() + (ptrdiff_t)i); dirty = true; changes++; }
bool Wind(uint32_t id) {
    for (size_t i = 0; i < all.size(); i++) if (all[i].id == id) {
        const bool out = !all[i].up;                               // then its reel lies somewhere yet, or is in the hands: that one is whole again by itself
        Drop(i);
        if (!out) goods::Give(goods::REEL);
        work::Changed();
        return true;
    }
    return false;
}
void Lost(uint32_t id) {
    bool any = false;
    for (size_t i = all.size(); i-- > 0;) if (std::any_of(all[i].stops.begin(), all[i].stops.end(), [&](const Stop& s) { return s.id == id; })) {
        const bool up = all[i].up;
        V at = Of(me);
        for (const Stop& s : all[i].stops) if (V p; Where(s, &p)) at = p;
        Drop(i);
        if (up) Reel(at);
        any = true;
    }
    if (any) ml->Toast("A data cable came down. Its reel lies where it still hung");
    book.DropBox(id);
}
// A bracket lets go of one cable: it goes on straight from the one before to the one after
std::string Unhook(uint32_t id, bool now) {
    Cable* c = nullptr;
    size_t i = 0;
    double best = 1e9;
    for (Cable& o : all) for (size_t s = 1; s < o.stops.size(); s++) if (V p; o.stops[s].id == id && Where(o.stops[s], &p)) {
        const double at[3] = { p.x, p.y, p.z };
        if (host::Off(at) < best) { best = host::Off(at); c = &o; i = s; }
    }
    V a, b;
    if (!c) return "No cable runs through it";
    if (!Where(c->stops[i - 1], &a)) return "What it is tied to before this is not there now";
    if (i + 1 == c->stops.size()) {                                // its reel is being walked on from here
        const V end = c->tail.End();
        const double left = METERS - (c->Meters() - c->stretches.back().meters);
        if (c->up) return "It ends here";
        if (rope::Flat(a, end) > left - 1) return "Its reel lies too far off. Bring that closer first";
        if (!now) return "";
        c->stops.pop_back(); c->stretches.pop_back();
        c->tail = {}; c->tail.Start(c->stops.back().id, a); c->tail.most = std::max(1, (int)left); c->tail.Carry(end.x, end.z);
        Loose(*c, nullptr);
    } else {
        if (!Where(c->stops[i + 1], &b)) return "What it goes on to from here is not there now";
        const Stretch &to = c->stretches[i - 1], &from = c->stretches[i];
        const bool hangs = Up(c->stops[i - 1].id, a) || Up(c->stops[i + 1].id, b);
        spans::Span s = spans::Join(a, b, { to.meters, to.lies }, { from.meters, from.lies }, hangs, High);
        if (c->Meters() - to.meters - from.meters + s.meters > METERS + .5) return "It is too short to lie on the ground there";
        if (std::string what; ends::Through(hangs ? Hang(a, b, s.meters) : s.lies, &what)) return "Then it would run through the " + what;
        if (!now) return "";
        c->stops.erase(c->stops.begin() + (ptrdiff_t)i); c->stretches.erase(c->stretches.begin() + (ptrdiff_t)i);
        c->stretches[i - 1] = { s.meters, std::move(s.lies), {} };
    }
    Shape(*c);
    dirty = true; changes++;
    return "";
}
// A building of another mod was brought again with its box somewhere else: its cable is let out or taken in, as far as the reel goes
static void Follow(Cable& c) {
    for (size_t i = 0; i < c.stretches.size(); i++) {
        V a, b;
        if ((c.stops[i].id < ends::GUESTS && c.stops[i + 1].id < ends::GUESTS) || !Where(c.stops[i], &a) || !Where(c.stops[i + 1], &b)) continue;
        spans::Span s{ c.stretches[i].meters, c.stretches[i].lies };
        spans::Follow(&s, a, b);
        if (s.meters == c.stretches[i].meters || c.Meters() - c.stretches[i].meters + s.meters > METERS + .5) continue;
        c.stretches[i].meters = s.meters; c.stretches[i].lies = std::move(s.lies);
        changes++;
    }
}
std::string Reaches(uint32_t cable, uint32_t from) {
    for (const Cable& c : all) if (c.id == cable) {
        if (!c.up) return "still on its reel";
        const uint32_t to = c.stops.front().id == from ? c.stops.back().id : c.stops.front().id;
        const ends::End *e = ends::Of(to), *h = ends::Of(from);
        if (!e) return "to something that is gone";
        return Says("to the %s, %.0f m away", e->title.c_str(), h ? std::hypot(e->at[0] - h->at[0], e->at[2] - h->at[2]) : c.Meters());
    }
    return "";
}

// ---- each tick
void Tick() {
    if (ticks < 300) { if (ticks % 30 == 0) for (Cable& c : all) { Shape(c); Loose(c, nullptr); } }
    goods::Kind k;
    const bool mine = goods::Held(&k) && k == goods::REEL_OUT;
    if (ticks % 6 == 0) {                                          // a reel that rides on a truck, or in a bucket, lets its cable run as well
        std::vector<goods::Lying> reels = goods::All(goods::REEL_OUT);
        for (Cable& c : all) if (!c.up) {
            const V end = c.tail.End();
            size_t at = reels.size();
            double within = 8;
            for (size_t i = 0; i < reels.size(); i++) if (const double d = std::hypot(reels[i].at[0] - end.x, reels[i].at[2] - end.z); d < within) { within = d; at = i; }
            if (at == reels.size()) continue;
            if (within > .1) { c.tail.Carry(reels[at].at[0], reels[at].at[2]); Loose(c, nullptr); }
            reels.erase(reels.begin() + (ptrdiff_t)at);
        }
        if (ticks % 60 == 0 && !mine && !goods::Swapping() && !reels.empty()) {      // its cable was taken off, or what it was tied to is gone: it is a whole reel again
            const goods::Lying& r = reels.front();
            const double low[3] = { r.at[0], r.at[1] - .26, r.at[2] };
            goods::Take(r.rock);
            goods::Put(goods::REEL, low, r.yaw);
        }
    }
    for (size_t i = all.size(); i-- > 0;) {
        Cable& c = all[i];
        if (ticks % 30 != c.id % 30) continue;
        bool there = true, tight = false;
        if (ticks > 300) Follow(c);
        for (size_t s = 0; s < c.stops.size(); s++) {
            V a, b;
            const hung::Thing* t = hung::Of(c.stops[s].id);
            if (t && !t->here) continue;                           // its pole belongs to a mod that has not come back yet. hung.cpp says when it is gone for good
            if (!Where(c.stops[s], &a)) { there = false; continue; }
            if (s + 1 < c.stops.size() && Where(c.stops[s + 1], &b) && rope::Far(a, b) > c.stretches[s].meters * 1.03 + .8) tight = true;
        }
        if (tight && ticks > 300) { ml->Toast("The data cable came off: what it was tied to has moved"); V at = Of(me); Where(c.stops[0], &at); const bool up = c.up; Drop(i); if (up) Reel(at); continue; }
        c.gone = there || ticks < 600 ? 0 : c.gone + 30;
        if (c.gone > 180) { uint32_t id = 0; for (const Stop& s : c.stops) if (V p; !hung::Of(s.id) && !Where(s, &p)) id = s.id; Lost(id); break; }
        Shape(c);
    }
    if (dirty || ticks % 60 == 0) {
        const auto had = [] { std::vector<std::pair<uint32_t, bool>> v; for (const auto& [id, sort] : book.ends) v.push_back({ id, book.Has(id) }); return v; };
        const auto was = had();
        Flow();
        if (dirty || was != had()) changes++;
        dirty = false;
    }
}
static void Strand(const std::vector<V>& line) {
    const std::vector<V> v = rope::Smooth(line, [](const V& p) { return std::hypot(p.x - me[0], p.z - me[2]) < 45; });
    for (size_t i = 0; i + 1 < v.size();) {
        const double d = std::hypot(v[i].x - me[0], v[i].z - me[2]);
        const size_t j = std::min(v.size() - 1, i + (d < 70 ? 1 : d < 160 ? 3 : 6));
        const double a[3] = { v[i].x, v[i].y, v[i].z }, b[3] = { v[j].x, v[j].y, v[j].z };
        if (d < 400) DrawBar(model, a, b, d > 50 ? THICK * std::min(4., d / 50) : THICK);
        i = j;
    }
}
void Draw() {
    for (const Cable& c : all) {
        for (const Stretch& s : c.stretches) if (s.shape.size() > 1) Strand(s.shape);
        if (!c.up && c.loose.size() > 1) Strand(c.loose);
        if (!c.up) continue;
        for (const Stop& s : { c.stops.front(), c.stops.back() }) if (const ends::End* e = ends::Of(s.id); e && e->sort == splices::BUILDING) {      // from its hook down the wall into the box
            const double a[3] = { e->tie[0], e->tie[1], e->tie[2] };
            if (e->tie[1] - e->hand[1] > .1) DrawBar(model, a, e->hand, THICK);
        }
    }
}

// ---- by hand
struct Spot { const ends::End* box = nullptr; const hung::Thing* bracket = nullptr; V at{}; std::string title, no; int slot = 0; uint32_t id = 0; };
static Spot Here(const Cable* mine) {                              // what it could be tied to, at hand
    Spot n;
    double best = 1;                                               // radians off where one looks
    V from = Of(me);
    if (mine) Where(mine->stops.back(), &from);
    for (const ends::End& e : ends::All()) {
        if (e.sort == splices::NONE) continue;
        const double d = std::min(Far(e.hand), Far(e.tie)), a = std::min(Off(e.hand), Off(e.tie));
        if (d > ARM + .4 || a > best) continue;
        best = a;
        n = {};
        n.box = &e; n.id = e.id; n.title = e.title; n.at = Of(e.tie);
        n.slot = Free(e.id, Most(e.id), from);
        n.no = mine && mine->stops.front().id == e.id ? "It begins here" : n.slot < 0 ? e.sort == splices::BUILDING ? "It has a data cable already" : "No more cables fit in here" : "";
    }
    if (mine) for (const hung::Thing& t : hung::All()) {
        if (t.kind != hung::BRACKET || !t.here || Far(t.at.at) > ARM + .2 || Off(t.at.at) > best) continue;
        best = Off(t.at.at);
        n = {};
        n.bracket = &t; n.id = t.id; n.title = hung::Title(t.kind);
        n.slot = Free(t.id, Most(t.id), from);
        n.no = std::any_of(mine->stops.begin(), mine->stops.end(), [&](const Stop& s) { return s.id == t.id; }) ? "It hangs in this one already" : !t.firm ? "The pole does not stand firm" : n.slot < 0 ? "No more cables fit in here" : "";
    }
    if (n.id && n.slot >= 0) Where({ n.id, n.slot }, &n.at);
    return n;
}
bool Held(goods::Kind k, HandHeld* h) {
    if (k != goods::REEL && k != goods::REEL_OUT) return false;
    const char* up = work::ClimbWord();
    if (k == goods::REEL) {
        const Spot n = Here(nullptr);
        if (!n.id) { Card("Data cable, 150 m", "Begin it at a splice box, a traffic box or a building", nullptr, up, "Then walk with the reel, and hang it in the brackets on the way"); return true; }
        Card("Data cable, 150 m", work::Share() > 0 ? Says("Leading it in, %.0f%%", work::Share() * 100) : n.no.empty() ? n.title : n.no, n.no.empty() ? "Hold to begin it here" : nullptr, up);
        if (!n.no.empty() || !work::Takes(0xC0000 + n.id, 1.4, h->work_held != 0)) return true;
        Cable c;
        c.id = next++;
        c.stops.push_back({ n.id, n.slot });
        c.tail.Start(n.id, n.at);
        c.tail.most = METERS;
        all.push_back(std::move(c));
        goods::Swap(goods::REEL_OUT); work::Changed();
        dirty = true; changes++;
        return true;
    }
    Cable* c = nullptr;
    double d = 8;
    for (Cable& o : all) if (!o.up) if (const double f = rope::Flat(o.tail.End(), Of(me)); f < d) { d = f; c = &o; }
    if (!c) { if (!goods::Swapping()) goods::Swap(goods::REEL); return true; }
    const V hand{ me[0] + ahead[0] * .35, me[1] + .1, me[2] + ahead[1] * .35 };
    const bool more = c->tail.Carry(hand.x, hand.z);
    if (ticks % 2 == 0) Loose(*c, &hand);
    V from;
    if (!Where(c->stops.back(), &from)) return true;
    const double used = c->Meters();
    const Spot n = Here(c);
    if (!n.id) {
        const double out = used + std::max((double)c->tail.Len(), rope::Far(from, hand));
        Card("Data cable", more && out < METERS ? Says("%.0f of %d m", out, METERS) : "That is all of it", nullptr, up, "Hang it in a bracket on a pole, or lead it into a box or to a building");
        return true;
    }
    std::string no = n.no;
    const bool hangs = Up(c->stops.back().id, from) || Up(n.id, n.at);
    const double straight = rope::Far(from, n.at), meters = hangs ? straight * TIGHT : std::max((double)c->tail.Len(), straight * 1.01);
    if (no.empty() && used + meters > METERS + .5) no = "It is too short to reach";
    std::string what;
    if (no.empty() && hangs && ends::Through(Hang(from, n.at, meters), &what)) no = "It would run through the " + what;
    const char* does = n.bracket ? "Hold to hang it in here" : n.box->sort == splices::BUILDING ? "Hold to connect it here" : "Hold to lead it in here";
    Card("Data cable", work::Share() > 0 ? Says("%.0f%%", work::Share() * 100) : no.empty() ? n.title + Says(", %.0f of %d m", used + meters, METERS) : no, no.empty() ? does : nullptr, up);
    if (!no.empty() || !work::Takes(0xC0000 + n.id, n.bracket ? .8 : 1.4, h->work_held != 0)) return true;
    Stretch s;
    s.meters = meters;
    if (!hangs) {                                                  // it stays the way it was walked, at the height it lies at now
        rope::Line l = c->tail;
        l.reel = false;
        l.holds = { { 0, rope::TIED, 0, from }, { l.Len(), rope::TIED, 1, n.at } };
        s.lies = l.Shape(High);
        if (s.lies.size() < 2) s.lies = { from, n.at };
    }
    c->stops.push_back({ n.id, n.slot }); c->stretches.push_back(std::move(s));
    if (n.bracket) { const double left = METERS - used - meters; c->tail = {}; c->tail.Start(n.id, n.at); c->tail.most = std::max(1, (int)left); c->tail.Carry(hand.x, hand.z); }
    else { c->up = true; c->tail = {}; c->loose.clear(); goods::UseUp(); }
    Shape(*c);
    work::Changed();
    dirty = true; changes++;
    ml->Toast(n.bracket ? "The cable hangs in the bracket" : n.box->sort == splices::BUILDING ? "The cable is connected. Now join its lines in the box at its other end" : "The cable is in the box. Open it to join its lines");
    return true;
}
bool Empty(bool held) {
    for (const ends::End& e : ends::All()) {
        if (e.sort != splices::BUILDING || Far(e.hand) > ARM || Off(e.hand) > .35) continue;
        const std::vector<uint32_t> in = book.In(e.id);
        const std::string why = book.Why(e.id);
        Card((e.title + ": data").c_str(), work::Share() > 0 ? Says("%.0f%%", work::Share() * 100) : why.empty() ? "It has data" : "No data", in.empty() ? nullptr : "Hold to take its cable off", nullptr, why.empty() ? nullptr : why.c_str());
        if (!in.empty() && work::Takes(0xD0000 + e.id, 2, held)) Wind(in[0]);
        return true;
    }
    return false;
}
}
