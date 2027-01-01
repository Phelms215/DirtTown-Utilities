// A cable that is taken out of one bracket, and one whose building has moved
#include "../src/net/spans.h"
#include "check.h"
#include <cmath>
using namespace spans;
#define CHECK(x) Check(#x, x)
static double Long(const std::vector<V>& v) { double m = 0; for (size_t i = 0; i + 1 < v.size(); i++) m += rope::Far(v[i], v[i + 1]); return m; }
int main() {
    const auto ground = [](double x, double) { return x > 4 && x < 6 ? -.8 : 0.; };
    const V a{ 0, 6, 0 }, m{ 20, 7, 0 }, b{ 40, 6, 0 };
    const Span to{ rope::Far(a, m) * TIGHT, {} }, from{ rope::Far(m, b) * TIGHT, {} };
    Span s = Join(a, b, to, from, true, ground); CHECK(s.lies.empty() && std::fabs(s.meters - 40 * TIGHT) < 1e-9 && s.meters <= to.meters + from.meters);
    s = Join(a, { 14, 6, 14 }, { 14.1, {} }, { 14.1, {} }, true, ground); CHECK(std::fabs(s.meters - rope::Far(a, { 14, 6, 14 }) * TIGHT) < 1e-9);      // round a corner: the slack goes back on the reel
    s = Join(a, b, { 19, {} }, { 20, {} }, true, ground); CHECK(s.meters >= 40);
    // both ends low: it lies on the ground, down in the trench too, and what lay already stays as it lay
    const V low{ 0, 1, 0 }, end{ 10, 1, 0 };
    s = Join(low, end, { 6, {} }, { 6, {} }, false, ground); CHECK(s.lies.size() == 11 && s.lies.front().y == 1 && s.lies.back().y == 1 && std::fabs(s.lies[5].y + .77) < 1e-9 && std::fabs(s.meters - Long(s.lies)) < 1e-9);
    const std::vector<V> lay{ low, { 0, .03, 2 }, { 3, .03, 2 }, { 3, 3, 0 } };
    s = Join(low, end, { 9, lay }, { 8, {} }, false, ground); CHECK(s.lies[1].z == 2 && s.lies[2].x == 3 && s.lies.back().x == 10); for (size_t i = 1; i + 1 < s.lies.size(); i++) CHECK(s.lies[i].y < .1);
    s = Join(low, end, { 9, lay }, { 8, { { 3, 3, 0 }, { 4, .03, 0 }, end } }, false, ground); CHECK(s.lies.size() == 7 && s.lies[3].x > 3 && s.lies[4].x < 4 && s.lies[5].x == 4);
    // a building that grew
    Span h{ 40 * TIGHT, {} }; Follow(&h, a, b); CHECK(h.meters == 40 * TIGHT); Follow(&h, a, { 46, 9, 0 }); CHECK(std::fabs(h.meters - rope::Far(a, { 46, 9, 0 }) * TIGHT) < 1e-9);
    Span l{ Long(lay) + .5, lay }; Follow(&l, low, lay.back()); CHECK(l.meters == Long(lay) + .5); Follow(&l, low, { 3, 3, -4 }); CHECK(l.lies.size() == 4 && l.lies.back().z == -4 && std::fabs(l.meters - Long(l.lies) - .5) < 1e-9);
    return Done();
}
