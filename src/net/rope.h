// How a line lies, drags, hangs and is drawn through. No game calls: test/rope.cpp tries it.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <string>
#include <vector>

namespace rope {
struct V { double x, y, z; };
inline double Flat(const V& a, const V& b) { return std::hypot(a.x - b.x, a.z - b.z); }
inline double Far(const V& a, const V& b) { return std::hypot(a.x - b.x, a.y - b.y, a.z - b.z); }
using Ground = std::function<double(double, double)>;
constexpr double LIES = .03, SPARE = 1.004, PAID = .95;           // over the ground; a line is never dead straight; m walked for each m laid out

// A point of the line that something holds. Tied: it cannot run through. A roller and a hand let it slide.
enum { TIED, ROLLER, HAND };
struct Hold { int s; int kind; uint32_t id; V at; };

// The line in pieces of one metre; node i is i metres from its start.
struct Line {
    struct N { double x, z; }; std::vector<N> n; std::vector<Hold> holds;      // by s
    bool reel = false; int most = 0;                              // its end is still on a reel, with this much on it altogether

    int Len() const { return (int)n.size() - 1; }
    void Start(uint32_t id, V at) { n = { { at.x, at.z }, { at.x, at.z } }; holds = { { 0, TIED, id, at } }; reel = true; }
    V End() const { return { n.back().x, 0, n.back().z }; }
    Hold* Of(int kind, uint32_t id) { for (Hold& h : holds) if (h.kind == kind && h.id == id) return &h; return nullptr; }

    // The reel goes with whoever carries it, and leaves the line where one walked. False: there is no more on it.
    bool Carry(double x, double z) {
        for (;;) {
            N& a = n[n.size() - 2]; const double d = std::hypot(x - a.x, z - a.z); if (d <= PAID) { n.back() = { x, z }; return true; }
            if (Len() >= most) { n.back() = { x, z }; Drag((int)n.size() - 1, -1, 0); return false; }
            const N b{ a.x + (x - a.x) * PAID / d, a.z + (z - a.z) * PAID / d }; n.back() = b; n.push_back({ x, z });
        }
    }
    // From node i on in this direction: what is more than its metre away follows.
    void Drag(int i, int way, int stop) { for (int k = i + way; k != stop && k >= 0 && k < (int)n.size(); k += way) { const N &a = n[k - way]; N& b = n[k]; const double d = std::hypot(b.x - a.x, b.z - a.z); if (d <= 1) return; b.x = a.x + (b.x - a.x) / d; b.z = a.z + (b.z - a.z) / d; } }

    // After a hold has moved: the line slides through rollers and hands until every stretch is long enough. False: it is tight, nothing was changed.
    bool Settle() {
        std::vector<int> s; for (const Hold& h : holds) s.push_back(h.s); const size_t m = holds.size(); if (!m) return true;
        auto Need = [&](size_t i) { return (int)std::ceil(Far(holds[i].at, holds[i + 1].at) * SPARE); };
        for (size_t i = 0; i + 1 < m; i++) if (s[i + 1] < s[i] + Need(i)) { if (holds[i + 1].kind == TIED) break; s[i + 1] = s[i] + Need(i); }
        int end = Len(); const V r{ n.back().x, holds[m - 1].at.y, n.back().z }; const int tail = reel ? (int)std::ceil(std::max(0., Flat(holds[m - 1].at, r) * SPARE)) : 0;
        if (reel && holds[m - 1].kind != TIED && s[m - 1] + tail > end) end = std::min(most, s[m - 1] + tail);
        int cap = holds[m - 1].kind == TIED ? s[m - 1] : end - tail;
        for (size_t i = m; i-- > 0;) { if (holds[i].kind != TIED) s[i] = std::min(s[i], cap); if (i) cap = s[i] - Need(i - 1); }
        for (size_t i = 0; i < m; i++) if (s[i] < 0 || (i + 1 < m && s[i + 1] - s[i] < Need(i))) return false;
        while (Len() < end) n.push_back(n.back());
        for (size_t i = 0; i < m; i++) holds[i].s = s[i];
        for (const Hold& h : holds) n[(size_t)h.s] = { h.at.x, h.at.z };
        for (int go = 0; go < 2; go++) for (size_t i = 0; i < m; i++) { Drag(holds[i].s, 1, i + 1 < m ? holds[i + 1].s : reel ? Len() : -1); Drag(holds[i].s, -1, i ? holds[i - 1].s : -1); }
        if (reel && m) Drag(Len(), -1, holds[m - 1].s);
        return true;
    }
    // The metre nearest to someone, not beyond `within`; -1: none. Only what lies or hangs low.
    int Near(const V& p, double within, const std::vector<V>& shape) const { int at = -1; for (int i = 0; i < (int)shape.size(); i++) if (const double d = std::hypot(shape[(size_t)i].x - p.x, shape[(size_t)i].z - p.z); d < within && shape[(size_t)i].y > p.y - 2.2 && shape[(size_t)i].y < p.y + 1.4) { within = d; at = i; } return at; }
    bool Grab(int s, const V& at) { for (const Hold& h : holds) if (h.s == s) { s += s < Len() ? 1 : -1; } for (const Hold& h : holds) if (h.s == s || h.kind == HAND) return false; if (s < 0 || s > Len()) return false;
        holds.push_back({ s, HAND, 0, at }); std::sort(holds.begin(), holds.end(), [](const Hold& a, const Hold& b) { return a.s < b.s; }); if (Settle()) return true; Release(); return false; }
    // Tied up high at its start and loose otherwise: its end lies no farther out than the line reaches down to. True: it had to come in.
    bool Fall(const Ground& g) {
        if (reel || holds.size() != 1 || holds[0].kind != TIED || holds[0].s != 0) return false; const V& a = holds[0].at; bool in = false;
        for (int go = 0; go < 200 && Far(a, { n.back().x, g(n.back().x, n.back().z) + LIES, n.back().z }) * SPARE > Len() - .3; go++) { in = true; for (N& p : n) p = { a.x + (p.x - a.x) * .98, a.z + (p.z - a.z) * .98 }; }
        return in;
    }
    void Release() { std::erase_if(holds, [](const Hold& h) { return h.kind == HAND; }); }
    // What the hand has goes into a roller. The order along the line has to stay that of the holds.
    bool Hang(uint32_t id, const V& at) { Hold* h = Of(HAND, 0); if (!h || Of(ROLLER, id)) return false; const Hold was = *h; *h = { h->s, ROLLER, id, at }; if (Settle()) return true; for (Hold& k : holds) if (k.s == was.s) k = was; return false; }
    void Cut(int s) { if (s < Len() && s > 0) n.resize((size_t)s + 1); reel = false; }

    // Where each metre of it is, seen from the ground up.
    std::vector<V> Shape(const Ground& g) const {
        std::vector<V> v(n.size()); for (size_t i = 0; i < n.size(); i++) v[i] = { n[i].x, 0, n[i].z };
        std::vector<char> done(n.size(), 0);
        for (size_t k = 0; k + 1 < holds.size(); k++) {           // a stretch between two holds that touches nothing hangs free
            const Hold &a = holds[k], &b = holds[k + 1]; const int L = b.s - a.s; if (L < 1) continue;
            const double d = Flat(a.at, b.at), e = std::max(0., L - Far(a.at, b.at)), sag = std::sqrt(3 * std::max(d, .5) * e / 8); bool clear = d > 1 || L < 2;
            for (int i = 1; i < L && clear; i++) { const double t = (double)i / L; clear = a.at.y + (b.at.y - a.at.y) * t - 4 * sag * t * (1 - t) > g(a.at.x + (b.at.x - a.at.x) * t, a.at.z + (b.at.z - a.at.z) * t) + LIES; }
            if (clear) for (int i = 0; i <= L; i++) { const double t = (double)i / L; v[(size_t)(a.s + i)] = { a.at.x + (b.at.x - a.at.x) * t, a.at.y + (b.at.y - a.at.y) * t - 4 * sag * t * (1 - t), a.at.z + (b.at.z - a.at.z) * t }; done[(size_t)(a.s + i)] = 1; }
        }
        for (size_t i = 0; i < n.size(); i++) if (!done[i]) v[i].y = g(n[i].x, n[i].z) + LIES;
        for (size_t k = 0; k < holds.size(); k++) for (int way : { -1, 1 }) {      // and what lies on the ground comes up to its hold in a curve, longer the less there is to spare
            const Hold& h = holds[k]; const bool more = way < 0 ? k > 0 : k + 1 < holds.size(); const int stop = way < 0 ? (more ? holds[k - 1].s : 0) : (more ? holds[k + 1].s : Len()), L = std::abs(stop - h.s); if (!L) continue;
            const double up = h.at.y - (g(h.at.x, h.at.z) + LIES); if (done[(size_t)h.s] && done[(size_t)(h.s + way)]) continue;
            double reach = up * 1.2 + 1.2; if (more) { const Hold& o = holds[way < 0 ? k - 1 : k + 1]; reach = std::max(up * .7 + 1.2, 4. / 3 * up * up / std::max(.1, L - Far(h.at, o.at))); } reach = std::min(reach, std::max(1., (double)L));
            if (const int down = std::min((int)std::ceil(reach), L); down > 1) {      // in the air it no longer lies the way somebody walked
                const N to = n[(size_t)(h.s + way * down)];
                for (int i = 1; i < down; i++) { const double u = (double)i / down, q = 1 - u, s = std::min(1., 3 * q * q * (3 - 2 * q)); V& p = v[(size_t)(h.s + way * i)]; p.x += (h.at.x + (to.x - h.at.x) * u - p.x) * s; p.z += (h.at.z + (to.z - h.at.z) * u - p.z) * s; if (!done[(size_t)(h.s + way * i)]) p.y = g(p.x, p.z) + LIES; }
            }
            v[(size_t)h.s] = h.at; for (int i = 1; i < reach && i <= L; i++) { V& p = v[(size_t)(h.s + way * i)]; const double q = 1 - i / reach; p.y = std::max(p.y, p.y + up * q * q); }
        }
        return v;
    }
    std::string Save() const { std::string t = std::to_string((int)reel) + " " + std::to_string(most) + " " + std::to_string(holds.size()); char b[96]; for (const Hold& h : holds) { snprintf(b, sizeof b, " %d %d %u %.2f %.2f %.2f", h.s, h.kind, h.id, h.at.x, h.at.y, h.at.z); t += b; } for (const N& p : n) { snprintf(b, sizeof b, " %.2f %.2f", p.x, p.z); t += b; } return t; }
    bool Load(const std::string& t) {
        const char* p = t.c_str(); char* e; auto Num = [&](double* v) { *v = strtod(p, &e); if (e == p) return false; p = e; return std::isfinite(*v); }; double a, b, c, v[6];
        Line l; if (!Num(&a) || !Num(&b) || !Num(&c) || c < 0 || c > 200) return false; l.reel = a != 0; l.most = (int)b;
        for (int i = 0; i < (int)c; i++) { for (double& q : v) if (!Num(&q)) return false; l.holds.push_back({ (int)v[0], (int)v[1], (uint32_t)v[2], { v[3], v[4], v[5] } }); }
        while (Num(&a)) { if (!Num(&b)) return false; l.n.push_back({ a, b }); }
        if (l.n.size() < 2) return false; for (const Hold& h : l.holds) if (h.s < 0 || h.s > l.Len()) return false; l.Release(); *this = l; return true;
    }
};

// The same line without corners, as it is drawn: a curve through all of its points
inline std::vector<V> Smooth(const std::vector<V>& v, const std::function<bool(const V&)>& near_, int parts = 4) {
    std::vector<V> f;
    for (size_t i = 0; i + 1 < v.size(); i++) {
        const V &b = v[i], &c = v[i + 1], &a = v[i ? i - 1 : 0], &d = v[std::min(i + 2, v.size() - 1)];
        f.push_back(b);
        const auto Bend = [](const V& p, const V& q, const V& r) { const double l = Far(p, q) * Far(q, r); return l > 1e-9 ? ((q.x - p.x) * (r.x - q.x) + (q.y - p.y) * (r.y - q.y) + (q.z - p.z) * (r.z - q.z)) / l : 1; };
        const double L = Far(b, c);
        if (L < .05 || !near_(b) || (Bend(a, b, c) > .998 && Bend(b, c, d) > .998)) continue;
        // no steeper out of a corner than the shorter side of it allows: else it loops where a long piece meets a short one
        const auto Out = [&](const V& p, const V& q, const V& r) { const double w = Far(p, r), s = std::min({ Far(p, q), Far(q, r), L }); return w > 1e-6 ? V{ (r.x - p.x) / w * s, (r.y - p.y) / w * s, (r.z - p.z) / w * s } : V{ 0, 0, 0 }; };
        const V m = i ? Out(a, b, c) : V{ c.x - b.x, c.y - b.y, c.z - b.z }, n = i + 2 < v.size() ? Out(b, c, d) : V{ c.x - b.x, c.y - b.y, c.z - b.z };
        for (int k = 1; k < parts; k++) {
            const double u = (double)k / parts, h1 = 2 * u * u * u - 3 * u * u + 1, h2 = u * u * u - 2 * u * u + u, h3 = 1 - h1, h4 = u * u * u - u * u;
            f.push_back({ h1 * b.x + h2 * m.x + h3 * c.x + h4 * n.x, h1 * b.y + h2 * m.y + h3 * c.y + h4 * n.y, h1 * b.z + h2 * m.z + h3 * c.z + h4 * n.z });
        }
    }
    if (!v.empty()) f.push_back(v.back());
    return f;
}

// All of it is up: rollers from the first pole to the last, then the sheave on the crane arm. The winch draws; first the slack
// comes in, from its own side on, then the line runs and the wire coupled to it comes after.
struct Through {
    static constexpr double RUN = .0011, FAST = 1.1, CATCH = .35;  // sag per m x m while it is drawn; m/s at which the coupling jumps out of a roller; m round a roller
    std::vector<V> at; std::vector<double> len; double front = 0; int stuck = -1, passed = 0;      // front: m the coupling has come. passed: rollers behind it

    static double Tight(const V& a, const V& b, double c) { const double d = Flat(a, b); return Far(a, b) + 8. / 3 * c * c * d * d * d; }
    void Begin(const std::vector<V>& points, const std::vector<double>& lengths) { at = points; len = lengths; for (size_t i = 0; i + 1 < at.size(); i++) len[i] = std::max(len[i], Tight(at[i], at[i + 1], RUN)); front = 0; stuck = -1; passed = 0; }
    size_t Poles() const { return at.size() - 1; }                // the last point is the sheave
    double To(size_t k) const { double m = 0; for (size_t i = 0; i < k && i < len.size(); i++) m += len[i]; return m; }
    double Slack() const { double m = 0; for (size_t i = 0; i < len.size(); i++) m += std::max(0., len[i] - Tight(at[i], at[i + 1], RUN)); return m; }
    double Sag(size_t i) const { const double e = std::max(0., len[i] - Far(at[i], at[i + 1])); return std::sqrt(3 * std::max(Flat(at[i], at[i + 1]), .5) * e / 8); }
    bool There() const { return front >= To(Poles() - 1) - .05; }
    // Draws m metres in dt seconds. What it did: 0 nothing more to draw, 1 slack came in, 2 the wire came nearer, 3 the coupling jumped out of a roller.
    int Draw(double m, double dt) {
        if (stuck >= 0 || m <= 0) return 0; const double speed = m / std::max(dt, 1e-6); int did = 0;
        for (size_t i = len.size(); i-- > 0 && m > 1e-9;) { const double has = len[i] - Tight(at[i], at[i + 1], RUN); if (has > 1e-9) { const double take = std::min(has, m); len[i] -= take; m -= take; did = 1; } }
        if (m <= 1e-9 || There()) return did;
        const double was = front; front = std::min(front + m, To(Poles() - 1));
        for (size_t k = 1; k < Poles(); k++) if (const double r = To(k); was < r - CATCH && front >= r - CATCH) { if (speed > FAST && k + 1 < Poles() + 1) { front = r - CATCH; stuck = (int)k; return 3; } passed = (int)k; }
        return 2;
    }
    // kN, what the winch pulls: the weight of what hangs, and a little more at every roller the wire runs over.
    double Pull(double speed) const { double t = 0; const double f = front; for (size_t i = 0; i < len.size(); i++) { const double from = To(i) + .5, w = f > from ? .021 : .003; const double d = Flat(at[i], at[i + 1]), s = std::max(.05, Sag(i)); t = std::max(t, w * d * d / (8 * s)); if (f > from) t += .25; } return t + speed * .5 + (stuck >= 0 ? 12 : 0); }
    V Point(double m) const { for (size_t i = 0; i < len.size(); i++) { if (m <= len[i] || i + 1 == len.size()) { const double t = std::clamp(m / std::max(len[i], 1e-6), 0., 1.); const V &a = at[i], &b = at[i + 1]; return { a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t - 4 * Sag(i) * t * (1 - t), a.z + (b.z - a.z) * t }; } m -= len[i]; } return at.back(); }
};
}
