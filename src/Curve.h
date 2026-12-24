#pragma once
#include "Core.h"

namespace red::curve {
// End stations, eastings and outgoing dx/dz. Matching the tangent across
// each join keeps the deck approaches straight and the turns predictable.
struct Knot {
    float z, x, tangent;
};
template <size_t N> inline float interpolate(float z, const Knot (&route)[N]) {
    auto end = std::end(route);
    auto it = std::upper_bound(std::begin(route), end, z, [](float value, Knot k) { return value < k.z; });
    if (it == std::begin(route))
        return it->x;
    if (it == end)
        return (it - 1)->x;
    const auto& a = it[-1];
    const auto& b = *it;
    float span = b.z - a.z, t = (z - a.z) / span;
    return a.x + (b.x - a.x) * t * t * (3 - 2 * t) + t * (1 - t) * span * ((1 - t) * a.tangent - t * b.tangent);
}
template <float (*path)(float)> inline float sampledLine(float z) {
    // Most tire and terrain queries hit the same short section repeatedly.
    // Cache the Hermite curve at 25 cm intervals to bound sampling cost.
    static const auto samples = [] {
        std::array<float, 9841> table;
        for (int i = 0; i < int(table.size()); i++)
            table[i] = path(i * .25f - 40);
        return table;
    }();
    float u = std::clamp((z + 40) * 4, 0.f, float(samples.size() - 2));
    int i = int(u);
    return samples[i] + (samples[i + 1] - samples[i]) * (u - i);
}
} // namespace red::curve
