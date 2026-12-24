#pragma once
#include "Scenery.h"
namespace red {
inline void groundMesh(Mesh& m, int z0, int z1) {
    std::vector<float> columns;
    bool wash = (z0 >= 520 && z0 < 600) || (z0 >= 1840 && z0 < 1920);
    bool ridge = z0 >= 1200 && z0 < 1560;
    // Nested columns keep both edges of every 40 m tile coincident.
    for (int i = 0; i < 70; i += wash ? 1 : 2)
        columns.push_back(i * .1f);
    for (int i = 0; i < 24; i += ridge ? 1 : 2)
        columns.push_back(7 + i * .25f);
    for (float x = 13; x < 150; x += x < 30 ? 1.5f : 4.f)
        columns.push_back(x);
    auto half = columns;
    // Resolve the far shore of glacial lakes without refining both
    // sides of each basin. Keep the same spacing across tile boundaries.
    if (glacier) {
        for (float x = 33; x < 128; x += 4)
            columns.push_back(x);
        // Carry half-metre trail sampling onto the high forks.
        for (float x = 13; x < 20; x += 1.5f) {
            columns.push_back(-x - .5f);
            columns.push_back(-x - 1);
        }
    }
    for (unsigned i = 1; i < half.size(); i++)
        columns.insert(columns.begin(), -half[i]);
    if (glacier)
        std::sort(columns.begin(), columns.end());
    unsigned stride = columns.size();
    int density = wash ? 8 : 4;
    size_t first = m.vertices.size();
    for (int j = 0; j <= density * (z1 - z0); j++) {
        float z = z0 + float(j) / density;
        for (float d : columns) {
            float x = center(z) + d;
            constexpr V colors[] = {{.62, .44, .29}, {.65, .48, .32},  {.54, .48, .40},  {.35, .23, .16},
                                    {.39, .43, .21}, {.48, .46, .425}, {.47, .325, .21}, {.36, .24, .13},
                                    {.54, .41, .31}, {.31, .28, .26}};
            float edge = edgeDistance(d, z) + (noise(x, z) - .5f) * .74f;
            Surface ground = surface(x, z);
            V color = colors[ground == Mud ? Packed : ground];
            if (z > 1200 && z < 1420 && edge <= 0 && ground == Grass)
                color = colors[Loose];
            if (edge > 0)
                color = colors[z > 700 && z < 960 ? Stone : Grass];
            if (glacier) {
                if (edge > 0) {
                    float meadow = smooth(1620, 2170, z) * smooth(56, 19, fabsf(d));
                    color = colors[Stone] + (colors[Grass] - colors[Stone]) * meadow;
                }
                color *= V{.83f, .93f, 1.03f};
            }
            if (inlet)
                color *= edge > 0 ? V{.58f, .98f, .92f} : V{.87f, .9f, .94f};
            if (blackwater)
                color *= edge > 0 ? V{.71f, .88f, .86f} : V{.73f, .82f, .89f};
            color *= .77f + .29f * noise(x * .65f, z * .41f) + .15f * noise(x * 3, z * 3);
            bool ravine = glacier && ice::span(z);
            float y = ravine ? alpineHeight(x, z, false) : height(x, z);
            if (j == 0 || j == density * (z1 - z0)) {
                float step = wash && fabsf(d) < 7 ? .1f : ridge && fabsf(d) > 7 && fabsf(d) < 13 ? .25f : 0.f;
                if (step && (lroundf(fabsf(d) / step) & 1))
                    y = .5f * (height(x - step, z) + height(x + step, z));
            }
            V n;
            if (ravine) {
                auto floor = [](float x, float z) { return alpineHeight(x, z, false); };
                n = normalize(
                    V{floor(x - .21f, z) - floor(x + .21f, z), .42f, floor(x, z - .21f) - floor(x, z + .21f)});
            } else
                n = normal(x, z);
            unsigned i = m.point({x, y, z}, n, color, 200 + d);
            m.vertices[i].mud = mudDepth(x, z);
            if (glacier && m.vertices[i].mud == 0)
                m.vertices[i].mud = -snowCover(x, z);
            m.vertices[i].branch = {edge, float(ground == Gravel || ground == Stone)};
            if (j && d > columns.front()) {
                m.face(i - stride - 1, i - 1, i);
                m.face(i - stride - 1, i, i - stride);
            }
        }
    }
    // Estimate sky occlusion in recessed ground from the surrounding
    // horizon. Sample the mesh itself, avoiding extra height queries.
    for (size_t j = first; j < m.vertices.size(); ++j) {
        auto& v = m.vertices[j];
        int column = int((j - first) % stride);
        if (column < 4 || column + 4 >= int(stride))
            continue;
        float shade = 0;
        for (int offset : {1, 4}) {
            auto horizon = [&](V q) {
                V d = q - v.p;
                return sat(dot(d, v.n) / std::max(.1f, length(d)));
            };
            shade += horizon(m.vertices[j - offset].p) + horizon(m.vertices[j + offset].p);
        }
        // Taper at tile boundaries where adjacent sectors may use
        // different sample spacing.
        float join = smooth(0, 1, std::min(v.p.z - z0, z1 - v.p.z));
        v.color *= 1 - .19f * sat(shade) * join;
    }
}

// Low blueberry shrubs and fireweed occupy broken patches along the trail.
// Keep the small leaves in their own distance-limited draw batch.
inline Mesh understory(int z0) {
    Mesh m;
    RNG rng{unsigned(z0) * 19061u + 124771};
    for (int i = 0; i < 110; i++) {
        float z = z0 + rng.range(0, 40);
        float d = width(z) + rng.range(.22f, 7.f);
        float x = center(z) + (rng.unit() < .5f ? -d : d);
        if (glacier && (z < 1850 || snowCover(x, z) > .2f))
            continue;
        if (edgeDistance(x - center(z), z) < .12f || creek(z) > .1f)
            continue;
        float k = noise(x * .25f, z * .21f);
        if (k < .27f || (z > 690 && z < 960 && k < .62f))
            continue;
        float h = rng.range(.21f, .76f) * (.75f + .65f * k);
        V root = flora::ground(x, z) - up * .07f;
        bool bloom = k > .61f && rng.unit() < .47f;
        V green = V{.29f, .39f, .127f} * rng.range(.69f, 1.28f);
        auto first = m.vertices.size();
        for (int j = 0; j < 8; j++) {
            V dir = forward(j * 2.4f + rng.range(-.5f, .5f));
            V axis = h * (up * rng.range(.52f, 1.08f) + dir * rng.range(.13f, .98f));
            if (bloom && j < 3)
                axis.y *= 1.5f;
            V stem = cross(up, dir) * .007f;
            m.tri(root - stem, root + stem, root + axis, green * .68f, 4);
            for (int n = 1; n <= 7; n++) {
                V p = root + axis * (n / 8.f);
                V a = right(2.4f * n + j);
                float w = h * rng.range(.081f, .19f);
                V side = cross(a, up) * w * .38f, tip = (a + up * rng.range(.22f, .97f)) * w;
                V normal = normalize(up - a * .56f);
                V c = green * (.43f + n * .12f);
                if (bloom && j < 3 && n >= 5) {
                    c = V{.86f, .285f, .52f} * rng.range(.72f, 1.24f);
                    tip *= .58f;
                }
                unsigned t = m.point(p, normal, c * .51f, 4);
                m.point(p + tip * .44f - side, normalize(normal - side * 3), c, 4);
                m.point(p + tip * .44f + side, normalize(normal + side * 3), c * .89f, 4);
                m.point(p + tip, normal, c * 1.26f, 4);
                m.face(t, t + 1, t + 2);
                m.face(t + 1, t + 2, t + 3);
            }
        }
        for (size_t j = first; j < m.vertices.size(); ++j) {
            auto& v = m.vertices[j];
            v.branch = {-sat((v.p.y - root.y) / h), h};
        }
    }
    // Clusters of displaced chips collect outside the packed line.
    for (int i = 0; i < 85; ++i) {
        float z = z0 + rng.range(0, 40);
        bool scree = z > 700 && z < 960;
        float u = rng.range(scree ? .24f : .53f, 1.14f);
        float x = center(z) + (rng.unit() < .5f ? -1 : 1) * width(z) * u;
        if (mudDepth(x, z) > .16f || (glacier && (ice::span(z) || snowCover(x, z) > .45f)))
            continue;
        for (int j = 0; j < 5; ++j) {
            float r = rng.range(.018f, scree ? .085f : .058f);
            V p = flora::ground(x + rng.range(-.41f, .41f), z + rng.range(-.57f, .57f));
            flora::stone(m, rng, p - up * (r * .22f), r, r * .63f);
        }
    }
    return m;
}
// Bake a soft footprint into the ground vertices across sector boundaries.
inline void shadeGround(Mesh& m, size_t count, int z0, const std::vector<Obstacle>& objects) {
    for (const auto& o : objects) {
        if (fabsf(o.p.z - z0 - 20) > 29)
            continue;
        float radius = o.tree ? o.radius * 3.f + 1.15f : o.radius * 1.38f + .45f;
        float inv = 1 / (radius * radius);
        for (size_t j = 0; j < count; j++) {
            auto& v = m.vertices[j];
            float dz = v.p.z - o.p.z;
            if (fabsf(dz) > radius)
                continue;
            float dx = v.p.x - o.p.x;
            float d = (dx * dx + dz * dz) * inv;
            if (d < 1)
                v.color *= 1.f - (o.tree ? .48f : .68f) * (1 - d) * (1 - d);
        }
    }
}
} // namespace red
