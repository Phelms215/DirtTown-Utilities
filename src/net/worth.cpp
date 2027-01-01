#include "worth.h"
#include "plans.h"
#include <cmath>

namespace worth {
static const std::string RING = "util_manhole_ring", TOP = "util_manhole_top", COVER = "util_manhole_cover";
const std::vector<std::string> STANDS{ "util_traffic_cabinet", "util_handhole", "util_fire_hydrant", "util_catch_basin", "util_gas_main", "util_gas_regulator", RING, TOP, COVER };
constexpr double OVER_GROUND = .35, RING_HIGH = .6, TOP_HIGH = .45, ASIDE = .25, OFF = .12;      // m. How high a ring is, and how high the cover lies in the top, is in figures.toml too
Goods Standing(const std::vector<Seen>& seen) {
    std::vector<char> in(seen.size(), 0);
    for (size_t i = 0; i < seen.size(); i++) { const Seen& s = seen[i]; in[i] = s.upright && s.item != TOP && s.item != COVER && s.at.y - s.ground < OVER_GROUND; }
    for (bool more = true; more;) {                                // what stands on one that counts
        more = false;
        for (size_t i = 0; i < seen.size(); i++) if (const Seen& s = seen[i]; !in[i] && s.upright && (s.item == RING || s.item == TOP || s.item == COVER)) for (size_t k = 0; k < seen.size(); k++) {
            const Seen& o = seen[k];
            if (!in[k] || o.item != (s.item == COVER ? TOP : RING) || std::hypot(s.at.x - o.at.x, s.at.z - o.at.z) > ASIDE || std::fabs(s.at.y - o.at.y - (s.item == COVER ? TOP_HIGH : RING_HIGH)) > OFF) continue;
            in[i] = more = true;
            break;
        }
    }
    Goods g;
    for (size_t i = 0; i < seen.size(); i++) if (in[i]) g[seen[i].item]++;
    return g;
}
static void Add(const char* plan, double many, Goods* out) { if (const plans::Sort* s = plans::Of(plan)) (*out)[s->item] += many; }
void Pipes(const pipes::Book& b, Goods* out) {
    static const char* const PIPE[] = { "util.water_pipe", "util.sewer_pipe", "util.gas_pipe" };
    for (const pipes::Pipe& p : b.pipes) Add(PIPE[p.kind], 1, out);      // a shorter one is cut from a whole one, and nothing is left of that
    for (const pipes::Valve& v : b.valves) if (const pipes::Pipe* p = b.Find(v.pipe)) Add(p->kind == pipes::GAS ? "util.gas_valve" : "util.water_valve", 1, out);
    for (const pipes::Meter& m : b.meters) Add(m.kind == pipes::GAS ? "util.gas_meter" : "util.water_meter", 1, out);
}
void Cable(double meters, Goods* out) { if (const plans::Sort* s = plans::Of("util.data_line"); s && meters > 0) Add(s->type, meters / s->each, out); }
void Hung(const char* plan, Goods* out) { Add(plan, 1, out); }
double Sum(const Goods& goods, const Price& price) {
    double sum = 0;
    bool known = goods.empty();
    for (const auto& [item, many] : goods) if (const double d = price(item.c_str()); d >= 0) { sum += d * many; known = true; }
    return known ? sum : -1;
}
}
