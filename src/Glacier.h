#pragma once
#include "Curve.h"

namespace red::ice {
inline float path(float z) {
    constexpr curve::Knot route[] = {
        {-40, 0, 0},     {27, 0, 0},         {103, -23, 0},        {234, 29, 0},          {335, -18, 0},
        {393, -5, .07f}, {485, 1.44f, .07f}, {531, -7, 0},         {566, -7, 0},          {648, 20, 0},
        {766, -35, 0},   {883, 17, 0},       {978, -17, 0},        {1037, -13, .1f},      {1104, 26, 0},
        {1171, -16, 0},  {1286, 23, 0},      {1425, -38, 0},       {1508, -7, .49f},      {1581, 11, 0},
        {1704, 11, 0},   {1734, 8, -.11f},   {1808, -.14f, -.11f}, {1850, -6, 0},         {1879, -6, 0},
        {1936, 25, 0},   {2008, -23, 0},     {2050, -18, .11f},    {2094, -13.16f, .11f}, {2171, 18, 0},
        {2259, -11, 0},  {2420, -11, 0}};
    return curve::interpolate(z, route);
}
inline float line(float z) { return curve::sampledLine<path>(z); }
struct Fork {
    float start, end, distance;
};
constexpr Fork forks[] = {{125, 335, 15.6f}, {850, 1060, 14.3f}, {1215, 1410, 13.8f}};
inline float upper(float z) {
    for (auto f : forks)
        if (z > f.start && z < f.end)
            return -f.distance * smooth(f.start, f.start + 73, z) * smooth(f.end, f.end - 73, z);
    return 0;
}
struct Span {
    float start, end, depth;
};
constexpr Span spans[] = {{422, 470, 28}, {1738, 1794, 36}};
constexpr float deckHalf = 5.15f;
inline const Span* span(float z) {
    for (const auto& s : spans)
        if (z >= s.start && z <= s.end)
            return &s;
    return nullptr;
}
inline float chasm(const Span& s, float z) {
    return smooth(s.start, s.start + 19, z) * smooth(s.end, s.end - 19, z);
}
inline float grade(float z) {
    // Step down through two high basins before diving to the finish.
    float relief = 1.63f * sinf(.023f * z) + 1.25f * sinf(.009f * z);
    return -.104f * z + relief - 11 * smooth(29, 197, z) + 9 * smooth(593, 824, z) - 8 * smooth(1408, 1578, z) +
           6 * smooth(1880, 2024, z) - 21 * smooth(2056, 2274, z);
}
// Each tarn is cut into the terrain at a fixed datum so
// the shoreline follows relief without the lake tilting with the course.
struct Tarn {
    float z, length, level;
};
constexpr Tarn tarns[] = {{728, 135, -92}, {1514, 142, -184}, {2204, 114, -271}};
inline bool basin(float z) {
    for (const auto& t : tarns)
        if (fabsf(z - t.z) < t.length + 20)
            return true;
    return false;
}
inline float shore(const Tarn& t, float z) {
    float u = (z - t.z) / t.length;
    return 13 + 1.66f * sinf(.069f * z) + 1.14f * cosf(.21f * z) + 38 * u * u * u * u;
}
inline float snowline(float z) {
    return 1 - .48f * smooth(480, 590, z) + .4f * smooth(810, 1180, z) - .83f * smooth(1640, 2060, z);
}
} // namespace red::ice
