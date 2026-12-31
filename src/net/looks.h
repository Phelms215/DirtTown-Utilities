// What Planner shows of something that is no plain box: a few blocks and round posts, in its own space, x to the left, y up, z forward. No game calls
#pragma once
#include "../../third_party/planner/planner.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace looks {
struct Block { double x0, x1, y0, y1, z0, z1; int round = 0; };    // round: a post with that many sides. x0 to x1 is how thick, around the middle of z0 to z1
using Look = std::vector<Block>;
inline int Faces(const Look& look, PlanFace* out, int most) {
    int n = 0;
    const auto quad = [&](PlanPoint a, PlanPoint b, PlanPoint c, PlanPoint d) { if (n < most) out[n++] = { { a, b, c, d } }; };
    for (const Block& b : look) {
        if (b.round > 2) {
            const double cx = (b.x0 + b.x1) / 2, cz = (b.z0 + b.z1) / 2, r = (b.x1 - b.x0) / 2;
            const auto at = [&](int i, double y) { const double t = 6.283185307179586 * (i + .5) / b.round; return PlanPoint{ cx + r * std::cos(t), y, cz + r * std::sin(t) }; };
            for (int i = 0; i < b.round; i++) quad(at(i, b.y0), at(i + 1, b.y0), at(i + 1, b.y1), at(i, b.y1));
            for (int i = 1; i + 1 < b.round; i += 2) quad(at(0, b.y1), at(i, b.y1), at(i + 1, b.y1), at(i + 2 < b.round ? i + 2 : i + 1, b.y1));
            continue;
        }
        for (double z : { b.z0, b.z1 }) quad({ b.x0, b.y0, z }, { b.x1, b.y0, z }, { b.x1, b.y1, z }, { b.x0, b.y1, z });
        for (double x : { b.x0, b.x1 }) quad({ x, b.y0, b.z0 }, { x, b.y0, b.z1 }, { x, b.y1, b.z1 }, { x, b.y1, b.z0 });
        for (double y : { b.y0, b.y1 }) if (y > b.y0 || b.y0 > .02) quad({ b.x0, y, b.z0 }, { b.x0, y, b.z1 }, { b.x1, y, b.z1 }, { b.x1, y, b.z0 });
    }
    return n;
}
inline void Sizes(const Look& look, float* w, float* l, float* h) {      // the box around it, with its middle where the thing has its own
    double x = 0, y = 0, z = 0;
    for (const Block& b : look) { x = std::max({ x, -b.x0, b.x1 }); y = std::max(y, b.y1); z = b.round ? std::max(z, (b.x1 - b.x0) / 2 + std::fabs(b.z0 + b.z1) / 2) : std::max({ z, -b.z0, b.z1 }); }
    *w = (float)(2 * x); *l = (float)(2 * z); *h = (float)y;
}
}
