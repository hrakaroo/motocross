#include "Sim.h"
#include "Scenery.h"
#include "Rider.h"
#include <cassert>
#include <cstdio>
using namespace red;

// Aim a free-running bike at the same granite mesh from four lines.
static void impact(float speed, float offset) {
    Sim s;
    s.place(100);
    auto& b = s.b;
    V p = b.p + forward(b.yaw) * 5 + right(b.yaw) * offset;
    p.y = height(p.x, p.z);
    RNG rng{321};
    Mesh m;
    std::vector<Obstacle> objects{flora::boulder(m, rng, p, 1.9f, 3.2f)};
    auto& rock = objects.front();
    for (auto& v : m.vertices)
        assert(collision::contact(rock, v.p, .001f).depth > 0);
    s.objects = &objects;
    b.v = forward(b.yaw) * speed;
    s.spin[0] = s.spin[1] = speed / bike::radius;
    for (int i = 0; i < 620; i++) {
        s.step({1});
        if (!b.crashed)
            continue;
        auto check = [&](V p, float r) {
            assert(std::isfinite(length(p)));
            assert(collision::contact(rock, p, r).depth < .002f);
        };
        collision::rider(b.torso, b, check);
        collision::machine(b, b.chassis, check);
        if (i < 95 || i % 12 == 0) {
            m.vertices.clear();
            m.indices.clear();
            drawBike(m, b);
            for (auto& v : m.vertices) {
                assert(std::isfinite(dot(v.p, v.n)));
                assert(collision::contact(rock, v.p, 0).depth < .005f);
            }
        }
    }
    assert(s.failure == Fall::Obstacle && s.crashes == 1);
    s.recover();
    assert(!b.crashed && b.crashTime == 0);
}
static void slide() {
    Sim s;
    s.place(100);
    s.b.roll = .93f;
    s.b.v = forward(s.b.yaw) * 19;
    s.crash(Fall::Slide);
    assert(s.wreck.rider.velocity.y < 1.f);
    bool scrape = false, asymmetric = false;
    float low = 1, high = -1;
    for (int i = 0; i < 360; i++) {
        s.step({});
        const auto& b = s.b;
        scrape |= b.scrape > 0;
        float reach = dot(b.reach[0], b.torso.y);
        low = std::min(low, reach);
        high = std::max(high, reach);
        asymmetric |= fabsf(reach - dot(b.reach[1], b.torso.y)) > .16f;
        for (float side : {-1.f, 1.f}) {
            auto l = moto::released(b.torso, b, side);
            assert(fabsf(length(l.hand - l.elbow) - .31f) < .001f);
            assert(fabsf(length(l.shoulder - l.elbow) - .302f) < .001f);
            assert(fabsf(length(l.knee - l.foot) - .447f) < .001f);
            assert(fabsf(length(l.knee - l.thigh) - .444f) < .001f);
        }
    }
    assert(high - low > .32f && scrape && asymmetric);
}
int main() {
    slide();
    for (float offset : {0.f, .8f, 1.5f, -1.5f})
        for (float speed : {15.f, 26.f})
            impact(speed, offset);
    Sim s;
    s.place(100);
    s.b.v = forward(s.b.yaw) * 21;
    s.crash(Fall::Obstacle);
    bool inverted = false, tucked = false, detached = false;
    for (int i = 0; i < 720; i++) {
        s.step({});
        inverted |= s.b.chassis.y.y < -.45f;
        tucked |= s.b.torso.y.y < -.45f;
        detached |= length(s.b.chassis.o - s.b.torso.o) > 2;
    }
    assert(inverted && tucked && detached);
    assert(length(s.b.v) < .2f && length(s.wreck.rider.velocity) < .2f);
    printf("Eight granite impacts, mesh clearance, separation, rotation, settling and recovery passed.\n");
}
