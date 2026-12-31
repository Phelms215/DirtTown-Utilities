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
    int buildings = 0, mains = 0, legs = 0;
    for (const Place& p : all) {
        const std::string n = p.item + ": ";
        for (const auto& s : p.stub) if (s.there) { mains += s.gives; Check((n + "a stub lies 30 cm to 1 m down").c_str(), s.at[1] <= -.3 && s.at[1] >= -1); }
        for (const Leg& l : p.legs) { legs++; Check((n + "a leg goes up").c_str(), l.to[2] > l.from[2] + 2 && std::fabs(std::hypot(l.out[0], l.out[1], l.out[2]) - 1) < 1e-9); }
        if (!p.building) continue;
        buildings++;
        Check((n + "its data box hangs on its wall").c_str(), p.data && p.hook[1] < p.high && (p.out[0] == 1 ? std::fabs(p.box[0] - p.half[0]) < .01 && std::fabs(p.box[2]) < p.half[1] : p.out[2] == 1 && std::fabs(p.box[2] - p.half[1]) < .01 && std::fabs(p.box[0]) < p.half[0]));
        for (const auto& s : p.stub) Check((n + "pipe is joined 1 m out from it").c_str(), s.there && s.gives == (p.item == "util_offmap_receiver" && &s == &p.stub[pipes::SEWER]) && std::fabs(s.at[2]) >= p.half[1] + .99);
    }
    CHECK(buildings == 3 && mains == 6 && legs == 8 && all.size() == 10);
    CHECK(Good("[[place]]\nitem = \"a\"\ndata = [1, 2, 3]\n") && !Good("[[place]]\ntitle = \"a\"\n") && !Good("[[place]]\nitem = \"a\"\nis = \"tree\"\n") && !Good("[[place]]\nitem = \"a\"\nis = \"cabinet\"\n") && !Good("[[place]]\nitem = \"a\"\nwater = [1, 2]\n") && !Good("[[place]]\nitem = \"a\"\nlegs = [1, 2]\n") && !Good("[[place"));
    CHECK(Read("[[place]]\nitem = \"lp_house\"\ntitle = \"Mine\"\n", &all, &why) && all.size() == 10 && all.back().title == "Mine" && !all.back().data);      // a later one goes over it
    return Done();
}
