#pragma once
#include "Course.h"
#include "Pose.h"
#include <deque>

namespace red::camera {
// Cubic B-spline basis. The compact support lets a replay seek to any tick
// without advancing a separate camera simulation or peeking into the future.
inline float cubic(float x) {
    x = fabsf(x);
    if (x >= 2)
        return 0;
    if (x < 1)
        return (4 - 6 * x * x + 3 * x * x * x) / 6;
    float u = 2 - x;
    return u * u * u / 6;
}
// Interpolate between the two banks. Riders look toward the landing,
// so the bottom of the ravine must not steer the lens into the ground.
inline float sightline(float z) {
    if (z <= 1630 || z >= 1651)
        return elevation(z);
    float t = (z - 1630) / 21;
    return (1 - t) * elevation(1630) + t * elevation(1651) + 4 * t * (1 - t);
}
// Look through a run of small bumps. This centred filter has no time lag.
inline float trail(float z) {
    float y = 0;
    for (int i = -5; i <= 5; i++)
        y += sightline(z + 2.5f * i) * (cubic(i / 3.f) / 3.f);
    return y;
}
struct Ride {
    float lift = 0, yaw = 0, speed = 0, flight = 0, balance = 0, roll = 0;
    V head = {}, gaze = {};
    Ride(const Bike& b, int mode, const std::deque<Bike>* path, size_t cursor) {
        if (b.crashed || (mode != 6 && mode >= 2)) {
            yaw = b.yaw;
            speed = length(b.v);
            return;
        }
        bool helmet = mode == 6;
        // Follow the descent immediately. Smooth only motion relative to
        // the local grade, so the camera doesn't float uphill at speed.
        float slope = (trail(b.p.z + 5) - trail(b.p.z - 5)) * .1f;
        float nearY = 0, farY = 0, fastSum = 0, mediumSum = 0, slowSum = 0;
        float pitchSum = 0;
        size_t end = path && !path->empty() ? std::min(cursor, path->size() - 1) : 0;
        // The gaze kernel ends at 26 ticks, the long chase kernel at 58.
        size_t history = std::min<size_t>(end, helmet ? 25 : 57);
        for (size_t i = 0; i <= history; i++) {
            const Bike& p = i ? (*path)[end - i] : b;
            if (i && (p.pass != b.pass || p.crashed || p.time < 0 || fabsf(b.time - p.time - i * dt) > .001f ||
                      (helmet && (p.trick == 1 || p.trick == 2))))
                break;
            // 50 ms for direction, 100 ms for changes of framing, 233 ms
            // for the broad arc travelled by the suspension.
            float fast = cubic((float(i) - 6) / 4);
            float medium = cubic((float(i) - 12) / 7);
            float slow = cubic((float(i) - 28) / 15);
            float rise = p.p.y - b.p.y + slope * (b.p.z - p.p.z);
            nearY += fast * rise;
            farY += slow * rise;
            fastSum += fast;
            mediumSum += medium;
            slowSum += slow;
            if (medium == 0)
                continue;
            float heading = p.yaw;
            float slide = p.rearSlide();
            if (!helmet && slide > 0) {
                // Keep looking down the trail as the rear wheel steps out.
                float slip = atan2f(dot(p.v, right(heading)), std::max(4.f, dot(p.v, forward(heading))));
                heading += .8f * sqrtf(slide) * std::clamp(slip, -.38f, .38f);
            }
            yaw += fast * std::remainder(heading - b.yaw, 2 * pi);
            speed += medium * length(p.v);
            flight += medium * smooth(.22f, .65f, p.air);
            balance += fast * p.balance;
            if (helmet) {
                auto frame = moto::mounted(p);
                auto lens = moto::helmetFrame(p, moto::torso(p, frame));
                V offset = lens.o - frame.o;
                head += fast * (offset - frame.z * (.158f + .72f * dot(offset, frame.z)) - .047f * frame.y);
                gaze += medium * lens.z;
                roll += fast * p.roll;
                pitchSum += fast * sinf(p.pitch);
            }
        }
        yaw = b.yaw + yaw / fastSum;
        balance /= fastSum;
        roll /= fastSum;
        speed /= mediumSum;
        flight /= mediumSum;
        head /= fastSum;
        gaze /= mediumSum;
        // Keep up with a real takeoff or drop. The helmet gets much less
        // travel than either chase boom so the controls stay within reach.
        nearY /= fastSum;
        if (helmet) {
            // Keep a steady eye line as the rider absorbs bumps in the legs.
            // The hands and front wheel still travel with the suspension.
            head.y = 1.32f + .44f * (head.y - 1.32f);
            // Follow the bars fore/aft sooner than the gaze. Otherwise
            // compressing the fork can throw the controls out of frame.
            float pitch = sinf(b.pitch);
            head += forward(yaw) * (.78f * (pitchSum / fastSum - pitch) + .32f * std::min(0.f, pitch));
            lift = .048f * tanhf(nearY / .055f);
            return;
        }
        float range = mode == 1 ? .54f : .40f;
        lift = nearY + .76f * range * tanhf((farY / slowSum - nearY) / range);
    }
};
} // namespace red::camera
