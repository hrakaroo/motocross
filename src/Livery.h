#pragma once
#include "Mesh.h"

namespace red::moto {
constexpr V coal{.086, .083, .095}, dark{.16, .15, .16}, steel{.47, .45, .43}, alloy{.78, .77, .74},
    ivory{.98, .94, .84}, flame{1, .27, .06}, redPaint{.84, .055, .04}, wine{.47, .055, .045},
    gold{.91, .59, .22}, ink{.075, .10, .14}, slate{.17, .21, .26};
constexpr float textile = .25f, leather = .5f;
constexpr Frame identity{{}, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}};

// Distinguish the plastic colour, graphics, number plate, goggle coating
// and matching fabrics. The same mechanical parts keep their own finishes.
struct Livery {
    V paint, trim, shadow, plate, legend, lens, jersey, boot;
    enum Mark { Slash, Ridge, Crown } mark;
};
constexpr int kitIndex(int index) { return index == 1 || index == 2 ? index : 0; }
inline const Livery& livery(int index) {
    static constexpr Livery kits[] = {
        {redPaint, flame, wine, ivory, ink, {1, .66, .19}, flame, ivory, Livery::Slash},
        {{.015, .76, .94},
         {.88, .996, 1},
         {.016, .26, .44},
         {.039, .123, .223},
         {.79, 1, 1},
         {.18, .82, 1},
         {.045, .89, .98},
         {.82, .96, 1},
         Livery::Ridge},
        {{.092, .099, .122},
         {1, .72, .225},
         {.235, .161, .075},
         {.075, .073, .079},
         {1, .828, .37},
         {1, .72, .19},
         {.149, .148, .157},
         {.154, .153, .161},
         Livery::Crown}};
    return kits[kitIndex(index)];
}

// A small repeating team badge on the bike and protective equipment.
// All three marks fit the same bounding rectangle [-1,1] in each axis.
inline void insignia(Mesh& m, const Livery& kit, V origin, V x, V y) {
    auto p = [&](float u, float v) -> V { return origin + u * x + v * y; };
    switch (kit.mark) {
    case Livery::Ridge:
        m.tri(p(-1, -.73), p(-.42, .49), p(-.21, .04), kit.paint, 2);
        m.tri(p(-.71, -.73), p(.12, 1), p(-.13, -.73), kit.trim, 2);
        m.tri(p(.12, 1), p(.66, -.16), p(.14, -.50), kit.paint, 2);
        m.tri(p(.46, -.73), p(.74, .13), p(1, -.73), kit.trim, 2);
        break;
    case Livery::Crown:
        m.quad(p(-.76, -.39), p(-1, .78), p(-.36, .12), p(-.15, -.39), kit.trim, 1);
        m.tri(p(-.54, -.39), p(0, 1), p(.54, -.39), kit.legend, 1);
        m.quad(p(.76, -.39), p(1, .78), p(.36, .12), p(.15, -.39), kit.trim, 1);
        m.quad(p(-.73, -.61), p(.73, -.61), p(.67, -.93), p(-.67, -.93), kit.legend, 1);
        break;
    default:
        for (int i = 0; i < 3; ++i) {
            float u = -.97f + .52f * i;
            m.quad(p(u, -.84), p(u + .31f, -.84), p(u + .88f, .84), p(u + .57f, .84), i == 2 ? kit.trim : ivory,
                   2);
        }
    }
}

// Rigid components are generated once in local metres. Animation only
// transforms their positions and normals, preserving local wear coordinates.
inline void appendPart(Mesh& m, const Mesh& part, Frame f) {
    unsigned offset = m.vertices.size();
    auto rotate = [&](V v) { return v.x * f.x + v.y * f.y + v.z * f.z; };
    for (const auto& v : part.vertices)
        m.vertices.push_back({f.o + rotate(v.p), rotate(v.n), v.color, v.mat, v.mud, v.branch});
    auto first = m.indices.size();
    m.indices.resize(first + part.indices.size());
    for (size_t i = 0; i < part.indices.size(); i++)
        m.indices[first + i] = offset + part.indices[i];
}

// Deposits are rooted under the surface. Each grows from a tiny smear to
// a raised lump as the load increases, then shrinks in place as it dries.
// Scatter and material variation come from the part's seed, never the frame.
struct Deposits {
    RNG rng;
    float amount, wet;
    void patch(Mesh& m, V center, V x, V y, V normal, float height) {
        float onset = rng.range(0, .77f);
        float tint = rng.range(.76f, 1.15f);
        if (amount <= onset)
            return;
        float fill = smooth(onset, onset + .34f, amount);
        V color = V{.398, .264, .176} * (tint * (1 - .31f * wet));
        float w = sqrtf(fill);
        unsigned apex = m.point(center + normal * (height * fill), normal, color);
        constexpr float u[] = {-1.f, -.54f, .53f, 1.f, .43f, -.61f};
        constexpr float v[] = {-.17f, -.89f, -.75f, .06f, 1.f, .79f};
        for (int k = 0; k < 6; k++) {
            V d = x * u[k] + y * v[k];
            m.point(center + d * w - normal * (.27f * height), normalize(normal + normalize(d) * w),
                    color * (.6f + .22f * u[k]));
            m.face(apex, apex + k + 1, apex + (k + 1) % 6 + 1);
        }
    }
};
} // namespace red::moto
