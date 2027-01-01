// The data files: ours as it ships, and broken ones of others
#include "../src/base/file.h"
#include "../src/net/places.h"
#include "check.h"
#include <cmath>
using namespace places;
#define CHECK(x) Check(#x, x)
static bool Good(const char* t) { std::vector<Place> v; std::string why; return Read(t, &v, &why) && why.empty(); }
int main() {
    std::string text, why;
    std::vector<Place> all;
    CHECK(base::ReadFile("mod/dirttown_utilities.places.toml", &text) && Read(text, &all, &why)); if (!why.empty()) printf("%s\n", why.c_str());
    int buildings = 0, mains = 0, legs = 0, beams = 0;
    for (const Place& p : all) {
        const std::string n = p.item + ": ";
        for (const auto& s : p.stub) if (s.there) { mains += s.gives; const double down = s.at[1] - (p.what == BASIN ? .8 : 0); Check((n + "a stub lies 30 cm to 1 m down").c_str(), down <= -.3 && down >= -1); }
        for (const Leg& l : p.legs) if (l.beam) { beams++; Check((n + "a beam goes outwards, and up a little").c_str(), std::fabs(l.to[2]) > std::fabs(l.from[2]) + 2 && l.to[1] - l.from[1] < 1 && l.out[1] == 1); } else { legs++; Check((n + "a leg goes up").c_str(), l.to[2] > l.from[2] + 2 && std::fabs(std::hypot(l.out[0], l.out[1], l.out[2]) - 1) < 1e-9); }
        if (!p.building) continue;
        buildings++;
        Check((n + "its data box hangs on its wall").c_str(), p.data && p.hook[1] < p.high && (p.out[0] == 1 ? std::fabs(p.box[0] - p.half[0]) < .01 && std::fabs(p.box[2]) < p.half[1] : p.out[2] == 1 && std::fabs(p.box[2] - p.half[1]) < .01 && std::fabs(p.box[0]) < p.half[0]));
        for (const auto& s : p.stub) Check((n + "pipe is joined 1 m out from it").c_str(), s.there && s.gives == (p.item == "util_offmap_receiver" && &s == &p.stub[pipes::SEWER]) && std::fabs(s.at[2]) >= p.half[1] + .99);
    }
    CHECK(buildings == 3 && mains == 6 && legs == 12 && beams == 4 && all.size() == 15);
    for (const Place& p : all) { if (p.item == "util_gas_regulator") CHECK(p.what == STATION && p.stub[pipes::GAS].there && p.out_[pipes::GAS].there && !p.stub[pipes::GAS].gives && !p.building); if (p.item == "util_handhole") CHECK(p.what == HANDHOLE && p.data); if (p.item == "util_catch_basin") CHECK(p.what == BASIN && p.stub[pipes::SEWER].there); }
    CHECK(!Good("[[place]]\nitem = \"a\"\nis = \"handhole\"\n") && !Good("[[place]]\nitem = \"a\"\nbeams = [1, 2]\n") && !Good("[[place]]\nitem = \"a\"\ngas = [1, 2, 3]\ngas_out = [1, 2, 3]\n") && !Good("[[place]]\nitem = \"a\"\nis = \"station\"\ngas_out = [1, 2, 3]\n"));
    CHECK(Good("[[place]]\nitem = \"a\"\ndata = [1, 2, 3]\n") && !Good("[[place]]\ntitle = \"a\"\n") && !Good("[[place]]\nitem = \"a\"\nis = \"tree\"\n") && !Good("[[place]]\nitem = \"a\"\nis = \"cabinet\"\n") && !Good("[[place]]\nitem = \"a\"\nwater = [1, 2]\n") && !Good("[[place]]\nitem = \"a\"\nlegs = [1, 2]\n") && !Good("[[place"));
    CHECK(Read("[[place]]\nitem = \"lp_house\"\ntitle = \"Mine\"\n", &all, &why) && all.size() == 15 && all.back().title == "Mine" && !all.back().data);      // a later one goes over it
    return Done();
}
