#include "drain.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace drain {
std::vector<uint32_t> Round(const Grid& g, double x, double z, double within) {
    std::vector<uint32_t> v;
    if (!(g.cell > 0) || !std::isfinite(x + z)) return v;
    const double ix = std::floor(x / g.cell) - g.ox, iz = std::floor(z / g.cell) - g.oz;
    if (!(ix >= 0 && iz >= 0 && ix < g.w && iz < g.h)) return v;
    const int n = (int)std::ceil(within / g.cell), i0 = (int)ix, k0 = (int)iz;
    for (int k = std::max(0, k0 - n); k <= std::min((int)g.h - 1, k0 + n); k++) for (int i = std::max(0, i0 - n); i <= std::min((int)g.w - 1, i0 + n); i++)
        if (std::hypot((i + g.ox + .5) * g.cell - x, (k + g.oz + .5) * g.cell - z) <= within) v.push_back((uint32_t)k * g.w + (uint32_t)i);
    return v;
}
static double Over(const Water& w, const Basin& b, uint32_t c, float d) {      // the depth first: on dry ground nobody has to ask for the height
    if (!std::isfinite(d) || d <= 0) return 0;
    const double high = w.bed(c) + d - (b.top - LIP);
    return std::isfinite(high) ? std::clamp(high, 0., (double)d) : 0;
}
double Over(const Water& w, const Basin& b, uint32_t c) { float d = 0; return w.deep(c, &d) ? Over(w, b, c, d) : 0; }
std::vector<uint32_t> Pool(const Water& w, const Basin& b) {
    std::vector<uint32_t> all, v;                                  // behind a curb there may be a puddle that has nothing to do with it
    for (const uint32_t c : Round(w.grid, b.x, b.z, REACH)) if (float d = 0; w.deep(c, &d) && d > FILM && Over(w, b, c, d) > FILM) all.push_back(c);
    if (all.empty()) return v;
    const auto pass = [&](uint32_t c) { const auto i = std::lower_bound(all.begin(), all.end(), c); if (i == all.end() || *i != c) return; v.push_back(c); all.erase(i); };
    for (const uint32_t c : Round(w.grid, b.x, b.z, TOUCH)) pass(c);
    for (size_t i = 0; i < v.size(); i++) {
        const uint32_t c = v[i], x = c % w.grid.w, z = c / w.grid.w;
        if (x > 0) pass(c - 1);
        if (x + 1 < w.grid.w) pass(c + 1);
        if (z > 0) pass(c - w.grid.w);
        if (z + 1 < w.grid.h) pass(c + w.grid.w);
    }
    std::sort(v.begin(), v.end());
    return v;
}
bool Low(const Water& w, const Basin& b) {
    for (const uint32_t c : Round(w.grid, b.x, b.z, TOUCH + .25)) if (float d = 0; w.deep(c, &d) && d > .01f && w.bed(c) > b.top - LIP - .5 && Over(w, b, c, d) <= FILM) return true;      // not what stands in the hole under the box
    return false;
}
double Take(const Water& w, const Basin& b, const std::vector<uint32_t>& cells, double m3) {
    struct One { uint32_t cell; double over; };
    std::vector<One> all;
    for (const uint32_t c : cells) if (const double o = Over(w, b, c); o > 0) all.push_back({ c, o });
    std::sort(all.begin(), all.end(), [](const One& p, const One& q) { return p.over < q.over; });
    const double area = w.grid.cell * w.grid.cell;
    double left = m3 / area, taken = 0;                            // in meters on one cell. The shallow ones first: what they lack comes from the others
    for (size_t i = 0; i < all.size() && left > 0; i++) {
        float d = 0;
        if (!w.deep(all[i].cell, &d)) continue;
        const double over = Over(w, b, all[i].cell, d), share = std::min(left / (double)(all.size() - i), over);
        const float to = share >= d ? 0.f : std::clamp((float)(d - share), 0.f, d);
        if (!(over > 0) || to == d || !w.set(all[i].cell, to)) continue;
        taken += (double)d - to; left -= (double)d - to;
    }
    return taken * area;
}

// ---- the routine
static bool Has(const uint8_t* p, size_t n, uint32_t number) {     // as four bytes of an instruction
    uint8_t b[4];
    memcpy(b, &number, 4);
    return std::search(p, p + n, b, b + 4) != p + n;
}
static bool Begins(const uint8_t* p, size_t n) {                   // it saves some registers and makes room, as every longer routine does
    size_t i = 0;
    int saved = 0;
    while (i + 8 < n && saved < 9) {
        if (p[i] == 0x41 && p[i + 1] >= 0x54 && p[i + 1] <= 0x57) i += 2;
        else if (p[i] == 0x53 || (p[i] >= 0x55 && p[i] <= 0x57)) i++;
        else break;
        saved++;
    }
    return saved >= 3 && i + 8 < n && p[i] == 0x48 && (p[i + 1] == 0x83 || p[i + 1] == 0x81) && p[i + 2] == 0xEC;
}
static bool Puts(const uint8_t* p, size_t n) {                     // a float goes to +0xC of something: where a queued cell keeps its depth
    for (size_t i = 0; i + 5 <= n; i++) {
        if (p[i] == 0xF3 && p[i + 1] == 0x0F && p[i + 2] == 0x11 && (p[i + 3] & 0xC0) == 0x40 && (p[i + 3] & 7) != 4 && p[i + 4] == 0x0C) return true;      // movss
        if (p[i] == 0xC5 && (p[i + 1] & 0x7F) == 0x7A && p[i + 2] == 0x11 && (p[i + 3] & 0xC0) == 0x40 && (p[i + 3] & 7) != 4 && p[i + 4] == 0x0C) return true;      // vmovss
    }
    return false;
}
bool SetsDepth(const uint8_t* code, size_t n, std::string* why) {
    std::string w;
    const auto lacks = [&](const char* s) { w += w.empty() ? "" : ", "; w += s; };
    const size_t head = std::min<size_t>(n, 0xA0);
    if (!Begins(code, n)) lacks("it does not begin like a routine that saves registers");
    if (!Has(code, head, 0x210)) lacks("it does not ask at once how many changes wait (+0x210)");
    if (!Has(code, head, 0x1FFFF) && !Has(code, head, 0x20000)) lacks("the limit of 131072 changes is not there");
    for (const uint32_t at : { 0x1F8u, 0x200u, 0x208u, 0x1E0u, 0x9Cu, 0xA4u }) if (!Has(code, n, at)) { char s[40]; snprintf(s, sizeof s, "no use of +0x%X", at); lacks(s); }
    if (!Puts(code, n)) lacks("no depth is put into a change (+0xC)");
    if (why) *why = w;
    return w.empty();
}
}
