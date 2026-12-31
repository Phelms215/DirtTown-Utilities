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
    return Done();
}
