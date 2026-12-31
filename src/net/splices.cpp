#include "splices.h"
#include <algorithm>

namespace splices {
const Color COLORS[LINES] = { { "Blue", 0x2F6FD6 }, { "Orange", 0xEE8A1D }, { "Green", 0x2E9E4B }, { "Brown", 0x8A5A32 }, { "Gray", 0x8C9299 }, { "White", 0xF4F4F0 } };

Sort Book::Of(uint32_t end) const { for (const auto& [id, sort] : ends) if (end && id == end) return sort; return NONE; }
const Cable* Book::Find(uint32_t cable) const { for (const Cable& c : cables) if (cable && c.id == cable) return &c; return nullptr; }
std::vector<uint32_t> Book::In(uint32_t box) const {
    std::vector<uint32_t> v;
    if (!box) return v;
    if (Of(box) == FED) v.push_back(TOWN);
    for (const Cable& c : cables) if (c.end[0] == box || c.end[1] == box) v.push_back(c.id);
    return v;
}
uint32_t Book::Other(uint32_t cable, uint32_t box) const { const Cable* c = Find(cable); return !c ? 0 : c->end[0] == box ? c->end[1] : c->end[0]; }
const Joined* Book::At(uint32_t box, uint32_t cable, int line) const {
    for (const Joined& j : joined) if (j.box == box) for (int i = 0; i < 2; i++) if (j.cable[i] == cable && j.line[i] == line) return &j;
    return nullptr;
}
bool Book::Join(uint32_t box, uint32_t a, int line_a, uint32_t b, int line_b, std::string* why) {
    const auto no = [&](const char* s) { if (why) *why = s; return false; };
    const Sort s = Of(box);
    if (s != BOX && s != FED) return no("There is no box to join them in");
    if (line_a < 0 || line_a >= LINES || line_b < 0 || line_b >= LINES) return no("There is no such line");
    const std::vector<uint32_t> in = In(box);
    if (std::find(in.begin(), in.end(), a) == in.end() || std::find(in.begin(), in.end(), b) == in.end()) return no("That cable does not end in this box");
    if (a == b) return no("Pick a line of another cable: these two are in the same one");
    Part(box, a, line_a); Part(box, b, line_b);
    joined.push_back({ box, { a, b }, { line_a, line_b } });
    return true;
}
bool Book::Part(uint32_t box, uint32_t cable, int line) {
    return std::erase_if(joined, [&](const Joined& j) { return j.box == box && ((j.cable[0] == cable && j.line[0] == line) || (j.cable[1] == cable && j.line[1] == line)); }) != 0;
}
int Book::Match(uint32_t box, uint32_t a, uint32_t b) {
    int n = 0;
    for (int i = 0; i < LINES; i++) if (!At(box, a, i) && !At(box, b, i)) n += Join(box, a, i, b, i);
    return n;
}
void Book::Drop(uint32_t cable) {
    if (!cable) return;
    std::erase_if(cables, [&](const Cable& c) { return c.id == cable; });
    std::erase_if(joined, [&](const Joined& j) { return j.cable[0] == cable || j.cable[1] == cable; });
}
void Book::DropBox(uint32_t box) {
    std::erase_if(joined, [&](const Joined& j) { return j.box == box; });
    std::erase_if(ends, [&](const auto& e) { return e.first == box; });
}

void Book::Flow() {
    lit.clear();
    std::vector<Line> next;
    const auto light = [&](const Line& l) { if (lit.insert(l).second) next.push_back(l); };
    for (const auto& [id, sort] : ends) if (sort == FED && !off.count(id)) for (int i = 0; i < LINES; i++) light({ id | FEED, i });
    while (!next.empty()) {
        const Line l = next.back();
        next.pop_back();
        for (const Joined& j : joined) if (const Sort s = Of(j.box); s == BOX || s == FED) for (int i = 0; i < 2; i++)
            if (Key(j.box, j.cable[i], j.line[i]) == l) light(Key(j.box, j.cable[!i], j.line[!i]));
    }
}
bool Book::Lit(uint32_t box, uint32_t cable, int line) const { return lit.count(Key(box, cable, line)) != 0; }
int Book::Count(uint32_t box, uint32_t cable) const { int n = 0; for (int i = 0; i < LINES; i++) n += Lit(box, cable, i); return n; }
bool Book::Has(uint32_t building) const {
    if (Of(building) != BUILDING || off.count(building)) return false;
    for (const uint32_t c : In(building)) if (Count(building, c)) return true;
    return false;
}
std::string Book::Why(uint32_t building) const {
    if (Has(building)) return "";
    if (off.count(building)) return "It is switched off";
    const std::vector<uint32_t> in = In(building);
    if (in.empty()) return "No data cable is connected to it";
    const uint32_t box = Other(in[0], building);
    if (!box) return "The other end of its cable is still on the reel";
    if (Of(box) == NONE) return "The box at the other end of its cable is gone";
    if (Of(box) == BUILDING) return "Its cable goes to another building, not to a box";
    int n = 0;
    for (int i = 0; i < LINES; i++) n += At(box, in[0], i) != nullptr;
    return n ? "Its lines are joined, but the cable they go on to carries no data" : "None of its lines is joined to anything in the box at the other end";
}
}
