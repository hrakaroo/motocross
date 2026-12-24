#include "Sim.h"
#include <cassert>
#include <cstdio>
using namespace red;

static void advance(Sim& s, int ticks, Input u = {}) {
    for (int i = 0; i < ticks; i++)
        s.step(u);
}
struct Drop {
    float compression = 0, impact = 0;
    bool bottomed = false;
    Fall failure = Fall::None;
};
static Drop drop(float metres) {
    Sim s;
    s.b.p.y += metres;
    Drop result;
    for (int i = 0; i < 360 && !s.b.crashed; i++) {
        s.step({});
        result.compression = std::max({result.compression, s.wheels[0].peakTravel, s.wheels[1].peakTravel});
        result.impact = std::max(result.impact, s.b.impact);
        for (const auto& wheel : s.wheels)
            result.bottomed |= wheel.bottomed;
    }
    result.failure = s.failure;
    if (!s.b.crashed) {
        assert(fabsf(s.b.front) < .003f && fabsf(s.b.rear) < .003f);
        float load = s.wheels[0].contact.load + s.wheels[1].contact.load;
        assert(fabsf(load - bike::mass * bike::gravity) < 15);
    }
    return result;
}

static void suspension() {
    auto small = drop(.25), large = drop(2), hard = drop(6), severe = drop(12);
    assert(small.failure == Fall::None && large.failure == Fall::None);
    assert(small.compression > .02f && large.compression > small.compression + .08f);
    assert(!large.bottomed && hard.bottomed && hard.compression == bike::bump);
    assert(severe.failure == Fall::Impact && severe.impact > hard.impact);
    Sim preload, forwardWeight, acceleration;
    advance(preload, 120, {0, 0, 0, true});
    assert(preload.b.front > .015 && preload.b.rear > .015);
    advance(preload, 10);
    assert(preload.b.v.y > .1);
    advance(forwardWeight, 120, {0, 0, 0, false, true});
    assert(forwardWeight.wheels[0].contact.load > forwardWeight.wheels[1].contact.load + 100);
    advance(acceleration, 120, {1});
    assert(acceleration.b.front < -.02f && acceleration.b.rear > .015f);
    advance(acceleration, 30, {0, 1});
    assert(acceleration.b.front > acceleration.b.rear);
    printf("Drop travel %.0f / %.0f / %.0f mm, severe impact %.1f m/s\n", small.compression * 1000,
           large.compression * 1000, hard.compression * 1000, severe.impact);
}

static Sim airborne(Input input) {
    Sim s;
    s.b.p.y += 20;
    s.b.v = {0, 0, 17};
    s.b.gear = 3;
    s.spin[0] = s.spin[1] = 50;
    advance(s, 75, input);
    assert(!s.b.crashed && !s.b.contacts && s.b.air > .62f);
    return s;
}

static void flight() {
    Sim neutral = airborne({}), power = airborne({1}), brake = airborne({0, 1}),
        lean = airborne({0, 0, 0, false, true});
    assert(power.b.pitch > neutral.b.pitch + .2f && brake.b.pitch < neutral.b.pitch - .04f);
    assert(lean.b.pitch < neutral.b.pitch - .09f);
    assert(brake.spin[1] < neutral.spin[1] && neutral.spin[1] < power.spin[1]);
    assert(power.spin[1] * bike::Drive::ratio[power.b.gear] * 9.5493f <= 11251);
    // Internal torques cannot alter the trajectory of the system centroid.
    for (auto* test : {&power, &brake, &lean}) {
        assert(length(test->b.v - neutral.b.v) < .0001f);
        assert(length(bike::centerOfMass(test->b) - bike::centerOfMass(neutral.b)) < .001f);
    }
    // Forward wheel spin has the opposite sign to nose-up pitch. At full
    // extension the difference in angular momenta should be small.
    float radius = bike::cg + bike::sag;
    float inertia =
        bike::pitchInertia +
        2 * bike::wheelMass * (bike::halfBase * bike::halfBase + radius * radius * bike::sprung / bike::mass);
    float wheelGain = bike::spinInertia * (power.spin[1] - neutral.spin[1]);
    float bodyGain = inertia * (power.pitchRate - neutral.pitchRate);
    assert(fabsf(wheelGain - bodyGain) < .07f * wheelGain);
    Sim inverted;
    inverted.b.p.y += 1.1f;
    inverted.b.pitch = pi;
    inverted.step({});
    assert(inverted.failure == Fall::Body);
}

static void traction() {
    auto corner = [](float z, bool rain = false) {
        V hub = {center(z), height(center(z), z) + .33f, z};
        auto patch = bike::tire(hub, forward(heading(z)) * 15 + right(heading(z)) * 4, right(heading(z)),
                                forward(heading(z)), 95, rain);
        assert(patch.load > 0 && patch.longitudinal > 0 && patch.lateral < 0);
        assert(fabsf(hypotf(patch.longitudinal, patch.lateral) - patch.traction) < .01f);
        return patch.traction / patch.load;
    };
    assert(corner(0) > corner(550) + .35f);
    for (float z : {0.f, 550.f, 800.f})
        assert(corner(z, true) < corner(z) - .05f);
    for (bool rain : {false, true}) {
        Sim pull(nullptr, rain);
        // A stationary recovery in either wash must leave the mud under power.
        for (float z : {550.f, 1865.f}) {
            pull.place(z);
            for (int i = 0; i < 8 * 120 && !pull.b.crashed && pull.b.p.z < z + 30; i++)
                pull.step(pilot(pull.b));
            assert(!pull.b.crashed && pull.b.p.z >= z + 30 && !pull.b.rearMud);
        }
    }
    auto steer = [](float speed) {
        Sim s;
        s.b.v = forward(s.b.yaw) * speed;
        s.spin[0] = s.spin[1] = speed / bike::radius;
        float yaw = s.b.yaw;
        advance(s, 36, {0, 0, .6f});
        assert(!s.b.crashed && s.b.yaw > yaw && s.b.roll > 0);
        return s.b.steer;
    };
    assert(steer(6) > steer(20));
    bike::Drive drive;
    Bike b;
    b.throttle = 1;
    float first = drive.transmission(b, 50, false);
    b.gear = 4;
    assert(first > drive.transmission(b, 50, false));
}

// Controlled approach fixtures vary the entry velocity. No adjustments
// to the state are made after spawning 50 m before the lip.
static Fall approach(float speed, float gas) {
    Sim s;
    s.place(1580);
    auto& b = s.b;
    b.v = forward(b.yaw) * speed + up * speed * sinf(b.pitch);
    b.gear = speed < 24 ? 3 : 4;
    s.spin[0] = s.spin[1] = speed / bike::radius;
    float longest = 0;
    while (!b.crashed && b.time < 12 && b.p.z < 1703) {
        auto u = pilot(b);
        u.throttle = sat(.18f + (speed - length(b.v)) * .5f);
        u.brake = sat((length(b.v) - speed - .5f) * .4f);
        u.weight = false;
        if (b.air > .015f) {
            u.brake = 0;
            u.throttle = gas;
        }
        s.step(u);
        longest = std::max(longest, b.air);
    }
    assert(b.crashed || (b.p.z >= 1703 && longest > 1));
    return s.failure;
}
static void jumps() {
    assert(approach(18, 0) != Fall::None);
    for (int speed = 20; speed <= 26; speed++)
        assert(approach(speed, 0) == Fall::None);
    assert(approach(26, 1) == Fall::Attitude);
    for (float z : {394, 1005, 1190, 1605, 1610, 1630, 1655, 1674, 2050}) {
        Sim s;
        s.lastZ = z;
        s.recover();
        assert(fabsf(s.b.time - 3) < .00001f && s.b.p.z < z);
        while (s.b.p.z < z + 115 && !s.b.crashed && s.b.time < 24)
            s.step(pilot(s.b));
        assert(!s.b.crashed && s.b.p.z >= z + 115);
    }
    // Landing once is insufficient. A crash during rebound must void the trick.
    Sim trick;
    trick.place(1570);
    while (!trick.landing.trick && !trick.b.crashed && trick.b.time < 15) {
        Input u = pilot(trick.b);
        if (trick.b.p.z > 1624)
            u.trick = 1;
        trick.step(u);
    }
    assert(trick.landing.trick && trick.score == 0);
    trick.crash(Fall::Obstacle);
    advance(trick, 120);
    assert(!trick.landing.trick && trick.score == 0);
}
static void cornering() {
    for (bool rain : {false, true})
        for (float side : {-1.f, 1.f}) {
            auto approach = [rain] {
                Sim s(nullptr, rain);
                s.b.v = forward(s.b.yaw) * 20;
                s.spin[0] = s.spin[1] = 20 / bike::radius;
                return s;
            };
            Input press{.2f, 0, side};
            Sim tap = approach();
            advance(tap, 12, press);
            assert(side * tap.b.turn > .22f && side * tap.b.roll > 0 && fabsf(tap.b.roll) < .07f);
            float peak = 0;
            for (int i = 0; i < 80; i++) {
                tap.step({.2f});
                peak = std::max(peak, fabsf(tap.b.roll));
            }
            assert(peak < .19f && fabsf(tap.b.roll) < .04f);
            Sim bend = approach();
            advance(bend, 60, press);
            auto& b = bend.b;
            assert(side * b.roll > .33f && side * b.roll < .65f);
            auto f = moto::mounted(b), t = moto::torso(b, f), head = moto::helmetFrame(b, t);
            assert(side * dot(t.o - f.o, f.x) < -.015f);
            assert(side * t.x.y < 0 && fabsf(t.x.y) < fabsf(f.x.y) - .06f);
            assert(fabsf(head.x.y) < fabsf(t.x.y) * .5f && side * dot(head.z, right(b.yaw)) > .15f);
            for (float sign : {-1.f, 1.f}) {
                auto l = moto::limbs(b, f, t, sign);
                float extension = dot(l.foot - f.at(.161f * sign, .143f, -.104f), f.z);
                if (sign == side)
                    assert(side * b.foot > .45f && extension > .21f);
                else
                    assert(length(l.foot - f.at(.161f * sign, .143f, -.104f)) < .001f);
                assert(fabsf(length(l.hand - l.elbow) - .31f) < .001f);
                assert(fabsf(length(l.knee - l.foot) - .447f) < .001f);
            }
            advance(bend, 12, {.2f, 0, -side});
            assert(b.turn * side < 0 && b.roll * side > 0);
            advance(bend, 54, {.2f, 0, -side});
            assert(!b.crashed && b.roll * side < -.24f);
            bend.recover();
            assert(!b.turn && !b.balance && !b.roll);
        }
    puts("Short corrections, loaded turns, body position, reversal and recovery passed.");
}
static void runoff() {
    Bike b;
    for (int i = 0; i < 600; i++)
        b.lens(10, 10);
    assert(b.drops > .8f && b.drops <= 1 && b.dirt > .8f && b.dirt <= 1);
    for (int i = 0; i < 120; i++)
        b.lens(0, 0);
    assert(b.drops > 0 && b.drops < b.dirt && b.dirt < .9f);
    for (int i = 0; i < 480; i++)
        b.lens(0, 0);
    assert(!b.drops && b.dirt > .3f);
    for (int i = 0; i < 1500; i++)
        b.lens(0, 0);
    assert(!b.drops && !b.dirt);
    Sim storm(nullptr, false, true);
    auto& r = storm.b;
    assert(!r.weather() && !r.wetness());
    r.time = 42;
    assert(r.weather() == 1 && r.wetness() == 1);
    for (int i = 0; i < 7200; i++)
        r.lens(1.46f, 0);
    assert(r.drops > .5f && r.drops < .7f);
    r.time = 75;
    assert(!r.weather() && r.wetness() > 0 && r.evening() > 0);
    r.time = 110;
    assert(!r.wetness() && r.evening() == 1);
    storm.recover();
    assert(!r.drops && !r.dirt && r.changing);

    Ruts cuts;
    for (float z : {550.f, 1865.f}) {
        float x = center(z);
        V hub = {x, height(x, z) + .329f, z};
        auto load = [&] {
            return bike::tire(hub, {}, right(heading(z)), forward(heading(z)), 0, 0, 0, &cuts).load;
        };
        float virgin = load();
        assert(!cuts.depth(x, z));
        cuts.press(hub, 1, 20);
        assert(virgin > 100 && load() < virgin && cuts.depth(x, z) > .019f && cuts.depth(x + .20f, z) < 0);
    }
    puts("Soil compression, runoff, sustained rain and drying passed.");
}
static void driveOut() {
    float peak[2] = {}, slip[2] = {};
    for (bool rain : {false, true})
        for (bool bend : {false, true}) {
            Sim s(nullptr, rain);
            s.b.v = forward(s.b.yaw) * (bend ? 13 : 7);
            s.spin[0] = s.spin[1] = length(s.b.v) / bike::radius;
            float shift = 0;
            for (int i = 0; i < 240; i++) {
                s.step({float(i > 40 && i < 140), 0, float(bend && i > 42 && i < 137)});
                auto& b = s.b;
                V hub = bike::Frame(b).hub(b, 0);
                if (!bend)
                    peak[rain] = std::max(peak[rain], hub.y - height(hub.x, hub.z) - bike::radius);
                else {
                    slip[rain] = std::max(slip[rain], fabsf(b.skid));
                    shift = std::max(shift, -b.lateralShift);
                }
            }
            assert(!s.b.crashed && !s.b.kick && s.b.slide < .01f && fabsf(s.b.skid) < .1f);
            assert(!bend || shift > .015f);
        }
    assert(peak[0] > .06f && peak[0] < .17f && peak[1] < peak[0]);
    assert(slip[0] > .3f && slip[1] > slip[0] + .5f);
    printf("Dry/wet lift %.3f/%.3fm, rear scrub %.2f/%.2fm/s and recovery passed.\n", peak[0], peak[1], slip[0],
           slip[1]);
}
static void powerSlides() {
    setCourse(0);
    Sim start(nullptr, true);
    Input gas{1};
    gas.player = true;
    gas.steeringHelp = 1;
    while (length(start.b.v) * 3.6f < 87 && start.b.time < 10)
        start.step(gas);
    assert(!start.b.crashed && start.b.contacts == 3);
    for (float side : {-1.f, 1.f}) {
        Input hard = gas;
        hard.steer = side;
        Sim slide = start;
        advance(slide, 15, hard);
        assert(!slide.b.powerSlide); // A 125 ms correction stays a normal turn.
        advance(slide, 57, hard);
        auto& b = slide.b;
        float slip = side * bike::wrap(b.yaw - atan2f(b.v.x, b.v.z));
        assert(!b.crashed && !b.rearLock && !b.brakeSlide && slide.spin[1] > 0);
        assert(slip > .07f && slip < .18f && -side * b.skid > 1.8f);
        assert(b.rearSlide() > .5f && b.rearThrow * side < -.5f && side * moto::barAngle(b) < 0);
        // The turn should tighten as well as yawing the chassis.
        Sim normal = start;
        Input reference = hard;
        reference.player = false;
        advance(normal, 72, reference);
        assert(side * bike::wrap(atan2f(b.v.x, b.v.z) - atan2f(normal.b.v.x, normal.b.v.z)) > .02f);
        for (Input release : {gas, Input{0, 0, side}, Input{1, 0, -side}}) {
            release.player = true;
            release.steeringHelp = 1;
            Sim exit = slide;
            advance(exit, 12, release);
            assert(exit.b.powerSlide < .15f && !exit.b.crashed);
        }
        advance(slide, 48, gas);
        assert(!b.crashed && b.powerSlide < .001f && fabsf(b.skid) < .5f);
        for (Input gentle : {Input{1, 0, .6f * side}, Input{.5f, 0, side}, Input{1, 1, side}}) {
            gentle.player = true;
            Sim ordinary = start;
            advance(ordinary, 60, gentle);
            assert(!ordinary.b.powerSlide);
        }
    }
    puts("Powered turns, outward skid, countersteer, lift, reversal and partial inputs passed.");
}
static void rearBrake() {
    for (bool rain : {false, true})
        for (float steer : {-1.f, 0.f, 1.f}) {
            Sim s(nullptr, rain);
            auto& b = s.b;
            b.v = forward(b.yaw) * 18;
            s.spin[0] = s.spin[1] = 18 / bike::radius;
            float maxSkid = 0;
            int still = 0;
            for (int i = 0; i < 130; i++) {
                float angle = b.rearAngle;
                s.step({0, 1, i > 41 ? steer : 0.f});
                if (i < 38)
                    assert(s.spin[1] > 30 && !b.rearLock);
                assert(s.spin[0] > 20);
                if (fabsf(s.spin[1]) < .01f && angle == b.rearAngle)
                    still++;
                maxSkid = std::max(maxSkid, fabsf(b.skid));
            }
            assert(!b.crashed && b.brakeSlide > .8f && still > 6 && length(b.v) < 13);
            float drift = atan2f(dot(b.v, right(b.yaw)), dot(b.v, forward(b.yaw)));
            if (steer == 0)
                assert(maxSkid < .25f && fabsf(drift) < .025f);
            else
                assert(drift * steer < -.17f && drift * steer > -.44f && maxSkid > 2);
            advance(s, 78);
            assert(!b.crashed && !b.rearLock && b.brakeSlide < .005f);
            assert(fabsf(dot(b.v, right(b.yaw))) < .5f && fabsf(s.spin[1] * bike::radius - length(b.v)) < .6f);
            s.recover();
            assert(!s.brakeHold && !b.rearLock && !b.brakeSlide);
        }
    Sim partial;
    partial.b.v = forward(partial.b.yaw) * 18;
    partial.spin[0] = partial.spin[1] = 18 / bike::radius;
    advance(partial, 145, {0, .7f});
    assert(!partial.b.rearLock && partial.spin[1] > 15);
    puts("Rear lock, mirrored skids, modulation, release and straight stops passed.");
}
int main() {
    powerSlides();
    rearBrake();
    runoff();
    driveOut();
    cornering();
    suspension();
    flight();
    traction();
    jumps();
    puts("Load transfer, wheel torque, airborne momentum, traction, landing envelope and respawns passed.");
}
