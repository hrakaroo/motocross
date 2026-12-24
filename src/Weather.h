#pragma once
#include "Mesh.h"
#include "Course.h"
namespace red {
// Each streak is a short exposure of a falling drop relative to the
// moving camera. The same world-space lattice follows the rider in replay.
inline void rainfall(Mesh& particles, const Bike& b, V eye, V x, V y, V z) {
    RNG rng{0xb37f};
    auto wrap = [](float distance, float period) {
        return distance - period * floorf(distance / period + .5f);
    };
    V middle = eye + z * 10;
    for (int i = 0; i < 11500; i++) {
        V fall = {1.6f, rng.range(-15, -9), .42f};
        V seed = {rng.range(0, 32), rng.range(0, 22), rng.range(0, 32)};
        V d = seed + fall * b.time - middle;
        V p = middle + V{wrap(d.x, 32), wrap(d.y, 22), wrap(d.z, 32)};
        float depth = dot(p - eye, z);
        if (depth < .8f || depth > 24 || fabsf(dot(p - eye, y)) > depth * .75f ||
            fabsf(dot(p - eye, x)) > depth * 1.32f)
            continue;
        V trail = (fall - b.v) * .016f;
        V perp = cross(z, trail);
        V width = perp * (.00083f * depth / std::max(.04f, length(perp)));
        float opacity = (.18f + .35f * hash2(i, 11)) * smooth(24, 8, depth) * smooth(.8f, 2, depth);
        V color = {.8f, .88f, .95f};
        unsigned k = particles.point(p - width, {0, 0, 0}, color, 2 + opacity * b.weather());
        particles.point(p + width, {1, 0, 0}, color, 2 + opacity * b.weather());
        particles.point(p + trail + width, {1, 1, 0}, color, 2 + opacity * b.weather());
        particles.point(p + trail - width, {0, 1, 0}, color, 2 + opacity * b.weather());
        particles.face(k, k + 1, k + 2);
        particles.face(k, k + 2, k + 3);
    }
}
// Lateral sheets of water from the front contact, heavier rear clods
// thrown backwards by spin. Birth time is the recorded contact tick.
inline void splash(Mesh& solids, Mesh& mist, const Bike& b, float age, bool rear, V x, V y) {
    float depth = rear ? b.rearMud : b.frontMud;
    if (!(b.contacts & (rear ? 2 : 1)) || age > .8f || b.crashed)
        return;
    float speed = length(b.v);
    float turn = rear ? b.rearSpray() : b.frontThrow;
    float wet = std::max(depth, b.wetness() * (.23f + .23f * fabsf(turn)));
    float strength = wet * sat(speed / 12) + depth * sat(b.slip) * .36f;
    if (strength < .05f)
        return;
    V p = rear ? b.rearPatch : b.frontPatch;
    V f = forward(b.yaw), r = right(b.yaw);
    RNG rng{unsigned(lroundf(b.time * 120)) * 2654435761u + (rear ? 1907u : 371u)};
    float kick = sat((rear ? b.driveSlip : .1f) + .45f * fabsf(turn) + b.brake * .36f);
    V brown = {.32f, .19f, .108f}, water = {.69f, .73f, .75f};
    // Stream water above the mud bed fans outward in a lighter sheet.
    float flow = creek(p.z);
    float muddy = smooth(.03f, .42f, depth) * (1 - .81f * flow);
    strength *= 1 + .14f * flow;
    int count = int(strength * (rear ? 29 : 20));
    for (int i = 0; i < count; i++) {
        float side = (i & 1) ? 1 : -1;
        float lift = rng.range(.8f, 4.6f) * (rear ? 1 + .58f * kick : .84f);
        float horizontal = rng.range(.9f, 5.9f) * (rear ? .64f : 1.f);
        V velocity = up * lift + r * (side * horizontal + turn * (rear ? 7.8f : 6.5f)) +
                     f * (rear ? -rng.range(.5f, 5.5f) * (1 + kick) : speed * rng.range(.13f, .52f));
        velocity *= .35f + .65f * strength;
        V q = p + velocity * (age / (1 + .85f * age)) + up * (.038f - 4.905f * age * age);
        float size = rng.range(.003f, .021f) * (1 + .38f * kick);
        V color = (water + (brown - water) * muddy) * rng.range(.6f, 1.5f);
        // Consume the same random stream after earlier droplets hit the ground.
        float glint = i % 4 == 1 ? rng.range(.32f, 1) : 0.f;
        if (q.y < height(q.x, q.z))
            continue;
        if (i % 5 == 0 && muddy > .35f) {
            // A rotating lump with uneven faces, not a camera-facing square.
            V a = right(i * 2.4f + age * 18) * size;
            V c = cross(a, up);
            solids.ellipsoid(q, a * .92f, up * size * 1.25f, c * .74f, color, 7, 5, 4);
        } else {
            V streak = velocity - up * (age * 9.81f);
            V a = x * size, v = y * size + streak * .0028f;
            color += V{.32f, .32f, .31f} * glint;
            float opacity = (.53f + .45f * muddy) * smooth(.8f, .25f, age);
            unsigned k = mist.point(q - a - v, {0, 0, 0}, color, opacity);
            mist.point(q + a - v, {1, 0, 0}, color, opacity);
            mist.point(q + a + v, {1, 1, 0}, color, opacity);
            mist.point(q - a + v, {0, 1, 0}, color, opacity);
            mist.face(k, k + 1, k + 2);
            mist.face(k, k + 2, k + 3);
        }
    }
    if (age > .47f)
        return;
    for (float side : {-1.f, 1.f}) {
        V q = p + up * (.06f + age * 1.1f) + r * (side * (.12f + age * 2.7f) + age * turn * 5.f) +
              f * age * (rear ? -2 : 5);
        V a = x * (.14f + .65f * age), c = y * (.17f + .5f * age);
        float alpha = strength * .25f * smooth(.47f, .035f, age);
        V color = water + (brown * 1.54f - water) * muddy;
        unsigned k = mist.point(q - a - c, {0, 0, 0}, color, alpha);
        mist.point(q + a - c, {1, 0, 0}, color, alpha);
        mist.point(q + a + c, {1, 1, 0}, color, alpha);
        mist.point(q - a + c, {0, 1, 0}, color, alpha);
        mist.face(k, k + 1, k + 2);
        mist.face(k, k + 2, k + 3);
    }
}
} // namespace red
