#pragma once
#include "Collision.h"

namespace red {
struct Crash {
    struct Motion {
        V velocity = {}, spin = {};
    } bike, rider;
    std::array<V, 4> rates{};
    bool sliding = false;
    float frontSpin = 0, rearSpin = 0;
    void begin(Bike& b, float pitchRate, bool slide) {
        sliding = slide;
        lastKick = {};
        b.chassis = moto::mounted(b);
        b.torso = moto::torso(b, b.chassis);
        float speed = length(b.v);
        float energy = sat(speed / 18);
        frontSpin = speed / .34f;
        rearSpin = frontSpin * (1 + .35f * b.driveSlip - .9f * b.brakeSlide);
        V side = right(b.yaw), f = forward(b.yaw);
        float sign = b.roll < 0 ? -1 : 1;
        V lateral = side * sign;
        // Front impacts arrest the chassis first. The rider retains more
        // of the approach velocity and rotates forward about the shoulders.
        float endOver = slide ? .22f : 1.f;
        float spin = std::clamp(-pitchRate, -4.f, 4.f);
        bike.velocity = b.v * .55f + energy * (up * 3.65f - lateral * 1.55f);
        rider.velocity = b.v * .82f + energy * (up * 3.05f + lateral * 2.05f);
        bike.velocity.y = std::max(bike.velocity.y, energy * 2.85f);
        rider.velocity.y = std::max(rider.velocity.y, energy * 2.52f);
        bike.spin =
            side * (endOver * energy * 8.4f + spin) - sign * (f * (2.6f + energy * 2) + up * (2.8f * energy));
        if (slide) {
            rider.velocity = b.v * .89f + lateral * 1.9f;
            rider.velocity.y = std::min(.25f, rider.velocity.y);
            bike.velocity.y = std::min(.52f, bike.velocity.y);
        }
        rider.spin = side * (endOver * energy * 8.8f + spin * .45f) + sign * f * (2.3f + energy * 1.5f);
        for (int i = 0; i < 4; i++) {
            float s = (i & 1) ? 1.f : -1.f;
            auto limb = moto::limbs(b, b.chassis, b.torso, s);
            V end = i < 2 ? limb.hand : limb.foot;
            V reach = end - moto::socket(b.torso, i);
            b.reach[i] = normalize(reach) * std::min(length(reach), i < 2 ? .59f : .86f);
            rates[i] = energy * (side * s * (i < 2 ? 2.8f : 1.2f) + up * (i < 2 ? 2.f + s * 1.7f : -1.f * s) -
                                 f * (i < 2 ? .5f : 1.6f));
        }
    }
    // Independent damped endpoints retain their momentum while the torso
    // rotates. Constrain reach before solving the two bones of each limb.
    void articulate(Bike& b, V kick) {
        auto& f = b.torso;
        float active = sat(.11f * length(rider.spin) + .035f * length(rider.velocity));
        for (int i = 0; i < 4; i++) {
            bool arm = i < 2;
            float sign = i & 1 ? 1.f : -1.f;
            V base = moto::socket(f, i);
            V& r = b.reach[i];
            V& v = rates[i];
            float sweep = sign * dot(rider.spin, f.z) * .065f;
            V neutral = arm ? sign * f.x * (.23f + .17f * active) + f.y * (-.41f + .54f * active + sweep) +
                                  f.z * (.14f + .22f * active)
                            : sign * f.x * (.09f + .15f * active) - f.y * (.80f - .23f * active + sweep) +
                                  f.z * (.16f + .16f * sign * active);
            float speed = length(rider.velocity);
            V drag = rider.velocity / std::max(1.f, speed);
            neutral -= drag * (sliding ? .27f : .12f) * sat(speed / 6);
            V velocity = cross(rider.spin, r);
            v += dt * ((arm ? 76.f : 102.f) * (neutral - r) + .9f * velocity - 6.7f * v - up * 4.8f);
            v -= kick * (arm ? .65f : .47f);
            r += dt * v;
            V p = base + r;
            float penetration = height(p.x, p.z) + (arm ? .09f : .115f) - p.y;
            if (penetration > 0) {
                r.y += std::min(.07f, penetration);
                v.y = std::max(0.f, v.y);
                v -= dt * 5.f * drag;
            }
            // Prevent reaching through the opposite shoulder or hip.
            r += sign * f.x * std::max(0.f, -.06f - sign * dot(r, f.x));
            if (!arm)
                r -= f.y * std::max(0.f, dot(r, f.y) + .21f);
            float len = length(r), limit = std::clamp(len, arm ? .245f : .38f, arm ? .602f : .88f);
            if (limit != len) {
                V axis = len > .001f ? r / len : -f.y;
                r = axis * limit;
                v -= axis * dot(axis, v);
            }
        }
    }
    static void integrate(moto::Frame& f, Motion& m, float pivot, float h) {
        m.velocity.y -= 9.81f * h;
        V center = f.o + pivot * f.y + h * m.velocity;
        V rotation = h * m.spin;
        f.x = normalize(f.x + cross(rotation, f.x));
        f.z = normalize(cross(f.x, f.y + cross(rotation, f.y)));
        f.y = cross(f.z, f.x);
        f.o = center - pivot * f.y;
        m.spin *= 1 - .32f * h;
        m.velocity *= 1 - .13f * h;
    }
    static void resolve(moto::Frame& f, Motion& m, float pivot, float invInertia, V p, collision::Hit hit) {
        auto n = hit.normal;
        V arm = p - (f.o + pivot * f.y);
        f.o += n * hit.depth;
        V velocity = m.velocity + cross(m.spin, arm);
        float normalSpeed = dot(velocity, n);
        if (normalSpeed >= 0)
            return;
        auto inverseMass = [&](V axis) {
            V lever = cross(arm, axis);
            return 1 + invInertia * dot(lever, lever);
        };
        float bounce = normalSpeed < -1.7f ? .29f : 0;
        float impulse = -(1 + bounce) * normalSpeed / inverseMass(n);
        V force = impulse * n;
        V tangent = velocity - n * normalSpeed;
        float slip = length(tangent);
        if (slip > .0001f) {
            tangent /= slip;
            force -= tangent * std::min(.68f * impulse, slip / inverseMass(tangent));
        }
        m.velocity += force;
        m.spin += invInertia * cross(arm, force);
    }
    static void move(Bike& b, Motion& m, bool human, const std::vector<Obstacle>* objects,
                     bool initial = false) {
        auto& f = human ? b.torso : b.chassis;
        float pivot = human ? .14f : .33f;
        float invInertia = human ? 5.6f : 3.2f;
        std::vector<const Obstacle*> nearby;
        if (objects)
            for (const auto& o : *objects)
                if (collision::near(o, f.o, 2.f))
                    nearby.push_back(&o);
        for (int i = 0; i < (initial ? 1 : 3); i++) {
            if (!initial)
                integrate(f, m, pivot, dt / 3);
            bool grounded = false;
            // Iterate projected contacts at the rim, bars and articulated body.
            for (int iteration = 0; iteration < 5; iteration++) {
                V start = f.o;
                float deepest = 0;
                auto check = [&](V p, float r) {
                    V offset = p - start;
                    p = f.o + offset;
                    float depth = height(p.x, p.z) + r - p.y;
                    if (depth > 0) {
                        V n = normal(p.x, p.z);
                        float strike = -dot(n, m.velocity + cross(m.spin, p - n * r - (f.o + pivot * f.y)));
                        if (strike > b.strikeSpeed) {
                            b.strikeSpeed = strike;
                            b.strikePoint = p - n * r;
                        }
                        resolve(f, m, pivot, invInertia, p - n * r, {n, depth * n.y});
                        if (human && length(m.velocity) > 1.4f) {
                            b.scrape = sat(length(m.velocity) / 10);
                            b.scrapePoint = p - n * r;
                        }
                        grounded = true;
                        deepest = std::max(deepest, depth);
                    }
                    for (auto o : nearby) {
                        p = f.o + offset;
                        auto hit = collision::contact(*o, p, r);
                        if (hit.depth <= 0)
                            continue;
                        resolve(f, m, pivot, invInertia, p - hit.normal * r, hit);
                        deepest = std::max(deepest, hit.depth);
                    }
                };
                auto frame = f;
                if (human)
                    collision::rider(frame, b, check);
                else
                    collision::machine(b, frame, check);
                if (deepest < .001f)
                    break;
            }
            if (grounded) {
                m.spin *= .994f;
                m.velocity *= .997f;
                if (b.crashTime > 1.6f && length(m.velocity) < .16f && length(m.spin) < .48f)
                    m = {};
            }
        }
    }
    // Clear the saddle before checking rider-to-bike contacts. Resolve
    // the deepest pair first, then let the world contacts take priority.
    void separate(Bike& b) {
        if (length(b.chassis.o - b.torso.o) > 2.5f)
            return;
        collision::Hit best;
        collision::machine(b, b.chassis, [&](V p, float r) {
            auto check = [&](V q, float radius) {
                float d = length(q - p);
                float overlap = r + radius - d;
                if (overlap > best.depth && d > .0001f)
                    best = {(q - p) / d, overlap};
            };
            check(b.torso.at(0, .65f, .08f), .19f);
            check(b.torso.at(0, .36f, 0), .21f);
            if (b.crashTime > .12f)
                check(b.torso.o, .17f);
        });
        if (best.depth <= .001f)
            return;
        V push = best.normal * best.depth;
        b.torso.o += push * .59f;
        b.chassis.o -= push * .41f;
        V impulse = best.normal * std::max(0.f, dot(bike.velocity - rider.velocity, best.normal));
        rider.velocity += impulse * .68f;
        bike.velocity -= impulse * .47f;
    }
    V lastKick = {};
    void update(Bike& b, const std::vector<Obstacle>* objects) {
        float previousHit = b.strikeSpeed;
        b.strikeSpeed = 0;
        b.scrape = 0;
        b.impact *= .90f;
        if (b.crashTime > 2 &&
            length(bike.velocity) + length(rider.velocity) + length(bike.spin) + length(rider.spin) == 0)
            return;
        b.crashTime += dt;
        articulate(b, lastKick);
        V prior = rider.velocity;
        // The free front wheel coasts. The attached drivetrain and brake
        // drain the rear more quickly. Each wheel arrests on its own impact.
        auto wheel = [&](float z, float& travel, float& spin, float drag) {
            V axle = b.chassis.at(0, travel, z);
            float low = height(axle.x, axle.z) + .37f - axle.y;
            float hit = smooth(-.05f, .02f, low);
            float load = hit * sat(.10f * previousHit) * sat(b.chassis.y.y);
            travel += (load * .122f - .025f - travel) * dt * (load > 0 ? 55.f : 13.f);
            spin *= 1 - dt * (drag + 11.f * hit);
        };
        wheel(.74f, b.front, frontSpin, .78f);
        wheel(-.74f, b.rear, rearSpin, 1.82f);
        b.frontAngle += frontSpin * dt;
        b.rearAngle += rearSpin * dt;
        separate(b);
        move(b, bike, false, objects);
        move(b, rider, true, objects);
        lastKick = rider.velocity - prior + up * (9.81f * dt);
        b.impact = std::max(b.impact, b.strikeSpeed * .53f);
        b.p = b.chassis.o;
        b.v = bike.velocity;
    }
};
} // namespace red
