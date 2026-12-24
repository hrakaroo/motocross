#pragma once
#include "Rivals.h"

namespace red::ceremony {
using moto::Frame;
using rivals::Team;
struct Suit {
    Mesh shirt, helmet;
    explicit Suit(Team team) {
        rivals::gear(shirt, team, 2);
        rivals::helmet(helmet, team, 2);
    }
};
inline void trophy(Mesh& m, V hand, V x, V z) {
    V c = hand + .135f * up, alloy = {.99, .696, .208};
    auto lathe = [&](float y, float a, float h, float b) {
        m.tube(c + up * y, c + up * h, a, b, alloy, 1, 24);
    };
    lathe(-.205, .057, -.18, .061);
    lathe(-.18, .018, -.035, .017);
    lathe(-.038, .05, 0, .036);
    lathe(0, .036, .044, .081);
    lathe(.044, .081, .143, .10);
    lathe(.143, .108, .158, .108);
    for (float side : {-1.f, 1.f}) {
        V p = c + up * .126f + x * side * .091f;
        for (int i = 1; i <= 9; i++) {
            V q = c + up * (.078f + .048f * cosf(pi * i / 9)) + x * side * (.074f + .078f * sinf(pi * i / 9));
            m.tube(p, q, .008, .008, alloy, 1, 7);
            p = q;
        }
    }
    m.ellipsoid(c + .094f * up + z * .098f, x * .031f, up * .031f, z * .009f, moto::ink, 2);
}
inline void stage(Mesh& m, const Bike& b, const std::array<int, 5>& podium) {
    static const Suit suits[] = {Suit(rivals::teams[0]),
                                 Suit(rivals::teams[1]),
                                 Suit(rivals::teams[2]),
                                 Suit(rivals::teams[3]),
                                 Suit({moto::redPaint, moto::flame, 27}),
                                 Suit({moto::livery(1).paint, moto::ivory, 27}),
                                 Suit({moto::livery(2).paint, moto::livery(2).trim, 27})};
    V x = right(b.yaw), z = forward(b.yaw), base = b.p - up * .22f;
    float t = b.time;
    V dark = {.073, .085, .114}, black = {.045, .054, .061}, white = {.96, .96, .928};
    for (int rank = 0; rank < 3; rank++) {
        int id = podium[rank];
        float lane = rank == 1 ? -1.f : rank == 2 ? 1.f : 0.f;
        auto& kit = moto::livery(b.kit);
        Team team = id ? rivals::teams[id - 1] : Team{kit.paint, kit.trim, 27};
        auto& suit = suits[id ? id - 1 : 4 + b.kit];
        float top = rank == 0 ? .664f : rank == 1 ? .443f : .277f;
        V deck = base + lane * x + up * top;
        V band = rank == 0 ? V{1, .64, .104} : rank == 1 ? V{.712, .783, .874} : V{.864, .412, .202};
        m.box(deck - up * (top * .5f + .13f), x * .495f, up * (top * .5f + .13f), z * .51f, dark, 2);
        m.box(deck - up * .037f, x * .496f, up * .026f, z * .52f, band, 2);
        V face = deck - up * .206f - z * .516f;
        for (float side : {-1.f, 1.f}) {
            m.box(face + x * side * .335f, x * .126f, up * .011f, z * .004f, band, 2);
            for (int j = 0; j < 3; j++)
                m.box(face + x * side * (.212f + .093f * j) - up * .044f, x * .036f, up * .007f, z * .004f,
                      band, 2);
        }
        // Reuse the same numeral cuts as the race plates, centred on the step.
        rivals::number(m, rank + 1, face, x * .121f, up * .094f, white);
        float beat = sinf(t * (2.25f + .42f * rank) + rank * 2.4f);
        Frame torso{deck + up * (.901f + .012f * beat) + x * (.017f * beat), -x, up, -z};
        torso = torso.turn(.19f * lane + .05f * beat).bank(.033f * beat);
        moto::appendPart(m, suit.shirt, torso);
        Frame head = torso.turn(.25f * sinf(t * 1.56f + rank)).lift(.079f * beat);
        head.o = torso.at(0, .643, .035);
        moto::appendPart(m, id ? suit.helmet : moto::helmetMesh(b.kit), head);
        V chest = torso.at(0, .293, .15);
        m.box(chest, .12f * torso.x, .098f * up, .006f * torso.z, dark, 3);
        rivals::number(m, team.number, chest + .008f * torso.z, -.087f * torso.x, .072f * up, white);
        for (float s : {-1.f, 1.f}) {
            V hip = torso.at(.10f * s, -.025, 0);
            V ankle = deck + up * .103f - x * (s * .178f) + z * (.069f * s);
            V knee = (hip + ankle) * .5f - z * (.062f - .023f * beat);
            m.tube(hip, knee, .11, .081, dark, .5, 12);
            m.tube(hip * .78f + knee * .22f, hip * .53f + knee * .47f, .108, .098, team.paint, .25, 12);
            m.ellipsoid(knee - .022f * z, x * .09f, up * .083f, z * .094f, dark, 3);
            m.tube(ankle, knee, .066, .094, white, 2, 10);
            m.ellipsoid(knee, x * .088f, up * .111f, z * .102f, team.paint, 2);
            m.ellipsoid(ankle - .097f * up - .04f * z, x * .13f, up * .008f, z * .205f, black, 3);
            m.box(ankle - .083f * up - .04f * z, x * .079f, up * .018f, z * .133f, dark, 3);
            m.ellipsoid(ankle - .043f * up - .046f * z, x * .085f, up * .061f, z * .161f, black, 3);
            for (int i = 0; i < 3; i++) {
                V at = ankle + (knee - ankle) * (.16f + .19f * i);
                m.box(at - z * .081f, x * .062f, up * .018f, z * .012f, black, 3);
            }
            bool lift = (!rank && s > 0) || (rank == 1 && s > 0) || (rank == 2 && s < 0);
            float raise = lift ? smooth(-.32f, 1.14f, t) + .095f * beat : 0;
            V shoulder = torso.at(.217f * s, .432, 0);
            float angle = -1.04f + 2.f * raise;
            V elbow = shoulder + torso.x * (s * .285f * cosf(angle)) + up * (.285f * sinf(angle)) - z * .065f;
            V hand = elbow + torso.x * (s * (-.148f + .137f * raise)) + up * (-.155f + .449f * raise) -
                     z * (.156f - .131f * raise);
            m.tube(shoulder, elbow, .088, .061, team.paint, .25, 14);
            m.tube(.52f * shoulder + .48f * elbow, .38f * shoulder + .62f * elbow, .079, .075, white, .25, 14);
            m.tube(.18f * shoulder + .82f * elbow, elbow, .075, .071, dark, .5, 14);
            m.ellipsoid(elbow, x * .069f, up * .071f, z * .069f, black, 3);
            m.tube(elbow, hand, .07, .042, team.trim, .25, 12);
            m.tube(elbow * .21f + hand * .79f, hand, .061, .048, dark, 3, 10);
            m.ellipsoid(hand, x * .061f, up * .082f, z * .06f, team.paint, .5, 10, 7);
            for (int j = 0; j < 4; j++)
                m.box(hand - z * .057f + up * ((j - 1.5f) * .022f), x * .041f, up * .009f, z * .018f, black,
                      .5);
            if (!rank && s > 0)
                trophy(m, hand, x, -z);
        }
    }
    RNG rng{13121};
    for (int i = 0; i < 138; i++) {
        float phase = rng.range(0, 2 * pi) + t * rng.range(3, 9);
        float age = fmodf(rng.range(0, 5) + t, 5);
        V p = base + z * rng.range(-.86f, 2.5f) + up * (3.6f - .72f * age) +
              x * (rng.range(-3.4f, 3.4f) + .24f * sinf(.63f * phase));
        V a = (x * sinf(phase) + up * cosf(phase)) * .031f;
        V v = (z * cosf(phase * 1.2f) + up * sinf(phase * 1.2f)) * .014f;
        m.quad(p - a - v, p + a - v, p + a + v, p - a + v,
               i % 3 == 0   ? moto::flame
               : i % 3 == 1 ? white
                            : moto::gold,
               10);
    }
}
} // namespace red::ceremony
