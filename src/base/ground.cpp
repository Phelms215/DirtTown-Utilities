#include "ground.h"
#include <algorithm>

namespace base {
static int Top(const Layer in[4]) { int t = 3; while (t > 0 && in[t].thick <= 0) t--; return t; }

double High(Land& land, At a) {
    Layer in[4];
    float base = 0;
    if (!land.Get(land.X(a), land.Z(a), in, &base)) return NONE;
    double h = base;
    for (const Layer& l : in) h += l.thick;
    return h;
}
int On(Land& land, At a, double* thick) {
    Layer in[4];
    float base = 0;
    if (thick) *thick = 0;
    if (!land.Get(land.X(a), land.Z(a), in, &base)) return -1;
    const Layer& l = in[Top(in)];
    if (l.thick <= 0) return -1;
    if (thick) *thick = l.thick;
    return l.material;
}
bool Raise(Land& land, At a, double by, int material) {
    Layer in[4];
    float base = 0;
    if (material < 0 || !(by > 0) || !land.Get(land.X(a), land.Z(a), in, &base)) return false;
    int flags[4];
    for (int i = 0; i < 4; i++) flags[i] = in[i].extra;            // these belong to the cell, not to the layer beside them
    flags[1] &= ~1;                                                // grass grows here: not through a slab or a road
    int t = Top(in);
    if (in[t].thick > 0 && in[t].material != material) {
        if (t == 3) {                                              // no layer is free: the two lowest become one
            in[1].thick += in[0].thick;
            for (int i = 0; i < 3; i++) in[i] = in[i + 1];
        } else t++;
        in[t].thick = 0;
    }
    in[t].material = material;
    in[t].thick = (float)(in[t].thick + by);
    for (int i = 0; i < 4; i++) in[i].extra = flags[i];
    return land.Set(land.X(a), land.Z(a), in);
}

double Depth(const Rect& a, const Rect& b) {
    struct Axis { double x, z; };
    const Axis axes[4] = { { std::cos(a.yaw), -std::sin(a.yaw) }, { std::sin(a.yaw), std::cos(a.yaw) },
                           { std::cos(b.yaw), -std::sin(b.yaw) }, { std::sin(b.yaw), std::cos(b.yaw) } };
    double least = 1e18;
    for (const Axis& n : axes) {
        const auto half = [&](const Axis& left, const Axis& ahead, const Rect& r) {
            return r.half_w * std::fabs(left.x * n.x + left.z * n.z) + r.half_l * std::fabs(ahead.x * n.x + ahead.z * n.z);
        };
        const double apart = std::fabs((b.x - a.x) * n.x + (b.z - a.z) * n.z);
        least = std::min(least, half(axes[0], axes[1], a) + half(axes[2], axes[3], b) - apart);
    }
    return least;
}
bool Covers(const Rect& r, double x, double z) {
    const double dx = x - r.x, dz = z - r.z, s = std::sin(r.yaw), c = std::cos(r.yaw);
    return std::fabs(dx * c - dz * s) <= r.half_w && std::fabs(dx * s + dz * c) <= r.half_l;
}
}
