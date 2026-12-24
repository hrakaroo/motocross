#pragma once
#include <simd/simd.h>
#include <algorithm>
#include <cmath>
#include <vector>
#include <array>
#include <memory>
#include <cstdint>
namespace red {
using V = simd_float3;
using simd::normalize, simd::dot, simd::cross, simd::length;
constexpr V up = {0, 1, 0};
constexpr float pi = 3.14159265f, finish = 2300, dt = 1.f / 120;
inline float sat(float x) { return std::clamp(x, 0.f, 1.f); }
inline float smooth(float a, float b, float x) {
    float t = sat((x - a) / (b - a));
    return t * t * (3 - 2 * t);
}
inline V forward(float yaw) { return {sinf(yaw), 0, cosf(yaw)}; }
inline V right(float yaw) { return {cosf(yaw), 0, -sinf(yaw)}; }
struct RNG {
    unsigned seed;
    float unit() {
        seed = 1664525u * seed + 1013904223u;
        return (seed >> 8) / 16777216.f;
    }
    float range(float a, float b) { return a + (b - a) * unit(); }
};
// The main thread changes route only at the title. Each parallel world
// builder needs its own sampler selection while it constructs a course.
inline thread_local bool blackwater = false;
inline thread_local bool glacier = false;
inline thread_local bool inlet = false;
constexpr int courseCount = 4;
inline int courseIndex() { return inlet ? 3 : glacier ? 2 : int(blackwater); }
inline void setCourse(int index) {
    blackwater = index == 1;
    glacier = index == 2;
    inlet = index == 3;
}
struct Input {
    float throttle = 0, brake = 0, steer = 0;
    bool preload = false;
    float weight = 0;  // positive forward, negative back
    int trick = 0;     // 1 backflip, 2 frontflip, 3 whip, 4 tabletop
    int trickSide = 1; // -1 left, +1 right
    bool wheelie = false, scrub = false;
    float trickScale = 1;
    float steeringHelp = 0; // Human controls only
    bool player = false; // Player steering in flight and under power
};
struct Mesh;
namespace moto {
struct Frame {
    V o, x, y, z;
    V at(float a, float b, float c) const { return o + a * x + b * y + c * z; }
    Frame turn(float yaw) const {
        float c = cosf(yaw), s = sinf(yaw);
        return {o, c * x - s * z, y, s * x + c * z};
    }
    Frame lift(float angle) const {
        float c = cosf(angle), s = sinf(angle);
        return {o, x, c * y - s * z, c * z + s * y};
    }
    void oval(Mesh& m, V p, float w, float h, float l, V color, float mat = 0) const;
    Frame bank(float angle) const {
        float c = cosf(angle), s = sinf(angle);
        return {o, c * x - s * y, c * y + s * x, z};
    }
};
} // namespace moto
struct Bike {
    int kit = 0;
    float soilLoad = 0, tireLoad = 0;
    // Independent transforms starting at impact, retained in the replay tape.
    moto::Frame chassis{}, torso{};
    // World-space reaches from left/right shoulders and hip sockets.
    std::array<V, 4> reach{};
    float scrape = 0;
    V scrapePoint = {};

    bool rain = false, changing = false;
    float weather() const { return changing ? smooth(12, 35, time) * smooth(73, 49, time) : float(rain); }
    float wetness() const { return changing ? smooth(14, 35, time) * smooth(100, 50, time) : float(rain); }
    float evening() const { return changing ? smooth(54, 91, time) : 0; }
    // Water drains faster than dirt. The post pass keeps the sightline clear.
    float drops = 0, dirt = 0;
    void lens(float water, float mud) {
        drops = sat(drops + dt * (water * (1 - drops) - .78f * drops - .037f));
        dirt = sat(dirt + dt * (mud * (1 - dirt) - (.11f + .23f * weather()) * dirt - .025f));
    }
    float foot = 0, rise = 0, squat = 0, damage = 0, scrub = 0, mount = 0;
    float stance = 0, lateralShift = 0, slide = 0, skid = 0, kick = 0;

    float manual = 0, leftBend = 0, rightBend = 0;
    int chain = 0, pass = 1;
    float rearLock = 0, brakeSlide = 0; // brake pressure beyond ABS, measured rear skid
    float brakeTurn = 0; // deliberate rear braking into a turn
    float powerSlide = 0; // commitment to a throttle slide, 0..1
    // Use the measured rear slip for the visible skid, even under full power.
    float rearSlide() const { return std::max(brakeSlide, powerSlide * smooth(.5f, 2.5f, fabsf(skid))); }
    float rearGripLoss() const { return slide + powerSlide * (1 - slide); }
    float frontThrow = 0, rearThrow = 0, driveSlip = 0;
    float rearSpray() const { return std::clamp(rearThrow + brakeSlide * skid * .32f, -1.f, 1.f); }
    float frontMud = 0, rearMud = 0, spatter = 0;

    V p = {}, v = {}; // Nominal axle midpoint, system centre of mass velocity
    V frontPatch = {}, rearPatch = {};
    unsigned contacts = 0;                         // front bit 0, rear bit 1
    float yaw = 0, pitch = 0, roll = 0, steer = 0; // radians
    float front = 0, rear = 0;                     // axle upward displacement in m from nominal
    float turn = 0, balance = 0;                   // progressive turn request and signed corner load
    float effort = 0;                             // rider's high-speed steering gesture, signed
    float shift = 0, weightBlend = 0, launchBrace = 0;
    float frontAngle = 0, rearAngle = 0; // positive forward rotation
    float rpm = 1700, throttle = 0, brake = 0, slip = 0, air = 0, impact = 0, time = 0;
    int gear = 1, trick = 0, trickSide = 1;
    float trickScale = 1;
    float trickPose() const { return trickScale * sinf(pi * sat(progress)); }
    float progress = 0; // trick 0..1, flip pitch already included
    float weight = 0;
    bool crashed = false, done = false;
    float crashTime = 0;
    V strikePoint = {};
    float strikeSpeed = 0;
};
struct Hull {
    std::array<float, 26> limits{};
};
struct Obstacle {
    V p;
    float radius, height;
    bool tree;
    std::shared_ptr<const Hull> hull{};
};
} // namespace red
