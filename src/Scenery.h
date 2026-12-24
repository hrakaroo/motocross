#pragma once
#include "Mesh.h"
#include "Collision.h"
#include "Trailside.h"
#include "Falls.h"

namespace red {
namespace flora {
constexpr V orange = {.99f, .24f, .055f}, ink = {.095f, .093f, .094f}, snow = {.97f, .96f, .91f};
inline V ground(float x, float z) { return {x, height(x, z), z}; }

// Each whorl follows a spiral up the trunk. Limb droop changes from heavy old
// lower branches to upright leaders, with a different silhouette per species.
inline void fir(Mesh& m, RNG& rng, V p, float h, float radius, int lod) {
    bool pine = rng.unit() < .31f;
    float bare = pine ? rng.range(.35f, .68f) : rng.range(.075f, .32f);
    if (h < 7)
        bare *= .4f;
    float span = std::min(h * rng.range(.115f, .20f), 3.6f);
    V stem = up + right(rng.unit() * 2 * pi) * rng.range(.001f, .065f);
    V bark = V{.255f, .177f, .118f} * rng.range(.72f, 1.37f);
    V green = pine ? V{.19f, .265f, .155f} : V{.117f, .222f, .162f};
    if (blackwater)
        green *= V{.86f, 1.07f, .94f};
    green *= rng.range(.67f, 1.32f);
    green.x += rng.range(0, .04f);
    m.tube(p - up * (glacier ? 2.35f : .95f), p + stem * (h * .94f), radius, .018f, bark, 6, lod == 0 ? 12 : 5);
    if (lod == 0) {
        for (int j = 0; j < 7; j++) {
            V d = right(j * .898f + rng.range(-.25f, .25f));
            V end = p + d * radius * rng.range(2, 5);
            end.y = height(end.x, end.z) - .05f;
            m.tube(p + up * radius * 1.9f, end, radius * .54f, .032f, bark * .82f, 6, 4);
            V root = p + stem * (h * bare * rng.range(.18f, .97f));
            V snag = root + d * span * rng.range(.14f, .37f) - up * .17f;
            m.tube(root, snag, .045f, .013f, bark, 6, 5);
            if (j % 3 == 1)
                m.tube(snag, snag + d * .17f - up * .095f, .014f, .006f, bark, 6, 4);
        }
    }
    // Branch detail has its own seed so mesh refinements do not move trunks.
    RNG twigs{rng.seed ^ 0x27ddfa0bu};
    if (lod == 2) {
        // Flattened overlapping branch fans. Rotate each fan independently to
        // keep the distant skyline broken up even in sparse alpine stands.
        float a = rng.range(0, 2 * pi);
        for (int i = 0; i < 28; i++) {
            float t = i / 28.f;
            a += twigs.range(2.08f, 2.74f);
            V d = right(a), side = forward(a);
            float scale = 1 - t;
            float w = span * (pine ? sqrtf(scale) : scale + .052f) * rng.range(.67f, 1.25f);
            float low = twigs.range(.18f, .59f) - .37f * t;
            V branch = p + stem * h * (bare + (1 - bare) * t);
            V tip = branch + d * w - up * low * w;
            V b = branch + up * h * (1 - bare) * rng.range(.076f, .17f);
            V c = green * rng.range(.76f, 1.22f);
            unsigned k = m.point(b, up, c * .86f, 4);
            m.point(tip, normalize(d + up), c * 1.19f, 4);
            m.point(branch + (d * .28f - side * .78f - up * (low + .17f)) * w, normalize(up - side), c * .63f,
                    4);
            m.point(branch + (d * .42f + side * .62f - up * (low + .11f)) * w, normalize(up + side), c * .86f,
                    4);
            m.vertices[k + 1].branch = {1.f, 0};
            m.vertices[k + 2].branch = {.45f, -1.f};
            m.vertices[k + 3].branch = {.55f, 1.f};
            m.face(k, k + 1, k + 2);
            m.face(k, k + 1, k + 3);
            if (i % 3 == 0)
                m.face(k, k + 2, k + 3);
        }
        return;
    }
    int count = lod == 0 ? 84 : 53;
    float a = rng.range(0, 2 * pi);
    for (int i = 0; i < count; i++) {
        float t = float(i) / count;
        a += rng.range(2.1f, 2.69f);
        V d = right(a), side = forward(a);
        float envelope = (1 - t) * (.89f + .37f * t);
        if (pine)
            envelope = sqrtf(1 - t) * (.78f + .2f * sinf(t * pi));
        float w = span * (.04f + envelope) * rng.range(.65f, 1.19f);
        float drop = (pine ? .15f : .47f) - .67f * t + rng.range(-.12f, .22f);
        V root = p + stem * h * (bare + t * (1 - bare));
        V end = root + w * (d - up * drop);
        V c = green * rng.range(.84f, 1.25f) * (.9f + .31f * t);
        float spread = (lod == 0 ? .39f : .55f) * w;
        unsigned k = m.point(root, up, c * .39f, 4);
        m.point(root + (end - root) * .57f + up * .13f * w, up, c, 4);
        m.point(end, normalize(up + d), c * 1.36f, 4);
        // Store normalized coordinates down and across each bough.
        m.vertices[k + 1].branch = {.57f, 0};
        m.vertices[k + 2].branch = {1.f, 0};
        // Serrated profile, dark undersides, and lighter new growth on tips.
        for (float sign : {-1.f, 1.f}) {
            V s = side * sign;
            int sprays = lod == 0 ? 6 : 3;
            unsigned prev = k;
            for (int j = 0; j < sprays; j++) {
                float f = (j + .2f) / sprays;
                float l = spread * (1.1f - .67f * f) * (j % 2 == 0 ? 1.27f : .62f);
                float ext = twigs.range(.13f, .32f);
                V tip = root + (end - root) * (f + ext) + s * l - up * l * twigs.range(.24f, .84f);
                unsigned idx = m.point(tip, normalize(s + up * .78f + d * .5f), c * twigs.range(.72f, 1.4f), 4);
                m.vertices[idx].branch = {f + ext, sign * l / spread};
                m.face(k + 1, prev, idx);
                prev = idx;
            }
            m.face(k + 1, prev, k + 2);
        }
    }
}

// Granite wedges with a tilted joint plane, irregular perimeter and bevel.
inline void stone(Mesh& m, RNG& rng, V p, float r, float h) {
    V c = V{.435f, .424f, .402f} * rng.range(.72f, 1.19f);
    float yaw = rng.range(0, 2 * pi), lean = rng.range(-.38f, .38f);
    V X = right(yaw) * r, Z = forward(yaw) * r * rng.range(.71f, 1.32f);
    V top = p + up * h + X * lean;
    int n = r < .18f ? 5 : 8;
    unsigned base = m.vertices.size();
    for (int i = 0; i < n; i++) {
        float a = (i + rng.range(-.19f, .19f)) * 2 * pi / n;
        V d = X * cosf(a) + Z * sinf(a);
        V crest = top + d * rng.range(.45f, .78f) + up * h * (lean * cosf(a) - rng.range(.01f, .29f));
        V knee = p + d * rng.range(.82f, 1.12f) + up * h * rng.range(.04f, .52f);
        V normal = normalize(d + up * .19f * r);
        m.point(crest, normalize(normal + up), c * rng.range(.86f, 1.21f), 5);
        m.point(knee, normal, c * rng.range(.49f, .92f), 5);
        if (r >= .18f)
            m.point(p + d * .85f - up * r, normal, c * .45f, 5);
    }
    unsigned peak = m.point(top, up, c * 1.08f, 5);
    for (int i = 0; i < n; i++) {
        int stride = r < .18f ? 2 : 3;
        unsigned a = base + i * stride, b = base + ((i + 1) % n) * stride;
        m.face(peak, a, b);
        for (int j = 1; j < stride; j++) {
            m.face(a + j - 1, a + j, b + j);
            m.face(a + j - 1, b + j, b + j - 1);
        }
    }
}

// Weathered granite. Flattened crowns, oblique joints and erosion are
// sampled in 3D so the shading and the silhouette share the same strata.
inline Obstacle boulder(Mesh& m, RNG& rng, V base, float r, float h) {
    RNG detail{rng.seed};
    // Keep the next landmark in the same place as the earlier 8-sided stone.
    for (int i = 0; i < 4 + 8 * 7; i++)
        rng.unit();
    float angle = detail.range(0, 2 * pi);
    V x = right(angle), z = forward(angle);
    float lengthZ = detail.range(.78f, 1.14f);
    float lean = detail.range(-.23f, .23f);
    V color = V{.436f, .43f, .423f} * detail.range(.76f, 1.19f);
    auto hull = std::make_shared<Hull>();
    hull->limits.fill(-1e6f);
    Obstacle object{base, 0, 0, false, hull};
    // Sample the intersection of tilted fracture planes. Radial projection
    // keeps overhangs connected and the same vertices define the solid hull.
    std::array<V, 14> cuts;
    for (int i = 0; i < 13; ++i) {
        bool cap = i >= 7;
        float azimuth = 2 * pi * (i + detail.range(-.26f, .26f)) / (cap ? 6 : 7);
        float slope = cap ? detail.range(.45f, 1.38f) : detail.range(-.32f, .24f);
        cuts[i] = normalize(right(azimuth) + up * slope) / detail.range(.79f, 1.08f);
    }
    cuts[13] = V{detail.range(-.36f, .36f), 1, detail.range(-.36f, .36f)} / detail.range(.81f, 1.07f);
    int count = r > 1.2f ? 38 : 18, rings = r > 1.2f ? 21 : 10;
    auto surface = [&](float u, float v) {
        V d = {cosf(u) * cosf(v), sinf(v), sinf(u) * cosf(v)};
        float plane = .795f;
        for (V cut : cuts)
            plane = std::max(plane, dot(cut, d));
        V q = d / plane;
        float joint = dot(q, normalize(cuts[3])) + .13f;
        float split = 1 - smooth(0, .093f, fabsf(joint));
        float weather = noise(base.x + 5 * q.x + 2 * q.y, base.z + 5 * q.z - 3 * q.y) - .5f;
        q *= 1 + .09f * weather - .073f * split;
        q.x += lean * q.y;
        return r * (x * q.x + z * (lengthZ * q.z)) + up * (h * (.21f + .82f * q.y));
    };
    unsigned start = m.vertices.size();
    for (int j = 0; j <= rings; j++)
        for (int i = 0; i < count; i++) {
            float u = 2 * pi * i / count, v = pi * (float(j) / rings - .5f);
            V d = surface(u, v);
            V a = surface(u + .055f, v) - surface(u - .055f, v);
            V b = surface(u, v + .054f) - surface(u, v - .054f);
            V n = j == 0 ? -up : j == rings ? up : normalize(cross(b, a));
            auto idx = m.point(base + d, n, color * (.42f + .65f * smooth(-.09f, .53f, d.y / h)), 5);
            m.vertices[idx].branch = {x.x, x.z};
            for (size_t k = 0; k < collision::directions.size(); k++)
                hull->limits[k] = std::max(hull->limits[k], dot(d, collision::directions[k]));
            object.radius = std::max(object.radius, std::max(fabsf(d.x), fabsf(d.z)));
            object.height = std::max(object.height, d.y);
            if (!j)
                continue;
            unsigned k = start + j * count + i, l = start + j * count + (i + 1) % count;
            if (j > 1)
                m.face(k - count, k, l - count);
            if (j < rings)
                m.face(k, l, l - count);
        }
    return object;
}

inline void tuft(Mesh& m, RNG& rng, V p, float h, bool dry) {
    V c = (dry ? V{.66f, .51f, .28f} : V{.34f, .415f, .149f}) * rng.range(.64f, 1.25f);
    float a = rng.unit() * pi;
    for (int j = 0; j < 8; j++) {
        a += 2.4f;
        V d = right(a), side = forward(a);
        V base = p + h * (d * rng.range(.02f, .76f) - up * .28f);
        V tip = base + h * (up * rng.range(.57f, 1.39f) + d * rng.range(.17f, .89f) + V{.23f, 0, 0});
        V b = side * h * rng.range(.024f, .063f);
        V n = normalize(d + up * .42f);
        unsigned k = m.point(base - b, n, c * .38f, 4);
        m.point(base + b, n, c * .51f, 4);
        m.point(tip, n, c * rng.range(1.03f, 1.46f), 4);
        m.vertices[k + 2].branch = {-1, h};
        m.face(k, k + 1, k + 2);
    }
}

// Loose clusters of low, arching sword fern fronds.
inline void fern(Mesh& m, RNG& rng, V p, float size) {
    V color = V{.28f, .39f, .137f} * rng.range(.74f, 1.24f);
    float yaw = rng.range(0, 2 * pi);
    for (int i = 0; i < 9; i++) {
        yaw += 2.4f;
        V d = right(yaw), side = forward(yaw);
        float w = size * rng.range(.32f, 1.18f);
        float h = size * rng.range(.31f, .77f);
        unsigned base = m.point(p - up * .096f, up, color * .4f, 4);
        // Build a tapered, arching frond. Its signed side coordinate is
        // also the distance along each leaflet in the foliage shader.
        for (int j = 1; j <= 5; j++) {
            float t = j * .2f;
            V tip = p + d * w * t + up * h * (2.8f * t - 2.34f * t * t);
            V n = normalize(up + d * (t - .5f));
            float lateral = size * (.025f + .12f * sinf(t * pi));
            for (float s : {-1.f, 1.f}) {
                V pos = tip + s * side * lateral - up * (.066f * size);
                unsigned a = m.point(pos, normalize(n + side * s * .41f), color * (.43f + t * .89f), 4);
                m.vertices[a].branch = {-t, s * 2};
                m.vertices[a].mud = 1;
            }
            unsigned k = base + 2 * j;
            m.face(k - 2, k - 1, k);
            if (j > 1)
                m.face(k - 3, k - 2, k - 1);
        }
    }
}

// Fallen cedar beside the trail. Use narrow hulls along its length so
// that the footprint stays close to the bark on oblique logs.
inline void deadwood(Mesh& m, std::vector<Obstacle>& objects, int z0) {
    RNG rng{unsigned(z0) * 19331u + 81721};
    for (int i = 0; i < (blackwater ? 4 : 2); ++i) {
        float z = z0 + rng.range(4, 36);
        if (ridge(z) > .37f || creek(z) > 0 || z < 92 || (z > 710 && z < 955))
            continue;
        float side = i % 2 ? 1.f : -1.f;
        auto root = [&](float z, float offset) {
            return ground(center(z) + side * (margin(z, side) + offset), z);
        };
        float r = rng.range(.14f, .27f);
        V a = root(z, rng.range(5.7f, 8.5f)) + up * (.62f * r);
        V b = root(z + rng.range(.6f, 3.8f), rng.range(8.4f, 10.21f)) + up * (.47f * r);
        V axis = normalize(b - a), x = normalize(cross(axis, up)), y = cross(x, axis);
        V bark = {.245f, .154f, .096f}, cut = {.596f, .399f, .219f};
        if (length(b - a) > 6)
            continue;
        m.tube(a, b, r, r * .64f, bark, 6, 11);
        m.tube(a, a - axis * .019f, r * .89f, r * .87f, cut, 0, 11);
        m.tube(a - axis * .02f, a - axis * .024f, r * .43f, r * .43f, cut * .71f, 0, 9);
        for (int j = 0; j < 8; ++j) {
            float t = (j + .5f) / 8;
            V mid = a + (b - a) * t, half = (b - a) / 16.f;
            float radius = r * (1 - .36f * t);
            auto hull = std::make_shared<Hull>();
            for (size_t k = 0; k < collision::directions.size(); ++k) {
                V d = collision::directions[k];
                hull->limits[k] = fabsf(dot(d, half)) + radius;
            }
            objects.push_back({mid, radius + length(half), radius + fabsf(half.y), false, hull});
            if (rng.unit() < .29f) {
                V dir = normalize(y + x * rng.range(-2, 2) + axis * .38f);
                m.tube(mid, mid + dir * (radius * 1.93f), radius * .31f, radius * .11f, bark, 6, 6);
            }
            V moss = V{.271f, .352f, .117f} * rng.range(.75f, 1.18f);
            V center = mid + y * radius * .9f + x * rng.range(-.31f, .31f) * radius;
            m.ellipsoid(center, x * radius * .57f, y * radius * .28f, half * 1.23f, moss, 4, 6, 4);
        }
    }
}

inline void gate(Mesh& m, std::vector<Obstacle>& obstacles, float z) {
    V x = right(heading(z)), f = forward(heading(z));
    V p = ground(center(z), z);
    float w = (width(z) + .15f) * x.x;
    V top = p + up * 4.75f;
    for (float s : {-1.f, 1.f}) {
        V post = top + x * w * s;
        V base = ground(post.x, post.z);
        obstacles.push_back({base, .195f, post.y - base.y, false});
        m.box((base + post) * .5f, x * .18f, (post - base) * .5f, f * .195f, ink);
        m.box(base + up * .71f, x * .22f, up * .84f, f * .23f, orange);
        for (int i = 0; i < 3; i++)
            m.box(post - up * (1.4f + i * .235f), x * .185f, up * .067f, f * .2f, i == 0 ? snow : orange);
    }
    m.box(top, x * (w + .3f), up * .64f, f * .21f, ink);
    m.box(top - up * .61f, x * (w + .31f), up * .037f, f * .223f, orange);
    V front = top - f * .225f;
    for (float s : {-1.f, 1.f}) {
        if (z == finish) {
            for (int i = 0; i < 5; i++)
                for (int j = 0; j < 4; j++)
                    if ((i + j) % 2 == 0)
                        m.quad(front + x * s * (w - .27f * i) + up * (.54f - .27f * j),
                               front + x * s * (w - .27f * (i + 1)) + up * (.54f - .27f * j),
                               front + x * s * (w - .27f * (i + 1)) + up * (.27f - .27f * j),
                               front + x * s * (w - .27f * i) + up * (.27f - .27f * j), snow);
        } else
            for (int i = 0; i < 5; i++) {
                V a = front + x * s * (w - .48f - .4f * i) - up * .43f;
                V b = a + x * .35f + up * .86f;
                m.quad(a, b, b + x * .21f, a + x * .21f, i == 4 ? snow : orange);
            }
    }
    // Slanted, continuous stroke lettering, using a 3 by 5 lattice.
    const char* strokes[] = {"c0286-7e", "20ce-68", "c015bdc", "0ce", "1d", "c0e2", "20ce-68"};
    for (int i = 0; i < 7; i++) {
        auto pos = [&](char t) {
            int n = t <= '9' ? t - '0' : 10 + t - 'a';
            return front + x * ((i - 3) * .64f + (n % 3 - 1) * .182f + (2 - n / 3) * .041f) +
                   up * ((2 - n / 3) * .17f);
        };
        for (const char* s = strokes[i]; s[1]; s++) {
            if (s[0] == '-' || s[1] == '-')
                continue;
            V a = pos(s[0]), b = pos(s[1]), d = normalize(b - a) * .062f, r = cross(d, f);
            m.quad(a - d - r, a - d + r, b + d + r, b + d - r, i < 3 ? orange : snow);
        }
    }
}
inline void stakes(Mesh& m, float z) {
    float turn = heading(z + 12) - heading(z - 8);
    V x = right(heading(z)), f = forward(heading(z));
    for (float sign : {-1.f, 1.f}) {
        V p = ground(center(z) + sign * (margin(z, sign) - .16f), z);
        bool board = turn * sign < -.135f;
        m.tube(p - up * .175f, p + up * (board ? 1.37f : .89f), .04f, .04f, ink, 0, 5);
        m.tube(p + up * .45f, p + up * .76f, .047f, .048f, orange, 0, 5);
        m.tube(p + up * .76f, p + up * .9f, .048f, .048f, snow, 0, 5);
        if (board) {
            V c = p + up * 1.235f;
            m.box(c, x * .355f, up * .36f, f * .032f, ink);
            c -= f * .034f;
            for (float s : {-1.f, 1.f}) {
                V a = c - x * (sign * .21f), b = c + x * (sign * .044f) + up * (s * .28f);
                m.quad(a, b, b + x * (sign * .18f), a + x * (sign * .18f), orange);
            }
        }
    }
}
// Split rails mark exposed drop-offs and the outsides of the start and
// finish meadows. Fit contact planes to the two actual sloping rails,
// leaving the gaps between them open.
inline void railFence(Mesh& m, std::vector<Obstacle>& obstacles, int z0, int z1) {
    auto runs = [](int z, int side) {
        if (inlet && side > 0 && z >= 1320 && z < 2220)
            return true;
        return (z >= 28 && z < 108) || (side > 0 && z >= 1392 && z < 1548) || (z >= 2220 && z < 2300) ||
               (side < 0 && z >= 1592 && z < 1624);
    };
    auto post = [](int z, int side) {
        float clearance = 8.4f + 1.6f * sinf(z * .047f) - 3.4f * cliff(z);
        if (inlet && side > 0 && z >= 1320)
            clearance = 4.2f + .64f * sinf(.04f * z);
        return ground(center(z) + side * (margin(z, side) + clearance), z);
    };
    for (int z = z0; z < z1; z += 4)
        for (int side : {-1, 1}) {
            if (!runs(z, side) && !runs(z - 4, side))
                continue;
            V a = post(z, side);
            V timber = V{.39, .263, .173} * (.83f + .31f * hash2(z, side));
            m.tube(a - up * .32f, a + up * 1.21f, .105, .081, timber, 6, 7);
            m.tube(a + up * 1.08f, a + up * 1.16f, .087, .086, orange, inlet ? 15 : 0, 7);
            obstacles.push_back({a, .097f, 1.21f, false});
            if (!runs(z, side))
                continue;
            V b = post(z + 4, side), axis = (b - a) * .5f, normal = normalize(cross(up, axis));
            V beam = normalize(cross(axis, normal)) * .078f;
            V across = normal * .043f;
            for (float h : {.44f, .94f}) {
                V mid = (a + b) * .5f + up * h;
                m.box(mid, across, beam, axis, timber * (h > .7f ? 1.15f : .86f), 6);
                auto hull = std::make_shared<Hull>();
                for (size_t j = 0; j < collision::directions.size(); j++) {
                    V n = collision::directions[j];
                    hull->limits[j] = fabsf(dot(n, axis)) + fabsf(dot(n, beam)) + fabsf(dot(n, across));
                }
                obstacles.push_back({mid, length(axis) + .14f, fabsf(axis.y) + .1f, false, hull});
            }
        }
}
} // namespace flora

namespace ice {
// The deck runs exactly between the collision edges. Planks have local UVs
// to preserve end grain detail even near the far end of the course.
inline V deck(float d, float z) { return {center(z) + d, elevation(z), z}; }
inline void bridge(Mesh& m, std::vector<Obstacle>& objects, Span span) {
    const V x = {1, 0, 0}, steel = {.208f, .213f, .228f}, wood = {.38f, .234f, .135f};
    const bool suspension = span.start > 1000;
    float lengthZ = span.end - span.start;
    // Match the 40 cm cadence of the tire ripple on each plank.
    int boards = int(lengthZ) * 5 / 2;
    RNG rng{unsigned(span.start * 3128)};
    for (int i = 0; i < boards; ++i) {
        float z = span.start + float(i) * .4f;
        V a = deck(0, z), b = deck(0, z + .4f);
        V along = (b - a) * .478f;
        float thickness = .078f + rng.range(-.002f, .002f);
        auto begin = m.vertices.size();
        m.box((a + b) * .5f - up * .075f, x * deckHalf, up * thickness, along,
              V{.551f, .39f, .261f} * rng.range(.76f, 1.12f), 13);
        for (size_t k = begin; k < m.vertices.size(); k++) {
            auto& vertex = m.vertices[k];
            vertex.branch = {vertex.p.x - a.x, vertex.p.z - span.start};
        }
        if (!(i % 2))
            for (float side : {-1.f, 1.f}) {
                V peg = deck(side * 4.04f, z + .2f);
                m.tube(peg, peg + up * .012f, .04f, .035f, steel, 1, 6);
            }
    }
    // Bound each rail with the same support planes as a boulder, keeping
    // clearance under the rail and on the rideable side of each post.
    auto beam = [&](V a, V b, float r, V color, bool solid = false) {
        m.tube(a, b, r, r, color, 6, 9);
        if (solid) {
            V axis = (b - a) * .5f;
            auto hull = std::make_shared<Hull>();
            for (size_t k = 0; k < collision::directions.size(); k++)
                hull->limits[k] = fabsf(dot(axis, collision::directions[k])) + r;
            objects.push_back({(a + b) * .5f, length(axis) + r, fabsf(axis.y) + r, false, hull});
        }
    };
    for (float side : {-1.f, 1.f}) {
        auto rim = [&](float z) { return deck(side * 4.91f, z); };
        auto rope = [&](float z) {
            float u = (z - span.start) / lengthZ;
            return rim(z) + up * (2.38f + 6.3f * (2 * u - 1) * (2 * u - 1));
        };
        for (int j = 0; j <= int(lengthZ); j += 2) {
            float z = span.start + j;
            V a = rim(z);
            beam(a - up * .54f, a + up * 1.31f, .106f, wood, true);
            m.tube(a + up, a + up * 1.22f, .114f, .114f, j % 4 ? flora::snow : flora::orange);
            if (suspension)
                beam(rope(z), a, .029f, steel);
            if (j == int(lengthZ))
                continue;
            V b = rim(z + 2);
            for (float h : {.28f, 1.24f})
                beam(a + up * h, b + up * h, .084f, wood, true);
            m.tube(a + up * .75f, b + up * .75f, .023f, .023f, steel, 1);
            if (suspension)
                m.tube(rope(z), rope(z + 2), .11f, .11f, steel, 1);
            else {
                beam(a - up * 3, b - up * 3, .174f, wood);
                beam(a - up * .38f, b - up * 3, .15f, wood);
                beam(b - up * .38f, a - up * 3, .15f, wood);
            }
            for (float d : {1.f, 3.f, 4.76f}) {
                V base = deck(d * side, z) - up * .274f;
                V end = deck(d * side, z + 2) - up * .274f;
                m.box((base + end) * .5f, x * .172f, up * .17f, (end - base) * .51f, wood, 6);
            }
        }
    }
    for (float z : {span.start, span.end}) {
        float h = suspension ? 8.7f : 5.67f;
        V top = deck(0, z) + up * h;
        V post = suspension ? steel : wood;
        // Granite footings and the split faces of the gorge below them.
        // The tops of the nearest blocks sit just below the bridge.
        float dir = z == span.start ? 1 : -1;
        for (float side : {-1.f, 1.f}) {
            for (float d = 11; d < 65; d += rng.range(4.2f, 9.f)) {
                float station = z + dir * rng.range(3.f, 9.f);
                V p = trail::spot(side * d, station);
                float r = std::min((d - 6) * .51f, rng.range(3.7f, 7.71f));
                float height = r * rng.range(1.94f, 3.73f);
                auto buttress = flora::boulder(m, rng, p - up * (.78f * height), r, height);
                if (d < 32)
                    objects.push_back(buttress);
            }
        }
        for (float s : {-1.f, 1.f}) {
            V base = deck(s * 4.93f, z);
            beam(base - up * 2, base + up * (h + .41f), .263f, post, true);
            beam(base + up * (h - 2.48f), top + x * (s * 2.41f), .156f, post);
            for (int j = 0; j < 4; j++) {
                V band = base + up * (.47f + j * .28f);
                m.tube(band, band + up * .17f, .269f, .269f, j % 2 ? flora::orange : flora::snow, 0, 9);
            }
            if (suspension) {
                V anchor = trail::spot(s * 6.74f, z + (z == span.start ? -11 : 11));
                m.tube(base + up * h, anchor, .103f, .103f, steel, 1, 8);
                m.box(anchor, x * .41f, up * .38f, V{0, 0, .47f}, steel, 1);
                objects.push_back({anchor, .48f, .41f, false});
                m.tube(anchor, anchor + up * .46f, .21f, .18f, flora::orange);
            }
        }
        m.box(top, x * 5.51f, up * .24f, V{0, 0, .236f}, post, 6);
        if (!suspension)
            m.box(top + up * .24f, x * 5.51f, up * .039f, V{0, 0, .25f}, flora::snow);
    }
}

inline void water(Mesh& m, int z0, int z1) {
    auto patch = [&](float a, float b, float left, float right, float level, bool river) {
        if (z0 >= b || z1 <= a)
            return;
        float begin = std::max(a, float(z0)), end = std::min(b, float(z1));
        int rows = int(end - begin), cols = int((right - left) * .5f);
        for (int j = 0; j <= rows; ++j)
            for (int i = 0; i <= cols; ++i) {
                float z = begin + j, d = left + 2 * i, x = center(z) + d;
                float y = level - (river ? d * .061f : 0);
                float depth = y - alpineHeight(x, z, false);
                auto k = m.point({x, y, z}, up, {.16f, .49f, .56f}, 12);
                m.vertices[k].branch = {depth, float(river)};
                if (i && j) {
                    m.face(k - cols - 2, k - 1, k);
                    m.face(k - cols - 2, k, k - cols - 1);
                }
            }
    };
    for (auto lake : tarns)
        patch(lake.z - lake.length - 14, lake.z + lake.length + 14, 2, 112, lake.level, false);
    for (auto s : spans)
        patch(s.start + 5, s.end - 5, -104, 104, grade((s.start + s.end) * .5f) - s.depth + 2.31f, true);
}

// Wind piles broken lake ice along the moraine. Project small rafts onto
// the same level as the lake and leave the lower half of each face submerged.
inline void floe(Mesh& m, RNG& rng, V p, float radius) {
    V longAxis = right(rng.range(0, 2 * pi)) * radius;
    V shortAxis = cross(longAxis, up) * rng.range(.42f, .94f);
    V edge = {.29f, .621f, .735f}, crust = {.839f, .955f, .982f};
    float h = rng.range(.12f, .32f) * radius;
    int cuts = 6 + int(rng.unit() * 4);
    unsigned base = m.point(p + up * h, up, crust, 5);
    for (int j = 0; j < cuts; ++j) {
        float a = (j + rng.range(-.21f, .21f)) * 2 * pi / cuts;
        V d = (longAxis * sinf(a) + shortAxis * cosf(a)) * rng.range(.73f, 1.13f);
        V front = normalize(d);
        V lip = p + d + up * h * (1.04f + .5f * cosf(a));
        m.point(lip, up, crust * rng.range(.87f, 1.08f), 5);
        m.point(lip, front, crust * .8f, 5);
        m.point(p + d * 1.16f - up * .21f, front, edge, 5);
        unsigned k = base + 1 + j * 3, l = base + 1 + ((j + 1) % cuts) * 3;
        m.face(base, k, l);
        m.face(k + 1, k + 2, l + 1);
        m.face(l + 1, k + 2, l + 2);
    }
}

inline void lakeshore(Mesh& m, std::vector<Obstacle>& objects, const Tarn& lake, int z0) {
    if (fabsf(z0 + 20 - lake.z) > lake.length + 24)
        return;
    RNG rng{unsigned(z0) * 739391u};
    for (int i = 0; i < 36; ++i) {
        float z = z0 + rng.range(.2f, 39.8f);
        if (fabsf(z - lake.z) > lake.length - 4)
            continue;
        float waterline = shore(lake, z);
        if (i < 16 && lake.z < 2000) {
            float x = center(z) + rng.range(waterline + 7, 86);
            float radius = rng.range(.58f, 3.67f);
            floe(m, rng, V{x, lake.level, z}, radius);
            for (int j = 0; j < 3; ++j) {
                V drift = right(rng.range(0, 2 * pi)) * radius * rng.range(1.3f, 2.5f);
                floe(m, rng, V{x, lake.level, z} + drift, radius * rng.range(.09f, .42f));
            }
        } else {
            float size = rng.range(.72f, 3.4f);
            float bank = i % 2 ? 95 + 8 * sinf(.052f * z) + rng.range(-4, 3) : waterline + rng.range(0, 5);
            float x = center(z) + bank;
            V p = flora::ground(x, z);
            float h = size * rng.range(.85f, 1.68f);
            if (p.y + h < lake.level || bank < width(z) + size * 1.7f + 1.9f || p.y > lake.level + 2.5f ||
                normal(x, z, 1.3f).y < .62f)
                continue;
            // Seat the skerries below the waterline. Far shore contours
            // are sampled more sparsely than the track's riding surface.
            p.y = std::min(p.y - .28f * h, lake.level - .12f);
            auto stone = flora::boulder(m, rng, p, size, h);
            if (bank < 31)
                objects.push_back(stone);
        }
    }
}

inline void trails(Mesh& m, std::vector<Obstacle>& objects, int z0, int z1) {
    auto here = [&](float z) { return z >= z0 && z < z1; };
    water(m, z0, z1);
    for (const auto& lake : tarns)
        lakeshore(m, objects, lake, z0);
    for (auto s : spans)
        if (here(s.start))
            bridge(m, objects, s);
    for (auto f : forks) {
        if (here(f.start))
            for (float side : {-1.f, 1.f})
                trail::marker(m, objects, side * 6.25f, f.start, side);
        // Snow poles define the island separating the two lines.
        for (float z = f.start + 51; z <= f.end - 49; z += 8) {
            if (!here(z))
                continue;
            V p = trail::spot(highLine(z) * .5f + .9f, z);
            m.tube(p, p + up * 1.31f, .071f, .041f, flora::ink, 0, 6);
            m.tube(p + up * .84f, p + up * 1.29f, .064f, .051f, flora::orange, 0, 6);
            objects.push_back({p, .068f, 1.30f, false});
        }
    }
}
} // namespace ice

// A fast ravine landing needs a longer, obstacle-free runout before the
// bend. Edge vegetation and stones still mark the limits of packed dirt.
inline float landingApron(float z) { return smooth(1640, 1670, z) * smooth(1780, 1740, z); }

namespace coast {
inline void beacon(Mesh& m, RNG& rng) {
    const V base{49, sea + 5.2f, 2092}, red{.88f, .092f, .052f}, ivory{1, .958f, .84f}, iron{.063f, .09f, .12f};
    for (int i = 0; i < 18; ++i) {
        V p = base + forward(i * 2.4f) * rng.range(3, 13);
        flora::stone(m, rng, {p.x, sea - 1, p.z}, rng.range(3, 8), rng.range(2, 7));
    }
    flora::boulder(m, rng, base - up * 7, 11, 9);
    auto ring = [&](float a, float b, float r, float s, V tint, float material = 0) {
        m.tube(base + up * a, base + up * b, r, s, tint, material, 24);
    };
    ring(-3, 1.5, 5.4, 4.7, iron);
    ring(1.5, 1.66, 4.7, 4.7, ivory);
    for (int i = 0; i < 5; ++i)
        ring(1.66f + 4 * i, 5.66f + 4 * i, 3.92f - .34f * i, 3.58f - .34f * i, i % 2 ? red : ivory);
    for (int i = 0; i < 4; ++i) {
        float h = 4.5f + i * 4.5f;
        V face = forward(3.78f);
        m.box(base + face * (3.98f - .085f * h) + up * h, right(3.78f) * .37f, up * .83f, face * .17f, iron);
    }
    ring(21.66, 22.2, 2.22, 3.26, iron);
    ring(22.2, 22.32, 3.26, 1.61, ivory);
    ring(22.32, 23.3, 1.61, 1.61, red);
    ring(23.3, 25.6, 1.54, 1.54, V{1, .88, .51}, 15);
    ring(25.6, 25.9, 1.97, 1.97, iron);
    ring(25.9, 27.4, 2.03, .16, red);
    ring(27.4, 29.2, .11, .034, iron);
    for (int i = 0; i < 16; ++i) {
        V dir = forward(pi * i / 8), next = forward(pi * (i + 1) / 8);
        V foot = base + up * 22.28f + dir * 3.16f;
        m.tube(foot, foot + up, .045, .045, iron, 1, 5);
        m.tube(foot + up, foot + up + (next - dir) * 3.16f, .057, .057, iron, 1, 5);
        if (i % 2 == 0)
            m.tube(base + dir * 1.53f + up * 23.25f, base + dir * 1.53f + up * 25.68f, .093, .093, iron);
    }
}
inline void shoreline(Mesh& m, int z0, int z1) {
    // Seat exposed wood against the same meandering crest sampled by both tires.
    for (auto root : roots) {
        if (root.z < z0 || root.z >= z1)
            continue;
        auto point = [&](float d) {
            float lane = d * root.side;
            return trail::spot(lane, rootZ(root, lane)) - up * (.046f + .027f * smooth(-3, 5, d));
        };
        V prev = point(-3);
        for (int i = 1; i <= 50; ++i) {
            float d = -3 + i * .2f, r = .043f + .039f * smooth(-3, 5, d);
            V p = point(d);
            m.tube(prev, p, r, r, V{.37, .209, .116}, 6, 8);
            prev = p;
        }
    }
    if (z0 < 1240)
        return;
    RNG rng{unsigned(z0) * 11881u};
    if (z0 == 2080) {
        beacon(m, rng);
    }
    if (z0 < 1360)
        return;
    for (int i = 0; i < 8; ++i) {
        float z = rng.range(z0, z1), x = center(z) + rng.range(30, 64);
        float r = rng.range(1, 5);
        flora::stone(m, rng, {x, sea - .53f, z}, r, r * rng.range(.64f, 1.43f));
    }
    // Tree-crowned basalt stacks bracket the view out across the inlet.
    if (z0 % 120 == 0) {
        float x = rng.range(102, 161), z = z0 + 14, h = rng.range(9, 23);
        flora::boulder(m, rng, {x, sea - 3, z}, 19, h);
        for (int i = 0; i < 12; i++) {
            float dx = rng.range(-8, 8), dz = rng.range(-9, 9);
            flora::fir(m, rng, {x + dx, sea + 1, z + dz}, h + rng.range(2, 13), .23f, 2);
        }
    }
}
} // namespace coast

inline void scenery(Mesh& m, std::vector<Obstacle>& obstacles, int z0, int z1,
                    std::vector<trail::Fan>* fans = nullptr) {
    using namespace flora;
    RNG rng{unsigned(z0) * 0x52dce729u + 93171};
    if (inlet)
        rng.seed ^= 0x9ee2483du;
    auto side = [&] { return rng.unit() < .5f ? -1.f : 1.f; };
    for (float z : {7.f, finish})
        if (z >= z0 && z < z1)
            gate(m, obstacles, z);
    for (int z = z0; z < z1; z++)
        if (z % 20 == 0 && z > 10 && z < finish && !(glacier && ice::span(z)))
            stakes(m, z);

    struct Tree {
        V p;
        size_t first, last, collider;
    };
    std::vector<Tree> trees;
    // Jitter within staggered cells to preserve gaps between mature trees.
    // Remote slopes require less detail than the playable corridor.
    for (int j = 0; j < z1 - z0; j += 5)
        for (float s : {-1.f, 1.f}) {
            for (float edge = 0; edge < 108; edge += (edge < 30 ? 4.65f : 7.f)) {
                float z = z0 + j + rng.range(.3f, 4.7f);
                // Irregular clearings between the marked trail and the first
                // mature trunks leave room for a rider to steer back in.
                float row = edge + rng.range(1.25f, 4.72f);
                float apron = 3.25f + 2.8f * noise(z * .038f, s * 5.f) + 7.5f * landingApron(z);
                float d = margin(z, s) + row + apron * smooth(18, 0, row);
                float x = center(z) + s * d;
                float density = .94f - .51f * smooth(670, 747, z) * smooth(994, 910, z);
                density *= 1 - (s > 0 ? .99f : .74f) * ridge(z);
                if (z < 86 && d < 24)
                    density *= smooth(18, 86, z);
                if (d > 35)
                    density *= .83f;
                if (glacier) {
                    bool stream = d < 24 && (fabsf(z - 551) < 18 || fabsf(z - 1864) < 18);
                    if (stream || ice::span(z) || (s > 0 && ice::basin(z)))
                        continue;
                    float grove = noise(.037f * x, .035f * z);
                    density = (.13f + smooth(1635, 2020, z) * .58f + .22f * smooth(65, 150, z)) *
                              smooth(.19f, .63f, grove);
                }
                if (inlet) {
                    if (s > 0 && z > 1290)
                        continue;
                    density = (z < 1200 ? .88f : .58f) * smooth(20, 68, z);
                    if (d > 48)
                        density *= .57f;
                }
                if (rng.unit() > density || falls::clearing(x, z))
                    continue;
                V p = ground(x, z);
                float h = rng.range(10, 24) * (1 - .6f * ridge(z));
                if (rng.unit() < .18f)
                    h *= .37f;
                if (blackwater || inlet)
                    h *= 1.28f;
                if (inlet && d < 23)
                    h *= 1.13f;
                if (glacier)
                    h *= .58f + .32f * smooth(1470, 1990, z);
                float r = h * rng.range(.009f, .016f);
                size_t first = m.indices.size();
                if (d < 40)
                    obstacles.push_back({p, r, h, true});
                fir(m, rng, p, h, r, d < 12 ? 0 : (d < 29 ? 1 : 2));
                if (d < 40)
                    trees.push_back({p, first, m.indices.size(), obstacles.size() - 1});
            }
        }
    auto rocksBegin = obstacles.size();
    bool granite = glacier ? z0 < 410 || (z0 >= 880 && z0 < 1350) : z0 >= 680 && z0 < 960;
    for (int i = 0; i < (granite ? 34 : 13); i++) {
        float z = rng.range(z0, z1), r = rng.range(.36f, granite ? 4.3f : 1.87f);
        float sign = side();
        float gap = granite ? 1.8f : 3.6f + 7.8f * landingApron(z);
        float x = center(z) + sign * (margin(z, sign) + r * 1.36f + rng.range(gap, granite ? 11.f : 18.f));
        if (glacier && (ice::span(z) || (sign > 0 && ice::basin(z))))
            continue;
        if (inlet && sign > 0 && z > 1290 && x - center(z) > 12)
            continue;
        V base = ground(x, z);
        if (glacier)
            base.y -= r * (.17f + .41f * smooth(.79f, .37f, normal(x, z, 1.1f).y));
        float h = r * rng.range(.59f, granite ? 1.95f : 1.19f);
        obstacles.push_back(boulder(m, rng, base, r, h));
    }
    // Remove buried trunks and their colliders together. Reverse order
    // keeps the saved ranges valid as earlier trees are considered.
    std::vector<size_t> buried;
    for (auto& tree : trees) {
        for (size_t i = rocksBegin; i < obstacles.size(); ++i) {
            if (collision::contact(obstacles[i], tree.p + up * .44f, .08f).depth > .04f) {
                buried.push_back(&tree - trees.data());
                break;
            }
        }
    }
    for (auto it = buried.rbegin(); it != buried.rend(); ++it) {
        auto& tree = trees[*it];
        m.indices.erase(m.indices.begin() + tree.first, m.indices.begin() + tree.last);
        obstacles.erase(obstacles.begin() + tree.collider);
    }
    for (int i = 0; i < (granite ? 220 : 100); i++) {
        float z = rng.range(z0, z1);
        float d = width(z) * rng.range(.55f, 1.45f);
        float x = center(z) + side() * d;
        float r = rng.range(.029f, d < width(z) ? .089f : .21f);
        if (glacier && (ice::span(z) || snowCover(x, z) > .49f))
            continue;
        if (x < center(z) - width(z))
            x += highLine(z);
        stone(m, rng, ground(x, z) - up * .018f, r, r * rng.range(.44f, .85f));
    }
    if (glacier) {
        ice::trails(m, obstacles, z0, z1);
        for (float z : {15.f, 687.f, 1488.f, 2265.f, 2280.f})
            if (z >= z0 && z < z1)
                trail::crowd(m, obstacles, z, z == 2280 ? 1 : -1, fans);
        if (z0 >= 1880)
            deadwood(m, obstacles, z0);
        return;
    }
    for (int i = 0; i < (granite ? 95 : 250); i++) {
        float z = rng.range(z0, z1), x = center(z) + side() * (width(z) + rng.unit() * rng.unit() * 13);
        bool dry = noise(x * .17f, z * .17f) > .61f;
        float h = rng.range(.15f, .395f);
        for (int j = 0; j < 6; j++) {
            V p = ground(x + rng.range(-.7f, .7f), z + rng.range(-.64f, .64f));
            if (edgeDistance(p.x - center(p.z), p.z) > -.41f && creek(z) < .05f)
                tuft(m, rng, p, h * rng.range(.57f, 1.26f), dry);
        }
    }
    for (int i = 0; i < (granite ? 14 : 46); i++) {
        float z = rng.range(z0, z1);
        float x = center(z) + side() * (width(z) + rng.range(.6f, 15.f));
        float size = rng.range(.47f, 1.21f) * (inlet ? 1.42f : blackwater ? 1.21f : 1.f);
        if (creek(z) > .1f)
            continue;
        if (x < center(z))
            x += highLine(z);
        fern(m, rng, ground(x, z), size);
        fern(m, rng, ground(x + .45f, z + .18f), size * .64f);
    }
    auto here = [&](float z) { return z >= z0 && z < z1; };
    if (here(1209)) {
        trail::marker(m, obstacles, -5.3f, 1209, -1);
        trail::marker(m, obstacles, 5.3f, 1209, 1);
    }
    if (here(1265)) {
        trail::marker(m, obstacles, -5.81f, 1265, -1);
        for (float z = 1268; z <= 1350; z += 6) {
            V p = trail::spot(-5.75f, z);
            m.tube(p - up * .45f, p + up * .65f, .075, .062, ink);
            m.tube(p + up * .4f, p + up * .78f, .081, .081, orange);
            obstacles.push_back({p, .082f, .78f, false});
            fern(m, rng, p, .79f);
        }
    }
    for (float z : {995.f, 1292.f}) {
        if (here(z)) {
            float offset = highLine(z);
            float half = z > 1100 ? 2.7f : 4.3f;
            for (float s : {-1.f, 1.f}) {
                V p = trail::spot(offset + s * half, z), d = right(heading(z)) * s;
                m.tube(p - up * .3f, p + up * 3.35f, .045, .036, ink);
                m.quad(p + up * .9f, p + up * 3.32f, p + up * 3.04f + d * .64f, p + up * 1.23f + d * .68f,
                       orange);
                for (int j = 0; j < 3; j++) {
                    V q = p + up * (1.45f + .44f * j) - forward(heading(z)) * .03f;
                    m.quad(q, q + up * .17f, q + d * .61f + up * .39f, q + d * .61f + up * .22f, ink);
                }
                obstacles.push_back({p, .062f, 3.35f, false});
            }
        }
    }
    if (!inlet && here(268))
        trail::fallen(m, 268, false);
    if (!inlet && here(309))
        trail::fallen(m, 309, true);
    for (float z : {15.f, 985.f, 1424.f, 2275.f})
        if (here(z))
            trail::crowd(m, obstacles, z, z == 985 ? 1 : -1, fans);
    deadwood(m, obstacles, z0);
    railFence(m, obstacles, z0, z1);
    if (inlet)
        coast::shoreline(m, z0, z1);
    if (blackwater)
        for (auto& reach : falls::reaches)
            if (here(reach.station))
                falls::canyon(m, obstacles, reach, boulder, fir);
    if (here(1860) || ((blackwater || inlet) && here(551))) {
        for (int j = 0; j < 180; j++) {
            float z = (here(551) ? 540.f : 1854.f) + rng.range(0, 21), d = side() * rng.range(2.37f, 6.62f);
            float r = rng.range(.052f, .33f) * smooth(1.7f, 4.2f, fabsf(d));
            // The first ford sits just beyond a curve. Leave the
            // downslope approach free of the larger river cobbles.
            if ((blackwater || inlet) && z < 1000)
                r *= .36f + .64f * smooth(width(z) + .94f, width(z) + 2.1f, fabsf(d));
            V p = trail::spot(d, z) - up * (r * .23f);
            stone(m, rng, p, r, r * .95f);
            if (r > .22f)
                obstacles.push_back({p, r, r * .91f, false});
        }
    }
}
} // namespace red
