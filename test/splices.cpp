// Which line goes on to which, and who has data
#include "../src/net/splices.h"
#include "check.h"
using namespace splices;
#define CHECK(x) Check(#x, x)
int main() {
    // town box 1 -- cable 10 -- loop 2 -- cable 11 -- house 3; cable 12 from the loop to house 4
    Book b;
    b.cables = { { 10, { 1, 2 } }, { 11, { 2, 3 } }, { 12, { 4, 2 } } };
    b.ends = { { 1, FED }, { 2, BOX }, { 3, BUILDING }, { 4, BUILDING } };
    b.Flow();
    CHECK(!b.Has(3) && !b.Has(4) && !b.Why(3).empty() && b.Lit(1, TOWN, 0) && b.Count(1, TOWN) == LINES);
    CHECK(b.In(1).size() == 2 && b.In(1)[0] == TOWN && b.In(2).size() == 3 && b.Other(10, 1) == 2 && b.Other(12, 2) == 4);
    std::string why;
    CHECK(b.Join(1, TOWN, 0, 10, 3)); b.Flow(); CHECK(b.Lit(2, 10, 3) && !b.Lit(2, 10, 0) && !b.Has(3));      // any color goes on to any
    CHECK(b.Join(2, 10, 3, 11, 5)); b.Flow(); CHECK(b.Has(3) && b.Why(3).empty() && !b.Has(4) && b.Count(2, 11) == 1);
    CHECK(!b.Join(2, 10, 1, 10, 1, &why)); CHECK(!b.Join(2, 10, 1, 99, 1, &why)); CHECK(!b.Join(2, 10, 9, 11, 1, &why)); CHECK(!b.Join(1, 11, 1, 10, 1, &why)); CHECK(!why.empty());
    CHECK(b.Join(2, 10, 3, 12, 0)); b.Flow(); CHECK(!b.Has(3) && b.Has(4));      // a line goes one way only: the other comes apart
    CHECK(b.joined.size() == 2 && !b.At(2, 11, 5) && b.At(2, 12, 0));
    CHECK(b.Part(2, 12, 0) && !b.Part(2, 12, 0)); b.Flow(); CHECK(!b.Has(4));
    CHECK(b.Match(1, TOWN, 10) == 4);                              // blue is taken here, brown there
    CHECK(b.Match(2, 10, 11) == LINES); b.Flow(); CHECK(b.Has(3));
    // a second town box at the far end of a ring does no harm
    b.ends.push_back({ 5, FED }); b.cables.push_back({ 13, { 2, 5 } }); CHECK(b.Match(5, TOWN, 13) == LINES); b.Join(2, 13, 0, 12, 0); b.Flow(); CHECK(b.Has(4) && b.Has(3));
    b.cables.push_back({ 14, { 2, 0 } }); b.Flow(); CHECK(b.In(2).size() == 5 && b.Other(14, 2) == 0);      // its reel is still being walked
    b.Drop(10); b.Flow(); CHECK(!b.Find(10) && !b.Has(3) && b.Has(4)); for (const Joined& j : b.joined) CHECK(j.cable[0] != 10 && j.cable[1] != 10);
    b.DropBox(2); b.Flow(); CHECK(!b.Has(4)); for (const Joined& j : b.joined) CHECK(j.box != 2);
    return Done();
}
