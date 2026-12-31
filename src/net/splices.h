// Data: cables with colored lines, the boxes they end in, and which line is joined to which in there. The town's own line comes up in a
// traffic box on the ground. A building has data when one of the lines of its cable leads back to the town. No game calls: test/splices.cpp tries it.
#pragma once
#include <cstdint>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace splices {
constexpr int LINES = 6;                                           // in every cable
constexpr uint32_t TOWN = 0;                                       // in a box: the town's line, which is there as if it were a cable
struct Color { const char* name; uint32_t rgb; };
extern const Color COLORS[LINES];                                  // in the order real cables have them

struct Cable { uint32_t id = 0, end[2] = {}; };                    // the boxes or buildings it ends in. The second is 0 while its reel is still being walked
struct Joined { uint32_t box = 0, cable[2] = {}; int line[2] = {}; };
enum Sort { NONE, BOX, FED, BUILDING };                            // FED: a box with the town's line in it

struct Book {
    std::vector<Cable> cables;
    std::vector<Joined> joined;
    std::vector<std::pair<uint32_t, Sort>> ends;                   // every box and building there is now

    std::set<uint32_t> off;                                        // of those, what is switched off: nothing comes out of it, and it takes nothing

    Sort Of(uint32_t end) const;
    const Cable* Find(uint32_t cable) const;
    std::vector<uint32_t> In(uint32_t box) const;                  // the cables that end there, the town's line first when it has one
    uint32_t Other(uint32_t cable, uint32_t box) const;            // where it goes from there. 0: nowhere yet
    const Joined* At(uint32_t box, uint32_t cable, int line) const;      // null: that line ends there
    // Joins two lines in a box. What they were joined to before comes apart. false: `why` says why not
    bool Join(uint32_t box, uint32_t a, int line_a, uint32_t b, int line_b, std::string* why = nullptr);
    bool Part(uint32_t box, uint32_t cable, int line);             // false: it was not joined
    int Match(uint32_t box, uint32_t a, uint32_t b);               // blue to blue and so on, where both are free. How many
    void Drop(uint32_t cable);                                     // it is taken away, with all that was joined to it
    void DropBox(uint32_t box);

    void Flow();                                                   // works out where the town's lines get to. After anything changed
    bool Lit(uint32_t box, uint32_t cable, int line) const;
    int Count(uint32_t box, uint32_t cable) const;                 // of its lines that carry data
    bool Has(uint32_t building) const;
    std::string Why(uint32_t building) const;                      // it has none: what is missing, for the player. "" when it has
private:
    using Line = std::pair<uint32_t, int>;                         // of a cable. The town's line in box b goes by b | FEED
    static constexpr uint32_t FEED = 0x80000000u;
    static Line Key(uint32_t box, uint32_t cable, int line) { return { cable == TOWN ? box | FEED : cable, line }; }
    std::set<Line> lit;
};
}
