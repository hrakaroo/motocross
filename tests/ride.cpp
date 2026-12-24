#include "Sim.h"
#include "World.h"
#include "Peaks.h"
#include "Rider.h"
#include "Roost.h"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace red;
// A row per control tick. Load and travel peaks include all four substeps.
struct Trace {
    FILE* stream = nullptr;
    explicit Trace(bool enabled) {
        if (!enabled)
            return;
        stream = fopen("build/contacts.csv", "w");
        assert(stream);
        fprintf(stream, "period,tick,z,offset,speed,air,pitch,pitch_rate,yaw_rate,roll,throttle,brake,steer,"
                        "gear,rpm,contacts,fall");
        for (const char* wheel : {"front", "rear"})
            for (const char* channel : {"load_N", "peak_N", "travel_m", "peak_travel_m", "closing_mps",
                                        "tire_m", "slip", "omega", "fx_N", "fy_N", "bottomed"})
                fprintf(stream, ",%s_%s", wheel, channel);
        fprintf(stream, "\n");
    }
    void write(const Sim& s, int period) {
        if (!stream)
            return;
        const Bike& b = s.b;
        fprintf(stream, "%d,%d,%.4f,%.4f,%.4f,%.4f,%.5f,%.5f,%.5f,%.5f,%.3f,%.3f,%.4f,%d,%.1f,%u,%d", period,
                s.ticks, b.p.z, b.p.x - center(b.p.z), length(b.v), b.air, b.pitch, s.pitchRate, s.yawRate,
                b.roll, b.throttle, b.brake, b.steer, b.gear, b.rpm, b.contacts, int(s.failure));
        for (int i = 0; i < 2; i++) {
            const auto& w = s.wheels[i];
            const auto& c = w.contact;
            fprintf(stream, ",%.1f,%.1f,%.5f,%.5f,%.3f,%.4f,%.4f,%.3f,%.1f,%.1f,%d", c.load, w.peakLoad,
                    bike::travel(b, i), w.peakTravel, w.closing, c.deflection, c.slip, s.spin[i],
                    c.longitudinal, c.lateral, int(w.bottomed));
        }
        fprintf(stream, "\n");
    }
    ~Trace() {
        if (stream)
            fclose(stream);
    }
};
static void weather(const std::vector<Obstacle>& objects, bool rain) {
    Sim run(&objects, rain);
    auto& b = run.b;
    Ruts replay;
    for (float z : {550.f, 1865.f}) {
        float line = center(z) + (z < 1000 ? 1 : -1) * (width(z) - .45f);
        assert(mudDepth(line, z) < .12f && mudDepth(center(z), z) > .65f);
    }
    auto reach = [&](float z) {
        while (!b.done && !b.crashed && b.p.z < z && b.time < 155) {
            run.step(pilot(b));
            replay.record(b);
        }
        assert(!b.crashed && b.p.z >= z && b.rain == rain);
        return length(b.v) * 3.6f;
    };
    float entry = reach(528);
    float middle = reach(558);
    assert(b.dirt > .15f && b.drops > .15f);
    assert(replay.bed == run.ruts.bed && *std::max_element(replay.bed.begin(), replay.bed.end()) >= 16);
    assert(b.frontMud > .5f && b.rearMud > .5f && b.spatter > .4f);
    for (bool rear : {false, true}) {
        Mesh clods, water, again, drops;
        splash(clods, water, b, .08f, rear, right(b.yaw), up);
        splash(again, drops, b, .08f, rear, right(b.yaw), up);
        assert(!clods.vertices.empty() && !water.vertices.empty());
        assert(again.indices == clods.indices && drops.indices == water.indices);
        for (size_t i = 0; i < clods.vertices.size(); i++)
            assert(length(again.vertices[i].p - clods.vertices[i].p) == 0);
        Bike flying = b;
        flying.contacts = 0;
        Mesh empty;
        splash(empty, empty, flying, .08f, rear, right(b.yaw), up);
        assert(empty.vertices.empty());
    }
    float exit = reach(588);
    assert(!b.frontMud && !b.rearMud && b.spatter > 0);
    assert(entry > middle + 5 && exit > middle + 10);
    printf("%s first wash %.1f -> %.1f -> %.1f km/h\n", rain ? "Rain" : "Clear", entry, middle, exit);
    reach(920);
    assert(b.dirt == 0 && (rain ? b.drops > .1f : b.drops == 0));
    entry = reach(1842);
    middle = reach(1865);
    exit = reach(1915);
    assert(entry > middle + 5 && exit > middle + 10);
    assert(replay.bed == run.ruts.bed);
    reach(finish);
    assert(b.done && run.checkpoint == 9 && !run.crashes);
    printf("%s full course %.2f s\n", rain ? "Rain" : "Clear", b.time);
}
static void tireEffects() {
    // Exercise real steering both ways and verify the resulting lateral bias.
    for (float turn : {-1.f, 1.f}) {
        Sim run;
        run.place(760);
        auto& b = run.b;
        b.v = forward(b.yaw) * 16;
        run.spin[0] = run.spin[1] = 16 / bike::radius;
        for (int i = 0; i < 37; i++)
            run.step({.3f, 0, turn});
        assert(!b.crashed && b.contacts == 3);
        assert(turn * b.frontThrow < -.1f && turn * b.rearThrow < -.1f);
        for (bool rear : {false, true}) {
            Mesh solids, mist;
            auto mean = [&]() {
                float side = 0;
                assert(!solids.vertices.empty());
                V patch = rear ? b.rearPatch : b.frontPatch;
                for (auto& v : solids.vertices)
                    side += dot(v.p - patch, right(b.yaw));
                return side / solids.vertices.size();
            };
            gravelSpray(solids, b, .1f, rear);
            assert(mean() * turn < 0);
            solids = {};
            b.rearMud = b.frontMud = .8f;
            splash(solids, mist, b, .1f, rear, right(b.yaw), up);
            assert(mean() * turn < 0);
        }
    }
    Bike b;
    b.contacts = 2;
    b.rearPatch = flora::ground(center(760), 760);
    b.v = forward(0) * 15;
    Mesh coast, spin, brake, air;
    gravelSpray(coast, b, .02f, true);
    b.brake = 1;
    gravelSpray(brake, b, .02f, true);
    b.brake = 0;
    b.driveSlip = 1;
    gravelSpray(spin, b, .02f, true);
    b.contacts = 0;
    gravelSpray(air, b, .02f, true);
    assert(spin.indices.size() > brake.indices.size() && brake.indices.size() > coast.indices.size() &&
           air.indices.empty());
    printf("Directional wet and dry spray, coasting, brake, drive slip and liftoff passed.\n");
}

int main(int argc, char** argv) {
    Trace trace(argc == 2 && !strcmp(argv[1], "--trace"));
    auto verifyMesh = [](const Mesh& mesh) {
        for (auto& v : mesh.vertices)
            assert(std::isfinite(dot(v.p, v.n) + length(v.color)));
        for (auto i : mesh.indices)
            assert(i < mesh.vertices.size());
    };
    std::vector<Obstacle> objects;
    std::vector<trail::Fan> fans;
    for (int z = -40; z < 2400; z += 40) {
        Mesh m;
        scenery(m, objects, z, z + 40, &fans);
        verifyMesh(m);
        verifyMesh(understory(z));
    }
    assert(fans.size() > 20);
    for (const auto& fan : fans) {
        Bike pose;
        pose.p = fan.p + fan.forward * 5;
        Mesh atGate, replay, later, distant;
        trail::spectator(atGate, fan, pose);
        trail::spectator(replay, fan, pose);
        pose.time = .216f;
        trail::spectator(later, fan, pose);
        pose.p = fan.p + fan.forward * 60;
        trail::spectator(distant, fan, pose);
        verifyMesh(distant);
        assert(distant.vertices.size() < atGate.vertices.size());
        verifyMesh(atGate);
        verifyMesh(later);
        assert(atGate.vertices.size() == later.vertices.size() && atGate.indices == replay.indices);
        float travel = 0;
        for (size_t i = 0; i < atGate.vertices.size(); ++i) {
            assert(length(atGate.vertices[i].p - replay.vertices[i].p) == 0);
            travel = std::max(travel, length(atGate.vertices[i].p - later.vertices[i].p));
        }
        assert(travel > .001f && length(atGate.vertices.front().p - later.vertices.front().p) == 0);
    }
    for (float side : {-1.f, 1.f}) {
        Bike b;
        Mesh rest, drive, brake;
        auto draw = [&](Mesh& m) {
            moto::glove(m, b, moto::mounted(b), V{}, normalize(V{.5f, -.28f, 1.f}), side);
            verifyMesh(m);
        };
        draw(rest);
        b.throttle = 1;
        draw(drive);
        b.throttle = 0;
        b.brake = 1;
        draw(brake);
        auto moves = [&](const Mesh& m) {
            assert(m.vertices.size() == rest.vertices.size());
            float reach = 0;
            for (size_t i = 0; i < m.vertices.size(); i++)
                reach = std::max(reach, length(m.vertices[i].p - rest.vertices[i].p));
            return reach > .01f;
        };
        assert(moves(drive) == (side > 0) && moves(brake) == (side > 0));
    }
    {
        // Each draw range must point at vertices from the expected arc.
        Mesh mountains = peaks();
        verifyMesh(mountains);
        assert(mountains.indices.size() % (3 * sectors) == 0);
        size_t count = mountains.indices.size() / sectors;
        for (int i = 0; i < sectors; i++) {
            V center = right(-(i + .5f) * 2 * pi / sectors);
            for (size_t j = i * count; j < (i + 1) * count; j++) {
                V p = mountains.vertices[mountains.indices[j]].p;
                p.y = 0;
                assert(dot(normalize(p), center) >= cosf(pi / sectors) - 1e-5f);
            }
        }
    }
    for (bool rain : {false, true}) {
        Sim launch(&objects, rain);
        for (int i = 0; i < 360; ++i)
            launch.gate({1});
        while (!launch.b.crashed && !launch.b.done && launch.b.time < 160)
            launch.step(pilot(launch.b));
        assert(launch.b.done && !launch.crashes);
        printf("%s revved start to finish in %.2f seconds.\n", rain ? "Rain" : "Dry", launch.b.time);
    }
    for (int weather = 0; weather < 3; ++weather) {
        Sim run(&objects, weather == 1, weather == 2);
        while (!run.b.crashed && run.b.p.z < 1205 && run.b.time < 90)
            run.step(pilot(run.b));
        assert(run.checkpoint == 4 && !run.b.crashed);
        bool recovered = false;
        float error = 0, air = 0;
        while (!run.b.crashed && run.b.p.z < 1418 && run.b.time < 95) {
            run.step(shelfPilot(run.b));
            if (run.b.p.z >= 1250)
                assert(run.checkpoint == 5);
            if (!recovered && run.b.p.z >= 1296) {
                auto retry = run;
                retry.recover();
                assert(retry.lastOnShelf && retry.b.p.z == 1266);
                while (!retry.b.crashed && retry.b.p.z < 1418 && retry.b.time < 110)
                    retry.step(shelfPilot(retry.b));
                assert(!retry.b.crashed && retry.b.p.z >= 1418);
                recovered = true;
            }
            const auto& b = run.b;
            error = std::max(error, fabsf(b.p.x - center(b.p.z) - highLine(b.p.z)));
            air = std::max(air, b.air);
        }
        assert(recovered && !run.b.crashed && run.b.p.z >= 1418 && error < 2.85f && air > .45f);
        // Check the decay on a continuous ride, including the fully wet
        // weather where new rain replaces beads that have run off.
        float wet = 0, water = 0, mud = 0;
        while (!run.b.done && !run.b.crashed && run.b.time < 160) {
            run.step(pilot(run.b));
            const auto& b = run.b;
            if (b.p.z < 1838)
                continue;
            if (b.frontMud > .01f || b.rearMud > .01f)
                wet = b.time;
            if (wet && !b.drops && !water)
                water = b.time - wet;
            if (wet && !b.dirt && !mud)
                mud = b.time - wet;
        }
        assert(run.b.done && run.checkpoint == 9 && !run.crashes && wet > 0);
        if (weather == 1)
            assert(!water && run.b.drops > .1f && mud > 4 && mud < 9);
        else
            assert(water > 2 && water < 5 && mud > 10 && mud < 17);
        printf("Shelf %d peak offset %.2fm flight %.2fs\n", weather, error, air);
    }
    tireEffects();
    weather(objects, false);
    weather(objects, true);
    Sim s(&objects);
    auto& b = s.b;
    float off = 0, air = 0, travel = 0;
    std::vector<Input> tape;
    std::vector<Bike> path;
    while (!b.done && !b.crashed && b.time < 160) {
        tape.push_back(pilot(b));
        s.step(tape.back());
        trace.write(s, 0);
        path.push_back(b);
        off = std::max(off, fabsf(b.p.x - center(b.p.z)));
        air = std::max(air, b.air);
        for (auto& w : s.wheels) {
            travel = std::max(travel, w.peakTravel);
            assert(!w.bottomed);
        }
        assert(std::isfinite(dot(b.p, b.v)));
        if (s.ticks % 60 == 0) {
            Mesh m;
            drawBike(m, b);
            for (auto& v : m.vertices)
                assert(std::isfinite(dot(v.p, v.n)));
        }
    }
    printf("Course: %.2f s, %zu colliders, %d checkpoints, max offset %.2fm, longest air %.2fs, max "
           "compression %.3fm\n",
           b.time, objects.size(), s.checkpoint, off, air, travel);
    assert(b.done && s.checkpoint == 9 && s.crashes == 0 && b.time >= 90 && b.time < 150 && air > 1.2f &&
           travel > .04f);
    Sim replay(&objects);
    for (unsigned i = 0; i < tape.size(); i++) {
        replay.step(tape[i]);
        auto& r = replay.b;
        auto& a = path[i];
        assert(length(a.p - r.p) == 0 && length(a.v - r.v) == 0 && a.yaw == r.yaw && a.pitch == r.pitch &&
               a.roll == r.roll && a.front == r.front && a.rear == r.rear && a.frontAngle == r.frontAngle &&
               a.rearAngle == r.rearAngle && a.contacts == r.contacts && a.gear == r.gear);
    }
    for (int t = 1; t <= 5; t++) {
        Sim test(&objects);
        auto& rider = test.b;
        while (!rider.done && !rider.crashed && rider.time < 150) {
            auto u = pilot(rider);
            if (t == 5 && rider.p.z > 375)
                u.trick = 1;
            if (t != 5 && rider.p.z > 1624 && rider.p.z < 1650)
                u.trick = t;
            test.step(u);
        }
        printf("Trick %d: %d points, fall %d\n", t, test.score, int(test.failure));
        if (t != 5)
            assert(rider.done && test.score > 0);
        else {
            assert(rider.crashed && test.score == 0);
            float time = rider.time;
            test.recover();
            assert(!rider.crashed && fabsf(rider.time - time - 3) < .001);
            for (int i = 0; i < 360; i++)
                test.step(pilot(rider));
            assert(!rider.crashed);
        }
    }
    Sim braking;
    for (int i = 0; i < 360; i++)
        braking.step({1});
    assert(length(braking.b.v) > 13);
    for (int i = 0; i < 420; i++)
        braking.step({0, 1});
    assert(length(braking.b.v) < .3f);
    Sim ballistic;
    ballistic.b.p.y += 7;
    ballistic.b.v = {0, 0, 12};
    for (int i = 0; i < 60; i++)
        ballistic.step({});
    assert(fabsf(ballistic.b.v.y + 4.905f) < .09 && ballistic.b.v.z > 11.7f);
    assert(soil(Mud).grip < soil(Packed).grip && soil(Grass).drag > soil(Packed).drag);
    std::vector<Obstacle> tree{{{center(10), height(center(10), 10), 10}, .3f, 12, true}};
    Sim impact(&tree);
    for (int i = 0; i < 360; i++)
        impact.step({1});
    assert(impact.b.crashed);
    RNG rng{27};
    int falls = 0;
    for (int j = 0; j < 400; j++) {
        Sim stress(&objects);
        stress.place(rng.range(0, 2250));
        float speed = rng.range(0, 34);
        stress.b.v = forward(stress.b.yaw) * speed;
        stress.spin[0] = stress.spin[1] = speed / .34f;
        Input u;
        for (int i = 0; i < 480; i++) {
            if (i % 45 == 0)
                u = {rng.unit(),       rng.unit() * .48f,   rng.range(-1, 1), rng.unit() < .4f,
                     rng.range(-1, 1), int(rng.unit() * 5), j % 2 ? 1 : -1};
            stress.step(u);
            auto& a = stress.b;
            assert(std::isfinite(length(a.p) + length(a.v) + a.pitch + a.roll + a.yaw + a.rpm));
            assert(a.front >= -.085f && a.front <= .21f && a.rear >= -.085f && a.rear <= .21f);
            if (a.crashed) {
                falls++;
                break;
            }
        }
    }
    printf("Replay, braking, flight, impacts, tricks, recovery and 400 seeded stress runs passed (%d falls).\n",
           falls);

    // Pulse-density modulation holds only digital keys for each control interval.
    // This probes input sensitivity, not human reaction or route knowledge.
    bool sweep = argc == 2 && !strcmp(argv[1], "--sweep");
    for (int course = 0; course < courseCount; ++course) {
        setCourse(course);
        puts(inlet        ? "Cedar Inlet"
             : glacier    ? "Glacier Pass"
             : blackwater ? "Blackwater Falls"
                          : "Timberline Ridge");
        if (course) {
            objects.clear();
            for (int z = -40; z < 2400; z += 40) {
                Mesh mesh;
                scenery(mesh, objects, z, z + 40);
                verifyMesh(mesh);
                if (glacier)
                    verifyMesh(understory(z));
            }
        }
        if (inlet) {
            assert(elevation(0) - elevation(finish) > 300);
            assert(height(center(2050) + 60, 2050) < coast::sea);
            for (auto root : coast::roots) {
                float d = 2 * root.side, z = coast::rootZ(root, d);
                assert(surface(center(z) + d, z) == Root && coast::rootHeight(d, z) > .05f);
            }
        }
        if (glacier) {
            assert(surface(center(168), 168) == Snow);
            assert(soil(Snow).grip < soil(Packed).grip);
            Bike spinning;
            spinning.contacts = 2;
            spinning.driveSlip = 1;
            spinning.v = forward(0) * 18;
            spinning.rearPatch = flora::ground(center(168), 168);
            Mesh snow;
            gravelSpray(snow, spinning, .02f, true);
            assert(!snow.indices.empty() && snow.vertices.front().color.z > snow.vertices.front().color.x);
            for (const auto& span : ice::spans) {
                float z = (span.start + span.end) * .5f, x = center(z);
                assert(surface(x, z) == Timber);
                assert(height(x, z) - alpineHeight(x, z, false) > 20);
                spinning.rearPatch = flora::ground(x, z);
                Mesh wood;
                gravelSpray(wood, spinning, .02f, true);
                assert(wood.indices.empty());
            }
            for (const auto& lake : ice::tarns) {
                assert(height(center(lake.z) + 40, lake.z) < lake.level);
                for (float z = lake.z - lake.length; z <= lake.z + lake.length; ++z) {
                    assert(height(center(z) + width(z), z) > lake.level);
                    assert(height(center(z) + 112, z) > lake.level);
                }
            }
            // Exercise all three upper routes in a single continuous ride.
            for (int weather = 0; weather < 3; ++weather) {
                Sim upper(&objects, weather == 1, weather == 2);
                int forks = 0;
                while (!upper.b.done && !upper.b.crashed && upper.b.time < 170) {
                    float z = upper.b.p.z;
                    bool elevated = false;
                    for (auto fork : ice::forks)
                        elevated |= z > fork.start - 13 && z < fork.end + 4;
                    if (forks < int(std::size(ice::forks))) {
                        auto fork = ice::forks[forks];
                        if (z >= .5f * (fork.start + fork.end)) {
                            assert(fabsf(upper.b.p.x - center(z) - highLine(z)) < 2.85f);
                            ++forks;
                        }
                    }
                    upper.step(elevated ? shelfPilot(upper.b, 15) : pilot(upper.b));
                }
                assert(upper.b.done && upper.b.pass == 1 && forks == std::size(ice::forks));
                printf("All three Glacier Pass high lines, weather %d: %.2f s\n", weather, upper.b.time);
            }
        }
        for (int weather = 0; weather < 3; ++weather) {
            bool rain = weather == 1, changing = weather == 2;
            int digitalFinishes = 0;
            for (bool digital : {true, false}) {
                if (!digital && !sweep)
                    break;
                int successes = 0;
                for (int period = sweep ? 1 : 2; period <= (sweep ? 24 : 16); period += sweep ? 1 : 2) {
                    Sim s(&objects, rain, changing);
                    Input u;
                    float accum[3] = {};
                    auto discrete = [](float& a, float v) {
                        a += v;
                        float out = roundf(a);
                        a -= out;
                        return out;
                    };
                    float off = 0;
                    while (!s.b.done && !s.b.crashed && s.b.time < (course ? 170 : 150)) {
                        if (s.ticks % period == 0) {
                            u = pilot(s.b);
                            if (digital) {
                                u.steer = discrete(accum[0], u.steer);
                                u.throttle = discrete(accum[1], u.throttle);
                                u.brake = discrete(accum[2], u.brake);
                            }
                        }
                        s.step(u);
                        if (!course && !rain && !changing)
                            trace.write(s, period);
                        off = std::max(off, fabsf(s.b.p.x - center(s.b.p.z)));
                    }
                    bool completed = s.b.done && s.b.pass == 1;
                    if (completed) {
                        successes++;
                        if (digital && period <= 16 && period % 2 == 0)
                            digitalFinishes++;
                    }
                    printf("%s %d ticks: t%.2f z%.2f off%.2f %s (fall %d)\n", digital ? "digital" : "analog",
                           period, s.b.time, s.b.p.z, off, completed ? "finish" : "failed", int(s.failure));
                }
                printf("%s %s: %d of %d completed\n",
                       changing ? "Dynamic"
                       : rain   ? "Rain"
                                : "Clear",
                       digital ? "digital" : "analog", successes, sweep ? 24 : 8);
            }
            assert(digitalFinishes == 8);
        }
    }
}
