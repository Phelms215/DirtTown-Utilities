// Pipe from a main to a building: what fits, what is covered, what works
#include "../src/net/pipes.h"
#include "check.h"
#include <cmath>
using namespace pipes;
#define CHECK(x) Check(#x, x)
int main() {
    double trench = -.8;                                           // along z at x 0, from -1 to 11; and a branch along x at z 5
    const auto ground = [&](double x, double z) { return (std::fabs(x) < .5 && z > -1 && z < 11) || (std::fabs(z - 5) < .5 && x > 0 && x < 9) ? trench : 0.; };
    const double y = -.7;
    Book b;
    const uint32_t main_ = b.Stub(WATER, 7, { 0, y, 0 }, true), house = b.Stub(WATER, 8, { 0, y, 9.4 }, false), sewer = b.Stub(SEWER, 8, { 1, y, 9.4 }, false);
    CHECK(main_ && house && sewer && b.Stub(WATER, 7, { 0, y, 0 }, true) == main_ && b.joints.size() == 3);
    CHECK(b.Why(house, b.Works(house, ground)) == "No pipe is connected to it");
    CHECK(b.No(WATER, main_, { 0, y, 3 }, ground).empty()); CHECK(!b.No(SEWER, main_, { 0, y, 3 }, ground).empty()); CHECK(!b.No(WATER, main_, { 0, y, 4 }, ground).empty()); CHECK(!b.No(WATER, main_, { 0, y, .1 }, ground).empty());
    CHECK(!b.No(WATER, main_, { 3, y, 0 }, ground).empty()); CHECK(!b.No(WATER, main_, { 0, y + 2.4, 1 }, ground).empty());
    const auto end = [&] { return b.pipes.back().end[1]; };
    const uint32_t p1 = b.Lay(WATER, main_, { 0, y, 3 }), j1 = end(), p2 = b.Lay(WATER, j1, { 0, y, 5 }), j2 = end(), p3 = b.Lay(WATER, j2, { 0, y, 8 }), j3 = end();
    CHECK(p1 && p2 && p3); CHECK(!b.No(WATER, main_, { 0, y, 3 }, ground).empty()); CHECK(!b.No(WATER, j1, { 0, y, 1 }, ground).empty());
    CHECK(b.What(j1) == COUPLING && b.What(j3) == CAP && b.What(main_) == COUPLING && b.What(house) == CAP);
    CHECK(b.No(WATER, j2, { 3, y, 5 }, ground).empty()); const uint32_t side = b.Lay(WATER, j2, { 3, y, 5 }); CHECK(b.What(j2) == TEE); CHECK(!b.No(WATER, j2, { -3, y, 5 }, ground).empty());
    CHECK(b.Why(house, b.Works(house, ground)) == "No pipe is connected to it"); const uint32_t last = b.Close(WATER, j3, house); CHECK(last && !b.Close(WATER, j3, house) && !b.Close(WATER, j3, sewer));
    Book::State s = b.Works(house, ground); CHECK(!s.has && s.joined && s.open == 4); trench = 0; s = b.Works(house, ground); CHECK(s.has && b.Why(house, s).empty());
    trench = -.5; CHECK(!b.Works(house, ground).has); trench = 0;  // 20 cm over it are not enough
    b.Take(p2); CHECK(!b.Works(house, ground).has && b.Why(house, b.Works(house, ground)) == "Its pipe does not lead to a main yet"); CHECK(b.Of(j1) && b.Of(j2));
    b.Take(side); b.Take(p3); CHECK(!b.Of(j2)); b.Take(last); CHECK(!b.Of(j3) && b.Of(house));
    const uint32_t e = b.Lay(WATER, j1, { 2.9, y, 3.5 }); CHECK(e && b.What(j1) == ELBOW);
    b.Stub(WATER, 7, { 5, y, 0 }, true); CHECK(b.Of(main_) && !b.Of(main_)->gives); CHECK(b.joints.size() == 6);      // the main was moved away: a new stub, and the old end stays with its pipe
    b.Gone(8); CHECK(!b.Of(house) && !b.Of(sewer));
    b.pipes.push_back({ 99, { j1, 12345 }, WATER }); b.Tidy(); CHECK(!b.Find(99) && b.next > 1);

    // ---- valves, meters and a regulator station, along a street that is turned 30 degrees
    const double c = std::cos(.5236), n = std::sin(.5236);
    double hill = -.8;
    const auto flat = [&](double, double) { return hill; };
    const auto at = [&](double m, double side = 0) { return V{ m * c + side * n, y, m * n - side * c }; };
    Book g;
    const uint32_t gm = g.Stub(GAS, 1, at(0), true), in = g.Stub(GAS, 2, at(6), false, 0, true), out = g.Stub(GAS, 2, at(9), false, 1, true), shop = g.Stub(GAS, 3, at(15), false);
    CHECK(in != out && g.Stub(GAS, 2, at(9), false, 1, true) == out && g.Stub(GAS, 2, at(6), false, 0, true) == in && g.joints.size() == 4);
    const auto to = [&] { return g.pipes.back().end[1]; };
    const uint32_t q3 = g.Lay(GAS, out, at(12)), q4 = g.Close(GAS, to(), shop); CHECK(q3 && q4);
    CHECK(g.Why(shop, g.Works(shop, flat)).find("regulator station") != std::string::npos); CHECK(g.Why(out, g.Works(out, flat)) == "Its pipe does not lead to a main yet");
    const uint32_t q1 = g.Lay(GAS, gm, at(3)), q2 = g.Close(GAS, to(), in); CHECK(q1 && q2);
    CHECK(!g.Works(shop, flat).has && g.Works(shop, flat).joined); hill = 0; CHECK(g.Works(shop, flat).has && g.Works(in, flat).has && g.Works(out, flat).has);
    double m = 1.5; CHECK(g.NoValve(q1, &m).empty() && m == 1.5); const uint32_t v1 = g.SetValve(q1, 1.5, 0); CHECK(v1 && g.On(q1) && !g.On(q2)); CHECK(rope::Far(g.Place(*g.On(q1)), at(1.5)) < 1e-9);
    CHECK(g.Works(shop, flat).has); CHECK(g.Turn(v1)); { const Book::State w = g.Works(shop, flat); CHECK(!w.has && w.valve && g.Why(shop, w) == "The gas shutoff valve on its pipe is shut"); } CHECK(!g.Turn(v1) && g.Works(shop, flat).has); CHECK(!g.Turn(999));
    m = 1.6; CHECK(g.NoValve(q1, &m).empty() && m == 2); m = -4; CHECK(g.NoValve(q1, &m).empty() && std::fabs(m - .3) < 1e-9); m = 9; CHECK(g.NoValve(q1, &m).empty() && std::fabs(m - 2.7) < 1e-9);      // off the ends, and off the other
    CHECK(!g.Take(q1) && g.Find(q1)); 
    // a second way round a shut valve: it has it all the same
    g.Turn(v1); const uint32_t r1 = g.Lay(GAS, g.Find(q1)->end[1], at(3, 2)); CHECK(r1); const uint32_t gm2 = g.Stub(GAS, 5, at(3, 4.5), true); CHECK(g.Close(GAS, to(), gm2) && g.Works(shop, flat).has); g.off = { 5 }; { const Book::State w = g.Works(shop, flat); CHECK(!w.has && w.valve); } g.off = {}; g.Gone(5); g.Turn(v1);
    CHECK(!g.SetMeter(0, GAS) && !g.SetMeter(3, SEWER)); const uint32_t mm = g.SetMeter(3, GAS); CHECK(mm && !g.SetMeter(3, GAS) && g.SetMeter(3, WATER) && g.MeterOn(3, GAS)->id == mm);
    { Book t = g; t.Tidy(); CHECK(t.valves.size() == 1 && t.meters.size() == 2 && t.next > mm); t.valves.push_back({ 500, 4711, 1, 0 }); t.valves.push_back({ 501, q2, 40, 0 }); t.meters.push_back({ 502, 3, GAS }); t.Tidy(); CHECK(t.valves.size() == 1 && t.meters.size() == 2); CHECK(t.TakeValve(v1) && t.Take(q1) && !t.TakeValve(v1) && t.TakeMeter(mm) && !t.TakeMeter(mm)); }
    { Book t = g; t.Gone(2); CHECK(!t.Works(shop, flat).has && t.Of(in) && !t.Of(in)->through); t.Gone(3); CHECK(t.meters.empty()); }      // the station is lifted out: its pipes stay
    // a building of another mod that grows: its stub goes along, or stays with its pipe
    { Book t = g; const V near_ = at(15.15, .4), far_ = at(20); CHECK(t.Stub(GAS, 3, near_, false, 0, false, 12) == shop && rope::Far(t.Of(shop)->at, near_) < 1e-9 && t.Works(shop, flat).has);
      CHECK(t.Stub(GAS, 3, far_, false, 0, false, 12) == shop && rope::Far(t.Of(shop)->at, near_) < 1e-9 && t.Works(shop, flat).has); CHECK(t.Stub(GAS, 3, at(40), false, 0, false, 12) != shop && !t.Of(shop)->on); }
    { Book t = g; t.Off(3, GAS); CHECK(t.Of(shop) && !t.Of(shop)->on); }
    CHECK(Beside({ 0, -.7, 5 }, 0, 1, [](double x, double) { return std::fabs(x) < .5 ? -.8 : x > 0 ? 0. : 1.2; }) == 0);      // the dirt lies on one side: the other counts
    CHECK(std::fabs(Beside({ 0, -.7, 5 }, 0, 1, [](double, double) { return -.8; }) - 0) < 1e-9);
    return Done();
}
