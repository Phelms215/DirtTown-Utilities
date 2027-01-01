#include "plans.h"
#include <algorithm>
#include <cmath>

namespace plans {
static const looks::Look POST{ { -.05, .05, 0, 1.05, -.05, .05, 8 }, { -.09, .09, .95, 1.1, -.09, .09, 8 }, { -.25, .25, 0, .2, -.25, .25 } };
static const looks::Look VALVE{ { -.13, .13, 0, .06, -.13, .13, 8 }, { -.02, .02, .06, .5, -.02, .02, 6 } };      // its lid, and a rod so that one finds it
static const looks::Look METER{ { -.03, .03, 0, .7, -.25, -.19, 6 }, { -.03, .03, 0, .7, .19, .25, 6 }, { -.14, .14, .55, .95, -.2, .2 }, { .14, .17, .68, .84, -.09, .09 } };
static const looks::Look BOXES{ { -.4, .4, 0, .16, -.3, .3 }, { -.38, .38, .16, 2, -.28, .28 }, { -.585, -.515, 1.86, 3.1, -.035, .035, 8 }, { -.55, -.38, 1.86, 1.93, -.035, .035 } };
static const std::vector<Sort> SORTS{
    // data
    { HANG, "util.bracket", "Data bracket", "Holds the data cable on a pole. Click on the pole.", "util_data", "data/supports", "util_pole_bracket", 0, { { -.04, .04, 0, .22, .1, .4 }, { -.06, .06, 0, .3, .1, .16 } }, 6.2, "util_pole_bracket" },
    { STAND, "util.traffic_cabinet", "Traffic box", "The town's data comes up in it. Cables go from here to the buildings.", "util_data", "data/equipment", "util_traffic_cabinet", 0, { { -.45, .45, 0, .15, -.35, .35 }, { -.4, .4, .15, 1.6, -.3, .3 }, { -.44, .44, 1.6, 1.68, -.34, .34 } }, 0, "util_traffic_cabinet" },
    { HANG, "util.pole_cabinet", "Traffic box on a pole", "Where cables are joined, at chest height. Click on the pole.", "util_data", "data/equipment", "util_pole_cabinet", 0, { { -.3, .3, 0, 1.1, .14, .5 } }, .8, "util_pole_cabinet" },
    { HANG, "util.service_loop", "Service loop", "Spare cable and a splice box high on a pole, to join cables up there. Click on the pole.", "util_data", "data/accessories", "util_service_loop", 0, { { -1.5, 1.5, .4, .46, .2, .26 }, { -.45, .45, .1, .32, .15, .35 }, { -1.5, -1.1, .05, .6, .2, .24 }, { 1.1, 1.5, .05, .6, .2, .24 } }, 5.6, "util_service_loop" },
    { HANG, "util.street_light", "Street light", "Hangs on a pole that has power. Click on the pole.", "util_data", "power/accessories, data/accessories", "util_street_light", 0, { { -.04, .04, 0, .35, .1, .2 }, { -.03, .03, .3, .36, .1, 1.7 }, { -.13, .13, .28, .42, 1.6, 2.2 } }, 7.2, "util_street_light" },
    { STAND, "util.handhole", "Handhole", "A box in the ground with a lid, where buried cables end and are joined.", "util_data", "data/accessories", "util_handhole", 0, { { -.34, .34, 0, .06, -.25, .25 }, { -.3, .3, .06, .08, -.21, .21 } }, 0, "util_handhole" },
    { SPAN, "util.data_span", "Data cable, overhead", "From pole to pole, 80 m at most. It may begin and end at a traffic box or a building.", "util_data", "data/lines", "util_data_reel", 600, {} },
    { LINE, "util.data_line", "Data cable, buried", "Lies in a trench. Click along its way.", "util_data", "data/lines", "util_data_reel", 600, {} },
    // all of them
    { STAND, "util.offmap_source", "Off-map source", "Brings power, data, water and gas onto the map and takes the sewer away.", "util_data", "power/equipment, data/equipment, water/equipment, gas/equipment", "util_offmap_source", 0, BOXES, 0, "util_offmap_source" },
    { STAND, "util.offmap_receiver", "Off-map receiver", "Stands for whoever is served beyond the edge of the map.", "util_data", "power/equipment, data/equipment, water/equipment, gas/equipment", "util_offmap_receiver", 0, BOXES, 0, "util_offmap_receiver" },
    { STAND, "util.trench_box", "Trench box", "Keeps the sides of a deep trench up while you work in it.", "util_water", "water/supports, gas/supports, data/supports", "util_trench_box", 0, { { -.6, -.5, 0, 2, -1.5, 1.5 }, { .5, .6, 0, 2, -1.5, 1.5 }, { -.5, .5, .5, .6, -1.2, -1.1 }, { -.5, .5, .5, .6, 1.1, 1.2 }, { -.5, .5, 1.5, 1.6, -1.2, -1.1 }, { -.5, .5, 1.5, 1.6, 1.1, 1.2 } }, 0, "util_trench_box" },
    // water and sewer
    { STAND, "util.hydrant", "Fire hydrant", "Stands on the town's water main. Water pipe begins here.", "util_water", "water/equipment", "util_fire_hydrant", 0, { { -.18, .18, 0, .08, -.18, .18, 8 }, { -.12, .12, .08, .7, -.12, .12, 8 }, { -.15, .15, .7, .78, -.15, .15, 8 }, { -.08, .08, .78, .92, -.08, .08, 8 }, { -.24, .24, .48, .62, -.06, .06 } }, 0, "util_fire_hydrant" },
    { STAND, "util.manhole", "Manhole", "Stands on the town's sewer main. Sewer pipe ends here.", "util_water", "water/equipment", "util_manhole_ring", 0, { { -.5, .5, 0, .12, -.5, .5, 12 }, { -.36, .36, .12, .16, -.36, .36, 12 } }, 0, "util_manhole_ring" },
    { STAND, "util.water_valve", "Water shutoff valve", "Goes into the pipe under it. Its lid is level with the ground.", "util_water", "water/accessories", "util_water_valve", 0, VALVE, 0, "util_water_valve" },
    { STAND, "util.water_meter", "Water meter", "Goes where the pipe comes to the building.", "util_water", "water/accessories", "util_water_meter", 0, METER, 0, "util_water_meter" },
    { STAND, "util.catch_basin", "Catch basin", "Goes into the ground beside a road or on a lot. Sewer pipe leads away from it.", "util_water", "water/accessories", "util_catch_basin", 0, { { -.45, .45, 0, .08, -.35, .35 }, { -.36, .36, .08, .1, -.26, .26 } }, 0, "util_catch_basin" },
    { LINE, "util.water_pipe", "Water pipe", "From a hydrant or a source to a building, in a trench with 30 cm of dirt over it.", "util_water", "water/lines", "util_water_pipe", 3, {} },
    { LINE, "util.sewer_pipe", "Sewer pipe", "From a building to a manhole or a source, in a trench with 30 cm of dirt over it.", "util_water", "water/lines", "util_sewer_pipe", 3, {} },
    // gas
    { STAND, "util.gas_main", "Gas main", "The post that marks the town's gas main. Gas pipe begins here.", "util_gas", "gas/equipment", "util_gas_main", 0, POST, 0, "util_gas_main" },
    { STAND, "util.gas_regulator", "Regulator station", "Goes between the gas main and the pipe of the street. Gas works without one as well.", "util_gas", "gas/equipment", "util_gas_regulator", 0, { { -.6, .6, 0, .12, -.9, .9 }, { -.06, .06, .12, .68, -.78, -.66, 8 }, { -.06, .06, .12, .68, .66, .78, 8 }, { -.06, .06, .56, .68, -.66, .66 }, { -.2, .2, .74, 1.04, .06, .46, 8 } }, 0, "util_gas_regulator" },
    { STAND, "util.gas_valve", "Gas shutoff valve", "Goes into the pipe under it. Its lid is level with the ground.", "util_gas", "gas/accessories", "util_gas_valve", 0, VALVE, 0, "util_gas_valve" },
    { STAND, "util.gas_meter", "Gas meter", "Goes where the pipe comes to the building.", "util_gas", "gas/accessories", "util_gas_meter", 0, METER, 0, "util_gas_meter" },
    { LINE, "util.gas_pipe", "Gas pipe", "From a gas main or a source to a building, in a trench with 30 cm of dirt over it.", "util_gas", "gas/lines", "util_gas_pipe", 3, {} },
};
const std::vector<Sort>& All() { return SORTS; }
const Sort* Of(const std::string& type) { for (const Sort& s : SORTS) if (type == s.type) return &s; return nullptr; }
const std::vector<Tab>& Tabs() {
    static const std::vector<Tab> v{ { "data", "Data", 50 }, { "data/supports", "Supports", 1 }, { "data/equipment", "Equipment", 2 }, { "data/lines", "Cable", 3 }, { "data/accessories", "Accessories", 4 },
        { "water", "Water", 60 }, { "water/supports", "Supports", 1 }, { "water/equipment", "Equipment", 2 }, { "water/lines", "Pipe", 3 }, { "water/accessories", "Accessories", 4 },
        { "gas", "Gas", 70 }, { "gas/supports", "Supports", 1 }, { "gas/equipment", "Equipment", 2 }, { "gas/lines", "Pipe", 3 }, { "gas/accessories", "Accessories", 4 } };
    return v;
}
std::vector<V> Span(V a, V b, int parts) {
    std::vector<V> v; const double sag = .02 * std::hypot(b.x - a.x, b.z - a.z);
    for (int i = 0; i <= std::max(1, parts); i++) { const double t = (double)i / std::max(1, parts); v.push_back({ a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t - 4 * sag * t * (1 - t), a.z + (b.z - a.z) * t }); }
    return v;
}
bool Along(V a, V b, const std::vector<std::vector<V>>& laid, double within) {
    const double l = std::hypot(b.x - a.x, b.z - a.z); if (l < .1) return false;
    const int n = std::max(4, (int)std::ceil(l / within));
    for (int i = 0; i <= n; i++) {
        const double t = (double)i / n, x = a.x + (b.x - a.x) * t, z = a.z + (b.z - a.z) * t; bool near_ = false;
        for (const auto& w : laid) for (size_t k = 0; k + 1 < w.size() && !near_; k++) {
            const double ux = w[k + 1].x - w[k].x, uz = w[k + 1].z - w[k].z, q = std::clamp(((x - w[k].x) * ux + (z - w[k].z) * uz) / std::max(1e-9, ux * ux + uz * uz), 0., 1.);
            near_ = std::hypot(w[k].x + ux * q - x, w[k].z + uz * q - z) < within;
        }
        if (!near_) return false;
    }
    return true;
}
}
