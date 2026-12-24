#pragma once
#include "Sim.h"
#include <deque>
namespace red {
constexpr int rivalCount = 4;
inline const char* rivalName(int i) {
    constexpr const char* names[] = {"N. CHEN", "S. DUVAL", "J. REYES", "A. KIM"};
    return names[i];
}
inline const char* rivalStyle(int i) {
    constexpr const char* styles[] = {"LATE BRAKER", "LINE GUARD", "TRAIL HUNTER", "FREESTYLER"};
    return styles[i];
}
// The gate is perpendicular to the starting straight, so an outside
// rider on the same row must not gain places just from a larger world Z.
inline float raceStation(const Bike& b) {
    float z = b.p.z;
    if (z >= 50)
        return z;
    float a = heading(0);
    return z + (b.p.x - center(z)) * sinf(a) * cosf(a) * smooth(50, 18, z);
}
using RaceTape = std::array<std::deque<Bike>, rivalCount>;

// Riders share one track and one clock. Their controls pass through the
// same throttle, brake, tire, suspension and crash solvers as the player.
struct Field {
    std::vector<Sim> riders;
    std::array<float, rivalCount> line{};
    int position = 1;
    // A decision lasts longer than a steering correction. Hold the chosen
    // side until clear instead of darting across the other bike's front tire.
    struct Tactics {
        float phase = 0, launch = 0, reaction = 0, errorAt = 0, errorSize = 0;
        int target = -1;
        float passSide = 0, hold = 0, cooldown = 0, defense = 0;
        float launchError = 0, lastAttempt = -100, missedLine = 0, cautiousUntil = 0;
        int attacks = 0, defenses = 0, passes = 0;
        void clear() {
            target = -1;
            hold = defense = 0;
            cooldown = .78f;
        }
    };
    std::array<Tactics, rivalCount> plan{};
    int skillLevel = 1;
    void start(const Sim& player, int difficulty = 1, int round = 0) {
        skillLevel = std::clamp(difficulty, 0, 2);
        riders.clear();
        riders.reserve(rivalCount);
        position = 1;
        for (int i = 0; i < rivalCount; i++) {
            auto& ai = riders.emplace_back(player.objects, player.b.rain, player.b.changing);
            line[i] = (i & 1 ? 1.f : -1.f) * (i < 2 ? 1.82f : 3.64f);
            float z = -.36f - line[i] * sinf(heading(0)) * cosf(heading(0));
            ai.place(z, false, line[i]);
            ai.b.pass = 2 + i;
            // Generate a fixed set of rider decisions before the start.
            // No frame-rate-dependent randomness or player time scaling.
            auto& p = plan[i];
            p = {};
            RNG rng{0x5b1abed5u + unsigned(round) * 0x83a2de1bu + unsigned(i) * 0x79c39e7bu};
            p.phase = 2 * pi * rng.unit();
            p.launch = rng.range(.56f, .83f) + .06f * (skillLevel - 1);
            p.reaction = std::max(0.f, rng.range(-.1f, .17f) + .025f * i - .065f * (skillLevel - 1));
            if (skillLevel == 2) {
                p.reaction *= .6f;
                p.launch += .045f;
            }
            p.errorAt = rng.range(711, 788);
            p.errorSize = rng.range(.15f, .52f) * (rng.unit() > .5f ? 1 : -1);
            p.launchError = rng.range(-.18f, .65f) - .11f * skillLevel;
            if (rng.unit() < .42f - .10f * skillLevel)
                p.missedLine = .48f;
        }
    }
    void gate(float time) {
        int i = 0;
        for (auto& ai : riders) {
            auto& p = plan[i++];
            ai.gate({p.launch + .15f * sinf(8 * time + p.phase)});
        }
    }
    static void record(RaceTape& tape, const std::vector<Sim>& riders, size_t limit, float gateTime = 0) {
        for (size_t i = 0; i < riders.size(); ++i) {
            auto& history = tape[i];
            history.push_back(riders[i].b);
            if (gateTime < 0)
                history.back().time = gateTime;
            if (history.size() > limit)
                history.pop_front();
        }
    }
    // Contact between two upright bikes is a pair of rounded segments on
    // the trail plane. Separate axles end-on, bars side-to-side. Damp only
    // closing speed, preserving the tangential velocity of both riders.
    static void contact(Bike& a, Bike& b) {
        if (a.done || b.done || a.crashed || b.crashed || fabsf(a.p.z - b.p.z) > 2.45f ||
            fabsf(a.p.y - b.p.y) > .95f)
            return;
        V axis = forward(.5f * (a.yaw + b.yaw));
        V d = a.p - b.p;
        d.y = 0;
        d -= axis * std::clamp(dot(d, axis), -1.36f, 1.36f);
        float len = length(d);
        if (len >= .89f)
            return;
        V n = len > .0001f ? d / len : right(a.yaw);
        V impulse = n * std::min(4.f, .53f * std::max(0.f, dot(b.v - a.v, n)));
        a.v += impulse;
        b.v -= impulse;
        V correct = n * std::min(.048f, .5f * (.89f - len));
        a.p += correct;
        b.p -= correct;
    }
    // The rider estimates clearance from the velocity at takeoff. A
    // conservative rider leaves time for both ends to settle. Kim sometimes
    // overestimates lift on shorter ramps. Never retry the same failed trick.
    static bool room(const Bike& b, float duration, float optimism) {
        for (int j = 1; j <= 10; j++) {
            float t = duration * j / 10;
            V p = b.p + b.v * t - up * (.5f * bike::gravity * t * t);
            if (p.y + optimism * t < height(p.x, p.z) + bike::radius + .055f)
                return false;
        }
        return true;
    }
    struct Nearby {
        float gap = 100, offset = 0, gain = 0;
    };
    struct Traffic {
        std::array<Nearby, rivalCount + 1> group{};
        int ahead = -1;
        bool guard = false;
        float separation = 0, braking = 0, left = -10, right = 10;

        // Prefer an open side of the slower rider. Penalize extreme cuts,
        // the trail boundary, and occupied lanes up to four metres beyond.
        float passCost(float side, float lane, float desired, float limit) const {
            auto& rival = group[ahead];
            float track = std::clamp(rival.offset + side * 1.78f, -limit, limit);
            float score = fabsf(track - lane) + .52f * fabsf(track - desired);
            score += 6 * sat(1.32f - side * (track - rival.offset));
            for (int j = 0; j <= rivalCount; j++)
                if (j != ahead && group[j].gap > -4 && group[j].gap < rival.gap + 4)
                    score += 3 * sat(1.55f - fabsf(group[j].offset - track));
            return score;
        }
    };
    // Use road coordinates, so two bikes following the same rut on a
    // sweeping corner remain in one another's path. Ignore remote riders.
    Traffic observe(int i, const Bike& player, bool away, float lane) const {
        Traffic t;
        const auto& b = riders[i].b;
        for (int j = 0; j <= rivalCount; ++j) {
            if (j == i || (away && j == rivalCount))
                continue;
            const Bike& o = j == rivalCount ? player : riders[j].b;
            if (o.done || o.crashed || fabsf(o.p.z - b.p.z) > 24)
                continue;
            float offset = o.p.x - center(o.p.z), across = offset - lane;
            if (fabsf(across) > 3.8f)
                continue;
            float gap = raceStation(o) - raceStation(b), gain = length(b.v) - length(o.v);
            t.group[j] = {gap, offset, gain};
            if (gap > 1 && gap < (gain > 5 ? 20 : 15) && (t.ahead < 0 || gap < t.group[t.ahead].gap))
                t.ahead = j;
            if (gap < -3.4f && gap > -11 && gain < gap * .16f)
                t.guard = true;
            if (gap <= -2.8f || gap >= 6.5f)
                continue;
            float side = fabsf(across) > .04f ? (across > 0 ? -1 : 1) : (i & 1 ? 1 : -1);
            t.separation += side * 1.35f * smooth(6.5f, 2, fabsf(gap)) * smooth(1.82f, .63f, fabsf(across));
            if (gap > .5f && fabsf(across) < 1.04f) {
                float distance = 3.45f + std::clamp(gain * .52f, 0.f, 3.f);
                t.braking = std::max(t.braking, smooth(distance, 2.15f, gap));
            }
            // Leave room on the occupied side when already alongside.
            if (gap < 3 && fabsf(across) > .32f) {
                if (across < 0)
                    t.left = std::max(t.left, offset + 1.45f);
                else
                    t.right = std::min(t.right, offset - 1.45f);
            }
        }
        return t;
    }
    static void maneuver(Tactics& intent, const Traffic& traffic, int i, float bend, float lane, float desired,
                         float limit, bool open, bool abandon) {
        intent.cooldown = std::max(0.f, intent.cooldown - dt);
        if (intent.hold > 0) {
            intent.hold -= dt;
            if (intent.target >= 0) {
                float gap = traffic.group[intent.target].gap;
                if (gap < -2.75f)
                    ++intent.passes;
                if (gap < -2.75f || gap > 22)
                    intent.clear();
            }
            if (intent.hold <= 0 || abandon)
                intent.clear();
        }
        if (!open || intent.cooldown || intent.hold)
            return;
        int ahead = traffic.ahead;
        if (ahead >= 0 && traffic.group[ahead].gain > std::max(.45f, traffic.group[ahead].gap * .19f)) {
            float left = traffic.passCost(-1, lane, desired, limit),
                  right = traffic.passCost(1, lane, desired, limit);
            if (std::min(left, right) < 4.1f) {
                intent.target = ahead;
                intent.hold = 5.f;
                intent.passSide = left < right ? -1 : 1;
                ++intent.attacks;
            }
        } else if (traffic.guard && fabsf(bend) > (i == 1 ? .24f : .65f)) {
            // Cover the inside when another rider closes from behind.
            intent.defense = copysignf(i == 1 ? 1.28f : .85f, bend);
            intent.hold = 1.28f;
            ++intent.defenses;
        }
    }
    static void stunt(int i, const Sim& ai, Tactics& intent, Input& u, float lane) {
        const Bike& b = ai.b;
        float z = b.p.z;
        u.trickSide = lane < 0 ? 1 : -1;
        // Kim sometimes links a whip and tabletop on the long flight.
        if (i == 3 && b.trick == 3 && b.progress == 1 && b.chain == 1 && z > 1630 && z < 1660 &&
            room(b, .81f, 0)) {
            u.trick = 4;
            return;
        }
        if (b.air <= .067f || b.air >= .095f || b.trick || ai.landing.trick || z < intent.lastAttempt + 21)
            return;
        if (z > 1628 && z < 1636 && i != 0) {
            int trick = i == 2 ? 3 : 4;
            if (i == 3)
                trick = intent.phase > pi ? 1 : intent.phase > 1.5f ? 2 : 3;
            if (room(b, trick <= 2 ? 1.32f : .81f, 0))
                u.trick = trick;
        } else if (i == 3 && ((z > 391 && z < 401) || (z > 1002 && z < 1012) || (z > 2048 && z < 2057))) {
            if (room(b, .79f, intent.launchError))
                u.trick = z < 600 ? 3 : 4;
        }
        if (u.trick)
            intent.lastAttempt = z;
    }
    Input controls(int i, const Bike& player, bool away = false) {
        auto& ai = riders[i];
        const Bike& b = ai.b;
        if (b.done || b.crashed)
            return {};
        auto& intent = plan[i];
        float z = b.p.z, lane = b.p.x - center(z);
        float tendency = i & 1 ? 1.f : -1.f;
        float bend = std::clamp(3.5f * (heading(z + 24) - heading(z + 7)), -1.f, 1.f);
        float wave = sinf(.018f * z + intent.phase);
        // Different racing lines, even with nobody nearby. Chen straightens
        // exits. Duval clips apexes. Reyes hunts firmer shoulders. Kim sets
        // up near the middle of the track before takeoff.
        float desired = 0;
        float pace = skillLevel == 0 ? .835f : skillLevel == 1 ? .998f : 1.055f;
        pace += .042f * wave + .025f * sinf(.041f * z + 1.4f * i);
        switch (i) {
        case 0:
            desired = -.52f - .53f * bend;
            pace += .023f - .013f * fabsf(bend);
            break;
        case 1:
            desired = .43f + .57f * bend;
            pace += .018f * fabsf(bend);
            break;
        case 2:
            desired = -1.12f + .32f * wave;
            pace += z > 680 && z < 950 ? .034f : .005f;
            break;
        case 3:
            desired = .84f + .46f * wave;
            pace += z > 960 && z < 1220 ? .03f : -.025f;
            break;
        }
        float gate = smooth(42, 0, z);
        desired += gate * (tendency * (i < 2 ? 1.82f : 3.64f) - desired);
        bool approach = z > 1560 && z < 1680;
        bool narrow = glacier && ((z > 400 && z < 490) || (z > 1718 && z < 1814) || (z > 1070 && z < 1200) ||
                                  (z > 1930 && z < 2070));
        float limit = std::min(2.05f, (width(z + 13) - 1.4f) * .76f) + 2.5f * gate;
        if (z > 1370 && z < 1550)
            limit *= .73f;
        if (narrow)
            limit = 1.46f;
        if (glacier)
            limit = std::min(limit, 1.5f + 2.8f * gate);
        limit *= 1 - .72f * smooth(2240, 2280, z);
        bool shelf =
            i == 2 && (glacier ? ((z > 113 && z < 339) || (z > 837 && z < 1063) || (z > 1202 && z < 1417))
                               : z > 1206 && z < 1406);
        bool caution = z < intent.cautiousUntil;
        bool open = z > 43 && z < 2240 && !approach && !narrow && !shelf && !ai.recovery && !ai.remount &&
                    !b.air && !caution;
        auto traffic = observe(i, player, away, lane);
        maneuver(intent, traffic, i, bend, lane, desired, limit, open, narrow || shelf);
        if (intent.target >= 0)
            desired = traffic.group[intent.target].offset + intent.passSide * 1.82f;
        else if (intent.defense)
            desired = intent.defense;
        if (approach)
            desired = line[i];
        else {
            desired += traffic.separation;
            if (traffic.left < traffic.right)
                desired = std::clamp(desired, traffic.left, traffic.right);
        }
        if (skillLevel == 2) {
            // Accelerate out of the opening bends and ease off ahead of the
            // roller table, the late water crossing and the final jump.
            bool technical = !glacier && ((z > 915 && z < 1005) || (z > 1780 && z < 2110));
            if (technical)
                pace = std::min(pace, 1.035f);
            else {
                float openLine = smooth(310, 375, z) * smooth(2210, 2170, z);
                pace = std::min(1.18f, pace + openLine * (.10f - .025f * wave));
            }
        }
        if (caution)
            pace = std::min(pace, .84f);
        line[i] += dt * 3.15f * (std::clamp(desired, -limit, limit) - line[i]);
        if (blackwater && z > 465 && z < 565)
            pace *= .89f;
        if (narrow)
            pace = std::min(1.f, pace);
        Input u = shelf ? shelfPilot(b, glacier ? 15.f : 13.4f) : pilot(b, line[i], pace);
        if (!b.air) {
            // Late braker trades some exit grip for an extra few metres on
            // the approach. Brake normally when there is traffic to clear.
            if (i == 0 && !narrow && !shelf && !traffic.braking && !b.rearMud && !caution)
                u.brake *= .76f;
            if (!approach && traffic.braking) {
                u.throttle *= 1 - traffic.braking;
                u.brake = std::max(u.brake, .58f * traffic.braking);
            }
            if (b.time < intent.reaction)
                u.throttle = 0;
            if (i == 0 && z > 1621 && z < 1631)
                u.scrub = true;
            if (ai.recovery) {
                u.throttle = std::min(u.throttle, .45f);
                u.steer *= .52f;
            }
            // Missed turn-in on the marbles. Some riders lift and tap
            // the brake. The ordinary steering and tire model must save it.
            if (z > intent.errorAt && z < intent.errorAt + 8 && !narrow && !ai.crashes) {
                float drift = sinf(pi * (z - intent.errorAt) / 8);
                u.steer = std::clamp(u.steer + intent.errorSize * drift, -1.f, 1.f);
                if (intent.missedLine > 0) {
                    u.throttle *= 1 - drift;
                    u.brake = std::max(u.brake, intent.missedLine * drift);
                }
            }
        } else if (!caution)
            stunt(i, ai, intent, u, lane);
        return u;
    }
    void step(Sim& player, bool away = false) {
        std::array<Input, rivalCount> u;
        for (int i = 0; i < rivalCount; i++)
            u[i] = controls(i, player.b, away);
        for (int i = 0; i < rivalCount; i++) {
            auto& ai = riders[i];
            const auto& b = ai.b;
            if (!b.done) {
                if (b.crashed && b.crashTime > 1.8f) {
                    plan[i].clear();
                    plan[i].cautiousUntil = ai.lastZ + 32;
                    line[i] = 0;
                    ai.recover(false); // Real time lost while down and remounting.
                }
                ai.step(u[i], &player.ruts);
            }
            if (!away)
                contact(player.b, ai.b);
            for (int j = 0; j < i; j++)
                contact(riders[j].b, ai.b);
        }
        // Evaluate the whole grid after contact resolution. A late pair
        // can nudge a rider that was near the front of the update order.
        position = 1;
        for (const auto& rider : riders) {
            const auto& b = rider.b;
            if (b.done ? (!player.b.done || b.time < player.b.time)
                       : !player.b.done && raceStation(b) > raceStation(player.b))
                ++position;
        }
    }
};
} // namespace red
