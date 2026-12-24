#pragma once
#include "Weather.h"
#include "Pose.h"
#include "Mesh.h"
#include <deque>
namespace red {
constexpr V powder = {.79f, .898f, .98f};
// Tire forces point into the turn. Loose ground leaves the contact patch
// in the opposite direction. Keep seeds independent of camera and age.
inline void gravelSpray(Mesh& solids, const Bike& b, float age, bool rear) {
    if (b.crashed || age > .72f || !(b.contacts & (rear ? 2 : 1)))
        return;
    V p = rear ? b.rearPatch : b.frontPatch;
    Surface soil = surface(p.x, p.z);
    if (soil == Mud || soil == Grass || soil == Timber)
        return;
    float speed = sat(length(b.v) / 9);
    float turn = rear ? b.rearSpray() : b.frontThrow;
    float spin = rear ? std::max(b.driveSlip, b.rearSlide() * .69f) : 0;
    float power = sat(.09f * speed + .83f * fabsf(turn) + spin * 1.25f + .21f * b.brake) * speed;
    float loose = (soil == Gravel || soil == Loose) ? 1.f : (soil == Stone ? .39f : .54f);
    if (soil == Snow)
        loose = 1.13f - .41f * b.wetness();
    RNG rng{unsigned(lroundf(b.time * 120)) * 73109u + (rear ? 1117u : 9001u)};
    int count = int(rng.unit() + power * loose * (rear ? 14 : 6));
    V f = forward(b.yaw), r = right(b.yaw);
    for (int j = 0; j < count; j++) {
        V v = r * (rng.range(-1.8f, 1.8f) + turn * rng.range(2.9f, 6.8f)) +
              up * rng.range(1.25f, 5.7f) * (rear ? 1.f : .67f) -
              f * (rear ? rng.range(1.1f, 4.5f) + spin * rng.range(1.3f, 5.f) : -.24f * length(b.v));
        float scale = .36f + .64f * power;
        V q = p + v * (age * scale) + up * (.028f - 4.905f * age * age);
        float size = rng.range(.011f, .039f) * scale;
        float a = rng.range(0, pi) + age * 18;
        V color = (soil == Gravel || soil == Stone ? V{.43f, .408f, .374f} : V{.415f, .239f, .123f}) *
                  rng.range(.55f, 1.49f);
        float floor = height(q.x, q.z);
        if (soil == Snow) {
            // Snow clumps break up on impact instead of skipping.
            if (q.y < floor)
                continue;
            color = powder * rng.range(.83f, 1.09f);
            size *= smooth(.72f, .39f, age);
            if (size < .004f)
                continue;
        } else if (q.y < floor) {
            // One inelastic skip followed by a short roll on the gravel.
            float fall = v.y * scale;
            float t = (fall + sqrtf(std::max(0.f, fall * fall + 19.62f * (p.y + .028f - floor)))) / 9.81f;
            float after = std::max(0.f, age - t);
            q -= (v - up * v.y) * (.64f * after * scale);
            q.y = height(q.x, q.z) + size + std::max(0.f, after * (fall * .34f - 4.905f * after));
            size *= smooth(.72f, .51f, age);
            if (size < .004f)
                continue;
        }
        V axis = right(a) * size, side = forward(a) * size;
        V tip = up * (size * .76f * cosf(a)) + side * (.76f * sinf(a));
        solids.ellipsoid(q, axis * 1.16f, tip, cross(axis, tip) / size, color, 5, 5, 3);
    }
}

// Use recorded poses to reconstruct dust and tracks identically in replays.
inline void roost(Mesh& m, Mesh& dust, const std::deque<Bike>& path, size_t end, V x, V y, bool rival = false) {
    if (path.empty() || end >= path.size())
        return;
    const auto& now = path[end];
    // Pale exhaust condensate dissipates rapidly behind the silencer.
    for (int i = int(end); i >= 0 && now.time - path[i].time < .56f; i -= 4) {
        const Bike& b = path[i];
        if (b.crashed)
            continue;
        auto frame = moto::mounted(b);
        float t = now.time - b.time;
        float heat = sat(b.rpm / 10000);
        V p = frame.at(.148f, .555f, -.934f) - frame.z * t * (1.09f + 2.6f * heat) +
              up * t * (.41f + t * .51f) + frame.x * (.042f * sinf(b.time * 43) * t);
        float size = .039f + t * (.41f + .23f * heat);
        float a = (.072f + .069f * heat) * smooth(.56f, 0, t) * smooth(17, 3, length(b.v));
        if (a < .002f)
            continue;
        V c = {.69f, .737f, .77f};
        unsigned k = dust.point(p - size * x - size * y, {0, 0, 0}, c, a);
        dust.point(p + size * x - size * y, {1, 0, 0}, c, a);
        dust.point(p + size * x + size * y, {1, 1, 0}, c, a);
        dust.point(p - size * x + size * y, {0, 1, 0}, c, a);
        dust.face(k, k + 1, k + 2);
        dust.face(k, k + 2, k + 3);
    }
    // Impacts arrive on individual ticks, including during slow motion.
    for (int i = int(end); i >= 0 && now.time - path[i].time < .8f; --i) {
        const auto& b = path[i];
        bool slide = b.scrape > .05f && lroundf(b.time * 120) % 5 == 0;
        if (!slide && b.strikeSpeed < 2.7f)
            continue;
        V hit = slide ? b.scrapePoint : b.strikePoint;
        auto material = surface(hit.x, hit.z);
        if (material == Timber)
            continue;
        float t = now.time - b.time;
        float power = slide ? .46f * b.scrape : sat(b.strikeSpeed / 9);
        RNG rng{unsigned(lroundf(b.time * 120)) * 2969u};
        if (!b.crashed && power > .35f) {
            for (int j = 0; j < int(68 * power); j++) {
                V d = right(rng.range(0, 2 * pi));
                V p = b.strikePoint + d * (.13f + t * rng.range(1.7f, 6.4f) * power);
                p.y += .045f + t * (rng.range(1.2f, 4.3f) * power - 4.905f * t);
                if (p.y < height(p.x, p.z))
                    continue;
                float r = rng.range(.012f, .045f);
                V chips = material == Snow ? powder : V{.31f, .203f, .12f};
                m.ellipsoid(p, d * r, up * (.75f * r), cross(d, up) * r, chips * rng.range(.6f, 1.5f), 5, 5, 3);
            }
        }
        for (int j = 0; j < 12; j++) {
            V d = right(rng.range(0, 2 * pi));
            V p = hit + d * rng.range(.07f, .35f) +
                  t * (d * rng.range(1, 3) + up * rng.range(.34f, 1.7f)) * power;
            float size = rng.range(.14f, .43f) + t * .61f;
            float a = (.32f - .21f * b.weather()) * power * smooth(.8f, .03f, t);
            V color = b.wetness() > .5f ? V{.41f, .37f, .31f} : V{.73f, .56f, .39f};
            if (material == Snow)
                color = powder;
            unsigned k = dust.point(p - size * x - size * y, {0, 0, 0}, color, a);
            dust.point(p + size * x - size * y, {1, 0, 0}, color, a);
            dust.point(p + size * x + size * y, {1, 1, 0}, color, a);
            dust.point(p - size * x + size * y, {0, 1, 0}, color, a);
            dust.face(k, k + 1, k + 2);
            dust.face(k, k + 2, k + 3);
        }
    }
    V last = {}, lastWidth = {};
    float lastAngle = 0;
    bool connected = false;
    // Anchor emissions to the simulation clock. At variable frame rates
    // the same droplets must survive from one render to the next.
    int newest = int(end) - (int(lroundf(now.time * 120)) & 1);
    for (int i = newest; i >= 0 && (!rival || i > newest - 124); i -= rival ? 4 : 2) {
        const auto& b = path[i];
        float age = now.time - b.time;
        if (age > .8f && fabsf(b.p.z - now.p.z) > 65) {
            connected = false;
            continue;
        }
        gravelSpray(m, b, age, false);
        gravelSpray(m, b, age, true);
        splash(m, dust, b, age, false, x, y);
        splash(m, dust, b, age, true, x, y);
        if (!(b.contacts & 2) || b.crashed || length(b.v) < 1) {
            connected = false;
            continue;
        }
        V f = forward(b.yaw), r = right(b.yaw);
        V p = b.rearPatch;
        p.y = height(p.x, p.z) + .019f;
        Surface s = surface(p.x, p.z);
        V dirt = s == Gravel || s == Stone ? V{.42, .4, .375} : V{.44, .287, .185};
        float slide = b.rearSlide();
        V width = (.083f + .058f * slide) * r;
        if (connected && length(p - last) < 1.f && b.rearMud < .12f) {
            float opacity = (.38f + .39f * sat(b.slip * 3 + b.brake)) * (.66f + .34f * smooth(6, 3, age));
            if (opacity > 0) {
                V pigment = dirt * (.31f - .19f * slide);
                if (s == Snow)
                    pigment = V{.31f, .45f, .56f} * (1 - .34f * slide);
                unsigned k = dust.point(p - width, {-1, b.rearAngle, 0}, pigment, -opacity);
                dust.point(p + width, {1, b.rearAngle, 0}, pigment, -opacity);
                dust.point(last + lastWidth, {1, lastAngle, 0}, pigment, -opacity);
                dust.point(last - lastWidth, {-1, lastAngle, 0}, pigment, -opacity);
                dust.face(k, k + 1, k + 2);
                dust.face(k, k + 2, k + 3);
            }
        }
        last = p;
        lastWidth = width;
        lastAngle = b.rearAngle;
        connected = true;
        if (age > 1.2f || b.wetness() > .55f || b.rearMud > .06f || s == Timber)
            continue;
        RNG rng{unsigned(lroundf(b.time * 120)) * 927707u};
        float power = sat(.095f + .37f * slide + .82f * b.driveSlip + .24f * b.throttle +
                          .42f * b.brake + .51f * fabsf(b.rearSpray())) *
                      sat(length(b.v) * .12f);
        V dir = r * (rng.range(-1.6f, 1.6f) + 5.5f * b.rearSpray()) - f * rng.range(1, 4);
        if (s == Mud || s == Grass || s == Stone)
            continue;
        V q = p + dir * (.33f * age) + up * (age * rng.range(.32f, 1.15f));
        float size = (.18f + age * 1.06f) * rng.range(.72f, 1.4f);
        V color = s == Snow ? powder : dirt * 1.82f;
        float alpha = power * (1 - age / 1.2f) * .31f;
        unsigned k = dust.point(q - size * x - size * y, {0, 0, 0}, color, alpha);
        dust.point(q + size * x - size * y, {1, 0, 0}, color, alpha);
        dust.point(q + size * x + size * y, {1, 1, 0}, color, alpha);
        dust.point(q - size * x + size * y, {0, 1, 0}, color, alpha);
        dust.face(k, k + 1, k + 2);
        dust.face(k, k + 2, k + 3);
    }
}
} // namespace red
