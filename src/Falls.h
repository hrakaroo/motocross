#pragma once
#include "Course.h"
#include "Mesh.h"

namespace red::falls {
// Positive bank coordinates always point upstream. The first cascade
// spills from the left wall, the second from the right.
struct Reach {
    float station, side, drop;
    float lip(float z) const {
        return 14 - .38f * std::clamp(z - station, -10.f, 9.f);
    }
    V at(float z, float bank) const {
        float x = center(z) + bank * side;
        return {x, height(x, z), z};
    }
    float top() const { return elevation(station) + drop; }
    V plunge(float z) const { return at(z, lip(z) - 4.9f); }
};
constexpr Reach reaches[] = {{551, -1, 19}, {1864, 1, 15}};

inline bool clearing(float x, float z) {
    if (!blackwater)
        return false;
    for (auto& r : reaches) {
        float d = (x - center(z)) * r.side;
        float u = z - r.station;
        if (u > -36 && u < 12 && d > 0 && d < 26 * smooth(-39, -13, u))
            return true;
    }
    return false;
}

inline void sheet(Mesh& m, const Reach& r, float offset, float width, int n, RNG& rng) {
    // A curtain is made of overlapping cords with different exit speeds.
    // Store time of flight so that ripples accelerate with gravity.
    for (int i = 0; i < n; ++i) {
        float source = r.station + offset + width * (i + .5f) / n;
        float run = rng.range(4.4f, 5.8f);
        float strand = width / n * rng.range(.91f, 1.75f);
        float seed = rng.range(0, 35);
        float flight = sqrtf(2 * (r.top() - r.plunge(source).y + 1) / 9.81f);
        V c = V{.89f, .953f, .976f} * rng.range(.74f, 1.14f);
        for (int j = 0; j <= 32; ++j) {
            float t = float(j) / 32;
            float bank = r.lip(source) + 1.2f - run * t - 1.1f * smooth(0, .19f, t);
            float plume = .73f + 1.02f * t * t;
            float y = r.top() - 4.905f * flight * flight * t * t;
            for (int k = -1; k <= 1; ++k) {
                float z = source + strand * plume * k;
                float ripple = .09f * sinf(seed + j * .62f + k) * t;
                float spread = (r.side < 0 ? .89f : .38f) * (source - z);
                V p = {center(z) + r.side * (bank + spread + .10f * std::abs(k) + ripple), y, z};
                V normal = normalize(V{-r.side * t, .14f, float(k) * .34f});
                unsigned a = m.point(p, normal, c, 11);
                m.vertices[a].branch = {seed + k * strand, t * flight};
                m.vertices[a].mud = t;
                if (j && k > -1) {
                    m.face(a - 4, a - 1, a);
                    m.face(a - 4, a, a - 3);
                }
            }
        }
    }
}

template <class Rock, class Tree>
inline void canyon(Mesh& m, std::vector<Obstacle>& objects, const Reach& r, Rock rock, Tree tree) {
    RNG rng{unsigned(r.station * 61541)};
    // Fractured bedrock, scree at the plunge pool and a forested lip.
    for (int j = -10; j <= 10; ++j) {
        float z = r.station + 2.4f * j;
        float edge = smooth(4.f, 11.f, std::abs(j));
        float crown = r.top() - r.drop * .88f * edge + rng.range(-1.4f, 2.4f);
        float bank = r.lip(z) + rng.range(2.8f, 4.4f);
        V base = r.at(z, bank);
        float h = std::max(3.f, crown - base.y);
        float width = rng.range(3.4f, 4.5f);
        auto slab = rock(m, rng, base, width, h);
        objects.push_back(slab);
        if (std::abs(j) <= 2) {
            // Cut a broad spillway through the face.
            for (int k = 0; k < 3; ++k) {
                V p = r.at(z, bank + .34f * k);
                p.y = r.top() - 3 - k * r.drop * .32f;
                objects.push_back(rock(m, rng, p, 4.1f, 3.7f));
            }
        } else if (std::abs(j) < 8) {
            V apron = r.at(z, r.lip(z) + .25f);
            objects.push_back(rock(m, rng, apron, 3.1f, h * rng.range(.46f, .93f)));
        }
        if (std::abs(j) > 2) {
            V p = base + up * (slab.height * .74f);
            tree(m, rng, p, rng.range(5, 11), .14f, 1);
        }
    }
    for (int i = 0; i < 28; ++i) {
        float z = r.station + rng.range(-12, 13);
        float radius = rng.range(.51f, 1.83f);
        float bank = width(z) + radius * 1.74f + rng.range(.27f, 3.1f);
        V base = r.at(z, bank);
        objects.push_back(rock(m, rng, base, radius, radius * rng.range(.75f, 1.58f)));
    }
    if (r.side < 0) {
        sheet(m, r, -4, 8, 18, rng);
        sheet(m, r, 4.89f, .86f, 3, rng);
    } else {
        sheet(m, r, -5.7f, 4.43f, 12, rng);
        sheet(m, r, .68f, 3.73f, 9, rng);
    }
}

// Reconstruct water mist from the replay clock. This uses the same alpha
// path as tire spray, including depth testing against the rocks.
inline void spray(Mesh& dust, const Bike& bike, V x, V y) {
    if (!blackwater)
        return;
    for (auto& r : reaches) {
        float fade = smooth(115, 67, fabsf(bike.p.z - r.station));
        if (fade <= 0)
            continue;
        RNG rng{unsigned(r.station * 317)};
        for (int i = 0; i < 196; ++i) {
            float z = r.station + rng.range(-4.4f, 4.7f);
            V p = r.plunge(z);
            float t = bike.time * rng.range(.46f, .87f) + rng.unit();
            t -= floorf(t);
            bool vapor = i < 90;
            float size = vapor ? .71f + t * 1.47f : rng.range(.014f, .057f);
            float opacity = fade * smooth(0, .24f, t) * smooth(1, .46f, t) * (vapor ? .19f : .82f);
            p.x -= r.side * t * rng.range(1, 4.7f);
            p.y += vapor ? t * rng.range(1.9f, 5.2f) : 6 * t * (1 - t);
            p.z += t * rng.range(-1, 1);
            V c = {.825f, .932f, .962f}, X = x * size, Y = y * size;
            unsigned k = dust.point(p - X - Y, {0, 0, 0}, c, opacity);
            dust.point(p + X - Y, {1, 0, 0}, c, opacity);
            dust.point(p + X + Y, {1, 1, 0}, c, opacity);
            dust.point(p - X + Y, {0, 1, 0}, c, opacity);
            dust.face(k, k + 1, k + 2);
            dust.face(k, k + 2, k + 3);
        }
    }
}
} // namespace red::falls
