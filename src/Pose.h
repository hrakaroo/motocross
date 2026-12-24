#pragma once
#include "Core.h"
namespace red::moto {
inline Frame mounted(const Bike& b) {
    float pose = b.trickPose();
    Frame f{b.p, right(b.yaw), up, forward(b.yaw)};
    // A left whip sends the tail left, so the nose turns right.
    // Hold the axle line while loaded, then kick the tail across in flight.
    float release = smooth(0, .13f, b.air);
    float yaw = b.trick == 3 ? -.89f * b.trickSide * pose : -.18f * release * b.scrub;
    float roll = b.trick == 4 ? 1.12f * b.trickSide * pose : (.115f + .275f * release) * b.scrub;
    return f.lift(b.pitch).turn(yaw).bank(b.roll + roll);
}
// At speed the tire angle can be almost zero under full steering input.
// Show the reach at the grips, but yield to countersteer and trick poses.
inline float steeringReach(const Bike& b) {
    return b.effort * (1 - b.trickPose()) * (1 - fabsf(b.scrub)) * (1 - b.brakeSlide);
}
inline float barAngle(const Bike& b) {
    float speed = std::max(8.f, length(b.v));
    float oversteer = smooth(.042f, .19f, fabsf(b.skid) / speed) * std::max(b.slide, b.brakeSlide);
    oversteer = std::max(oversteer, b.powerSlide * smooth(.03f, .115f, fabsf(b.skid) / speed));
    float correction = std::clamp(atanf(b.skid / speed) * 1.4f, -.39f, .39f);
    if (b.steer * correction > correction * correction)
        correction = b.steer;
    float air = b.trick == 3 ? .38f : b.trick == 4 ? -.42f : 0.f;
    float angle = b.steer + .124f * steeringReach(b) * smooth(.14f, .04f, fabsf(b.steer));
    angle += oversteer * (correction - angle);
    return std::clamp(angle + air * b.trickSide * b.trickPose() + .18f * b.scrub, -.61f, .61f);
}
inline Frame handlebars(const Bike& b, Frame f) {
    Frame bars = f.turn(barAngle(b));
    bars.o = f.at(0, .862f, .395f) - bars.z * .075f;
    return bars;
}
// The struck outer tube folds about its riser. All lever hardware, hoses,
// guard and hand targets use this same transform.
inline Frame gripFrame(const Bike& b, Frame bars, float sign) {
    float bend = sign < 0 ? b.leftBend : b.rightBend;
    if (bend <= 0)
        return bars;
    Frame bent = bars.bank(.26f * sign * bend).turn(.19f * sign * bend);
    bent.o += bars.at(sign * .185f, .054f, -.022f) - bent.at(sign * .185f, .054f, -.022f);
    return bent;
}
// Separate anticipation from the load that builds after the tires bite.
// In tighter bends the bike can bank underneath
// the rider while the shoulders and eyes point through the exit.
struct Corner {
    float look, support, counter, lead;
    explicit Corner(const Bike& b) {
        float speed = length(b.v);
        float engaged = smooth(1, 6, speed) * smooth(.16f, .02f, b.air);
        float loose = std::max({b.frontMud, b.rearMud, b.wetness() * .35f});
        float tight = 1 - smooth(11, 27, speed) * (1 - .7f * loose);
        look = engaged * (.56f * b.turn + .44f * b.balance);
        support = engaged * (.62f * b.balance + .38f * std::clamp(b.roll / .54f, -1.f, 1.f));
        counter = support * (.158f + .153f * tight);
        // Lead with the shoulders while the bike is still upright or banked
        // the other way. Settle back over the outside peg as it catches up.
        float reach = steeringReach(b);
        float bank = reach < 0 ? -b.roll : b.roll;
        lead = reach * (1 - .76f * smooth(.04f, .49f, bank));
    }
};
// In the first part of recovery, push up off the left peg. Lift the
// pelvis clear of the seat before the right boot swings over the tail.
struct Remount {
    float lift, across, step;
    explicit Remount(float t)
        : lift(smooth(.99f, .55f, t)), across(smooth(.83f, .17f, t)), step(smooth(0, .41f, t)) {}
};
inline Frame torso(const Bike& b, Frame f) {
    float pose = b.trickPose();
    float whip = b.trick == 3 ? pose * b.trickSide : 0;
    float table = b.trick == 4 ? pose * b.trickSide : 0;
    float tuck = b.trick == 1 || b.trick == 2 ? pose : 0.f;
    float drive = b.trick == 2 ? 1.f : -1.f;
    float rearward = std::max(0.f, -b.weightBlend);
    float stand = (.03f + .116f * b.stance + .089f * b.rise) * (1 - .75f * rearward);
    float crouch = sat((b.front + b.rear) * 2.4f + .19f * b.kick);
    Corner corner(b);
    float brace = fabsf(corner.support);
    stand *= 1 - .57f * brace;
    float shift = .054f * b.throttle - .077f * b.brake + .118f * b.weightBlend - .088f * rearward;
    crouch = sat(crouch + b.launchBrace * (.33f * b.throttle + .38f * smooth(.08f, .19f, b.pitch)));
    float load = std::max(b.squat, std::max(tuck * .75f, fabsf(b.scrub) * .67f));
    float height = .752f + stand - .071f * crouch;
    height += (.749f - height) * load;
    float side = -corner.counter * .187f - .054f * table - .043f * whip - .046f * b.scrub;
    float fore = -.137f + shift + .054f * brace - .065f * b.kick + drive * tuck * .067f +
                 .048f * fabsf(b.foot) - .044f * b.squat;
    float bank = .21f * corner.lead - corner.counter - .45f * table - .21f * whip - .30f * b.scrub;
    float yaw = .12f * corner.lead + corner.look * .165f + .42f * whip - .15f * table + .17f * b.scrub;
    float lean = .43f + .85f * stand + .17f * crouch + .058f * brace - .069f * rearward + .23f * tuck +
                 .30f * load + .116f * fabsf(whip);
    if (b.mount > 0) {
        Remount r(b.mount);
        side -= .312f * (1 - r.across);
        height += (.55f + .402f * r.lift - height) * r.step;
        fore += (-.105f - fore) * r.step;
        bank += .31f * (1 - r.across);
        lean += (.49f + .24f * r.lift - lean) * r.step;
    }
    Frame body = f.bank(bank).turn(yaw).lift(-lean).turn(b.steer * .41f);
    body.o = f.at(side, height, fore);
    // Allow the hips to follow the longest reach, instead of stretching
    // the upper arm in a hard countersteer or a full rearward pull.
    Frame bars = handlebars(b, f);
    for (float sign : {-1.f, 1.f}) {
        V reach = gripFrame(b, bars, sign).at(.325f * sign, .058f, -.04f) - body.at(.193f * sign, .433f, 0);
        float d = length(reach);
        if (d > .607f)
            body.o += reach * ((d - .607f) / d);
    }
    return body;
}
inline Frame helmetFrame(const Bike& b, Frame body) {
    Frame head = body.lift(-.18f);
    if (!b.crashed) {
        Corner corner(b);
        float crouch = sat((b.front + b.rear) * 4);
        float pose = b.trickPose();
        float gaze = b.trick == 1 ? .34f : b.trick == 2 ? -.13f : .06f;
        float track = b.trick == 3 ? .26f : b.trick == 4 ? .19f : 0;
        head = body.lift(.43f + .11f * crouch + gaze * pose + .18f * b.squat + .11f * b.rise)
                   .turn(.23f * corner.look + .37f * b.steer + track * b.trickSide * pose)
                   .bank(-.23f * (b.trick == 4 ? b.trickSide * pose : b.scrub));
        float tilt = atan2f(head.x.y, head.y.y);
        head = head.bank(.78f * std::clamp(tilt, -.48f, .48f) * smooth(.14f, 0, b.air));
    }
    head.o = body.at(0, .653, .061);
    return head;
}
inline V hinge(V a, V b, V pole, float upper, float lower) {
    V axis = normalize(b - a);
    float d = length(b - a);
    float along = .5f * (d + (upper * upper - lower * lower) / d);
    V bend = pole - axis * dot(axis, pole);
    if (dot(bend, bend) < 1e-6f)
        bend = cross(axis, fabsf(axis.y) < .9f ? up : V{1, 0, 0});
    return a + axis * along + normalize(bend) * sqrtf(std::max(.0001f, upper * upper - along * along));
}

struct Limbs {
    V shoulder, elbow, hand, thigh, knee, foot;
};
inline V socket(Frame body, int i) {
    float sign = (i & 1) ? 1.f : -1.f;
    return i < 2 ? body.at(.193f * sign, .433f, 0) : body.at(.121f * sign, 0, 0);
}
inline Limbs released(Frame body, const Bike& b, float s) {
    int i = s > 0;
    V shoulder = socket(body, i), hand = shoulder + b.reach[i];
    V thigh = socket(body, i + 2), foot = thigh + b.reach[i + 2];
    V elbow = hinge(shoulder, hand, s * body.x - body.y * .75f - body.z * .58f, .302f, .31f);
    V knee = hinge(thigh, foot, body.z + body.x * (s * .29f), .444f, .447f);
    return {shoulder, elbow, hand, thigh, knee, foot};
}
inline Limbs limbs(const Bike& b, Frame f, Frame body, float s) {
    if (b.crashed)
        return released(body, b, s);
    Frame bars = gripFrame(b, handlebars(b, f), s);
    Limbs l;
    l.shoulder = body.at(.193f * s, .433f, 0);
    l.hand = bars.at(.325f * s, .058f, -.04f);
    Corner corner(b);
    float inside = s * corner.support;
    V pole = s * body.x - .68f * body.z - body.y * (.66f + .51f * inside + .43f * s * corner.lead);
    l.elbow = hinge(l.shoulder, l.hand, pole, .302f, .31f);
    l.thigh = body.o + f.x * (.121f * s);
    l.foot = f.at(.161f * s, .143f, -.104f);
    float out = sat(s * b.foot);
    // Clear the shroud before swinging the inside boot forward. Lift it
    // with the bank, and straighten the knee as the leg reaches out.
    float spread = smooth(0, .56f, out);
    l.foot += f.x * (.214f * s * spread) + f.z * (.567f * out) + f.y * (.104f * sinf(pi * out) + .044f * out);
    V kneePole = f.z + f.x * (s * (.14f + .29f * std::max(0.f, inside) + 1.28f * spread));
    if (b.mount > 0 && s > 0) {
        Remount r(b.mount);
        float arc = sinf(pi * r.across);
        float rise = smooth(1, .51f, b.mount);
        V p = f.at(-.332f + .664f * r.across, -.203f + .666f * rise + .538f * arc,
                   -.274f - .23f * rise - .474f * arc);
        l.foot += (p - l.foot) * r.step;
        V over = f.x * (2 * r.across - 1) - f.y * .39f + f.z * .53f;
        kneePole += (over - kneePole) * r.step;
    }
    V reach = l.foot - l.thigh;
    if (length(reach) > .886f)
        l.foot = l.thigh + normalize(reach) * .886f;
    l.knee = hinge(l.thigh, l.foot, kneePole, .444f, .447f);
    return l;
}
} // namespace red::moto
