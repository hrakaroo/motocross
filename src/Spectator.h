#pragma once
#include "Mesh.h"
#include "Course.h"

namespace red::trail {
// Store only the placement and personality with the scenery. Repose each
// nearby fan from the ride clock so shadows and slow motion match the race.
struct Fan {
    V p, forward, skin;
    float height, phase;
    int style;
};
namespace crowdMesh {
constexpr V charcoal{.105f, .123f, .145f}, bone{.81f, .785f, .70f};
constexpr float cloth = .25f, skinMat = .75f;

// Stack elliptical sections in a local frame. Centred differences along
// each meridian round the transition from the jaw to the cheeks, or the
// shoulder to the collar. Cloth coordinates travel with each panel.
struct Section {
    float y, w, d, z = 0, shade = 1;
};
struct Shape {
    Mesh& m;
    V o, x, y, z;
    V at(float a, float b, float c) const { return o + x * a + y * b + z * c; }
    void oval(V p, float w, float height, float d, V color, float mat = 0, int sides = 10) const {
        m.ellipsoid(p, x * w, y * height, z * d, color, mat, sides, 6);
    }
    void shell(std::initializer_list<Section> profile, V dye, int sides, float mat = cloth,
               float wrinkle = 0) const {
        auto ring = profile.begin();
        int last = int(profile.size()) - 1;

        for (int i = 0; i <= sides; i++) {
            float angle = i * (2 * pi / sides), u = -sinf(angle), v = -cosf(angle);
            auto surface = [&](int j) {
                auto r = ring[j];
                float fold = wrinkle * sinf(3 * angle + 37 * r.y + 2 * v) * sinf(2 * angle - 9 * r.y);
                return at(u * (r.w + fold), r.y, r.z + v * (r.d + fold));
            };
            V prev = surface(0), p = prev;
            for (int j = 0; j <= last; j++) {
                auto r = ring[j];
                V next = surface(std::min(last, j + 1));
                V normal = normalize(cross(x * (r.w * v) - z * (r.d * u), next - prev));
                unsigned k = m.point(p, normal, dye * r.shade, mat);
                // Centre the texture seam on the back of the garment.
                m.vertices[k].branch = {-2.f + (angle - pi) * .106f, r.y};
                if (mat == skinMat)
                    m.vertices[k].branch = {u * r.w, r.y};
                if (i && j) {
                    unsigned row = last + 1;
                    m.face(k - row - 1, k - 1, k);
                    m.face(k - row - 1, k, k - row);
                }
                prev = p;
                p = next;
            }
        }
    }
};

inline void portrait(Shape face, V skin, V coat, int style, float h, bool close, float cheer) {
    auto& m = face.m;
    bool longHair = style % 5 == 0 || style % 5 == 3;
    bool cap = style % 4 == 2, knit = style % 4 == 1;
    bool beard = !longHair && style % 3 != 1;
    V hair = style % 3 == 0 ? V{.373, .222, .13} : style % 5 == 4 ? V{.57, .421, .26} : V{.147, .10, .087};
    auto at = [&](float a, float b, float c) { return face.at(a, b, c); };
    face.shell({{-.119, .017, .031, .046, .70},
                {-.109, .043, .053, .032, .85},
                {-.083, .065, .071, .016},
                {-.045, .073, .087, .006},
                {-.019, .082, .095, .001},
                {.008, .081, .093, 0, .84},
                {.029, .082, .097},
                {.072, .081, .092, -.007},
                {.101, .061, .072, -.007},
                {.12, .012, .019}},
               skin, close ? 18 : 9, skinMat);
    if (close) {
        for (float s : {-1.f, 1.f}) {
            face.oval(at(.08f * s, -.019, 0), .014, .027, .017, skin * .91f, skinMat);
            face.oval(at(.031f * s, .004, .087), .018, .007, .005, skin * .56f, skinMat);
            face.oval(at(.030f * s, .004, .089), .013, .005, .005, bone * .74f, skinMat);
            face.oval(at(.029f * s, .004, .094), .005, .0055, .002, charcoal, skinMat);
            m.tube(at(s * .015, .018, .095), at(s * .054, .022, .075), .005 * h, .003 * h, hair, 0, 6);
            if (style % 3 == 2) {
                face.oval(at(s * .038, .003, .097), .037, .022, .014, charcoal, 2);
                m.tube(at(s * .063, .007, .097), at(s * .085, .003, 0), .004 * h, .003 * h, charcoal, 3, 6);
            }
        }
        if (style % 3 == 2)
            m.tube(at(-.016, .011, .104), at(.016, .011, .104), .004 * h, .004 * h, charcoal, 3, 6);
        m.tube(at(0, .019, .089), at(0, -.03, .108), .008 * h, .014 * h, skin, skinMat, 8);
        face.oval(at(0, -.033, .101), .019, .01, .015, skin * .92f, skinMat);
        V lip = skin * V{.61, .34, .32};
        face.oval(at(0, -.063, .092), .021, .003 + .006 * cheer, .004, lip, skinMat);
        for (float s : {-1.f, 1.f})
            m.tube(at(s * .012, -.063, .093), at(s * .025, -.061 + .005 * cheer, .086), .0036 * h, .0018 * h, lip, skinMat, 6);
        face.oval(at(0, -.060, .096), .014, .0025 * cheer + .0004, .001, bone * (.32f + .55f * cheer), skinMat);
        if (beard)
            face.shell({{-.125, .021, .038, .043},
                        {-.115, .048, .057, .035},
                        {-.092, .065, .071, .023},
                        {-.074, .073, .08, .013},
                        {-.051, .075, .075, .005}},
                       hair * .92f, 14);
    }
    if (longHair) {
        face.oval(at(0, -.065, -.067), .093, .161, .059, hair, cloth);
        for (float s : {-1.f, 1.f})
            face.oval(at(.074f * s, -.062, -.026), .024, .12, .049, hair, cloth);
    }
    V hat = (cap || knit) ? (style % 3 ? charcoal : coat * .76f) : hair;
    face.shell({{.033, .088, .104, -.007, .64},
                {.065, .095, .111, -.005},
                {.101, .087, .103, -.009},
                {.125, .065, .083, -.014},
                {knit ? .148f : .139f, .042, .052, -.022},
                {knit ? .158f : .144f, .001, .001, -.022}},
               hat, close ? 16 : 9);
    if (cap)
        face.oval(at(0, .042, .109), .088, .009, .074, hat * .85f, cloth, 14);
    else if (knit)
        face.shell({{.022, .093, .108, -.004, .8},
                    {.029, .098, .115, -.004},
                    {.067, .096, .113, -.007},
                    {.071, .092, .109, -.007, .65}},
                   coat * .82f, 14);
    else {
        for (float s : {-1.f, 1.f})
            face.oval(at(s * .071, .035, -.029), .021, .057, .075, hair, cloth);
        for (int i = 0; i < 5; i++) {
            float a = .028f * (i - 2);
            face.oval(at(a, .07 + .012 * sinf(i * 2.f), .061 - 6 * a * a), .032, .035, .049,
                      hair * (1.f + .12f * cosf(i)), cloth);
        }
    }
}

// Local sleeve axes keep cuffs and elbow folds perpendicular to the limb.
inline Shape segment(Mesh& m, V a, V b, V outward, float h) {
    V y = normalize(b - a);
    if (fabsf(dot(outward, y)) > .995f)
        outward = fabsf(y.y) < .9f ? up : V{1, 0, 0};
    V z = normalize(cross(outward, y));
    return {m, a, h * cross(y, z), h * y, h * z};
}
inline void hand(Mesh& m, V wrist, V knuckle, V side, float h, V skin, bool open, bool close) {
    Shape palm = segment(m, wrist, knuckle, side, h);
    palm.oval(knuckle, .045, .052, .027, skin, skinMat, 8);
    if (!close)
        return;
    V thumb = knuckle - palm.x * .051f + palm.y * .031f + palm.z * .019f;
    m.tube(knuckle - palm.x * .021f - palm.y * .017f, thumb, .018 * h, .012 * h, skin, skinMat, 7);
    for (int i = 0; i < 4; i++) {
        float a = (i - 1.5f) * .019f;
        V start = knuckle + palm.x * a + palm.y * .021f;
        V tip = knuckle + palm.x * (a * 1.26f) + palm.y * ((open ? .096f : .053f) - .009f * fabsf(i - 1.2f)) +
                palm.z * (open ? .009f : .031f);
        m.tube(start, tip, .011 * h, .008 * h, skin, skinMat, 6);
    }
}
} // namespace crowdMesh

inline void spectator(Mesh& m, const Fan& fan, const Bike& bike) {
    using namespace crowdMesh;
    constexpr V coats[] = {{.68, .205, .10},  {.12, .315, .406},  {.85, .514, .151}, {.19, .322, .273},
                           {.42, .112, .099}, {.243, .252, .346}, {.66, .668, .595}};
    int j = fan.style;
    V coat = coats[j % 7], skin = fan.skin, p = fan.p, f = fan.forward, x = cross(up, f);
    float h = fan.height, t = bike.time, phase = fan.phase;
    float distance = length(bike.p - p);
    bool close = distance < 32;
    float energy = 1 - smooth(8, 37, fabsf(bike.p.z - p.z));
    float beat = t * (4.3f + .27f * (j % 6)) + phase, pulse = .5f + .5f * sinf(beat);
    float bob = (.005f + .046f * energy) * pulse * (j % 4 == 2 ? .32f : 1.f);
    float sway = (.014f + .027f * energy) * sinf(beat * .51f);
    V look = bike.p - p;
    float yaw = std::clamp(atan2f(dot(look, x), std::max(.5f, dot(look, f))), -1.23f, 1.23f);
    auto local = [&](float a, float b, float c) { return p + h * (x * a + up * b + f * c); };
    V hip = local(sway, .904f + bob, 0);
    V face = f * cosf(.53f * yaw) + x * sinf(.53f * yaw), side = cross(up, face);
    V axis = normalize(up + side * sway + face * (.045f + .066f * energy));
    V chest = hip + axis * (.498f * h);
    float build = .91f + .044f * (j % 5);
    Shape jacket{m, chest, side * (h * build), axis * h, cross(side, axis) * h};
    auto q = [&](float a, float b, float c = 0) { return jacket.at(a, b, c); };
    V pants = j % 2 ? V{.18, .222, .278} : V{.173, .158, .149};
    for (float s : {-1.f, 1.f}) {
        V foot = local(s * (.133f + .024f * cosf(phase)), 0, s * (.04f + .069f * sinf(phase)));
        foot.y = height(foot.x, foot.z) + .065f * h;
        V socket = hip + s * .083f * h * side;
        V knee = (foot + socket) * .5f + f * h * (.108f - .8f * bob);
        Shape shoe{m, foot, x * h, up * h, f * h};
        shoe.oval(foot, .068, .067, .141, charcoal);
        shoe.oval(foot - up * (.036f * h), .069, .024, .147, pants * .8f);
        float l = length(knee - foot) / h, u = length(socket - knee) / h;
        segment(m, foot, knee, x, h)
            .shell({{0, .074, .081},
                    {.046, .083, .087, 0, .8},
                    {.085, .071, .078},
                    {l * .59f, .087, .09},
                    {l - .032f, .077, .083, 0, .86},
                    {l + .023f, .081, .084}},
                   pants, 9, cloth, .005);
        segment(m, knee, socket, x, h)
            .shell({{-.042, .077, .082},
                    {.026, .081, .087},
                    {.054, .078, .085, 0, .86},
                    {u * .67f, .098, .113},
                    {u - .065f, .093, .104},
                    {u + .012f, .076, .083}},
                   pants, 9, cloth, .005);
    }
    jacket.oval(hip, .161, .092, .118, pants, cloth);
    V trim = j % 3 ? coat * .53f : charcoal;
    int n = close ? 18 : 10;
    jacket.shell({{-.526, .188, .136, 0, .65},
                  {-.493, .202, .144},
                  {-.453, .196, .136, 0, .8},
                  {-.407, .192, .142},
                  {-.35, .178, .137},
                  {-.31, .184, .138, 0, .91},
                  {-.267, .178, .132},
                  {-.183, .195, .14},
                  {-.137, .208, .143},
                  {-.082, .22, .149},
                  {-.017, .229, .137},
                  {.032, .212, .12},
                  {.074, .146, .102},
                  {.082, .082, .082}},
                 coat, n, cloth, .009);
    jacket.shell({{-.542, .208, .162}, {-.498, .211, .164}}, trim, n);
    // Alternate insulated vests, light shells and high-visibility yokes.
    if (j % 3 == 1) {
        for (int row = 0; row < 5; ++row) {
            float y = -.496f + .083f * row;
            float r = .209f - .014f * sinf(row * .95f);
            jacket.shell({{y, r, .159, 0, .66},
                          {y + .015f, r + .009f, .171},
                          {y + .049f, r + .011f, .173},
                          {y + .079f, r, .159, 0, .79},
                          {y + .083f, r, .158, 0, .61}},
                         coat, n);
        }
    }
    jacket.shell(
        {{-.078, .227, .156}, {-.014, .235, .146}, {.033, .22, .127}, {.077, .15, .108}, {.083, .084, .087}},
        j % 2 ? trim : coat * .85f, n);
    if (j % 5 == 2 && j % 3 != 1)
        jacket.shell({{-.107, .225, .154}, {-.082, .23, .158}}, bone * .85f, n);
    jacket.oval(q(0, .047, -.082), .163, .09, .098, trim, cloth);
    jacket.shell({{.036, .116, .106}, {.095, .132, .109}, {.122, .109, .093}}, trim, n);
    m.tube(q(0, .07), q(0, .211, .033), .062 * h, .068 * h, skin, skinMat, 10);
    if (close) {
        for (float s : {-1.f, 1.f}) {
            m.tube(q(.162 * s, -.39, .087), q(.105 * s, -.288, .12), .008 * h, .008 * h, trim, cloth);
            m.tube(q(.16 * s, -.39, .088), q(.105 * s, -.288, .125), .002 * h, .002 * h, bone);
        }
        float zip = j % 3 == 1 ? .177f : .166f;
        m.tube(q(0, -.533, zip), q(0, -.081, zip), .006 * h, .006 * h, charcoal, cloth);
        m.tube(q(0, -.081, .164), q(0, .035, .14), .005 * h, .005 * h, charcoal, cloth);
        m.tube(q(0, .035, .14), q(0, .115, .11), .005 * h, .005 * h, charcoal, cloth);
        m.box(q(0, .04, .142), side * (.008f * h), axis * (.018f * h), face * (.004f * h), bone * .81f);
        m.box(q(.105, -.029, .13), side * (.029f * h), axis * (.011f * h), face * (.003f * h), bone);
    }
    V head = q(0, .232, .042), gaze = f * cosf(yaw) + x * sinf(yaw), across = cross(up, gaze);
    float tilt = .14f * sinf(phase + .35f * t) - .075f * energy;
    V eye = normalize(gaze + up * tilt);
    portrait({m, head, across * h, cross(eye, across) * h, eye * h}, skin, coat, j, h, close,
             j % 4 == 2 ? 0 : energy * pulse);
    // Each shoulder, elbow and wrist chain has a separate gesture.
    V sleeveDye = j % 3 == 1 ? charcoal * 1.45f : coat;
    for (float s : {-1.f, 1.f}) {
        V shoulder = q(s * .184f, 0), elbow, hand;
        float wave = sinf(beat + s * .59f), lift = .65f + .35f * energy;
        if (j % 4 == 1) { // Clap at chest height.
            float open = .5f + .5f * cosf(beat * 2);
            hand = q(s * (.026f + .169f * open), .008f + .078f * pulse, .462f - .045f * open);
            elbow = q(.329f * s + .036f * s * open, -.188f, .207f);
        } else if (j % 4 == 2) { // Follow the bike with a phone.
            hand = head + h * (gaze * .414f + across * (.081f * s) - up * .042f);
            elbow = q(s * .283f, -.066f, .232f);
            if (s > 0) {
                V phone = head + h * (gaze * .444f - up * .044f);
                m.box(phone, across * (h * .089f), up * (h * .049f), gaze * .009f, charcoal);
                V lens = phone + h * (across * .054f + up * .028f);
                m.tube(lens, lens + gaze * .013f, .012 * h, .012 * h, bone * .52f, 1, 8);
            }
        } else {
            bool high = j % 4 == 0 || s < 0;
            V arm = high ? side * s * .51f + axis * (lift + .16f * wave) + face * .42f
                         : side * s * .36f - axis + face * .29f;
            elbow = shoulder + .302f * h * normalize(arm);
            V reach = high ? side * (s * .16f + .72f * wave) + axis + face * (.3f + .32f * pulse)
                           : face + axis * (.23f + .38f * wave) - side * s * .35f;
            hand = elbow + .297f * h * normalize(reach);
        }
        V wrist = hand + .19f * (elbow - hand);
        if (j % 4 == 1)
            wrist = hand - h * (face * .043f + up * .036f);
        if (j % 4 == 2)
            wrist = hand - h * (up * .051f + gaze * .022f);
        float fore = length(wrist - elbow) / h, upper = length(elbow - shoulder) / h;
        int rings = close ? 12 : 8;
        auto sleeve = segment(m, shoulder, elbow, f, h);
        sleeve.shell({{-.072, .024, .026},
                      {-.047, .073, .08},
                      {.006, .091, .094},
                      {.077, .086, .084},
                      {.48f * upper, .077, .075},
                      {.71f * upper, .073, .077},
                      {.84f * upper, .066, .068, 0, .8},
                      {upper, .072, .071},
                      {upper + .042f, .047, .048}},
                     sleeveDye, rings, cloth, .007);
        sleeve.shell({{.066, .097, .097}, {.091, .095, .094}}, trim, rings);
        auto lower = segment(m, elbow, wrist, side * s, h);
        lower.shell({{-.052, .038, .041},
                     {-.026, .067, .063},
                     {.022, .07, .074},
                     {.041, .066, .07, 0, .82},
                     {fore * .48f, .07, .069},
                     {fore * .72f, .058, .058},
                     {fore - .016f, .055, .056},
                     {fore, .048, .049}},
                    sleeveDye * .91f, rings, cloth, .006);
        lower.shell({{fore - .029f, .065, .066}, {fore + .012f, .049, .048}, {fore + .014f, .023, .024}},
                    charcoal, rings);
        crowdMesh::hand(m, wrist, hand, j % 4 == 1 ? up * s : s * side, h, skin,
                        j % 4 == 1 || (j % 4 == 3 && s < 0), close);
    }
}
} // namespace red::trail
