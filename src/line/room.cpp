#include "room.h"
#include <algorithm>
#include <cmath>
namespace room {
double Left(const double feet[3], const Box& b) {
    double least = 1e9;
    for (int k = 0; k <= 4; k++) {
        const double d[3] = { feet[0] - b.at[0], feet[1] + FROM + (TO - FROM) * k / 4 - b.at[1], feet[2] - b.at[2] };
        const float* ways[3] = { b.left, b.up, b.front };
        double sum = 0;
        for (int i = 0; i < 3; i++) {
            const double out = std::fabs(d[0] * ways[i][0] + d[1] * ways[i][1] + d[2] * ways[i][2]) - b.half[i];
            sum += out > 0 ? out * out : 0;
        }
        least = std::min(least, std::sqrt(sum));
    }
    return least - WIDE;
}
}
