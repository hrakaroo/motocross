#import <Cocoa/Cocoa.h>
#include "Render.h"
#include "Audio.h"
#include "HUD.h"
using namespace red;
static Renderer renderer;
#include "Play.h"
#include <cassert>
static void waterAudio() {
    sound::Synth dry, wet, mud;
    Bike b;
    b.v = {0, 0, 17};
    dry.input.publish(b, .25f, false);
    b.rain = true;
    wet.input.publish(b, .25f, false);
    b.rearMud = .85f;
    mud.input.publish(b, .25f, false);
    constexpr int n = 8192;
    float left[n], right[n], rainL[n], rainR[n], mudL[n], mudR[n];
    dry.render(left, right, n);
    wet.render(rainL, rainR, n);
    mud.render(mudL, mudR, n);
    double patter = 0, spray = 0;
    for (int i = 0; i < n; i++) {
        patter += fabsf(rainL[i] - left[i]) + fabsf(rainR[i] - right[i]);
        spray += fabsf(mudL[i] - rainL[i]) + fabsf(mudR[i] - rainR[i]);
        assert(fabsf(mudL[i]) < 1 && fabsf(mudR[i]) < 1);
    }
    assert(patter / n > .001 && spray / n > .001);
    mud.input.publish(b, .25f, true);
    mud.render(left, right, n);
    assert(!left[n - 1] && !right[n - 1]);
}
static void countdownCamera() {
    for (int mode : {0, 1, 6}) {
        Run run(false);
        run.action(36);
        V origin = run.sim.b.p, forwardAxis = forward(run.sim.b.yaw), lateral = right(run.sim.b.yaw);
        auto sample = [&](double elapsed) {
            auto pose = run.update(elapsed, {1});
            return renderer.camera(pose, mode, 1920, 1080);
        };
        auto before = sample(0);
        if (mode != 6)
            assert(dot(before.eye - origin, lateral) > 3);
        for (int i = 1; i <= 360; i++) {
            auto now = sample(1. / 120);
            if (mode != 6) {
                assert(dot(now.eye - origin, lateral) <= dot(before.eye - origin, lateral) + .0001f);
                assert(now.eye.y >= before.eye.y - .0001f);
                assert(length(now.eye - before.eye) < .03f);
                assert(length(now.z - before.z) < .013f);
            }
            before = now;
        }
        assert(run.mode == Race && run.sim.b.time == 0);
        if (mode != 6) {
            assert(fabsf(dot(before.eye - origin, lateral)) < .001f);
            assert(dot(before.eye - origin, forwardAxis) < -3.4f && before.eye.y - origin.y > 1.5f);
        }
        auto first = sample(1. / 120);
        assert(length(first.eye - before.eye) < .015f && length(first.z - before.z) < .01f);
    }
    Sim launch;
    while (launch.b.p.z < 47 && launch.b.time < 10) {
        launch.step({1});
        auto trail = renderer.camera(launch.b, 1, 1920, 1080);
        if (fabsf(trail.eye.z - 7) < 1)
            assert(trail.eye.y < height(center(7), 7) + 3.6f);
        if (launch.b.p.z > 45)
            assert(trail.eye.y - launch.b.p.y > 4);
    }
    assert(launch.b.p.z >= 47);
    puts("Both chase cameras settle before release and helmet view stays mounted.");
}
// Sample a real ride at 60 Hz. Test the view independently of the fixed
// 120 Hz suspension impulses and measure jumps using the same replay path.
static void rideCamera() {
    Sim s;
    std::deque<Bike> path;
    while (s.b.p.z < 1690 && !s.b.crashed && s.b.time < 120) {
        s.step(pilot(s.b));
        path.push_back(s.b);
    }
    assert(s.b.p.z >= 1690);
    for (int mode : {0, 1, 6}) {
        double energy = 0, pitch = 0;
        int count = 0;
        Frame prev{}, older{};
        for (size_t i = 0; i < path.size(); i += 2) {
            const auto& b = path[i];
            Frame f = renderer.camera(b, mode, 1920, 1080, &path, i);
            assert(f.eye.y >= height(f.eye.x, f.eye.z) + .61f);
            if (b.p.z >= 1050 && b.p.z < 1130) {
                float a = ((f.eye.y - prev.eye.y) - (prev.eye.y - older.eye.y)) * 3600;
                float rate = (asinf(f.z.y) - asinf(prev.z.y)) * 60;
                energy += a * a;
                pitch += rate * rate;
                count++;
                if (mode == 6) {
                    // The RPM strip should stay below the sightline and above
                    // the bottom edge as the fork compresses.
                    V gauge = moto::mounted(b).at(0, .918f, .387f) - f.eye;
                    float y = dot(gauge, f.y) * f.params.y / dot(gauge, f.z);
                    assert(y < -.12f && y > -1);
                }
            }
            if (b.p.z > 1600) {
                // Ride the full jump, including the steep approach and landing.
                float above = f.eye.y - b.p.y;
                assert(fabsf(f.z.y - prev.z.y) < .015f);
                if (mode == 6)
                    assert(above > 1.08f && above < 1.54f);
                else {
                    V offset = b.p - f.eye;
                    assert(fabsf(dot(offset, f.y) * f.params.y) < .85f * dot(offset, f.z));
                }
            }
            older = prev;
            prev = f;
        }
        assert(count > 200);
        float accel = sqrt(energy / count), degrees = sqrt(pitch / count) * 180 / red::pi;
        printf("Rollers view %d RMS vertical acceleration %.2f m/s², pitch rate %.2f deg/s\n", mode, accel,
               degrees);
        assert(accel < (mode == 6 ? 19 : 11) && degrees < (mode == 6 ? 9 : 1));

        // A replay seek can't look ahead. A respawn can't pull in old frames.
        size_t cut = path.size() - 80;
        std::deque<Bike> live(path.begin() + cut - 72, path.begin() + cut + 1);
        Frame a = renderer.camera(live.back(), mode, 1920, 1080, &live);
        Frame b = renderer.camera(path[cut], mode, 1920, 1080, &path, cut);
        assert(length(a.eye - b.eye) == 0 && length(a.z - b.z) == 0);
        Sim recovery = s;
        recovery.recover();
        live.push_back(recovery.b);
        Frame reset = renderer.camera(recovery.b, mode, 1920, 1080, &live);
        Frame fresh = renderer.camera(recovery.b, mode, 1920, 1080);
        assert(length(reset.eye - fresh.eye) == 0 && length(reset.z - fresh.z) == 0);
    }
}
static void starts(bool rain) {
    Run r(false);
    r.sim.b.rain = rain;
    r.sim.b.changing = false;
    r.action(36);
    auto origin = r.sim.b.p;
    // Drive the keyboard path with an idle controller, then measure the
    // existing engine mix from the same snapshots the audio thread receives.
    int gas = rain ? 13 : upKey; // W and Up
    sound::Synth audio;
    auto gateLevel = [&](int frames) {
        constexpr int block = sound::rate / 60;
        float left[block], right[block];
        double energy = 0;
        for (int i = 0; i < frames; ++i) {
            auto pose = r.update(1. / 60, {});
            assert(r.mode == Countdown && !r.sim.ticks && length(pose.p - origin) == 0);
            audio.input.publish(pose, 0, false);
            audio.render(left, right, block);
            for (int j = 0; j < block; ++j)
                energy += left[j] * left[j] + right[j] * right[j];
        }
        return sqrt(energy / (2 * frames * block));
    };
    double idle = gateLevel(15);
    r.keyDown(gas, false);
    double rev = gateLevel(45);
    printf("Gate %s idle %.3f RMS, rev %.3f RMS at %.0f rpm\n", rain ? "W" : "Up", idle, rev, r.sim.b.rpm);
    assert(idle > 0 && rev > idle * 2);
    assert(r.gateHistory.size() == 72 && r.gateHistory.back().time < 0 && r.reel.empty());
    assert(r.sim.b.rpm > 9700);
    r.keyUp(gas);
    for (int i = 0; i < 60; ++i)
        r.update(1. / 60, {});
    assert(r.sim.b.rpm < 2000);
    r.keyDown(gas, false);
    for (int i = 0; i < 120; ++i)
        r.update(1. / 120, {});
    assert(r.mode == Race && !r.sim.ticks && r.reel.empty());
    assert(length(r.sim.b.p - origin) == 0 && !r.sim.b.frontAngle && !r.sim.b.rearAngle);
    float peak = 0;
    for (int i = 0; i < 150; i++) {
        Bike b = r.update(1. / 120, {});
        auto hub = bike::Frame(b).hub(b, 0);
        peak = std::max(peak, hub.y - height(hub.x, hub.z) - bike::radius);
        assert(!b.crashed && (b.contacts & 2));
    }
    assert(peak > .09f && peak < .26f && r.sim.b.contacts == 3);
    r.keyUp(gas);
    r.action(36);
    assert(r.sim.b.rpm < 2000 && !r.sim.drive.launch);
    r.update(2.95, {1});
    r.update(.075, {0, 1});
    assert(r.sim.ticks == 3 && !r.sim.drive.launch && length(r.sim.b.v) < .1f);
    r.action(36);
    r.update(3., {});
    r.update(.5, {1});
    assert(!r.sim.drive.launch && r.sim.b.contacts == 3);
}
// Repeat the first lip with identical run-in, then hold the actual down
// arrow until first contact. Compare the bike with the local landing slope.
static void pullBack() {
    Run coast(true);
    coast.sim.place(350);
    while (coast.sim.b.air <= .015f && !coast.sim.b.crashed && coast.sim.b.time < 8)
        coast.update(1. / 120, {});
    assert(coast.sim.b.air > .015f && coast.sim.b.p.z > 393);
    coast.demo = false;
    coast.update(.1, {});
    Run pull = coast;
    // The short hop rejects a flip. Releasing Shift with the arrow still
    // down must immediately give the same pull as a fresh Down press.
    Run rejected = coast;
    rejected.keyDown(downKey, true);
    assert(!rejected.pendingTrick && !rejected.pitchKey());
    rejected.modifiers(false, false);
    rejected.update(.375, {});
    pull.keyDown(downKey, false);
    for (Run* ride : {&coast, &pull})
        ride->update(.375, {});
    auto& front = coast.sim.b;
    auto& rear = pull.sim.b;
    assert(rejected.sim.b.pitch == rear.pitch && rejected.sim.b.weightBlend == rear.weightBlend);
    assert(front.air > 0 && rear.air > 0 && !rear.trick && rear.brake == front.brake && rear.brake < .001f);
    assert(rear.pitch - front.pitch > .42f && rear.pitch - front.pitch < .60f);
    assert(length(bike::centerOfMass(front) - bike::centerOfMass(rear)) < .002f);
    auto hip = [](const Bike& b) {
        auto f = moto::mounted(b);
        V p = moto::torso(b, f).o - f.o;
        return V{dot(p, f.x), dot(p, f.y), dot(p, f.z)};
    };
    V travel = hip(rear) - hip(front);
    assert(travel.z < -.18f && travel.y < -.07f);
    auto error = [](Run& r) {
        const auto& b = r.sim.b;
        while (b.air && !b.crashed && b.time < 10)
            r.update(1. / 120, {});
        assert(!b.crashed && b.contacts && r.sim.pullAngle == 0);
        float grade = atan2f(height(b.p.x, b.p.z + .6f) - height(b.p.x, b.p.z - .6f), 1.2f);
        float degrees = fabsf(b.pitch - grade) * 180 / red::pi;
        r.keyUp(downKey);
        r.update(.75, {});
        assert(!b.crashed);
        return degrees;
    };
    float baseline = error(coast), corrected = error(pull);
    assert(corrected < 8 && corrected < .3f * baseline);
    printf("First landing slope error %.1f° coasting, %.1f° pulling back. Hip travel %.0f cm back.\n", baseline,
           corrected, -100 * travel.z);
}
static void trickKeys() {
    // Give every key the same run-in. After the lip only the player's
    // keyboard controls the bike, including the landing.
    Run jump(true);
    jump.sim.place(1570);
    while (jump.sim.b.air < .105f && !jump.sim.b.crashed && jump.sim.b.time < 10)
        jump.update(1. / 120, {});
    assert(jump.sim.b.air >= .105f && jump.sim.b.p.z > 1629);
    jump.demo = false;
    // A long hold reaches a limit. Countersteering must undo it, and
    // touchdown must restore the full correction for the next jump.
    for (int level = 0; level < 3; ++level) {
        Run turn = jump;
        turn.event.skill = level;
        turn.keyDown(rightKey, false);
        turn.update(.65, {});
        float peak = turn.sim.airYaw;
        assert(peak > .035f && peak <= .09001f && !turn.sim.b.trick);
        turn.update(.12, {});
        assert(turn.sim.airYaw == peak);
        turn.keyUp(rightKey);
        turn.keyDown(leftKey, false);
        // Large jumps run in slow motion. Measure half a simulated second.
        int reversal = turn.sim.ticks;
        while (turn.sim.ticks < reversal + 60)
            turn.update(1. / 120, {});
        assert(turn.sim.b.air && turn.sim.airYaw < 0 && turn.sim.b.roll < 0);
        turn.keyUp(leftKey);
        while (turn.sim.b.air && turn.sim.b.time < 12 && !turn.sim.b.crashed)
            turn.update(1. / 120, {});
        assert(!turn.sim.b.crashed && !turn.sim.airYaw && !turn.sim.score);
    }
    struct Move {
        int key;
        bool shift;
        int trick, side;
    };
    for (auto m : {Move{125, true, 1, 1}, Move{126, true, 2, 1}, Move{123, true, 3, -1}, Move{124, true, 3, 1},
                   Move{123, false, 4, -1}, Move{124, false, 4, 1}}) {
        Run run = jump;
        run.keyDown(m.key, m.shift, m.trick == 4);
        assert(run.rideInput({}).steer == 0);
        assert(run.pendingTrick == m.trick && !run.pitchKey());
        run.update(1. / 120, {});
        assert(run.sim.b.trick == m.trick && run.sim.b.trickSide == m.side && !run.sim.b.weight);
        run.keyUp(m.key);
        while (run.sim.b.progress < .49f && run.sim.b.air > 0 && !run.sim.b.crashed && run.sim.b.time < 12)
            run.update(1. / 120, {});
        auto& pose = run.reel.back();
        auto frame = moto::mounted(pose);
        V side = right(pose.yaw) * float(m.side);
        if (m.trick == 3)
            assert(dot(-frame.z, side) > .7f); // rear wheel swings toward the key
        if (m.trick == 4)
            assert(dot(frame.y, side) > .8f); // bike banks toward the key
        while (!run.sim.score && !run.sim.b.crashed && run.sim.b.time < 15)
            run.update(1. / 120, {});
        assert(!run.sim.b.crashed && run.sim.score > 0 && run.sim.lastTrick == m.trick);
    }
    // Hold through a flip, release only Shift, and keep the arrow down.
    // Check the actual landing, including a release before the first tick.
    for (int key : {upKey, downKey}) {
        for (float release : {0.f, .7f, 1.55f}) {
            Run run = jump;
            auto& b = run.sim.b;
            run.keyDown(key, true);
            while (b.air < release && b.time < 10)
                run.update(1. / 120, {});
            assert(!b.weight && !run.pitchKey());
            run.modifiers(false, false);
            run.update(.1, {});
            assert(b.trick == (key == upKey ? 2 : 1) && b.chain == 1 && !run.pendingTrick);
            assert(b.weight == (key == upKey ? 1 : -1) && b.weightBlend * b.weight > .045f);
            assert(!b.brake);
            while (b.air && !b.crashed && b.time < 12)
                run.update(1. / 120, {});
            assert(!b.crashed && b.contacts && !run.pitchKey());
            run.keyUp(key);
            run.update(1., {});
            assert(!b.crashed && run.sim.score && run.sim.combo == 1);
        }
    }
    // A Down press during a whip cannot start a second trick. It is
    // available for landing correction the moment the modifier goes up.
    Run whip = jump;
    whip.keyDown(leftKey, true);
    whip.update(.14, {});
    whip.keyDown(downKey, true);
    whip.update(.1, {});
    assert(!whip.sim.b.weight && !whip.pendingTrick);
    Run straight = whip;
    straight.keyUp(downKey);
    straight.modifiers(false, false);
    whip.modifiers(false, false);
    for (auto r : {&straight, &whip})
        r->update(.3, {});
    assert(whip.sim.b.pitch > straight.sim.b.pitch + .3f && whip.sim.b.trick == 3);
    whip.keyDown(upKey, false);
    assert(whip.pitchKey() == upKey);
    whip.keyUp(upKey);
    assert(whip.pitchKey() == downKey);
    whip.keyUp(downKey);
    assert(!whip.pitchKey());
    whip.update(.85, {});
    assert(whip.sim.b.chain == 1 && whip.sim.b.progress == 1 && !whip.sim.b.weight);
    // A carried accelerator stays neutral through modifier changes.
    Run neutral = jump, forward = jump, back = jump;
    neutral.keys[126] = true;
    neutral.keyDown(126, true);
    neutral.modifiers(true, false);
    neutral.keyDown(leftKey, true);
    neutral.keyUp(leftKey);
    assert(neutral.pendingTrick == 3);
    neutral.modifiers(false, false);
    assert(!neutral.pitchKey());
    neutral.clearAir();
    forward.keyDown(126, false);
    forward.keyDown(126, true);
    back.keyDown(125, false);
    for (auto* r : {&neutral, &forward, &back}) {
        for (int k : {3, 6, 7, 8, 9})
            r->keyDown(k, false); // F and ZXCV
        r->update(.35, {});
        assert(!r->sim.b.trick && !r->pendingTrick && !r->sim.b.brake && r->sim.b.throttle < .01f);
    }
    assert(forward.sim.b.pitch < neutral.sim.b.pitch - .10f);
    assert(back.sim.b.pitch > neutral.sim.b.pitch + .10f);
    assert(!neutral.sim.b.weight);
    forward.keyUp(126);
    forward.update(.4, {});
    neutral.update(.4, {});
    assert(fabsf(forward.sim.b.pitch - neutral.sim.b.pitch) < .015f);
    Run bump(true);
    bump.demo = false;
    bump.keyDown(123, true);
    bump.keyDown(49, false);
    bump.update(.05, {});
    assert(!bump.pendingTrick && bump.sim.b.turn < 0 && !bump.sim.b.weight && bump.sim.charge > 0);
    bump.sim.b.air = .08f;
    bump.sim.b.p.y += .15f;
    bump.keyDown(124, false);
    bump.keyDown(125, true);
    assert(!bump.pendingTrick && !bump.pitchKey());
    puts("Air pitch, Shift release, overlapping keys, short hops and scored landings passed.");
}
// Time key events relative to the simulated rear wheel leaving the first ramp.
// Include a downhill launch, where the bike is descending even on takeoff.
static void jumpTiming() {
    for (int course = 0; course < courseCount; ++course) {
        setCourse(course);
        Run launch(true);
        launch.sim.place(350);
        while (launch.sim.b.air < .015f && launch.sim.b.time < 9)
            launch.update(1. / 120, {});
        assert(launch.sim.b.air && launch.sim.b.p.z > 394);
        for (int offset : {-12, -4, 0, 8, 24, 47}) {
            Run run(true);
            run.sim.place(350);
            auto& b = run.sim.b;
            while (b.time < launch.sim.b.time + (offset - .25f) * dt)
                run.update(1. / 120, {});
            run.demo = false;
            bool whip = offset == -4;
            run.keyDown(rightKey, whip, !whip);
            run.keyUp(rightKey);
            float peak = 0;
            for (int i = 0; i < 310 && !run.sim.score; i++) {
                run.update(1. / 120, {});
                if (b.trick) {
                    assert(b.trickSide == 1 && b.chain == 1);
                    peak = std::max(peak, b.trickPose());
                }
            }
            assert(peak > .36f && !b.crashed && run.sim.score && run.sim.lastTrick == (whip ? 3 : 4));
        }
        // Start turning while the rear tire still has contact and hold
        // through takeoff. Even a very fresh press stays a steering input.
        Run held(true);
        held.sim.place(350);
        held.update(launch.sim.b.time - .065, {});
        assert(held.sim.b.contacts);
        held.demo = false;
        held.keyDown(rightKey, false);
        assert(!held.lipTicks);
        held.update(.225, {});
        assert(held.sim.b.air && held.sim.b.turn > .6f && !held.sim.b.trick && !held.sim.shortJump);
        assert(held.sim.airYaw > 0 && !held.pendingTrick);
        if (glacier) {
            held.keyUp(rightKey);
            held.update(.46, {});
            assert(held.sim.b.air);
            held.keyDown(rightKey, false, true);
            assert(!held.pendingTrick && held.sim.shortJump > 0);
            assert(held.rideInput({}).steer == 0);
            held.modifiers(false, false);
            assert(held.rideInput({}).steer == 1);
        }
    }
    // In the wet the front wheel reaches the far slope of Glacier's
    // roller table before a midpoint-only flight estimate would predict.
    setCourse(2);
    Run wet(true);
    wet.sim = Sim(nullptr, true);
    while ((wet.sim.b.p.z < 1005 || wet.sim.b.air < .015f) && wet.sim.b.time < 100)
        wet.update(1. / 120, {});
    assert(wet.sim.b.p.z < 1008 && wet.sim.b.air);
    wet.keyDown(rightKey, false, true);
    wet.keyUp(rightKey);
    wet.update(.15, {});
    assert(!wet.sim.b.trick && wet.sim.shortJump > 0);
    wet.update(.6, {});
    assert(!wet.sim.b.crashed && !wet.sim.shortJump);
    setCourse(0);
    puts("All four launch windows passed, including early taps, midair presses and held steering.");
}
static void raceControls() {
    Run r(true);
    r.mode = Title;
    auto ridgePoint = route::overviewPoint(0, 0, 650, 550, center(550));
    r.keyDown(rightKey, false);
    assert(blackwater && !r.keys[rightKey]);
    auto fallsPoint = route::overviewPoint(0, 0, 650, 550, center(550));
    assert(fabs(ridgePoint.y - fallsPoint.y) > 10);
    for (int i = 0; i < courseCount; i++) {
        const auto& d = route::distances();
        assert(d.at(-10) == 0 && d.at(2400) > 2450 && d.at(2400) < 2500);
        for (int z = 0; z < int(finish); z++)
            assert(d.at(z + 1) > d.at(z));
        r.action(8);
    }
    r.keyDown(leftKey, false);
    assert(!blackwater && !r.keys[leftKey]);
    r.action(8);
    assert(blackwater && r.sim.b.rain && [r.bestKey() isEqualToString:@"falls-bestRain"]);
    r.action(45);
    assert(r.racing && [r.bestKey() isEqualToString:@"race-falls-bestRain"]);
    r.action(36);
    r.update(2., {1});
    assert(r.mode == Countdown && r.pack() && r.pack()->at(0).size() == 72);
    r.update(2., {1});
    assert(r.mode == Race && r.field.riders.size() == 4);
    for (auto& history : r.opponents) {
        assert(history.size() == r.reel.size());
        assert(history.back().time == r.sim.b.time);
    }
    r.action(8);
    r.action(45);
    assert(blackwater && r.racing);
    r.sim.crash(Fall::Slide);
    r.update(3., {});
    r.action(35);
    assert(r.mode == Replay);
    r.update(1.35, {});
    assert(r.mode == Replay && r.pack()->at(0)[r.cursor].time == r.reel[r.cursor].time);
    r.action(35);
    int t = r.sim.ticks;
    r.action(15);
    assert(r.sim.ticks == t + 360 && r.sim.b.mount == 1 && r.sim.b.damage > 0);
    for (auto& rival : r.field.riders)
        assert(rival.ticks == r.sim.ticks);
    r.update(1.3, {});
    assert(!r.sim.b.mount && !r.sim.b.crashed);
    r.action(36);
    assert(r.sim.b.damage == 0 && r.opponents[0].empty());
    r.update(3., {});
    r.action(53);
    r.action(11);
    r.action(8);
    assert(glacier);
    r.action(8);
    assert(inlet && r.racing && [r.bestKey() isEqualToString:@"race-inlet-best"]);
    r.action(8);
    assert(r.mode == Title && courseIndex() == 0 && !r.sim.b.rain);

    Run jump(true);
    jump.sim.place(1570);
    while (jump.sim.b.air < .11f && jump.sim.b.time < 9)
        jump.update(1. / 120, {});
    jump.demo = false;
    jump.keyDown(leftKey, true);
    jump.update(.05, {});
    jump.keyUp(leftKey);
    while (jump.sim.b.progress < 1 && jump.sim.b.time < 9)
        jump.update(1. / 120, {});
    jump.keyDown(rightKey, false, true);
    assert(jump.pendingTrick == 4);
    jump.keyUp(rightKey);
    jump.update(.05, {});
    assert(jump.sim.b.chain == 2 && !jump.sim.score);
    while (jump.sim.b.time < 12 && !jump.sim.score)
        jump.update(1. / 120, {});
    assert(!jump.sim.b.crashed && jump.sim.score > 700 && jump.sim.combo == 2);
    puts("Course selection, rival sync, replay, recovery and keyboard whip/tabletop combo passed.");
}
// An identical half second press from a rolling start. Measure actual
// direction of travel, since chassis yaw alone can just be a skid.
static void steeringDifficulty() {
    setCourse(0);
    auto approach = [](int level, int kmh, bool wet) {
        Run r(true);
        r.demo = false;
        r.event.skill = level;
        r.sim.b.rain = wet;
        float speed = kmh / 3.6f;
        auto& b = r.sim.b;
        b.v = (forward(b.yaw) * cosf(b.pitch) + up * sinf(b.pitch)) * speed;
        r.sim.spin[0] = r.sim.spin[1] = speed / bike::radius;
        r.keyDown(upKey, false);
        return r;
    };
    for (bool wet : {false, true}) {
        for (int kmh : {60, 80, 100}) {
            for (int side : {1, -1}) {
                float angle[3];
                for (int level : {0, 1, 2}) {
                    Run r = approach(level, kmh, wet);
                    auto& b = r.sim.b;
                    float heading = b.yaw;
                    r.keyDown(side > 0 ? rightKey : leftKey, false);
                    r.update(.5, {});
                    assert(!b.crashed && b.turn * side > .85f && fabsf(b.roll) < .72f);
                    angle[level] = side * (atan2f(b.v.x, b.v.z) - heading) * 180 / red::pi;
                    r.keyUp(side > 0 ? rightKey : leftKey);
                    r.keyDown(side > 0 ? leftKey : rightKey, false);
                    r.update(.15, {});
                    assert(!b.crashed && b.turn * side < 0);
                }
                if (!wet && side > 0)
                    printf("Full throttle %d km/h turn in 0.5s, Rookie %.1f°, Sport %.1f°, Pro %.1f°\n", kmh,
                           angle[0], angle[1], angle[2]);
                assert(angle[0] > angle[1] + 1.5f && angle[1] > angle[2] + 1 && angle[2] > 1 && angle[0] < 19);
            }
        }
    }
    auto tap = approach(0, 80, false);
    auto& b = tap.sim.b;
    V across = right(b.yaw);
    tap.keyDown(rightKey, false);
    tap.update(.125, {});
    tap.keyUp(rightKey);
    tap.update(.875, {});
    float offset = dot(b.p, across);
    assert(offset > .6f && offset < 1.35f && fabsf(b.roll) < .08f && !b.crashed);
    auto cup = approach(2, 80, false);
    cup.event.series = true;
    cup.event.cup.level = 0;
    cup.update(.5, {1, 0, 1});
    assert(fabsf(dot(cup.sim.b.p, across)) > 1);
    assert([cup.bestKey() isEqualToString:@"ROOKIE-best"]);
    cup.event.series = false;
    assert([cup.bestKey() isEqualToString:@"PRO-best"]);
    // Ground handling agrees at low speeds. A stick in flight now gets
    // a limited correction on each setting, strongest on Rookie.
    for (bool air : {false, true}) {
        auto a = approach(0, air ? 90 : 18, false), p = approach(2, air ? 90 : 18, false);
        for (auto r : {&a, &p}) {
            if (air)
                r->sim.b.p.y += 6;
            r->update(.25, {1, 0, 1});
        }
        if (air) {
            assert(a.sim.airYaw > p.sim.airYaw && p.sim.airYaw > 0);
            assert(fabsf(a.sim.b.v.y - p.sim.b.v.y) < 1e-5f);
        } else
            assert(length(a.sim.b.v - p.sim.b.v) < 1e-5f && a.sim.b.yaw == p.sim.b.yaw);
    }
}
static Run fastApproach(bool wet) {
    setCourse(0);
    Run start(true);
    start.demo = false;
    start.sim.b.rain = wet;
    start.keyDown(upKey, false);
    while (length(start.sim.b.v) * 3.6f < 87 && start.sim.b.time < 10)
        start.update(1. / 120, {});
    assert(!start.sim.b.crashed && lroundf(length(start.sim.b.v) * 3.6f) == 87);
    return start;
}
// At 87 km/h a rider should visibly commit before the tires have turned
// the bike appreciably, even on Pro. Check the pose saved for replay.
static void steeringEffort() {
    for (bool wet : {false, true}) {
        Run start = fastApproach(wet);
        for (int level : {0, 1, 2})
            for (int side : {-1, 1}) {
                Run r = start;
                r.event.skill = level;
                int key = side > 0 ? rightKey : leftKey;
                r.keyDown(key, false);
                r.update(.1, {});
                Bike b = r.reel.back();
                auto f = moto::mounted(b), body = moto::torso(b, f);
                auto inside = moto::limbs(b, f, body, side), outside = moto::limbs(b, f, body, -side);
                assert(-side * body.x.y > .14f && side * dot(body.y, f.x) > .07f);
                assert(dot(outside.elbow - inside.elbow, f.y) > .09f);
                assert(dot(outside.hand - inside.hand, f.z) > .06f);
                for (auto arm : {inside, outside}) {
                    assert(fabsf(length(arm.elbow - arm.shoulder) - .302f) < .001f);
                    assert(fabsf(length(arm.hand - arm.elbow) - .31f) < .001f);
                }
                // Even when the chassis is still leaning the old way, the
                // grips should agree with the new direction, without a snap.
                r.keyUp(key);
                r.keyDown(side > 0 ? leftKey : rightKey, false);
                r.update(1. / 120, {});
                assert(side * moto::barAngle(r.sim.b) > 0);
                r.update(11. / 120, {});
                assert(side * moto::barAngle(r.sim.b) < -.05f);
                r.keyUp(side > 0 ? leftKey : rightKey);
                r.update(.35, {});
                assert(fabsf(r.sim.b.effort) < .015f && !r.sim.b.crashed);
                b.brakeSlide = 1;
                b.skid = -side * 6;
                assert(side * moto::barAngle(b) < -.2f);
            }
        start.update(.1, {1, 0, .5f});
        assert(start.sim.b.effort > .35f && start.sim.b.effort < .5f);
        start.sim.recover();
        assert(!start.sim.b.effort);
    }
    puts("High-speed shoulder lead, elbows, grips, reversal, release and countersteer passed.");
}
static void brakeSlides() {
    for (bool wet : {false, true}) {
        Run start = fastApproach(wet);
        start.keyUp(upKey);
        for (Input input : {Input{0, 1, 0}, Input{0, .7f, 1}, Input{0, 1, .4f}}) {
            Run r = start;
            r.update(.3, input);
            assert(!r.sim.b.brakeTurn && !r.sim.b.rearLock && r.sim.spin[1] > 20);
        }
        for (int level : {0, 1, 2})
            for (int side : {-1, 1}) {
                Run r = start;
                r.event.skill = level;
                auto& b = r.sim.b;
                float initial = atan2f(b.v.x, b.v.z);
                int key = side > 0 ? rightKey : leftKey;
                r.keyDown(downKey, false);
                r.keyDown(key, false);
                int slideTick = 0;
                for (int tick = 1; tick <= 90; ++tick) {
                    r.update(1. / 120, {});
                    assert(!b.crashed && !b.trick && !b.powerSlide && r.sim.spin[0] > 20);
                    if (tick <= 12)
                        assert(!b.rearLock && !b.brakeSlide);
                    if (!slideTick && (b.contacts & 2) && fabsf(r.sim.spin[1]) < .1f && b.brakeSlide > .5f &&
                        -side * b.skid > 2 && -side * b.rearSpray() > .35f && -side * moto::barAngle(b) > .1f)
                        slideTick = tick;
                }
                assert(slideTick && slideTick <= 78);
                float travel = atan2f(b.v.x, b.v.z);
                assert(side * bike::wrap(travel - initial) > .08f && length(b.v) * 3.6f < 80);
                assert(side * bike::wrap(b.yaw - travel) > .1f);
                r.keyUp(downKey);
                Run turning = r;
                turning.update(.2, {});
                assert(!turning.sim.b.brakeTurn && turning.sim.b.rearLock < .01f);
                assert(turning.sim.b.turn * side > .8f);
                r.keyUp(key);
                r.update(.65, {});
                assert(!b.crashed && !b.rearLock && !b.brakeTurn && b.brakeSlide < .01f && r.sim.spin[1] > 10);
            }
    }
    puts("Brake slides, steering, outward spray, countersteer and release at 87 km/h passed.");
}
// Keep the rear rolling at the Blackwater lip and on the Glacier bridge.
static void brakeApproaches() {
    for (int course : {1, 2}) {
        setCourse(course);
        Run r(true);
        r.event.skill = 1;
        auto& b = r.sim.b;
        float entry = course == 1 ? 1182.34f : 416.53f;
        while (b.p.z < entry && !b.crashed && b.time < 120)
            r.update(1. / 120, {});
        assert(!b.crashed && b.time < 120);
        r.demo = false;
        r.keyDown(downKey, false);
        r.keyDown(rightKey, false);
        r.update(.75, {});
        assert(course == 1 ? b.air > .2f : ice::span(b.p.z) != nullptr);
        assert(!b.brakeTurn && r.sim.spin[1] > 10);
        r.keyUp(downKey);
        r.keyUp(rightKey);
        // Pull the nose up for landing or steer back toward the deck centre.
        int correction = course == 1 ? downKey : leftKey;
        r.keyDown(correction, false);
        r.update(.5, {});
        r.keyUp(correction);
        r.update(.75, {});
        assert(!b.crashed && b.contacts);
    }
    setCourse(0);
}
// Roll from one arrow to the other without lifting off the throttle.
// Measure lean and actual travel from the second press, including overlap.
static void keyboardSteering() {
    setCourse(0);
    Run start(true);
    start.demo = false;
    start.event.skill = 0;
    start.sim.b.rain = true;
    start.keyDown(upKey, false);
    while (length(start.sim.b.v) < 22.2f && start.sim.b.time < 10)
        start.update(1. / 60, {});
    assert(!start.sim.b.crashed && length(start.sim.b.v) >= 22.2f);
    for (int side : {-1, 1}) {
        int next = side > 0 ? rightKey : leftKey;
        for (int old : {side > 0 ? leftKey : rightKey, side > 0 ? 0 : 2}) {
            Run r = start;
            r.keyDown(old, false);
            r.update(28. / 120, {});
            auto& b = r.sim.b;
            assert(b.roll * side < -.2f);
            float heading = atan2f(b.v.x, b.v.z);
            r.keyDown(next, false);
            assert(r.rideInput({}).steer == side);
            r.update(.1, {});
            assert(r.sim.steerCue == side && b.turn * side > 0 && !b.trick);
            r.keyUp(old);
            r.update(.1, {});
            assert(!b.crashed && b.roll * side > .1f);
            assert(side * bike::wrap(atan2f(b.v.x, b.v.z) - heading) > .01f);
            r.keyDown(old, false);
            assert(r.rideInput({}).steer == -side);
            r.update(1. / 60, {});
            r.keyUp(old);
            assert(r.rideInput({}).steer == side);
        }
        // Both events arrived in one frame. A 65 ms press should be
        // equivalent to holding the key for eight simulation ticks.
        Run tap = start, held = start;
        tap.keyDown(next, false, false, 1);
        tap.keyUp(next, 1.065);
        held.keyDown(next, false);
        tap.update(8. / 120, {});
        held.update(8. / 120, {});
        held.keyUp(next);
        assert(tap.sim.steerCue == side && !tap.rideInput({}).steer);
        tap.update(.15, {});
        held.update(.15, {});
        assert(!tap.sim.steerCue && tap.sim.b.roll * side > .05f);
        assert(length(tap.sim.b.v - held.sim.b.v) < 1e-5f && tap.sim.b.roll == held.sim.b.roll);
        tap.keyDown(next, false);
        tap.keyUp(next);
        tap.action(53);
        tap.action(53);
        assert(!tap.rideInput({}).steer);
    }
    puts("Wet Rookie keyboard reversals, overlapping directions and between-frame taps passed.");
}
// Reproduce actual losses of contact on Timberline. Use the pilot only
// for the approach, then branch into a keyboard ride and a no-steer control.
static void steerOverBumps() {
    setCourse(0);
    Sim path;
    for (int start : {310, 394, 1053}) {
        while ((path.b.p.z < start || !path.b.air) && !path.b.crashed && path.b.time < 80)
            path.step(pilot(path.b));
        assert(path.b.p.z < start + 1 && path.b.air > 0 && path.b.air < .01f);
        Run takeoff(true);
        takeoff.sim = path;
        takeoff.demo = false;
        takeoff.event.skill = 0;
        takeoff.keys[upKey] = true; // throttle carried over the lip
        for (int side : {-1, 1}) {
            int key = side > 0 ? rightKey : leftKey;
            Run r = takeoff, coast = takeoff;
            r.keyDown(key, false);
            int hold = start == 310 ? 12 : 36;
            float bank = 0;
            for (int i = 0; i < 36; ++i) {
                if (i == hold)
                    r.keyUp(key);
                assert(r.rideInput({}).steer == (i < hold ? side : 0));
                r.update(1. / 120, {});
                coast.update(1. / 120, {});
                assert(!r.lipTicks && !r.pendingTrick && !r.sim.b.trick && !r.sim.shortJump);
                bank = std::max(bank, side * (r.sim.b.roll - coast.sim.b.roll));
            }
            auto& b = r.sim.b;
            float angle = side * bike::wrap(atan2f(b.v.x, b.v.z) - atan2f(coast.sim.b.v.x, coast.sim.b.v.z));
            assert(!b.crashed && bank > .05f && angle > .005f);
            assert(side * dot(b.p - coast.sim.b.p, right(path.b.yaw)) > .015f);
            if (start == 310)
                continue;
            assert(!b.contacts && fabsf(b.v.y - coast.sim.b.v.y) < .0001f);
            assert(fabsf(length(b.v) - length(coast.sim.b.v)) < .001f);
            r.modifiers(true, false);
            assert(r.rideInput({}).steer == side && !r.pendingTrick);
            r.keyUp(key);
            r.keyDown(side > 0 ? leftKey : rightKey, false);
            r.update(.12, {});
            assert(b.turn * side < 0 && !b.trick);
        }
    }
    puts("Rookie steering through the Timberline skip, first jump and rollers passed.");
}
// Carry a hard turn into the first timber deck or over the wet crest
// after the ravine. The latter used to spin too far to land safely.
static void slideTransitions() {
    for (bool bridge : {false, true}) {
        setCourse(bridge ? 2 : 0);
        Run r(true);
        r.sim.b.rain = !bridge;
        r.event.skill = 1;
        auto& b = r.sim.b;
        while (b.p.z < (bridge ? 416.65f : 1686.36f) && !b.crashed && b.time < 180)
            r.update(1. / 120, {});
        assert(!b.crashed && b.time < 180);
        r.demo = false;
        int key = bridge ? rightKey : leftKey;
        r.keyDown(upKey, false);
        r.keyDown(key, false);
        float peak = 0, flight = 0;
        for (int i = 0; i < 146; ++i) {
            if (i == 72) {
                r.keyUp(key);
                r.keyUp(upKey);
            }
            r.update(1. / 120, {});
            peak = std::max(peak, b.powerSlide);
            flight = std::max(flight, b.air);
            assert(!b.crashed && !b.trick);
        }
        if (bridge)
            assert(!peak && ice::span(b.p.z));
        else
            assert(peak > .75f && flight > .25f && b.contacts && !b.powerSlide);
    }
    setCourse(0);
}
static void raceDifficulty() {
    setCourse(0);
    Run r(true);
    r.mode = Title;
    r.action(45);
    assert(r.racing && r.event.skill == 1);
    for (int level : {2, 0, 1}) {
        r.keyDown(37, false); // L on the course menu
        r.keyUp(37);
        assert(r.event.level() == level);
        assert([r.bestKey() isEqualToString:(@[ @"race-ROOKIE-best", @"race-best", @"race-PRO-best" ])[level]]);
        r.action(36);
        assert(r.mode == Countdown && r.field.skillLevel == level && r.field.riders.size() == rivalCount);
        r.update(3, {1});
        r.action(53);
        r.action(37);
        assert(r.mode == Pause && r.event.level() == level);
        r.action(11);
        assert(r.mode == Title && r.event.level() == level);
    }
}
static void cupControls() {
    setCourse(0);
    Run r(true);
    r.mode = Title;
    r.action(8);
    r.action(8);
    assert(glacier && !r.racing && [r.bestKey() isEqualToString:@"glacier-best"]);
    r.action(37);
    assert(r.event.skill == 2);
    r.action(4);
    assert(r.racing && r.event.series && r.event.level() == 2 && courseIndex() == 0);
    r.action(8);
    r.action(17);
    assert(!r.sim.b.rain && courseIndex() == 0);
    r.action(36);
    assert(r.field.skillLevel == 2);
    r.update(3, {});
    r.action(53);
    r.action(11);
    assert(!r.racing && glacier && !r.event.series && !r.event.cup.rounds);
    r.action(4);
    r.action(37);
    assert(r.event.level() == 0);
    // Complete the series, serializing and restoring after every round.
    for (int i = 0; i < courseCount; i++) {
        assert(courseIndex() == i && r.sim.b.rain == (i == 1) && r.sim.b.changing == (i == 2));
        r.action(36);
        r.update(3, {1});
        while (r.mode == Race && !r.sim.b.crashed && r.sim.b.time < 210)
            r.update(.1, {});
        assert(r.mode == Result && r.event.cup.rounds == i + 1 && r.event.unlocked >= 1);
        assert(!r.event.award({0, 1, 2, 3, 4}));
        int total = 0;
        for (int j = 0; j < 5; j++)
            total += r.event.cup.points(j);
        assert(total == 26 * (i + 1));
        auto saved = r.event.cup.save();
        r.event.cup = {};
        r.event.cup.restore(saved);
        assert(r.event.cup.rounds == i + 1);
        r.action(35);
        assert(!r.clips.empty());
        for (int i = 0; i < 500 && r.mode == Replay; i++)
            r.update(.1, {});
        assert(r.mode == Result && [saved isEqual:r.event.cup.save()]);
        r.action(36);
        assert(r.mode == Title && r.event.series);
        r.action(37);
        assert(r.event.level() == 0);
        if (i == 0) {
            r.action(40);
            assert(r.sim.b.kit == 1);
            r.action(4);
            r.action(37);
            assert(r.event.skill == 1);
            r.action(4);
            assert(blackwater && r.sim.b.kit == 1 && r.event.level() == 0);
        }
    }
    assert(r.event.cup.complete());
    r.action(36);
    assert(r.event.cup.rounds == 0 && r.event.unlocked >= 1 && courseIndex() == 0);
    Event check;
    check.series = true;
    for (int round = 0; round < courseCount; round++) {
        setCourse(round);
        assert(check.award({0, 1, 2, 3, 4}));
    }
    assert(check.unlocked == 2 && check.cup.points(0) == 10 * courseCount);
    Cup legacy;
    legacy.restore(@[ @2, @0, @1, @2, @3, @4 ], true);
    assert(legacy.stages == 3 && legacy.rounds == 1 && legacy.level == 2 && !legacy.complete());
    Cup resumed;
    resumed.restore(legacy.save());
    assert(resumed.stages == 3 && resumed.points(0) == 10);
    legacy.restore(@[ @1, @0, @1, @2, @3, @4, @1, @2, @0, @4, @3, @2, @1, @4, @3, @0 ], true);
    assert(legacy.complete() && legacy.points(0) == 16);
    Cup corrupt;
    corrupt.restore(@[ @1, @4, @1, @1, @2, @3, @4 ]);
    assert(!corrupt.rounds);
    corrupt.restore(@[ @1, @4, @0.5, @1, @2, @3, @4 ]);
    assert(!corrupt.rounds);
    NSString* suite = [@"redline.test." stringByAppendingString:NSUUID.UUID.UUIDString];
    auto scratch = [[NSUserDefaults alloc] initWithSuiteName:suite];
    check.skill = 2;
    check.quality = 1;
    check.kit = 2;
    check.save(scratch);
    Event saved;
    saved.read([[NSUserDefaults alloc] initWithSuiteName:suite]);
    assert(saved.cup.complete() && saved.cup.points(0) == 10 * courseCount && saved.kit == 2 &&
           saved.unlocked == 2 && saved.skill == 2 && saved.quality == 1);
    [scratch removePersistentDomainForName:suite];
    FrameBudget budget;
    assert(budget.height() == 1080);
    for (int i = 0; i < 100; i++)
        budget.observe(24);
    assert(budget.height() == 720);
    for (int i = 0; i < 450; i++)
        budget.observe(7);
    assert(budget.height() == 1080);
    setCourse(0);
    puts("Full BC Cup, save/resume, replay, menu, rewards and points passed.");
}
static void surfaceEffects() {
    Run r(true);
    r.racing = true;
    r.field.start(r.sim);
    Bike& b = r.sim.b;
    auto& spray = r.field.riders[0].b;
    spray.rearPatch = b.p + forward(b.yaw) * 4;
    spray.yaw = b.yaw;
    spray.rearMud = 1;
    spray.contacts = 2;
    spray.v = forward(b.yaw) * 16;
    r.traffic();
    assert(b.dirt > 0 && b.soilLoad > 0 && b.drops > 0);
    spray.rearPatch += right(b.yaw) * 6;
    float dirt = b.dirt;
    r.traffic();
    assert(b.dirt == dirt);
    Track marks;
    V patch = {center(205), 0, 205};
    marks.press(patch, 1, .2f, 1, 1);
    float first = marks.depth(patch.x, patch.z);
    marks.press(patch, 1, .2f, 1, 1.2f);
    assert(first > 0 && marks.depth(patch.x, patch.z) == first);
    marks.press(patch, 1, .2f, 3, 2);
    assert(marks.depth(patch.x, patch.z) > first);
    Sim run;
    run.place(496);
    run.b.kit = 2;
    while (run.b.p.z < 566 && run.b.time < 10)
        run.step(pilot(run.b));
    auto amount = run.b.soilLoad;
    auto tire = run.b.tireLoad;
    assert(amount > .25f && tire > .45f);
    run.recover();
    assert(run.b.kit == 2 && run.b.soilLoad == amount && run.b.tireLoad == tire);
    puts("Dirt transfer, tire marks, mud accumulation and persistent kit passed.");
}
int main() {
    @autoreleasepool {
        raceControls();
        surfaceEffects();
        raceDifficulty();
        steeringDifficulty();
        steeringEffort();
        brakeSlides();
        brakeApproaches();
        keyboardSteering();
        steerOverBumps();
        slideTransitions();
        cupControls();
    }
    pullBack();
    trickKeys();
    jumpTiming();
    @autoreleasepool {
        sound::Valley valley;
        for (int i = 0; i <= 14372; ++i) {
            float l = 0, r = 0;
            valley.mix(i == 0 ? 1.f : 0.f, 1, l, r);
            if (i < 5239)
                assert(!l && !r);
            if (i == 5239)
                assert(l > .015f && !r);
            if (i == 8053)
                assert(r > .015f);
            if (i == 14372)
                assert(l > .005f && r > .005f);
        }
        waterAudio();
        countdownCamera();
        rideCamera();
        starts(false);
        starts(true);
        std::array<bool, 128> keys{};
        keys[126] = keys[123] = true;
        auto input = keyboard(keys, false);
        assert(input.throttle == 1 && input.steer == -1 && !input.brake);
        assert(keyboard(keys, true, 0, {0, 0, .12f}).steer == -1);
        keys = {};
        keys[125] = keys[124] = true;
        input = keyboard(keys, false);
        assert(input.brake == 1 && input.steer == 1 && !input.throttle);
        keys[0] = true;
        assert(keyboard(keys, false).steer == 0);
        keys[126] = true;
        assert(keyboard(keys, false).brake && !keyboard(keys, false).throttle);
        Run r(false);
        assert(r.mode == Title);
        r.action(36);
        assert(r.mode == Countdown);
        for (int i = 0; i < 190; i++)
            r.update(1. / 60, {});
        assert(r.mode == Race);
        for (int i = 0; i < 120; i++)
            r.update(1. / 60, {1});
        assert(r.sim.b.p.z > 8);
        float t = r.sim.b.time;
        r.action(53);
        r.update(.1, {});
        assert(r.mode == Pause && r.sim.b.time == t);
        r.action(53);
        r.action(35);
        assert(r.mode == Replay);
        for (int i = 0; i < 80; i++)
            r.update(.01, {});
        assert(r.mode == Replay && r.sim.b.time == t);
        r.action(35);
        assert(r.mode == Race);
        r.action(15);
        assert(r.sim.b.time > t + 2.99);
        r.action(36);
        assert(r.reel.empty() && r.sim.b.time == 0);
        Run tour(true);
        tour.action(53);
        tour.action(11);
        assert(tour.mode == Title && [tour.bestKey() isEqualToString:@"best"]);
        tour.action(17);
        assert(tour.sim.b.rain && [tour.bestKey() isEqualToString:@"bestRain"]);
        tour.action(17);
        assert(tour.sim.b.changing && !tour.sim.b.rain && [tour.bestKey() isEqualToString:@"bestChanging"]);
        tour.action(17);
        assert(!tour.sim.b.changing && !tour.sim.b.rain);
        tour.action(17);
        for (int v : {1, 2, 0}) {
            tour.action(48);
            assert(tour.view == v);
        }
        tour.action(36);
        for (int i = 0; i < 190; i++)
            tour.update(1. / 60, {});
        tour.action(17);
        tour.action(15);
        assert(tour.mode == Race && tour.sim.b.rain);
        while (tour.mode == Race && tour.sim.b.time < 160)
            tour.update(1. / 60, {});
        assert(tour.mode == Result);
        tour.action(35);
        assert(tour.mode == Replay);
        int frames = 0;
        while (tour.mode == Replay && frames < 1200) {
            assert(tour.update(1. / 60, {}).rain);
            frames++;
        }
        assert(tour.mode == Result);
        printf("Race state transitions and %d highlight frames passed.\n", frames);
    }
}
