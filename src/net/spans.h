// A data cable between two places that hold it: what is left when the bracket between two stretches lets go of it. No game calls: test/spans.cpp tries it
#pragma once
#include "rope.h"
#include <functional>
#include <vector>

namespace spans {
using rope::V;
constexpr double TIGHT = 1.008;                                    // how much longer than straight it hangs
struct Span { double meters = 0; std::vector<V> lies; };           // lies: its way on the ground. Empty: it hangs
// From a to b, that were two spans with a bracket between them. hangs: one of the two is high up, so it hangs free: pulled as tight as any other.
// Else it lies on the ground: the way it lay already, and straight on from there
Span Join(const V& a, const V& b, const Span& to, const Span& from, bool hangs, const std::function<double(double, double)>& ground);
// One of its ends has moved from there to here
void Follow(Span* s, const V& a, const V& b);
}
