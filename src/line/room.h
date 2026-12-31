// How much air is left between whoever stands in a bucket and something solid
#pragma once
namespace room {
struct Box { double at[3], half[3]; float left[3], up[3], front[3]; };      // its middle, and which way it lies
constexpr double WIDE = .3, FROM = .9, TO = 1.6;                   // m: the rider as thick as this, from here to here over their feet. What is lower the bucket keeps off
double Left(const double feet[3], const Box& b);                   // m. 0 and less: it is in them
}
