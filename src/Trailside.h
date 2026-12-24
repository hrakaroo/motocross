#pragma once
#include "Mesh.h"
#include "Course.h"
#include "Spectator.h"
namespace red::trail {
constexpr V red{.98f, .22f, .041f}, dark{.081f, .106f, .13f}, white{.98f, .95f, .87f};
inline V spot(float d, float z) {
    float x = center(z) + d;
    return {x, height(x, z), z};
}
// A pair of differently coloured directional boards marks the split.
// The elevated line gets a takeoff profile and the low road a straight bar.
inline void marker(Mesh& m, std::vector<Obstacle>& objects, float d, float z, float side) {
    V p = spot(d, z), x = right(heading(z)), f = forward(heading(z));
    V c = p + up * 1.68f;
    m.tube(p - up * .26f, c + up * .5f, .07, .056, dark, 3, 8);
    objects.push_back({p, .09f, 2.2f, false});
    m.box(c, x * .66f, up * .48f, f * .04f, dark);
    c -= f * .047f;
    V color = side < 0 ? red : V{.15, .76, .67};
    m.quad(c - x * .66f - up * .48f, c + x * .66f - up * .48f, c + x * .66f - up * .39f,
           c - x * .66f - up * .39f, color);
    auto line = [&](float a, float b, float u, float v, float w, V dye) {
        V r = c + x * (side * a) + up * b, s = c + x * (side * u) + up * v;
        V t = normalize(cross(s - r, f)) * w;
        m.quad(r - t, r + t, s + t, s - t, dye);
    };
    line(-.35f, -.17f, .19f, .28f, .064f, white);
    line(.20f, .29f, .20f, -.05f, .06f, white);
    line(.26f, .29f, -.14f, .29f, .06f, white);
    line(-.47f, -.28f, .48f, -.28f, .034f, color);
    if (side < 0)
        line(.08f, -.28f, .46f, -.10f, .048f, color);
    for (int i = 0; i < 3; i++)
        m.tube(p + up * (.28f * i + .25f), p + up * (.28f * i + .39f), .075, .075, color);
}
inline void crowd(Mesh& m, std::vector<Obstacle>& objects, float z0, float side, std::vector<Fan>* fans) {
    RNG rng{unsigned(z0 * 251)};
    V last = {};
    for (int i = 0; i <= 8; i++) {
        float z = z0 + i * 1.28f;
        float d = side * (margin(z, side) + .64f);
        V a = spot(d, z), p = spot(d + side * .84f, z);
        m.tube(a - up * .25f, a + up * 1.12f, .046, .046, white);
        objects.push_back({a, .096f, 1.13f, false});
        if (i) {
            V u = last + up * .95f, v = a + up * .95f;
            m.quad(u, v, v - up * .52f, u - up * .52f, i % 2 ? red : dark);
            for (int k = 1; k < 5; k++)
                objects.push_back({last + (a - last) * (k * .2f), .19f, 1.f, false});
        }
        last = a;
        bool clear = true;
        for (const auto& o : objects)
            if (fabsf(p.z - o.p.z) < o.radius + .5f && length(p - o.p) < o.radius + .55f)
                clear = false;
        V toward = normalize(-side * right(heading(z)) - forward(heading(z)) * .43f);
        if (clear && fans) {
            V skin = V{.81, .55, .374} * rng.range(.51f, 1.18f);
            fans->push_back({p, toward, skin, rng.range(.88f, 1.09f), rng.range(0, 2 * pi), i + int(z0 / 10)});
        }
    }
}
inline void fallen(Mesh& m, float z0, bool log) {
    V bark = {.28, .153, .081}, wood = {.71, .5, .29};
    float start = log ? .56f : -4.8f;
    auto at = [&](float d) {
        float z = z0 + (log ? .24f * d : -.36f * d + .14f * sinf(d * 3));
        V p = spot(d, z);
        float lift = log ? .136f * smooth(4.3f, 5.9f, d) - .101f - .056f * smooth(2.55f, 3.5f, d) : -.041f;
        return p + up * lift;
    };
    V last = at(start);
    for (int i = 1; i <= 48; i++) {
        float d = start + (.21f * i);
        V next = at(d);
        float r = log ? .115f + .056f * smooth(2.55f, 3.5f, d) : .053f;
        m.tube(last, next, r, r, bark * (.94f + .06f * sinf(i * 8.1f)), 6, 12);
        // Break up the top of the trunk with long splinters and strips of bark.
        if (log)
            for (int k = 0; k < 5; k++) {
                V strip = r * (up * cosf((k - 2) * .41f) + V{-.24f, 0, 1} * sinf((k - 2) * .41f));
                m.tube(last + strip, next + strip, .008, .008, k == 2 ? wood * .73f : bark * .63f, 6, 5);
            }
        if (log && (i == 1 || i == 48)) {
            V p = i == 1 ? last : next, tip = p + normalize(next - last) * (i == 1 ? -.006f : .006f);
            m.tube(p, tip, .102, .102, wood, 0, 14);
        }
        if (i % 5 == 0) {
            V end = spot(d + .68f, next.z - .74f);
            m.tube(next, end - up * .023f, r * .58f, .014f, bark, 6, 7);
        }
        last = next;
    }
}
// A flock above the ridge. Each bird banks around a common thermal with
// independent wing beats and short glides.
inline void birds(Mesh& m, float time, float z) {
    if (z < 1180 || z > 1700)
        return;
    for (int i = 0; i < 9; ++i) {
        float a = .245f * time + i * .84f, r = 17 + i * 1.85f;
        V x = right(a), f = -forward(a);
        V p = V{center(1480) - 4, elevation(1480) + 9 + i * .93f, 1480} + x * r;
        float beat = .36f * sinf(time * 5.9f + i * 1.73f) * smooth(.0f, .6f, sinf(a * 3));
        m.ellipsoid(p, x * .086f, up * .076f, f * .33f, dark);
        m.tri(p - f * .12f, p - f * .49f - x * .13f, p - f * .49f + x * .13f, dark);
        for (float s : {-1.f, 1.f}) {
            V elbow = p + s * x * .47f + up * (.085f + .28f * beat + .1f * s);
            V tip = p + s * x * .96f + up * (beat + .21f * s) - f * .088f;
            m.quad(p + f * .12f, p - f * .16f, elbow - f * .16f, elbow + f * .115f, dark);
            m.tri(elbow + f * .115f, elbow - f * .16f, tip, dark);
            for (int k = 0; k < 4; k++)
                m.tri(elbow - f * (.036f * k), tip - f * (k * .046f), elbow - f * (.036f * k + .08f), dark);
        }
    }
}
} // namespace red::trail
