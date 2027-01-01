// What all that is joined up and stands costs in the shops today. Economy adds that to the price of the land. No game calls: test/worth.cpp tries it
#pragma once
#include "pipes.h"
#include <functional>
#include <map>
#include <string>
#include <vector>

namespace worth {
using Goods = std::map<std::string, double>;                       // things of the shop, and how many of each. Of a pack also a part
extern const std::vector<std::string> STANDS;                      // what of ours counts when it stands on the map. Not the van, a trench box or the off-map boxes
struct Seen { std::string item; rope::V at; bool upright = true; double ground = 0; };      // at: the middle of its foot
Goods Standing(const std::vector<Seen>& seen);                     // upright on the ground or in it. Of a manhole also ring on ring, the top on those and the cover on that
void Pipes(const pipes::Book& book, Goods* out);                   // each piece, with the valves and meters
void Cable(double meters, Goods* out);
void Hung(const char* plan, Goods* out);                           // one of what hangs on poles: "util.bracket"
using Price = std::function<double(const char* item)>;             // dollars for one, below 0: nobody knows
double Sum(const Goods& goods, const Price& price);                // below 0: there is something, but nothing of it has a price
}
