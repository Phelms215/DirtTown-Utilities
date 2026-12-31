// What of ours can be planned in Planner: data, water and gas. Its places in Planner's menu, its looks, what it takes, and when a planned line counts as laid. No game calls
#pragma once
#include "looks.h"
#include "rope.h"
#include <string>
#include <vector>

namespace plans {
using rope::V;
// STAND: on the ground. HANG: on a pole. LINE: along the ground, as one walks it. SPAN: from pole to pole
enum How { STAND, HANG, LINE, SPAN };
struct Sort {
    How how;
    const char *type, *title, *about, *section, *tabs;
    const char* item; double each;                                 // what it takes: one, or one for every `each` meters of a line
    looks::Look look;
    double up = 0;                                                 // HANG: m over the ground
    const char* set = nullptr;                                     // the item that stands there when it is built. Null: nothing builds it yet
};
const std::vector<Sort>& All();
const Sort* Of(const std::string& type);
struct Tab { const char *path, *title; int order; };
const std::vector<Tab>& Tabs();
constexpr double SPAN_MOST = 80;                                   // m from pole to pole
std::vector<V> Span(V a, V b, int parts);                          // how a cable hangs between two places
bool Along(V a, V b, const std::vector<std::vector<V>>& laid, double within);      // something was laid all the way from a to b, seen from above
}
