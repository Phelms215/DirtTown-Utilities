#include "spans.h"
#include <algorithm>
#include <cmath>

namespace spans {
static double Long(const std::vector<V>& v) { double m = 0; for (size_t i = 0; i + 1 < v.size(); i++) m += rope::Far(v[i], v[i + 1]); return m; }
Span Join(const V& a, const V& b, const Span& to, const Span& from, bool hangs, const std::function<double(double, double)>& ground) {
    Span s;
    if (hangs) { const double d = rope::Far(a, b); s.meters = std::max(d, std::min(to.meters + from.meters, d * TIGHT)); return s; }
    // the points at the bracket were up at its arm: they go
    s.lies = { a };
    if (to.lies.size() > 2) s.lies.insert(s.lies.end(), to.lies.begin() + 1, to.lies.end() - 1);
    std::vector<V> rest;
    if (from.lies.size() > 2) rest.assign(from.lies.begin() + 1, from.lies.end() - 1);
    rest.push_back(b);
    const V u = s.lies.back(), v = rest.front();
    const int n = std::max(1, (int)std::ceil(rope::Flat(u, v)));
    for (int i = 1; i < n; i++) { const double t = (double)i / n, x = u.x + (v.x - u.x) * t, z = u.z + (v.z - u.z) * t; s.lies.push_back({ x, ground(x, z) + rope::LIES, z }); }
    s.lies.insert(s.lies.end(), rest.begin(), rest.end());
    s.meters = Long(s.lies);
    return s;
}
void Follow(Span* s, const V& a, const V& b) {
    if (s->lies.empty()) { if (const double want = rope::Far(a, b) * TIGHT; std::fabs(want - s->meters) > .05) s->meters = want; return; }
    if (s->lies.size() < 2 || (rope::Far(s->lies.front(), a) < .05 && rope::Far(s->lies.back(), b) < .05)) return;
    const double was = Long(s->lies);
    s->lies.front() = a; s->lies.back() = b;
    s->meters = std::max(rope::Far(a, b), s->meters + Long(s->lies) - was);
}
}
