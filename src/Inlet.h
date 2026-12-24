#pragma once
#include "Curve.h"

namespace red::coast {
// The route winds inland twice before following the eastern shore.
// Hold a straight tangent from each long lip through the runout.
inline float path(float z) {
    constexpr curve::Knot route[] = {
        {-40, 0, 0},          {38, 0, 0},        {141, 36, 0},         {253, -21, 0},
        {348, 14, 0},         {377, 12, -.14f},  {438, 3.46f, -.14f},  {503, -20, 0},
        {584, 10, 0},         {649, 28, 0},      {680, 24, -.23f},     {743, 9.51f, -.23f},
        {812, -24, 0},        {935, 30, 0},      {985, 15, -.38f},     {1076, -19.58f, -.38f},
        {1129, -32, 0},       {1171, -23, .28f}, {1222, -8.72f, .28f}, {1300, 23, 0},
        {1420, -37, 0},       {1524, 12, .28f},  {1580, 20, 0},        {1694, 20, 0},
        {1789, -20, 0},       {1870, 9, 0},      {1960, -26, 0},       {2028, -8, .32f},
        {2100, 15.04f, .32f}, {2140, 22, 0},     {2250, -24, 0},       {2420, -24, 0}};
    return curve::interpolate(z, route);
}
inline float line(float z) { return curve::sampledLine<path>(z); }
inline float shore(float z) { return smooth(1250, 1370, z); }
constexpr float sea = -315;
inline float grade(float z) {
    float descent = .084f * std::min(2180.f, z) + 45 * smooth(57, 388, z) + 38 * smooth(581, 950, z) +
                    24 * smooth(1150, 1500, z) + 18 * smooth(1680, 1970, z);
    return -descent + 1.53f * sinf(.018f * z) + .94f * sinf(.033f * z);
}
struct Root {
    float z, slope, side;
};
constexpr Root roots[] = {{212, .35f, -1}, {225, -.24f, 1},  {329, .16f, 1},  {619, -.3f, -1},
                          {779, .32f, 1},  {884, -.23f, -1}, {1152, .21f, 1}, {1385, -.26f, -1}};
inline float rootZ(Root root, float d) {
    return root.z + d * root.slope + .14f * sinf(d * 2.6f + root.z) + .21f * sinf(.84f * d);
}
inline float rootHeight(float d, float z) {
    if (fabsf(d) > 7)
        return 0;
    for (auto root : roots)
        if (fabsf(z - root.z) < 3.5f)
            return .052f * smooth(-3, 1, d * root.side) * smooth(7, 5, fabsf(d)) *
                   smooth(.26f, .045f, fabsf(z - rootZ(root, d)));
    return 0;
}
} // namespace red::coast
