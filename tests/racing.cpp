#include "Race.h"
#include "World.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <thread>
using namespace red;

static void handling() {
    Sim s;
    float peak = 0;
    for (int i = 0; i < 480; ++i) {
        Input u{1};
        u.wheelie = i >= 132 && i < 324;
        s.step(u);
        peak = std::max(peak, s.b.pitch);
    }
    assert(peak > .32f && peak < .6f && s.b.pitch < .13f && !s.b.crashed);
    float air[2] = {};
    for (int low = 0; low <= 1; ++low) {
        Sim run;
        run.place(1570);
        while (run.b.time < 8 && run.b.p.z < 1710 && !run.b.crashed) {
            Input u = pilot(run.b);
            u.scrub = low && run.b.p.z > 1620 && run.b.p.z < 1631;
            run.step(u);
            air[low] = std::max(air[low], run.b.air);
        }
        assert(!run.b.crashed && (run.grade == Perfect || run.grade == Clean));
    }
    assert(air[1] + .1f < air[0]);
    printf("Wheelie %.1f degrees, normal/scrubbed jump %.2f/%.2f seconds.\n", peak * 180 / pi, air[0], air[1]);

    for (int i = 0; i < 2; ++i) {
        Sim s;
        s.b.air = .85f;
        s.b.v = forward(s.b.yaw) * 16;
        s.spin[0] = s.spin[1] = 16 / bike::radius;
        s.b.contacts = 3;
        s.touchdown(.63f, 1.f);
        assert(s.recovery > 0 && s.grade == Sketchy);
        for (int j = 0; j < 72; j++)
            s.step(i ? Input{1, 0, 1} : Input{});
        assert(s.b.crashed == bool(i));
    }
    Ruts cuts;
    V p = {center(550), 0, 550};
    for (int i = 0; i < 8; i++)
        cuts.press(p, 1, 21);
    float depth = cuts.depth(p.x, p.z);
    assert(depth < .022f);
    cuts.press(p, 1, 21, 2);
    assert(cuts.depth(p.x, p.z) > depth);
    Bike a, b;
    a.p.x = .5f;
    b.v.x = 2;
    Field::contact(a, b);
    assert(a.v.x > 0 && b.v.x < 2 && a.p.x - b.p.x > .55f);
}

static void courseEdges(const std::vector<Obstacle>& objects) {
    // Take both shoulders on the same bend, using only steering and the
    // normal tire model. Leave enough room to find the marked line again.
    for (float side : {-1.f, 1.f}) {
        Sim run(&objects);
        run.place(154);
        const auto& b = run.b;
        float widest = 0;
        while (b.p.z < 261 && b.time < 15 && !b.crashed) {
            float z = b.p.z - 154;
            float lane = side * 8 * smooth(3, 31, z) * smooth(82, 50, z);
            run.step(pilot(b, lane, .78f));
            widest = std::max(widest, side * (b.p.x - center(b.p.z)));
        }
        assert(!run.crashes && b.pass == 1 && b.p.z >= 261 && widest > 7.5f);
        assert(fabsf(b.p.x - center(b.p.z)) < 2.5f);
    }
    // Compare rolling resistance at equal speed and load, with the wheel
    // already spinning at road speed.
    auto resistance = [](float d) {
        float z = 195, x = center(z) + d;
        auto n = normal(x, z, .20f);
        auto dir = forward(heading(z));
        auto tangent = normalize(dir - n * dot(dir, n));
        V hub = {x, height(x, z) + .324f, z};
        auto c = bike::tire(hub, 18 * tangent, right(heading(z)), dir, 18 / bike::radius);
        assert(c.load > 0);
        return (c.longitudinal - dot(c.force, tangent)) / c.load;
    };
    assert(resistance(8) > resistance(0) + .45f);

    // A coordinate alone must never eject the rider. With no scenery
    // even the old hard 17 m limit can be crossed safely.
    Sim outside;
    outside.place(124, false, 17.5f);
    outside.step({});
    assert(!outside.b.crashed && !outside.crashes);
    outside.place(128, false, width(128) + 18);
    outside.lastZ = 120;
    for (int i = 0; i < 370 && outside.b.pass == 1; i++) {
        outside.step({0, 1});
        assert(!outside.b.crashed);
    }
    assert(outside.b.pass != 1 && outside.outsideTime == 0 && !outside.crashes);
    assert(fabsf(outside.b.p.z - 116) < 1);
    std::vector<Obstacle> rails;
    Mesh m;
    flora::railFence(m, rails, 40, 80);
    for (auto& rail : rails)
        assert(collision::contact(rail, rail.p + up * (rail.hull ? 0.f : .4f), .1f).depth > 0);
    assert(rails.size() >= 60);

    if (blackwater || inlet)
        for (float station : {551.f, 1864.f})
            for (int channel = -8; channel <= 8; channel++) {
                float last = 1e4f;
                for (int j = 48; j >= -48; --j) {
                    float bank = j * .25f, z = station + channel - .18f * bank;
                    float y = height(center(z) + (station < 1000 ? -bank : bank), z);
                    assert(y < last);
                    last = y;
                }
            }
    printf("%s off-trail return, grass drag, reset, fence and stream profiles passed.\n", inlet ? "Cedar Inlet"
                                                                                          : blackwater
                                                                                              ? "Blackwater"
                                                                                              : "Timberline");
}

// Isolate tactical decisions from course difficulty. A player well outside
// the local traffic envelope cannot make the computer speed up or slow down.
static void tactics() {
    Sim player;
    Field field;
    field.start(player);
    auto& late = field.riders[0];
    late.place(175);
    late.b.v = forward(late.b.yaw) * 19;
    field.line[0] = 0;
    Field remote = field;
    player.place(500);
    auto a = field.controls(0, player.b);
    player.place(0);
    auto b = remote.controls(0, player.b);
    assert(a.throttle == b.throttle && a.brake == b.brake && a.steer == b.steer);
    // Slower rider ahead and the left lane occupied. Commit to the right.
    player.place(183);
    player.b.v = forward(player.b.yaw) * 14;
    field.riders[1].place(175, false, -1.8f);
    field.riders[1].b.v = late.b.v;
    field.controls(0, player.b);
    assert(field.plan[0].target == rivalCount && field.plan[0].passSide > 0 && field.line[0] > 0);
    float old = field.line[0];
    player.place(175, false, -.82f);
    field.controls(0, player.b);
    assert(field.line[0] > old && field.plan[0].passSide > 0);

    field.start(player);
    auto& guard = field.riders[1];
    float turn = 0, at = 95;
    while (at < 220 && fabsf(turn) < .12f) {
        at++;
        turn = heading(at + 24) - heading(at + 7);
    }
    assert(fabsf(turn) > .1f);
    guard.place(at);
    guard.b.v = forward(guard.b.yaw) * 15;
    player.place(at - 6);
    player.b.v = forward(player.b.yaw) * 19;
    field.line[1] = 0;
    field.controls(1, player.b);
    assert(field.plan[1].defenses == 1 && field.line[1] * turn > 0);
}

static void startsAndRecovery() {
    Sim s;
    Field race, copy, other;
    race.start(s, 1, 7);
    copy.start(s, 1, 7);
    other.start(s, 1, 8);
    for (int k = -360; k < 0; k++) {
        race.gate(k * dt);
        copy.gate(k * dt);
        other.gate(k * dt);
    }
    for (int j = 0; j < rivalCount; j++) {
        assert(race.riders[j].b.rpm == copy.riders[j].b.rpm);
        assert(race.riders[j].b.rpm != other.riders[j].b.rpm);
        assert(race.plan[j].phase != other.plan[j].phase);
    }
    Sim second = s;
    for (int k = 0; k < 720; k++) {
        s.step(pilot(s.b));
        second.step(pilot(second.b));
        race.step(s);
        copy.step(second);
        for (int j = 0; j < rivalCount; j++) {
            auto& a = race.riders[j].b;
            auto& b = copy.riders[j].b;
            assert(length(a.p - b.p) == 0 && a.yaw == b.yaw && a.steer == b.steer);
        }
    }
    auto& rider = race.riders[0];
    float z = rider.b.p.z;
    rider.crash(Fall::Slide);
    for (int k = 0; k < 780; k++) {
        s.step(pilot(s.b));
        race.step(s);
        if (k < 210)
            assert(rider.b.crashed);
        assert(rider.ticks == s.ticks);
    }
    assert(rider.crashes == 1 && !rider.b.crashed && !rider.b.mount && rider.b.p.z > z);
}

static void stuntCheck() {
    Sim player;
    Field field;
    field.start(player, 1, 1);
    auto& kim = field.riders[3];
    kim.place(1570);
    field.line[3] = 0;
    assert(!Field::room(kim.b, .77f, 0));
    while (kim.b.p.z < 1702 && kim.b.time < 12 && !kim.b.crashed) {
        auto u = field.controls(3, player.b, true);
        kim.step(u);
    }
    assert(!kim.b.crashed && kim.b.chain == 2 && kim.lastTrick == 4 && kim.score > 0);
}

struct SweepResult {
    int finishes = 0, recoveries = 0, position = 0, changes = 0;
    double leaderTime = 0;
};
static float raceCheck(const std::vector<Obstacle>& objects, int weather, int skill, int variant = -1,
                       SweepResult* totals = nullptr) {
    Sim s(&objects, weather == 1, weather == 2);
    Field field;
    field.start(s, skill, std::max(variant, 0));
    if (variant >= 0)
        for (int i = 0; i < 360; i++) {
            s.gate({.78f});
            field.gate(-3 + i * dt);
        }
    bool shelf = false;
    int exchanges = 0, order[rivalCount][rivalCount + 1] = {};
    for (int k = 0; k < 22800; k++) {
        if (!s.b.done)
            s.step(pilot(s.b));
        assert(!s.b.crashed);
        field.step(s);
        bool all = s.b.done;
        for (int i = 0; i < rivalCount; i++) {
            auto& b = field.riders[i].b;
            assert(std::isfinite(length(b.p)));
            all &= b.done;
            if (b.p.z > 1280 && b.p.z < 1340 && b.p.x - center(b.p.z) < -7)
                shelf = true;
            // Confirm changes in actual running order, allowing a bike
            // length each way and excluding the start, crashes and resets.
            for (int j = i + 1; j <= rivalCount; j++) {
                const Bike& o = j == rivalCount ? s.b : field.riders[j].b;
                auto& last = order[i][j];
                if (b.p.z < 60 || b.crashed || o.crashed || b.mount || o.mount || b.done || o.done) {
                    last = 0;
                    continue;
                }
                float dz = b.p.z - o.p.z;
                if (fabsf(dz) > 2) {
                    int lead = dz > 0 ? 1 : -1;
                    exchanges += last && lead != last;
                    last = lead;
                }
            }
        }
        if (all)
            break;
    }
    assert(s.b.done && shelf);
    int place = 1, trickRiders = 0, attacks = 0, defenses = 0;
    float first = field.riders[0].b.time, last = s.b.time, total = 0;
    for (int i = 0; i < rivalCount; i++) {
        const Sim& ai = field.riders[i];
        assert(ai.b.done && ai.checkpoint == 9);
        place += ai.b.time < s.b.time;
        trickRiders += ai.score > 0;
        attacks += field.plan[i].attacks;
        defenses += field.plan[i].defenses;
        first = std::min(first, ai.b.time);
        last = std::max(last, ai.b.time);
        total += ai.b.time;
        if (totals) {
            assert(ai.b.pass == i + 2 + ai.crashes * 5);
            totals->recoveries += ai.crashes;
        }
    }
    assert(place == field.position && trickRiders >= 2);
    if (totals) {
        assert(s.b.pass == 1);
        totals->finishes += 5;
        totals->position += place;
        totals->changes += exchanges;
        totals->leaderTime += first;
        return total / rivalCount;
    }
    assert(attacks > 0 && defenses > 0 && exchanges > 0);
    printf("%s weather %d skill %d, all five finished, leader %.2fs, last %.2fs, %d exchanges, %d riders "
           "landed tricks.\n",
           inlet        ? "Cedar Inlet"
           : glacier    ? "Glacier"
           : blackwater ? "Blackwater"
                        : "Timberline",
           weather, skill, std::min(s.b.time, first), last, exchanges, trickRiders);
    return total / rivalCount;
}

static void sweep() {
    // Each thread selects its own course sampler and immutable scenery.
    std::array<std::thread, courseCount> workers;
    SweepResult results[courseCount][3]{};
    for (int c = 0; c < courseCount; c++)
        workers[c] = std::thread([&, c] {
            setCourse(c);
            std::vector<Obstacle> objects;
            for (int z = -40; z < 2400; z += 40) {
                Mesh m;
                scenery(m, objects, z, z + 40);
            }
            for (int skill = 0; skill < 3; skill++)
                for (int weather = 0; weather < 3; weather++)
                    for (int variant = 0; variant < 6; variant++)
                        raceCheck(objects, weather, skill, variant, &results[c][skill]);
        });
    for (auto& worker : workers)
        worker.join();
    for (int skill = 0; skill < 3; skill++) {
        SweepResult total;
        for (auto& course : results) {
            auto& run = course[skill];
            if (skill > 0)
                assert(run.leaderTime < course[skill - 1].leaderTime);
            total.finishes += run.finishes;
            total.recoveries += run.recoveries;
            total.position += run.position;
            total.changes += run.changes;
            total.leaderTime += run.leaderTime;
        }
        constexpr int races = courseCount * 3 * 6;
        assert(total.finishes == races * (rivalCount + 1) && total.changes > races);
        printf("Level %d over %d races, %d finishes, %d recoveries, %d exchanges, mean player place %.2f, "
               "mean fastest rival %.2fs.\n",
               skill, races, total.finishes, total.recoveries, total.changes, total.position / float(races),
               total.leaderTime / races);
    }
}
int main(int argc, char** argv) {
    if (argc > 1 && !strcmp(argv[1], "--field-sweep")) {
        sweep();
        return 0;
    }
    handling();
    tactics();
    startsAndRecovery();
    for (int c = 0; c < courseCount; c++) {
        setCourse(c);
        stuntCheck();
        std::vector<Obstacle> objects;
        for (int z = -40; z < 2400; z += 40) {
            Mesh m;
            scenery(m, objects, z, z + 40);
        }
        if (!glacier)
            courseEdges(objects);
        float sport = raceCheck(objects, 0, 1);
        raceCheck(objects, 1, 1);
        raceCheck(objects, 2, 1);
        if (c == 0) {
            float rookie = raceCheck(objects, 0, 0);
            float pro = raceCheck(objects, 0, 2);
            assert(rookie > sport + 5 && pro < sport - 1);
        }
    }
}
