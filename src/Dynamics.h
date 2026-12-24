#pragma once
#include "Ruts.h"
namespace red {
namespace bike {
constexpr float mass = 183, wheelMass = 11.5f, sprung = mass - 2 * wheelMass, fraction = wheelMass / mass;
constexpr float pitchInertia = 51, yawInertia = 55, spinInertia = 1.04f, gravity = 9.81f;
constexpr float sag = .085f, bump = .21f, radius = .34f, halfBase = .74f, cg = .33f;
constexpr int steps = 4;
constexpr float h = dt / steps;
inline float lever(int i) { return i ? -halfBase : halfBase; }
inline float travel(const Bike& b, int i) { return i ? b.rear : b.front; }
inline float wrap(float angle) { return std::remainder(angle, 2 * pi); }

inline float flipAngle(int trick, float progress) {
    return (trick == 1 ? 1 : trick == 2 ? -1 : 0) * 2 * pi * smooth(0, 1, progress);
}
struct Frame {
    V f, r, longitudinal, vertical, strut, axle;
    explicit Frame(const Bike& b) {
        f = forward(b.yaw);
        r = right(b.yaw);
        longitudinal = f * cosf(b.pitch) + up * sinf(b.pitch);
        vertical = up * cosf(b.pitch) - f * sinf(b.pitch);
        strut = vertical * cosf(b.roll) + r * sinf(b.roll);
        axle = r * cosf(b.roll) - vertical * sinf(b.roll);
    }
    V hub(const Bike& b, int i) const { return b.p + lever(i) * longitudinal + travel(b, i) * strut; }
    // The velocity in each snapshot belongs to the whole system. Shifting
    // weight, extending a fork or rotating in free flight cannot move its COM.
    V offset(const Bike& b) const {
        return (sprung / mass) *
                   ((cg + .021f * b.stance) * vertical + b.shift * longitudinal + b.lateralShift * r) +
               fraction * (b.front + b.rear) * strut;
    }
};
inline V centerOfMass(const Bike& b) { return b.p + Frame(b).offset(b); }

struct Contact {
    V point = {}, normal = up, force = {};
    Surface material = Packed;
    float mud = 0;
    float load = 0, deflection = 0, closing = 0, slip = 0, lateral = 0, longitudinal = 0, traction = 0;
};

// Estimate the tangent over a footprint rather than following every small
// stone. The projected wheel disc loses effective height when banked.
inline Contact tire(V hub, V velocity, V axle, V direction, float omega, float rain = 0, float slide = 0,
                    const Ruts* ruts = nullptr) {
    Contact c;
    float y = height(hub.x, hub.z);
    if (ruts && ((hub.z > 528 && hub.z < 573) || (hub.z > 1841 && hub.z < 1893)))
        y -= ruts->depth(hub.x, hub.z);
    // Across the rest of the route the soft top layer compacts a few
    // millimetres with traffic. The two wet beds above have a deeper cut.
    if (ruts && !(glacier && ice::span(hub.z)) && (hub.z < 700 || hub.z > 960 || glacier))
        y -= ruts->track.depth(hub.x, hub.z);
    if (hub.y - y > .54f)
        return c;
    V n = normal(hub.x, hub.z, .20f);
    c.normal = n;
    float camber = dot(n, axle);
    float reach = .052f + .288f * sqrtf(std::max(0.f, 1 - camber * camber));
    c.deflection = std::max(0.f, reach - (hub.y - y) * n.y);
    if (c.deflection <= 0)
        return c;
    c.closing = -dot(velocity, n);
    // Support of a rounded tread in the downhill normal direction.
    // When leaning, the patch moves laterally away from the hub.
    V radial = n - camber * axle;
    radial = dot(radial, radial) > .0001f ? normalize(radial) : n;
    c.point = hub - .288f * radial - (.052f - c.deflection) * n;
    c.material = surface(c.point.x, c.point.z);
    c.mud = mudDepth(c.point.x, c.point.z);
    Soil ground = soil(c.material == Mud ? Packed : c.material);
    if (inlet && c.material == Root)
        ground.grip *= .84f; // The cedar roots stay damp under the canopy.
    if (rain) {
        float slick = c.material == Root || c.material == Stone ? .68f : .84f;
        ground.grip *= 1 - rain * (1 - slick);
        ground.drag += .009f * rain;
    }
    ground.grip += c.mud * ((.51f - .07f * rain) - ground.grip);
    // Progressive pneumatic stiffness and compression-dependent damping.
    float k = 185000 + 1450000 * c.deflection;
    c.load = std::max(0.f, k * c.deflection + 820 * sat(c.deflection / .009f) * c.closing);
    if (c.load == 0)
        return c;
    V across = cross(n, direction);
    if (dot(across, across) < 1e-6f) {
        c.force = n * c.load;
        return c;
    }
    across = normalize(across);
    V along = cross(across, n);
    float speed = dot(velocity, along);
    // Roll into the grass progressively. Tall vegetation costs much more
    // speed at race pace than at walking speed, so a rider can still turn
    // around and climb onto the packed line. No airborne drag penalty.
    if (c.material == Grass || c.material == Stone) {
        float edge = edgeDistance(c.point.x - center(c.point.z), c.point.z);
        float cover = smooth(0, 2.8f, edge);
        float resistance = c.material == Grass ? 1.f : .76f;
        ground.drag += cover * resistance * (.134f + std::min(.72f, .00245f * speed * speed));
    }
    // Ploughing through the soft bed displaces more material at speed.
    // Resistance falls with speed so a rider can still pull away from rest.
    ground.drag += c.mud * (1 + .13f * rain) * (.09f + .00132f * std::min(speed * speed, 410.f));
    float error = omega * radius - speed;
    c.slip = error / std::max(4.f, fabsf(speed));
    // Force ellipse shared by the driven / braked wheel and lateral grip.
    float limit = c.load * ground.grip;
    float stiffness = std::min(1.6f, c.load / 900);
    float fx = error * std::min(1750.f, 13000.f / std::max(3.f, fabsf(speed))) * stiffness;
    float fy = -dot(velocity, across) * std::min(2700.f, 42000.f / std::max(8.f, fabsf(speed))) * stiffness;
    // Under power a sliding rear tire trades lateral bite for drive,
    // with less support on the loose shoulder. Preserve the force bound.
    float loose = sat((1 - ground.grip) * 2.5f);
    fy *= 1 - slide * (.70f + .16f * loose);
    float scale = std::min(1.f, limit / std::max(.001f, hypotf(fx, fy)));
    c.longitudinal = fx * scale;
    c.lateral = fy * scale * (1 - .38f * slide);
    c.traction = limit;
    c.force = n * c.load + along * (c.longitudinal - ground.drag * c.load * tanhf(speed)) + across * c.lateral;
    return c;
}

struct Drive {
    static constexpr float ratio[] = {0, 19, 14, 10.8, 8.7, 7.1};
    float shiftTime = 0, freeRPM = 0, launch = 0;
    bool limiting = false;

    // Gate closed, clutch disengaged. Only the engine can spin up.
    void rev(Bike& b, float throttle) {
        b.throttle += (sat(throttle) - b.throttle) * .18f;
        if (b.rpm >= 10800)
            limiting = true;
        if (b.rpm < 10000)
            limiting = false;
        float target = 1650 + (limiting ? 4800 : 9850) * b.throttle;
        b.rpm += (target - b.rpm) * dt * (target > b.rpm ? 6 : 4);
        freeRPM = b.rpm;
        launch = smooth(4800, 9800, b.rpm);
    }
    void release(Input in) {
        launch = std::min(launch, sat(in.throttle - 2 * in.brake));
        if (!launch)
            freeRPM = 0;
    }
    float transmission(Bike& b, float omega, bool loaded) {
        shiftTime = std::max(0.f, shiftTime - h);
        float coupled = fabsf(omega) * 9.5493f * ratio[b.gear];
        if (loaded && shiftTime == 0) {
            int old = b.gear;
            if (coupled > 10000 && b.gear < 5)
                b.gear++;
            else if (coupled < 5850 && b.gear > 1)
                b.gear--;
            if (old != b.gear) {
                shiftTime = .22f;
                coupled *= ratio[b.gear] / ratio[old];
            }
        }
        freeRPM = std::max(0.f, freeRPM - 12800 * h);
        float rpm = std::max({1650 + 1900 * b.throttle, coupled, freeRPM});
        b.rpm += (std::min(11600.f, rpm) - b.rpm) * h * 23;
        float power = smooth(11250, 10350, rpm);
        float torque = 25 + 6 * smooth(3300, 7600, rpm) - 5 * smooth(8700, 11400, rpm);
        float clutch = smooth(.22f, .16f, shiftTime);
        return b.throttle * power * torque * ratio[b.gear] * .93f * clutch;
    }
    // Update a free or loaded wheel. Return only the internal drive/brake
    // torque. Its reaction pitches the chassis, even with both tires in air.
    float spinWheel(int i, float& omega, const Contact& c, const Bike& b, float drive, float speed) {
        float brake = (i ? 140 : 340) * b.brake;
        if (i)
            brake += ratio[b.gear] * (1 - b.throttle) * 1.2f * smooth(12, 36, fabsf(omega));
        // Front ABS remains active. Sustained pedal pressure can overwhelm
        // rear traction, so rear rotation stops against real ground torque.
        float rim = omega * radius;
        float moving = smooth(1, 5, speed);
        brake *= 1 - moving * smooth(.06f, .18f, (speed - rim) / std::max(1.f, speed));
        if (c.load >= 10 && b.rearLock > 0) {
            if (i)
                brake += b.rearLock * ((535.f + 240.f * b.brakeTurn) * b.brake - brake);
            else
                brake *= 1 - .39f * b.rearLock;
        }
        // In flight the brake input drags the rear wheel. Do not lock
        // the airborne front wheel as a side effect of keyboard braking.
        if (c.load < 10)
            brake *= i ? .28f : 0;
        float motor = i ? drive * (1 - b.rearLock) : 0;
        if (i && b.air < .04f)
            motor *= 1 - .9f * smooth(.12f + .09f * b.rearGripLoss(), .33f + .15f * b.rearGripLoss(),
                                      (rim - speed) / std::max(6.f, speed));
        float freeOmega = omega + h * (motor - radius * c.longitudinal) / spinInertia;
        float applied = std::clamp(freeOmega * spinInertia / h, -brake, brake);
        omega = freeOmega - h * applied / spinInertia;
        return motor - applied;
    }
};
inline float springForce(float q, float rate, float preload) {
    float stop = std::max(0.f, q - .137f);
    float spring = 9250 * (q + sag) + 48000 * std::max(0.f, q) * std::max(0.f, q) + stop * stop * 1650000;
    float damper = rate * ((rate > 0 ? 1580.f : 1840.f) + stop * 21000);
    // Digressive high-speed damping frees travel on chatter while keeping
    // the progressive bump stop and low-speed support on landings.
    return spring + damper * (1 - .15f * smooth(.16f, .85f, fabsf(rate)) * smooth(.14f, .05f, q)) - preload;
}

struct Wheel {
    Contact contact;
    float rate = 0, force = 0, closing = 0;
    float peakLoad = 0, peakTravel = -sag;
    bool bottomed = false;
    void beginTick() {
        peakLoad = 0;
        peakTravel = -sag;
        bottomed = false;
    }
};

// Translational and pitch rows of the mass matrix after eliminating the
// independent suspension accelerations. Parallel to the struts, only the
// sprung mass resists a chassis translation. Across them both wheels do.
struct Suspension {
    V force = {}, coupling = {}, axis;
    float torque = 0, inertia = pitchInertia;
    V arm[2], bias[2];
    explicit Suspension(V s) : axis(s) {}
    V perpendicular(V v) const { return v - axis * dot(axis, v); }
    V inverseMass(V v) const { return v / mass + axis * (dot(axis, v) * (1 / sprung - 1 / mass)); }
    void add(int i, V pitchArm, V centripetal, const Wheel& w) {
        arm[i] = pitchArm;
        bias[i] = centripetal;
        V support = perpendicular(w.contact.force - wheelMass * centripetal) + axis * w.force;
        force += support;
        torque += dot(pitchArm, support);
        coupling += wheelMass * perpendicular(pitchArm);
        inertia += wheelMass * dot(pitchArm, perpendicular(pitchArm));
    }
    float solve(Wheel* wheels, Bike& b) const {
        float angular =
            (torque - dot(coupling, inverseMass(force))) / (inertia - dot(coupling, inverseMass(coupling)));
        V accel = inverseMass(force - coupling * angular);
        for (int i = 0; i < 2; i++) {
            auto& w = wheels[i];
            float relative = (dot(axis, w.contact.force) - w.force) / wheelMass -
                             dot(axis, accel + arm[i] * angular + bias[i]);
            w.rate += h * relative;
            float& q = i ? b.rear : b.front;
            float next = q + h * w.rate;
            if (next <= -sag || next >= bump)
                w.rate = 0;
            w.bottomed |= next >= bump;
            q = std::clamp(next, -sag, bump);
            w.peakTravel = std::max(w.peakTravel, q);
            w.peakLoad = std::max(w.peakLoad, w.contact.load);
        }
        return angular;
    }
};
} // namespace bike
} // namespace red
