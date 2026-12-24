#pragma once
#include "Course.h"
#include "Pose.h"

namespace red::collision {
// Support planes fitted to each boulder's actual vertices, including
// overhangs. A sphere outside any expanded plane cannot touch the rock.
inline const auto directions = [] {
    std::array<V, 26> axes;
    int i = 0;
    for (int x = -1; x <= 1; x++)
        for (int y = -1; y <= 1; y++)
            for (int z = -1; z <= 1; z++)
                if (x || y || z)
                    axes[i++] = normalize(V{float(x), float(y), float(z)});
    return axes;
}();
inline bool near(const Obstacle& o, V p, float extent) {
    V d = p - o.p;
    float r = o.radius + extent;
    return fabsf(d.z) < r && fabsf(d.x) < r && d.y < o.height + extent && (o.hull || d.y > -extent - o.radius);
}
struct Hit {
    V normal = {};
    float depth = 0;
};
inline Hit contact(const Obstacle& o, V p, float radius) {
    if (!near(o, p, radius))
        return {};
    V d = p - o.p;
    if (o.hull) {
        Hit hit{up, 1e5f};
        for (size_t i = 0; i < directions.size(); ++i) {
            V n = directions[i];
            float depth = o.hull->limits[i] + radius - dot(n, d);
            if (depth <= 0)
                return {};
            if (depth < hit.depth)
                hit = {n, depth};
        }
        return hit;
    }
    float top = o.height + radius - d.y;
    d.y = 0;
    float r = length(d), overlap = radius + o.radius - r;
    if (top < overlap)
        return {up, top};
    return {r > 1e-5f ? d / r : V{1, 0, 0}, std::max(0.f, overlap)};
}
template <class Check> inline void machine(const Bike& b, moto::Frame f, Check check) {
    for (int i : {0, 1}) {
        V hub = f.at(0, i ? b.rear : b.front, i ? -.74f : .74f);
        V axis = i ? f.z : f.turn(moto::barAngle(b)).z;
        check(hub, .16f);
        for (int j = 0; j < 16; j++) {
            float a = 2 * pi * j / 16;
            check(hub + .25f * (axis * cosf(a) + f.y * sinf(a)), .104f);
        }
    }
    check(f.at(0, .27f, 0), .245f);
    check(f.at(0, .55f, .18f), .22f);
    check(f.at(0, .59f, -.22f), .17f);
    check(f.at(0, .64f, -.55f), .14f);
    check(f.at(0, .73f, -.86f), .13f);
    check(f.at(0, .67f, .77f), .16f);
    check(f.at(0, .67f, 1.f), .135f);
    check(f.at(.15f, .53f, -.84f), .108f);
    check(f.at(.15f, .483f, -.67f), .099f); // muffler barrel
    check(f.at(.15f, .434f, -.553f), .081f);
    check(f.at(0, .74f, -1.f), .106f);
    auto bars = moto::handlebars(b, f);
    for (float s : {-1.f, 1.f}) {
        check(moto::gripFrame(b, bars, s).at(.374f * s, .073f, .008f), .118f);
        check(f.at(.18f * s, .17f, -.1f), .105f);
        check(f.at(.092f * s, .058f, .214f), .091f); // skid plate corners
    }
}
template <class Check> inline void rider(moto::Frame f, const Bike& b, Check check) {
    check(f.o, .18f);
    check(f.at(0, .22f, 0), .205f);
    check(f.at(0, .43f, 0), .20f);
    check(f.at(0, .653f, .08f), .193f);
    check(f.at(0, .70f, .242f), .131f);
    for (float s : {-1.f, 1.f}) {
        auto l = moto::released(f, b, s);
        check(l.shoulder, .10f);
        check(l.elbow, .096f);
        check(l.hand, .09f);
        check((l.thigh + l.knee) * .5f, .118f);
        check(l.knee, .128f);
        check((l.knee + l.foot) * .5f, .099f);
        check(l.foot, .10f);
        check(l.foot + f.z * .128f, .106f);
    }
}
inline bool mountedHit(const Bike& b, const Obstacle& o) {
    bool hit = false;
    auto check = [&](V p, float r) {
        if (!hit)
            hit = contact(o, p, r).depth > 0;
    };
    auto f = moto::mounted(b);
    machine(b, f, check);
    auto body = moto::torso(b, f);
    check(body.at(0, .65f, .11f), .21f);
    check(body.at(0, .35f, 0), .255f);
    check(body.o, .18f);
    for (float s : {-1.f, 1.f}) {
        auto limb = moto::limbs(b, f, body, s);
        check(limb.elbow, .128f);
        check(limb.knee, .14f);
        check((limb.knee + limb.foot) * .5f, .103f);
        check(limb.foot, .135f);
    }
    return hit;
}
} // namespace red::collision
