#pragma once
#include "Dynamics.h"
#include "Crash.h"
namespace red {
enum class Fall { None, Impact, BottomOut, Attitude, Slide, Obstacle, Course, Trick, Body };
enum Grade { NoJump, Perfect, Clean, Heavy, Sketchy };
struct Sim {
    static constexpr float airborneDelay = .065f, flipDuration = 1.28f, sideDuration = .77f;
    float outsideTime = 0;
    Grade grade = NoJump;
    float gradeAge = 10, recovery = 0, flightTime = 0;
    int combo = 0, points = 0, chainValue = 0;
    float shortJump = 0;
    float remount = 0, scrubPull = 0, easing = 0;
    Bike b;
    Crash wreck;
    Ruts ruts;
    const std::vector<Obstacle>* objects;
    bike::Wheel wheels[2];
    bike::Drive drive;
    float coast = 0, kickAge = 2, brakeHold = 0;
    float pullAngle = 0; // bounded nose-up correction for this flight
    float airYaw = 0;    // signed change in travel direction during this flight
    float steerCue = 0;  // Last accepted steering input, fading on release
    float pitchRate = 0, yawRate = 0, rollRate = 0, spin[2] = {}, charge = 0, lastZ = 0;
    struct Landing {
        int trick = 0;
        float airtime = 0, error = 0, impact = 0, settled = 0;
        unsigned touched = 0;
    } landing;
    int ticks = 0, score = 0, crashes = 0, checkpoint = 0, lastTrick = 0;
    bool locked = false, lastOnShelf = false;
    Fall failure = Fall::None;
    explicit Sim(const std::vector<Obstacle>* o = nullptr, bool rain = false, bool changing = false)
        : objects(o) {
        b.rain = rain;
        b.changing = changing;
        place(0);
    }
    void place(float z, bool shelf = false, float lane = 0) {
        shortJump = recovery = remount = scrubPull = easing = 0;
        outsideTime = 0;
        gradeAge = 10;
        chainValue = 0;
        grade = NoJump;
        landing = {};
        float t = b.time;
        bool rain = b.rain, changing = b.changing;
        coast = brakeHold = pullAngle = airYaw = steerCue = 0;
        kickAge = 2;
        b = Bike{};
        b.rain = rain;
        b.time = t;
        b.changing = changing;
        auto route = [&](float at) { return center(at) + (shelf ? highLine(at) : 0.f); };
        b.yaw = shelf ? atanf((route(z + 1) - route(z - 1)) * .5f) : heading(z);
        float x = route(z) + lane;
        lastOnShelf = shelf && highLine(z) < -2;
        V f = forward(b.yaw) * bike::halfBase;
        float frontH = height(x + f.x, z + f.z), rearH = height(x - f.x, z - f.z);
        b.p = {x, bike::radius - .0047f + (frontH + rearH) * .5f, z};
        b.pitch = atan2f(frontH - rearH, 2 * bike::halfBase);
        pitchRate = yawRate = rollRate = spin[0] = spin[1] = charge = 0;
        wheels[0] = wheels[1] = {};
        drive = {};
        locked = false;
        failure = Fall::None;
    }
    void recover(bool penalty = true) {
        float z = std::max(0.f, lastZ - 4);
        // A stationary restart near the ravine needs a longer run-in.
        if (z >= 1570 && z < 1680)
            z = 1570;
        for (float lip : {394, 1005, 1190, 2050})
            if (z > lip - 21 && z < lip + 48)
                z = lip - 40;
        if (lastOnShelf && z > 1280 && z < 1326)
            z = 1266;
        if (inlet && z > 677 && z < 746)
            z = 658;
        if (blackwater)
            for (float lip : {453, 835})
                if (z > lip - 21 && z < lip + 48)
                    z = lip - 36;
        bool fell = b.crashed;
        float damage = b.damage, mud = b.spatter, left = b.leftBend, right = b.rightBend;
        int kit = b.kit;
        float dirt = b.soilLoad, tire = b.tireLoad;
        int pass = b.pass;
        place(z, lastOnShelf);
        b.pass = 1 + ((pass - 1 + 5) % 255);
        b.damage = damage;
        b.leftBend = left;
        b.rightBend = right;
        b.spatter = mud;
        b.kit = kit;
        b.soilLoad = dirt;
        b.tireLoad = tire;
        if (fell)
            b.mount = remount = 1;
        lastZ = z;
        if (penalty)
            ticks += 360;
        b.time = ticks * dt;
    }
    void crash(Fall why) {
        if (b.crashed)
            return;
        landing = {};
        failure = why;
        wreck.begin(b, pitchRate, why == Fall::Slide);
        b.crashed = true;
        float severity = .21f + .48f * sat(length(b.v) / 23);
        b.damage = sat(b.damage + severity);
        auto& bend = b.roll < 0 ? b.leftBend : b.rightBend;
        bend = sat(bend + severity);
        b.spatter = sat(b.spatter + .28f + .22f * b.wetness());
        Crash::move(b, wreck.bike, false, objects, true);
        Crash::move(b, wreck.rider, true, objects, true);
        b.p = b.chassis.o;
        b.v = wreck.bike.velocity;
        b.contacts = 0;
        crashes++;
        b.trick = 0;
        b.pitch = bike::wrap(b.pitch);
    }
    // Wait for both wheels and sustained support before awarding points.
    void touchdown(float pitchError, float side) {
        if (b.air > .085f || b.trick) {
            if (b.trick && b.progress < .94f) {
                crash(Fall::Trick);
                return;
            }
            if (fabsf(pitchError) > .93f || fabsf(side) > 8) {
                crash(Fall::Attitude);
                return;
            }
            if (b.air > .48f || b.trick) {
                flightTime = b.air;
                combo = b.chain;
                points = 0;
                gradeAge = 0;
                float error = fabsf(pitchError) + .05f * fabsf(side);
                grade = error > .51f || fabsf(side) > 5.f  ? Sketchy
                        : b.impact > 7.1f                  ? Heavy
                        : error < .145f && b.impact < 5.6f ? Perfect
                                                           : Clean;
                // A crossed-up but still rideable landing leaves the pilot
                // a short window to straighten the bars and unload the rear.
                if (grade == Sketchy) {
                    recovery = .56f;
                    // The first wheel bites sideways. The roll solver damps the
                    // deflection if the rider gives it room to straighten.
                    rollRate += std::clamp(side * .43f + 2.1f * pitchError, -3.8f, 3.8f);
                }
                if (b.impact > 3.25f) {
                    b.strikeSpeed = b.impact;
                    b.strikePoint = (b.contacts & 2) ? b.rearPatch : b.frontPatch;
                }
            }
            if (b.trick) {
                landing = {b.trick, b.air, fabsf(pitchError) + .045f * fabsf(side)};
                b.trick = 0;
                b.progress = 0;
            }
        }
        b.air = pullAngle = airYaw = 0;
        if (grade != NoJump && gradeAge < .19f) {
            if (b.impact > 7.1f && grade != Sketchy)
                grade = Heavy;
            if (grade == Perfect && b.impact >= 5.6f)
                grade = Clean;
        }
        if (!landing.trick)
            return;
        landing.touched |= b.contacts;
        landing.impact = std::max(landing.impact, b.impact);
        landing.settled += bike::h;
        if (landing.settled > .22f && landing.touched == 3 && recovery <= 0) {
            float quality = 1 - .35f * sat(landing.error) - .30f * smooth(3, 12, landing.impact);
            points = int(chainValue * landing.airtime * quality * (1 + .22f * std::max(0, combo - 1)) *
                         (combo <= 1 && lastTrick == landing.trick ? .4f : 1.f));
            score += points;
            lastTrick = landing.trick;
            landing = {};
        }
    }
    void rider(Input in, float speed) {
        float requested = b.turn * (1 - .11f * smooth(10, 24, speed));
        requested *= 1 + .72f * b.powerSlide;
        // Leave steering authority for the existing countersteer assist
        // as the rear steps out. Do not force the heading on release.
        if (b.brakeSlide > 0)
            requested *= 1 - .76f * b.brakeSlide * smooth(.08f, .32f, fabsf(b.skid) / std::max(6.f, speed));
        float steer = requested * atanf(1.48f * 11 / (speed * speed + 27));
        float want = speed * tanf(steer) / 1.48f;
        float side = dot(b.v, right(b.yaw));
        // Request curvature at the bars. Correct for a yaw-rate error and
        // steer into an incipient slide. The optional assist follows the tire solve.
        float control = smooth(1, 7, speed);
        steer += control * std::clamp((1.75f * (want - yawRate) +
                                       (0.68f + .50f * smooth(.3f, 1.2f, fabsf(side))) * side + 1.05f * want) /
                                          std::max(6.f, speed),
                                      -.45f, .45f);
        b.steer += (steer - b.steer) * .31f;
        if (!in.trick)
            locked = false;
        if (b.air > airborneDelay && in.trick >= 1 && in.trick <= 4 && !locked &&
            (!b.trick || b.progress == 1) && !landing.trick) {
            if (!b.trick)
                b.chain = chainValue = 0;
            shortJump = 0;
            b.trickScale = in.trick <= 2 ? 1.f : std::clamp(in.trickScale, .36f, 1.f);
            chainValue += (in.trick <= 2 ? 500 : int(230 * b.trickScale)) / (in.trick == b.trick ? 2 : 1);
            ++b.chain;
            b.trick = in.trick;
            b.trickSide = in.trickSide;
            b.progress = 0;
            locked = true;
        }
    }
    // Only count time on the rear patch. Down is neutral in flight, so
    // preserve a held press over chatter but reset it on a real jump.
    void rearBrake(Input in, float speed) {
        bool skip = in.player && b.air > 0 && b.air <= .045f;
        if ((!skip && in.brake < .9f) || speed < 3 || b.air > .045f)
            brakeHold = 0;
        else if (b.rearLock > .1f && fabsf(dot(b.v, right(b.yaw))) > std::min(4.8f, .294f * speed))
            brakeHold = -1; // re-engage rear ABS for the rest of a deep skid
        else if ((b.contacts & 2) && brakeHold >= 0)
            brakeHold = std::min(.9f, brakeHold + dt);
        float onset = .45f - .11f * b.wetness() - .06f * b.rearMud;
        float lock = smooth(onset, onset + .19f, brakeHold) * smooth(4, 8, speed);
        // Brake and turn together to set the rear loose earlier. Leave
        // straight stops, light braking and short taps on the normal curve.
        b.brakeTurn = 0;
        if (in.player && !b.mount && !b.trick && !recovery && in.brake >= .9f && in.steer * b.turn > .29f) {
            float turn = smooth(.29f, .68f, in.steer * b.turn);
            float start = .15f - .035f * b.wetness() - .02f * b.rearMud;
            // Keep regular braking on timber and ease out before a sharp
            // crest. A rear wheel stopped on a lip can pitch the bike over.
            float span = std::clamp(.26f * b.v.z, 3.f, 7.f);
            float z = b.p.z + .5f * span;
            float crest = 2 * elevation(z) - elevation(z - span) - elevation(z + span);
            bool bridge = glacier && (ice::span(b.p.z) || ice::span(b.p.z + .72f * b.v.z));
            float support = bridge ? 0 : smooth(.40f, .12f, crest);
            b.brakeTurn = turn * support * smooth(start, start + .09f, brakeHold) * smooth(6, 11, speed);
            lock = std::max(lock, b.brakeTurn);
        }
        b.rearLock += (lock - b.rearLock) * dt * (lock > b.rearLock ? 25 : 41);
        if (b.rearLock < .0001f)
            b.rearLock = 0;
    }
    void posture(float speed) {
        using namespace bike;
        float rough = sat(fabsf(wheels[0].rate - wheels[1].rate) * .46f + fabsf(b.front - b.rear) * 3);
        float stand = sat(.025f * fabsf(speed) + rough * .67f + 2 * b.air);
        b.stance += (stand - b.stance) * dt * (stand > b.stance ? 11 : 6);
        // Grounded roll-on after coasting in first gear. Prevent repeated
        // lifts when feathering the throttle, braking or crossing a jump.
        if (b.contacts == 3 && speed > 3 && speed < 11 && b.gear == 1 && b.throttle < .23f && b.brake < .1f)
            coast += dt;
        else {
            if (coast > .24f && b.throttle >= .23f && kickAge > 1.7f)
                kickAge = 0;
            coast = 0;
        }
        kickAge += dt;
        if (b.brake > .1f || fabsf(b.turn) > .34f || b.weight || b.air > 0 || b.rearMud > .05f)
            kickAge = 2;
        b.kick = smooth(.71f, .96f, b.throttle) * smooth(0, .13f, kickAge) * smooth(.60f, .24f, kickAge);
        float power = smooth(.75f, .975f, b.throttle) * smooth(.36f, .78f, fabsf(b.turn));
        float spin =
            power * smooth(5, 12, speed) * smooth(31, 22, speed) * smooth(4, 1, fabsf(dot(b.v, right(b.yaw))));
        if (!(b.contacts & 2))
            spin = 0;
        b.slide += (spin - b.slide) * dt * (spin > b.slide ? 6 : 12);
    }
    // Commit only when a held turn agrees with the current input. Start
    // regaining rear grip on release, reversal or approach to a timber deck.
    void powerSlide(Input in, float speed) {
        float drift = 0;
        Surface ground = wheels[1].contact.material;
        bool bridge = glacier && (ground == Timber || ice::span(b.p.z + .25f * speed));
        if (in.player && (b.contacts & 2) && !bridge && ground != Grass && !b.mount && !recovery &&
            !b.trick && !in.scrub) {
            float steer = smooth(.64f + .10f * in.steeringHelp, .90f, b.turn * in.steer);
            float gas = smooth(.72f, .96f, std::min(b.throttle, in.throttle)) * smooth(.25f, 0, in.brake);
            // Look a fraction of a second ahead so that the rear starts
            // biting again before a bump can send the bike around.
            float slip = dot(b.v, right(b.yaw)) / std::max(8.f, speed) - .10f * yawRate;
            drift = steer * gas * smooth(8, 15, speed) * smooth(.20f, .12f, fabsf(slip));
        }
        b.powerSlide += (drift - b.powerSlide) * dt * 20;
        if (b.powerSlide < .0001f)
            b.powerSlide = 0;
    }
    void movement(Input in, float speed) {
        float load = .65f * b.turn + .35f * b.balance;
        float foot = b.contacts ? copysignf(smooth(.28f, .77f, fabsf(load)), load) * smooth(2, 7, speed) *
                                      smooth(26, 17, speed)
                                : 0;
        b.foot += (foot - b.foot) * dt * (b.air > 0 ? 21 : 10);
        // Read the next two metres, so the hips come up before the fork hits.
        V p = b.p + forward(b.yaw) * std::clamp(speed * .19f, 1.8f, 4.f);
        float ahead = height(p.x, p.z) + bike::radius - b.p.y - tanf(b.pitch) * length(p - b.p);
        float rise = b.contacts ? smooth(.036f, .19f, fabsf(ahead)) * smooth(3, 9, speed) : 0;
        b.rise += (rise - b.rise) * dt * (rise > b.rise ? 15 : 5);
        float tuck = std::max(charge, smooth(1.3f, 7.f, b.impact));
        b.squat += (tuck - b.squat) * dt * (tuck > b.squat ? 33 : 9);
        float manual = in.wheelie && in.brake < .05f && (b.contacts & 2)
                           ? smooth(.54f, .94f, b.throttle) * smooth(2, 6, speed) * smooth(24, 19, speed) *
                                 smooth(.55f, .24f, fabsf(b.turn))
                           : 0;
        b.manual += dt * (manual > b.manual ? 8 : 16) * (manual - b.manual);
        if (b.manual > .35f)
            easing = .63f;
        else
            easing = std::max(0.f, easing - dt);
        if (b.manual < .0001f)
            b.manual = 0;
        if (b.manual && b.contacts)
            b.weight = -b.manual;
        // A scrub tucks the chassis over the lip and absorbs some launch impulse.
        if (b.contacts)
            scrubPull += dt * 14 * (float(in.scrub) - scrubPull);
        float scrub = scrubPull * smooth(7, 14, speed) * smooth(.6f, .21f, b.air);
        if (b.trick)
            scrub = 0;
        float direction = fabsf(b.turn) > .2f ? b.turn : b.scrub < 0 ? -1.f : 1.f;
        b.scrub += dt * 11 * (copysignf(scrub, direction) - b.scrub);
    }
    // Turn chassis and travel together, preserving speed, vertical velocity
    // and the existing slip angle. Positive angles turn right.
    void turnHorizontal(float angle) {
        b.yaw += angle;
        b.v = right(angle) * b.v.x + up * b.v.y + forward(angle) * b.v.z;
    }
    void substep(Input in, Ruts& ground) {
        using namespace bike;
        bike::Frame frame(b);
        V center = b.p + frame.offset(b);
        float speed = dot(b.v, frame.f), side = dot(b.v, frame.r);
        float oldCharge = charge;
        charge += (float(in.preload) - charge) * h * (in.preload ? 6 : 32);
        float preload = charge * 255 - (oldCharge - charge) / h * 48;
        float oldWeight = b.weightBlend;
        // A rider tucked into a flip has less room to shift. Blend back to
        // full leverage as the wheels come around for the landing.
        float reach = b.trick == 1 || b.trick == 2 ? .22f + .78f * smooth(.52f, .9f, b.progress) : 1.f;
        b.weightBlend += (reach * b.weight - oldWeight) * h * 9;
        float rearward = std::max(0.f, -b.weightBlend);
        float shift = .034f * b.throttle - .038f * b.brake + .084f * b.weightBlend + .021f * fabsf(b.balance) -
                      .032f * b.kick - .037f * rearward;
        b.shift += (shift - b.shift) * h * 9;
        // The rider accounts for about 46% of sprung mass. Offset the
        // centroid by the hips and upper body projected toward the outer peg.
        float oldSide = b.lateralShift;
        float targetSide = -.46f * (.187f + .25f) * moto::Corner(b).counter;
        b.lateralShift += (targetSide - oldSide) * h * 9;
        float sideRate = (b.lateralShift - oldSide) / h;
        // Moving forward tucks the nose. A rearward pull also raises the
        // front against the natural nose-down rotation off a short lip.
        // Limit total correction per flight and let it ease out on release.
        float rotation = 0;
        if (b.air > 0) {
            rotation = .14f * (oldWeight - b.weightBlend);
            float previous = pullAngle;
            float pitch = wrap(b.pitch - flipAngle(b.trick, b.progress));
            float room = 1 - smooth(.26f, .63f, pitch);
            if (b.weight < 0)
                pullAngle += h * room * std::min(1.26f * reach, 7.f * (.43f * reach - pullAngle));
            else
                pullAngle -= h * pullAngle * (b.weight > 0 ? 7.f : 1.65f);
            rotation += pullAngle - previous;
        }
        if (b.trick) {
            float old = b.progress;
            b.progress =
                std::min(1.f, b.progress + h / (b.trick <= 2 ? flipDuration : sideDuration * b.trickScale));
            rotation += flipAngle(b.trick, b.progress) - flipAngle(b.trick, old);
        }
        float turnRate = pitchRate + rotation / h;
        V net = -.46f * length(b.v) * b.v;
        float yawTorque = 0, total = 0, slip = 0;
        Suspension system(frame.strut);
        float motor = drive.transmission(b, spin[1], wheels[1].contact.load > 150);
        V axisRate = frame.r * (rollRate * cosf(b.roll)) - frame.vertical * (rollRate * sinf(b.roll));
        V offsetRate =
            (frame.strut * (wheels[0].rate + wheels[1].rate) + axisRate * (b.front + b.rear)) * fraction;
        // Reject inverted contact before the tires would touch. A rider may
        // strike the face of a jump even when the wheels clear it.
        if (fabsf(b.pitch) > .8f || b.trick == 4) {
            float bank = b.roll + (b.trick == 4 ? 1.12f * b.trickSide * b.trickPose() : 0);
            V axis = cosf(bank) * frame.vertical + sinf(bank) * frame.r;
            V head = b.p + 1.38f * axis + .23f * frame.longitudinal;
            V seat = b.p + .64f * axis - .29f * frame.longitudinal;
            if (head.y < height(head.x, head.z) + .135f || seat.y < height(seat.x, seat.z) + .10f) {
                crash(Fall::Body);
                return;
            }
        }
        float pitchError = 0;
        b.contacts = 0;
        for (int i = 0; i < 2; i++) {
            auto& w = wheels[i];
            float q = travel(b, i), x = lever(i) - b.shift, y = q * cosf(b.roll) - (cg + .021f * b.stance);
            V hub = frame.hub(b, i);
            V arm = frame.vertical * x - frame.longitudinal * y;
            V rot = hub - center;
            V vel = b.v + turnRate * (up * dot(rot, frame.f) - frame.f * rot.y) + yawRate * cross(up, rot) +
                    frame.strut * w.rate + axisRate * q - offsetRate - frame.r * (sideRate * sprung / mass);
            V direction = forward(b.yaw + (i ? 0 : b.steer));
            auto& c = w.contact =
                tire(hub, vel, frame.axle, direction, spin[i], b.wetness(), i ? b.rearGripLoss() : 0, &ground);
            // Filter signed lateral force and powered rear slip for the roost.
            float& outward = i ? b.rearThrow : b.frontThrow;
            float fling = -c.lateral / 465.f + (i ? b.powerSlide * b.skid * .28f : 0);
            outward += h * 29 * (std::clamp(fling, -1.f, 1.f) - outward);
            if (i) {
                float drive = c.load > 0 ? sat(c.slip * 5.8f) * b.throttle : 0;
                float lockedSlip = c.load > 0 && b.rearLock > 0 ? smooth(.25f, .92f, -c.slip) * b.rearLock : 0;
                b.brakeSlide += (lockedSlip - b.brakeSlide) * h * (lockedSlip > b.brakeSlide ? 26 : 11);
                if (b.brakeSlide < .0001f)
                    b.brakeSlide = 0;
                float scrub = dot(vel, frame.r);
                b.skid += h * 16 * ((c.load > 0 ? std::clamp(scrub, -5.f, 5.f) : 0) - b.skid);
                b.driveSlip += h * 34 * (drive - b.driveSlip);
            }
            w.closing = c.closing + w.rate * dot(frame.strut, c.normal);
            (i ? b.rearMud : b.frontMud) = c.load > 0 ? c.mud : 0;
            if (c.load > 0) {
                b.contacts |= 1u << i;
                (i ? b.rearPatch : b.frontPatch) = c.point;
                total += c.load;
                yawTorque +=
                    (lever(i) - b.shift) * dot(c.force, frame.r) + b.lateralShift * dot(c.force, frame.f);
                slip = std::max(slip, fabsf(c.slip));
                b.impact = std::max(b.impact, w.closing);
                pitchError = wrap(b.pitch - atan2f(-dot(c.normal, frame.f), c.normal.y));
                if (w.closing > 13.5f)
                    crash(Fall::Impact);
                if (c.deflection > .105f)
                    crash(Fall::BottomOut);
            }
            net += c.force;
            float reaction = drive.spinWheel(i, spin[i], c, b, motor, speed);
            (i ? b.rearAngle : b.frontAngle) += spin[i] * h;
            system.torque += reaction;
            w.force = springForce(q, w.rate, preload);
            V bias = -(frame.longitudinal * x + frame.vertical * y) * (turnRate * turnRate) -
                     frame.longitudinal * (2 * turnRate * w.rate * cosf(b.roll));
            system.add(i, arm, bias, w);
        }
        if (b.crashed)
            return;
        // A brief pull on the bars as the clutch bites. Fade it out with
        // pitch and pitch rate, and only while the rear patch is planted.
        if (drive.launch > 0 && b.time < .92f && (b.contacts & 2)) {
            float pull = smooth(0, .12f, b.time) * smooth(.92f, .48f, b.time);
            float lift = smooth(.28f, .11f, pitchError + .14f * pitchRate);
            system.torque += 735 * drive.launch * pull * lift * (1 - .18f * b.wetness());
            system.torque -=
                350 * smooth(.34f, .54f, b.time) * smooth(.075f, .22f, pitchError + .12f * pitchRate);
        }
        if (kickAge < .83f && (b.contacts & 2)) {
            float balance = pitchError + .13f * pitchRate;
            system.torque += b.kick * (1 - .32f * b.wetness()) * 715 * smooth(.255f, .105f, balance) -
                             310 * smooth(.28f, .48f, kickAge) * smooth(.07f, .20f, balance);
        }
        if (b.manual && (b.contacts & 2)) {
            float balance = pitchError + .18f * pitchRate;
            system.torque +=
                b.manual * (960 * smooth(.445f, .17f, balance) - 1570 * smooth(.37f, .61f, balance));
        }
        if (easing > 0 && b.contacts == 2)
            system.torque -= (1 - b.manual) * 890 * smooth(0, .3f, easing) *
                             smooth(.045f, .31f, pitchError + .19f * pitchRate);
        pitchRate += h * system.solve(wheels, b);
        if (total > 0) {
            touchdown(pitchError, side);
            if (fabsf(side) > 10 || fabsf(b.roll) > 1.32f)
                crash(Fall::Slide);
        } else {
            if (!b.air && fabsf(b.scrub) > .05f && b.v.y > 1.8f)
                b.v.y *= 1 - (b.p.z > 1610 && b.p.z < 1651 ? .082f : .21f) * fabsf(b.scrub);
            b.air += h;
            if (b.air > .08f)
                landing.settled = 0;
            if (b.air > .55f)
                landing = {};
        }
        if (b.crashed)
            return;
        yawRate += h * (yawTorque / yawInertia - 3.8f * yawRate);
        // As the front lifts over a crest the bars lose their leverage.
        // Damp an outward spin through takeoff, leaving the rider free to
        // straighten the bike and steer in flight.
        float sliding = std::max(b.powerSlide, in.player ? b.brakeSlide : 0.f);
        if (!(b.contacts & 1) && sliding && side * yawRate < 0) {
            float catchSpin = total ? smooth(2, 4, fabsf(side)) : 1.f;
            yawRate *= 1 - h * 32 * sqrtf(sliding) * catchSpin;
        }
        float lateral = std::clamp(yawRate * speed, -11.f, 11.f);
        float demand = b.turn * 11 * speed * speed / (speed * speed + 27);
        // Tire support is a better guide than heading alone during a slide.
        float across = std::clamp(dot(net, frame.r) / mass, -11.f, 11.f);
        float want = .78f * atanf((lateral * .4f + across * .35f + demand * .25f) / gravity);
        float load = total > 0 ? std::clamp((across + lateral) / 16.f, -1.f, 1.f) : 0;
        b.balance += (load - b.balance) * h * 10;
        // Counterbalance contributes a real moment at the contact patches.
        float moment = -b.lateralShift * std::min(total, 2 * mass * gravity) / pitchInertia;
        bool steeringInAir = !b.contacts && in.player && !b.mount && (airYaw || fabsf(b.turn) > .001f);
        if (steeringInAir) {
            // Let the rider bank during a skip, then level out on release.
            float bank = (.21f + .10f * in.steeringHelp) * b.turn * reach;
            rollRate += h * (145 * (bank - b.roll) - 21 * rollRate);
        } else if (total > 0 && in.steeringHelp && !b.mount && !recovery) {
            // Let the rider lead the bike into a turn before the tires
            // finish unloading the previous side, particularly in the wet.
            float help = in.steeringHelp * smooth(9, 15, speed);
            float bank = .26f * in.steer + .13f * b.turn;
            if ((bank - want) * in.steer > 0)
                want += .7f * help * (bank - want);
            rollRate += h * (moment + (95 + 115 * help) * (want - b.roll) - (17 + 8 * help) * rollRate);
        } else {
            rollRate += h * (moment + (total > 0 ? 95 * (want - b.roll) : 0) - (total > 0 ? 17 : 8) * rollRate);
        }
        b.roll += rollRate * h;
        b.pitch = wrap(b.pitch + pitchRate * h + rotation);
        b.yaw += yawRate * h;
        b.v += h * (net / mass - gravity * up);
        if (steeringInAir && in.steer * b.turn > 0) {
            // A short hop responds immediately. A long jump has a finite
            // correction in each direction, recoverable by steering back.
            float limit = .04f + .05f * in.steeringHelp;
            float rate = 3.4f * limit * b.turn * reach * smooth(2, 10, speed);
            float next = std::clamp(airYaw + rate * h, -limit, limit);
            if (next != airYaw)
                turnHorizontal(next - airYaw);
            airYaw = next;
        }
        b.p = center + h * b.v - bike::Frame(b).offset(b);
        float spray = std::max(b.frontMud, b.rearMud) * sat(fabsf(speed) / 12);
        b.spatter = sat(b.spatter + h * (1.5f * spray * (1 - b.spatter) - (.006f + .03f * b.weather())));
        b.slip += (slip - b.slip) * h * 20;
    }
    void gate(Input in) {
        drive.rev(b, in.throttle);
        b.launchBrace = 1;
    }
    // Extra cornering authority during slides and on easier settings.
    // Rotate velocity and heading together to preserve speed and slip angle.
    // This follows the rider's input, with no knowledge of the racing line.
    void assistTurn(float help, float target) {
        if ((!help && !b.powerSlide && !b.brakeTurn) || !b.contacts || b.crashed || b.mount ||
            (!target && fabsf(b.turn) < .001f))
            return;
        // Use the traction left by the actual surface and wheel load.
        // Ease into the boost so a short key tap remains a small correction.
        float support = wheels[0].contact.traction + wheels[1].contact.traction;
        float grip = sat(support / (bike::mass * bike::gravity));
        float held = .28f + .72f * smooth(.32f, .94f, fabsf(b.turn));
        // During a reversal the filter can still point the wrong way.
        // Start changing course while the rider is lifting the bike.
        float reversing = smooth(.025f, .24f, -target * b.roll);
        float effort = b.turn * held;
        effort += .75f * reversing * (target - effort);
        // Keep the arc tightening under drive as rear lateral grip gives way.
        float drive = b.powerSlide * (.08f + .11f * help);
        float rate = (help * (.30f + .16f * b.throttle) + drive) * (1 - b.rearLock);
        // In a brake slide the rolling front still guides the bike into the bend.
        rate += b.brakeTurn * b.rearLock * (.21f + .38f * help);
        rate *= effort * grip;
        turnHorizontal(dt * rate);
    }
    void step(Input in, Ruts* shared = nullptr) {
        if (b.done)
            return;
        b.time = ++ticks * dt;
        if (b.crashed) {
            b.lens(0, 0);
            wreck.update(b, objects);
            return;
        }
        b.strikeSpeed = 0;
        gradeAge += dt;
        shortJump = std::max(0.f, shortJump - dt);
        remount = std::max(0.f, remount - dt / 1.15f);
        b.mount = smooth(0, 1, remount);
        if (b.mount > .12f) {
            in.throttle = 0;
            in.brake = .34f;
        }
        if (recovery > 0) {
            recovery = std::max(0.f, recovery - dt);
            float slip = fabsf(dot(b.v, right(b.yaw)));
            if (b.contacts && b.throttle > .75f)
                rollRate += dt * 68 * b.turn * smooth(.35f, .92f, fabsf(b.turn));
            if (!recovery && (slip > 5.8f || fabsf(b.roll) > .86f)) {
                crash(Fall::Slide);
                return;
            }
        }
        if (ticks == 1 && drive.freeRPM)
            b.throttle = std::min(b.throttle, sat(in.throttle - in.brake));
        if (b.launchBrace)
            b.launchBrace = smooth(1.85f, .42f, b.time);
        drive.release(in);
        b.throttle += (sat(in.throttle) - b.throttle) * .13f;
        b.brake += (sat(in.brake) - b.brake) * .22f;
        b.weight = in.weight;
        b.impact *= .935f;
        // Build curvature over a held press. Unwind faster on release or
        // reversal so the player can catch an approaching edge.
        float speed = dot(forward(b.yaw), b.v);
        float target = std::clamp(in.steer, -1.f, 1.f);
        float rise = .102f + .086f * smooth(6, 24, speed);
        float help = in.steeringHelp * smooth(9, 21, speed);
        rise *= 1 - .5f * help;
        float response = target * b.turn < 0          ? .045f - .025f * help
                         : fabsf(target) < fabsf(b.turn) ? .052f
                                                         : rise;
        steerCue = target ? target : std::copysign(std::max(0.f, fabsf(steerCue) - dt * 7), steerCue);
        b.turn += (target - b.turn) * dt / (response + dt);
        // Hands lead the slower tire response. Record this in the pose so a
        // replay or helmet camera sees the same motion at every difficulty.
        // Keep it through short skips and ease back into it on touchdown.
        float gesture = target * smooth(13, 24, speed) * smooth(.29f, .06f, b.air) * (1 - b.mount);
        // Limit how quickly the rider crosses the seat on a full reversal.
        bool relaxing = gesture * b.effort >= 0 && fabsf(gesture) < fabsf(b.effort);
        float delay = relaxing ? .073f : .048f;
        float rate = (gesture - b.effort) / (delay + dt);
        b.effort += dt * std::clamp(rate, -18.f, 18.f);
        // Move the chassis beneath the updated centroid without changing
        // the ballistic path in flight.
        V before = bike::Frame(b).offset(b);
        rearBrake(in, speed);
        posture(speed);
        powerSlide(in, speed);
        movement(in, speed);
        b.p += before - bike::Frame(b).offset(b);
        rider(in, speed);
        for (auto& w : wheels)
            w.beginTick();
        for (int i = 0; i < bike::steps && !b.crashed; i++)
            substep(in, shared ? *shared : ruts);
        assistTurn(help, target);
        (shared ? *shared : ruts).record(b);
        float spray = std::max(b.frontMud, b.rearMud) * sat(fabsf(speed) / 12);
        float moving = sat(fabsf(speed) / 10);
        float pickup = spray + (b.contacts ? .022f * moving * (.12f + b.wetness()) : 0);
        b.soilLoad = sat(b.soilLoad +
                         dt * (.67f * pickup * (1 - b.soilLoad) - b.soilLoad * (.003f + .027f * b.weather())));
        b.tireLoad = sat(b.tireLoad + dt * (2.2f * pickup * (1 - b.tireLoad) - .16f * moving * b.tireLoad));
        b.lens(b.weather() * (.46f + sat(speed / 20)) + spray * 2.6f, spray * 1.42f);
        if (objects && !b.crashed)
            for (const auto& o : *objects)
                if (collision::near(o, b.p, 2.f) && collision::mountedHit(b, o)) {
                    crash(Fall::Obstacle);
                    break;
                }
        if (b.crashed)
            return;
        float offset = b.p.x - center(b.p.z), edge = edgeDistance(offset, b.p.z), off = fabsf(offset);
        // Only physical impacts eject a rider. Beyond the forest or after
        // missing the finish, give time to turn back before a marshal reset.
        bool beyond = edge > 15 || b.p.z < -12 || b.p.y < elevation(b.p.z) - 9;
        bool missed = b.p.z >= finish && (off >= width(finish) || checkpoint < 9 || outsideTime > 0);
        outsideTime = beyond || missed ? outsideTime + dt : 0;
        if (outsideTime >= 3) {
            recover(false);
            return;
        }
        if (missed)
            return;
        if (b.air == 0 && edge < 0) {
            lastZ = b.p.z;
            lastOnShelf = highLine(lastZ) < -2 && fabsf(offset - highLine(lastZ)) < off;
        }
        if (b.p.z >= (checkpoint + 1) * 250 && edge < 12 && checkpoint < 9)
            checkpoint++;
        if (b.p.z >= finish && off < width(finish) && checkpoint == 9)
            b.done = true;
    }
};
inline Input pilot(const Bike& b, float lane = 0, float pace = 1) {
    float speed = length(b.v), look = 5 + speed * (.55f + .05f * b.wetness()), z = b.p.z;
    float dir = atan2f(center(z + look) + lane - b.p.x, look);
    float k = 0;
    for (float d = 0; d < 55; d += 5)
        k = std::max(k, fabsf(heading(z + d + 4) - heading(z + d - 4)) / 8);
    float goal = std::clamp(sqrtf((6.1f - 1.1f * b.wetness()) / (.001f + k)), 12.f, 29.f);
    goal *= pace;
    if (blackwater && z > 345 && z < 473)
        goal = std::min(goal, 19.5f);
    if (blackwater && z > 473 && z < 565)
        goal = std::min(goal, 12.4f);
    if (blackwater && z > 810 && z < 906)
        goal = std::min(goal, 13.1f);
    if (glacier) {
        // Snow scallops cross the final sweeping turn above the jump.
        // Finish setting up the line before winding the throttle back on.
        if (z > 1440 && z < 1560)
            goal = std::min(goal, 17.8f);
        if (z > 1134 && z < 1201)
            goal = std::min(goal, 13.2f);
    }
    if (inlet) {
        // Set up early on the steep hairpins and stay straight off the last lip.
        if ((z > 124 && z < 335) || (z > 785 && z < 891) || (z > 2060 && z < 2150))
            goal = std::min(goal, 13.2f);
        if (z > 1980 && z <= 2060)
            goal = std::min(goal, 17.f);
    }
    if (z > 985 && z < 1125)
        goal = std::min(goal, 17.5f);
    if (z > 1560 && z < 1670)
        goal = 24;
    Input u;
    u.throttle = sat(.32f + (goal - speed) * .43f);
    u.brake = sat((speed - goal - 1) * .26f);
    u.steer = std::clamp(2 * 1.48f * sinf(dir - b.yaw) / look * (speed * speed + 27) / 16.28f, -1.f, 1.f);
    if (b.air > .01f) {
        float rotation = bike::flipAngle(b.trick, b.progress);
        float attitude = bike::wrap(b.pitch - rotation);
        u.brake = 0;
        u.throttle = attitude < -.15f ? .35f : 0;
        u.weight = b.air > .6f && attitude > 0;
    }
    return u;
}
// The optional shelf proof uses the same bar and pedal controls as a player.
inline Input shelfPilot(const Bike& b, float goal = 16) {
    Input u = pilot(b);
    float speed = length(b.v), look = 5 + speed * .58f, z = b.p.z + look;
    float dir = atan2f(center(z) + highLine(z) - b.p.x, look);
    u.steer = std::clamp(2 * 1.48f * sinf(dir - b.yaw) / look * (speed * speed + 27) / 16.28f, -1.f, 1.f);
    if (b.air < .01f) {
        u.throttle = sat(.3f + (goal - speed) * .43f);
        u.brake = sat((speed - goal - 1) * .26f);
    }
    return u;
}
} // namespace red
