#pragma once
#include "Rider.h"

namespace red {
namespace rivals {
using moto::Frame;
using moto::ink, moto::ivory, moto::slate, moto::steel, moto::alloy, moto::coal, moto::gold;
using moto::leather, moto::textile;
struct Team {
    V paint, trim;
    int number;
};
constexpr Team teams[] = {{{.055, .36, 1}, {.07, .88, .98}, 14},
                          {{1, .81, .045}, {.13, .135, .15}, 63},
                          {{.55, .97, .045}, {.02, .34, .29}, 82},
                          {{1, .11, .51}, {.40, .115, .77}, 35}};
constexpr V X{1, 0, 0}, Y{0, 1, 0}, Z{0, 0, 1};
constexpr Frame local{{}, X, Y, Z};

// Italic numerals share the same stroke layout on jersey, fork and side plates.
inline void number(Mesh& m, int n, V o, V x, V y, V color) {
    constexpr int mask[] = {63, 6, 91, 79, 102, 109, 125, 7, 127, 111};
    for (int digit : {n / 10, n % 10}) {
        auto bar = [&](int bit, float u, float v, float w, float h) {
            if (!(mask[digit] & bit))
                return;
            V p = o + x * (u + v * .13f) + y * v, r = x * w, t = (y + x * .13f) * h;
            m.quad(p - r - t, p + r - t, p + r + t, p - r + t, color);
        };
        o -= x * .505f;
        bar(1, 0, .86, .405, .14);
        bar(2, .28, .43, .13, .445);
        bar(4, .28, -.43, .13, .445);
        bar(8, 0, -.86, .405, .14);
        bar(16, -.28, -.43, .13, .36);
        bar(32, -.28, .43, .13, .36);
        bar(64, 0, 0, .405, .14);
        if (digit == 1) {
            V top = o + x * .417f + y * .934f;
            m.quad(top - x * .56f - y * .21f, top - x * .15f, top - x * .21f - y * .31f,
                   top - x * .592f - y * .49f, color);
        }
        o += x * 1.515f;
    }
}

inline void wheel(Mesh& m, Team t, bool front, int detail) {
    int n = detail == 2 ? 32 : detail ? 20 : 12;
    float width = front ? .048f : .064f;
    auto band = [&](float x, float r, float u, float d, V c, float mat) {
        auto base = m.vertices.size();
        for (int i = 0; i < n; ++i) {
            float a = 2 * pi * i / n;
            V spoke = {0, cosf(a), sinf(a)};
            V normal = normalize((u - x) * spoke - (d - r) * X);
            m.point(x * X + r * spoke, normal, c, mat);
            m.point(u * X + d * spoke, normal, c, mat);
            unsigned k = base + 2 * i, l = base + 2 * ((i + 1) % n);
            m.face(k, l, k + 1);
            m.face(k + 1, l, l + 1);
        }
    };
    float r = detail == 2 ? .324f : .338f;
    band(-.72f * width, r, .72f * width, r, moto::dark, 3);
    for (float s : {-1.f, 1.f}) {
        float w = s * width;
        band(.72f * w, r, w, .302, slate, 3);
        band(w, .302, .77f * w, .253, coal, 3);
        band(.77f * w, .253, .65f * w, .241, t.paint, 2);
        band(.65f * w, .241, .55f * w, .228, alloy, 1);
        if (detail && (!front || s < 0))
            band(s * .073f, .077, s * .073f, .117, front || s > 0 ? alloy : gold, 1);
    }
    m.tube(-.09f * X, .09f * X, .05, .05, steel, 1, 8);
    for (int i = 0; i < n; i++) {
        float a = 2 * pi * i / n;
        V ray = {0, cosf(a), sinf(a)}, tangent = cross(X, ray);
        float s = i % 2 ? 1 : -1;
        if (detail == 2) {
            m.box(ray * .331f, width * .66f * X + s * .009f * tangent, ray * .009f, tangent * .016f, slate, 3);
            m.box(ray * .313f + width * .81f * s * X + .026f * tangent, width * .26f * X, ray * .014f,
                  tangent * .012f, moto::dark, 3);
        }
        // Flat strips have a visible spoke width from either side.
        V end = .233f * ray, hub = s * (.03f * X + .023f * tangent), e = tangent * (detail ? .0033f : .006f);
        m.quad(hub - e, end - e, end + e, hub + e, steel, 1);
        if (detail == 2 && !(i % 4))
            m.box(.065f * ray + (front ? -.072f : .072f) * X, .003f * X, .052f * ray, .012f * tangent, alloy,
                  1);
    }
    moto::finishPart(m, 0, local, 1);
}

inline void motor(Mesh& m, Team t, int detail) {
    V pivot{0, .135, -.105}, crank{0, .166, .083};
    m.tube(crank - .132f * X, crank + .132f * X, .144, .144, steel, 1, detail ? 12 : 6);
    m.box({0, .376, .125}, X * .117f, Y * .151f + .048f * Z, Z * .127f, slate, 1);
    m.box({0, .484, -.086}, .131f * X, .131f * Y, .242f * Z, coal, 3);
    m.box({0, .606, -.138}, .111f * X, .051f * Y, .403f * Z, ink, 3);
    m.ellipsoid({0, .645, -.409}, .111f * X, .06f * Y, .304f * Z - .032f * Y, coal, 3, detail ? 14 : 8, 8);
    m.box({0, .66, .18}, .091f * X, .059f * Y, .15f * Z + .06f * Y, t.paint, 2);
    // The tail narrows towards the trailing lip, with a rolled crown.
    auto tail = [](float u, float v) -> V {
        float width = .109f - .059f * v * v;
        return {width * u, .656f + .114f * v - .027f * u * u, -.532f - .539f * v + .026f * u * u * v};
    };
    int steps = detail ? 6 : 2;
    for (int i = 0; i < steps; i++)
        for (int j = -steps; j < steps; j++) {
            float a = i / float(steps), b = (i + 1) / float(steps), u = j / float(steps),
                  v = (j + 1) / float(steps);
            int k = j < 0 ? -j - 1 : j;
            V c = k == steps - 1 ? t.trim : k == steps - 2 ? ivory : k == steps - 3 ? ink : t.paint;
            V L = tail(u, a), R = tail(v, a), P = tail(v, b), Q = tail(u, b);
            m.quad(L, R, P, Q, c, 2);
            if (i == steps - 1)
                m.quad(P, Q, Q - .012f * Y, P - .012f * Y, t.trim, 2);
            if (j == -steps)
                m.quad(L, Q, Q - .014f * Y, L - .014f * Y, t.paint, 2);
            if (j == steps - 1)
                m.quad(R, P, P - .014f * Y, R - .014f * Y, t.paint, 2);
        }
    for (float s : {-1.f, 1.f}) {
        V side = s * X;
        m.tube(pivot + .107f * side, {.07f * s, .741, .393}, .035, .047, alloy, 1, 6);
        m.tube({.093f * s, .14, -.104}, {.216f * s, .071, -.104}, .019, .027, steel, 1, 5);
        m.tube(pivot + .105f * side, {s * .091f, .64, -.644}, .022, .016, steel, 1, 6);
        V panel{.139f * s, .526, -.435};
        m.quad(panel - .35f * Z + .151f * Y, panel + .224f * Z + .087f * Y, panel + .145f * Z - .111f * Y,
               panel - .128f * Z - .079f * Y, t.paint, 2);
        V back = panel - .35f * Z + .151f * Y;
        V lower = panel - .128f * Z - .079f * Y;
        V upper = panel + .224f * Z + .087f * Y;
        m.quad(back, lower, lower - .066f * side, back - .067f * side, t.trim, 2);
        m.quad(back, upper, upper - .053f * side + .034f * Y, back - .067f * side + .015f * Y, t.paint, 2);
        V p = panel + .005f * side;
        m.quad(p - .203f * Z + .097f * Y, p + .162f * Z + .071f * Y, p + .103f * Z - .082f * Y,
               p - .119f * Z - .055f * Y, ivory, 2);
        V front{.16f * s, .51, .185};
        m.quad(front + .238f * Z + .143f * Y, front - .298f * Z + .158f * Y, front - .076f * Z - .099f * Y,
               front + .095f * Z - .126f * Y, t.paint, 2);
        m.tri(front + .003f * side + .23f * Z + .143f * Y, front + .003f * side - .24f * Z + .14f * Y,
              front + .003f * side + .07f * Z - .013f * Y, t.trim, 2);
        if (detail) {
            number(m, t.number, p + .003f * side + .007f * Y, .082f * s * Z, .062f * Y, ink);
            for (float u : {.104f, .125f, .146f})
                m.quad(p + side * .004f + Z * u + Y * .066f, p + side * .004f + Z * (u + .013f) + Y * .066f,
                       p + side * .004f + Z * (u - .027f) - Y * .053f,
                       p + side * .004f + Z * (u - .04f) - Y * .053f, u < .11f ? t.paint : ink);
            for (float u : {.017f, .061f, .105f}) {
                V q = front + side * .005f + u * Z - .059f * Y;
                m.tri(q, q + .058f * Z + .104f * Y, q + .082f * Z + .104f * Y, coal, 3);
            }
            m.tube(crank + side * .131f, crank + side * .144f, .091, .093, slate, 1, 10);
            m.tube(crank + side * .143f, crank + side * .15f, .061, .057, alloy, 1, 10);
            m.tube({s * .11f, .065, .03}, {s * .11f, .074, .232}, .024, .021, alloy, 1, 6);
            m.tube({s * .11f, .074, .232}, {s * .056f, .705, .386}, .021, .034, alloy, 1, 6);
        }
    }
    V tip{.108, .604, -.835}, pipe{.071, .528, -.448};
    m.tube(pipe, tip, .046, .061, alloy, 1, 10);
    m.tube(tip, tip - .038f * Z, .044, .041, slate, 1);
    m.tube(tip - .037f * Z, tip - .04f * Z, .03, .031, coal, 3);
    m.tube(pipe, {.096, .336, .092}, .027, .032, steel, 1, 6);
    if (detail == 2) {
        m.tube(tip + .06f * Z - .014f * Y, tip + .088f * Z - .020f * Y, .062, .061, slate, 1, 10);
        for (int k = 0; k < 6; k++)
            m.box({0, .257f + .024f * k, .095f + .009f * k}, .122f * X, .006f * Y, .134f * Z, steel, 1);
        for (int k = 0; k < 6; k++)
            for (float s : {-1.f, 1.f}) {
                float z = -.61f + .051f * k;
                float h =
                    .645f + .06f * sqrtf(1 - powf((z + .409f) / .304f, 2.f)) - .032f * (z + .409f) / .304f;
                m.tube({0, h, z}, {s * .072f, h - .016f, z + .016f}, .005f, .005f, k % 4 ? slate : t.trim, 3,
                       6);
            }
        m.box({0, .495, -.343}, .069f * X, .081f * Y, .039f * Z, ink, 3);
        for (int i = 0; i < 4; i++)
            m.box({0, .392f + .033f * i, -.381}, .068f * X, .009f * Y, .008f * Z, slate, 3);
        m.tube({0, .171, -.285}, {0, .537, -.285}, .036, .036, steel, 1);
        V prev{.051f, .192f, -.285f};
        for (int k = 1; k <= 56; k++) {
            float a = k * pi * .25f;
            V next{.051f * cosf(a), .192f + .005f * k, -.285f + .051f * sinf(a)};
            m.tube(prev, next, .009f, .009f, t.paint, 2, 5);
            prev = next;
        }
    }
    moto::finishPart(m, 0, local, .73f);
}

inline void cockpit(Mesh& m, Team t, int detail) {
    V plate{0, 0, .105}, rise = Y - .32f * Z;
    m.box(plate, .126f * X, .13f * rise, .012f * Z, ivory, 2);
    m.box(plate + .115f * rise, .129f * X, .018f * rise, .016f * Z, t.paint, 2);
    if (detail)
        number(m, t.number, plate + .016f * Z - .01f * rise, -.081f * X, .084f * rise, ink);
    for (float s : {-1.f, 1.f}) {
        V side = s * X, end{.403f * s, .13, -.116};
        m.tube({0, .065, -.066}, end, .02, .014, slate, 1, 6);
        m.tube({.08f * s, .014, 0}, {.061f * s, .067, -.069}, .022, .019, steel, 1, 7);
        m.tube({.08f * s, .014, 0}, {.08f * s, .009, .105}, .014, .015, slate, 3, 7);
        m.tube({.08f * s, -.113, .051}, {.08f * s, -.114, .148}, .016, .014, slate, 3, 7);
        m.tube({.233f * s, .104, -.091}, {.236f * s, .126, -.007}, .012, .011, slate, 3, 7);
        m.box({.319f * s, .132, -.021}, side * .103f - Z * .022f, Y * .041f, Z * .014f, t.paint, 2);
        m.tube(end, end + .072f * Z, .013, .011, coal, 3, 5);
        auto fender = [&](float u, float v) -> V {
            float arch = .062f * sinf(pi * v) - .102f * powf(1 - v, 7.f);
            return {s * (.106f - .043f * v) * u, arch - .161f - .026f * u * u,
                    .69f * v - .06f - .061f * u * u * v};
        };
        int steps = detail ? 6 : 2;
        for (int i = 0; i < steps; i++)
            for (int j = 0; j < steps; j++) {
                float a = i / float(steps), b = (i + 1) / float(steps), u = j / float(steps),
                      v = (j + 1) / float(steps);
                V c = j == steps - 1 ? t.trim : j == steps - 2 ? ivory : j == steps - 3 ? ink : t.paint;
                V l = fender(u, a), r = fender(v, a), p = fender(v, b), q = fender(u, b);
                m.quad(l, r, p, q, c, 2);
                if (i == steps - 1)
                    m.quad(p, q, q - .012f * Y, p - .012f * Y, t.trim, 2);
                if (j == steps - 1)
                    m.quad(r, p, p - .014f * Y, r - .014f * Y, t.trim, 2);
            }
        if (detail) {
            m.tube({0, .072, -.075}, {.118f * s, .072, -.075}, .036, .036, ink, 3, 8);
            m.box({.319f * s, .132, -.005}, side * .088f - Z * .022f, Y * .009f, Z * .003f, t.trim, 2);
        }
    }
    moto::finishPart(m, 0, local, .45f);
}
inline void gear(Mesh& m, Team t, int detail) {
    int n = detail == 2 ? 14 : 8;
    auto oval = [&](V p, float w, float h, float d, V c, float mat) {
        m.ellipsoid(p, X * w, Y * h, Z * d, c, mat, n, n / 2);
    };
    oval(V{}, .163, .122, .137, ink, leather);
    oval(V{0, .445, 0}, .233, .089, .129, t.paint, textile);
    m.tube({0, .465, 0}, {0, .602, .043}, .103, .086, coal, 3, 8);
    for (float s : {1.f, -1.f})
        oval(V{.192f * s, .429, 0}, .097, .089, .11, t.trim, textile);
    auto strip = [&](float lo, float hi, float w, float W, float d, float D, V c) {
        auto start = m.vertices.size();
        for (int j = 0; j < n; j++) {
            float a = 2 * pi * j / n, u = cosf(a), v = sinf(a);
            V normal = normalize(V{u, 0, v * 1.46f});
            m.point({w * u, lo, d * v}, normal, c, textile);
            m.point({W * u, hi, D * v}, normal, c, textile);
            unsigned i = start + j * 2, k = start + (j + 1) % n * 2;
            m.face(i, k, i + 1);
            m.face(i + 1, k, k + 1);
        }
    };
    strip(.01, .125, .16, .165, .127, .124, ink);
    strip(.125, .157, .165, .171, .124, .123, t.trim);
    strip(.157, .419, .171, .219, .123, .14, t.paint);
    strip(.419, .485, .219, .146, .14, .1, t.trim);
    if (detail) {
        m.quad({-.128, .182, -.132}, {.128, .182, -.132}, {.136, .406, -.144}, {-.136, .406, -.144}, ink,
               leather);
        m.quad({-.128, .182, -.132}, {.128, .182, -.132}, {.143, .15, -.066}, {-.143, .15, -.066}, t.trim,
               textile);
        m.quad({-.136, .406, -.144}, {.136, .406, -.144}, {.15, .448, -.088}, {-.15, .448, -.088}, t.trim,
               textile);
        number(m, t.number, V{0, .294, -.141}, X * .111f, Y * .092f - .005f * Z, ivory);
        m.box({0, .089, -.126}, X * .072f, Y * .019f, Z * .007f, slate, 3);
        for (int j = -1; j <= 1; j++)
            m.box({0, .089f + .012f * j, -.134}, X * .061f, Y * .003f, Z * .002f, ink, 3);

        for (float s : {-1.f, 1.f}) {
            m.quad({.128f * s, .182, -.132}, {.136f * s, .406, -.144}, {.209f * s, .421, -.053},
                   {.162f * s, .173, -.046}, t.paint, textile);
            m.tri({.136f * s, .406, -.145}, {.209f * s, .421, -.054}, {.131f * s, .258, -.138}, ivory, textile);
            m.tri({.133f * s, .411, .145}, {.209f * s, .421, .053}, {.018f * s, .2, .138}, t.trim, textile);
        }
    }
    moto::finishPart(m, 0, local, .35f);
}
inline void helmet(Mesh& m, Team t, int detail) {
    if (detail == 2) {
        auto kit = moto::livery(0);
        kit.paint = t.paint;
        kit.trim = t.trim;
        kit.shadow = t.paint * .55f;
        moto::helmet(m, local, kit);
        for (auto& v : m.vertices) {
            if (simd_all(v.color == ivory) && v.p.y > -.03f)
                v.color = t.paint * .75f + .25f * ivory;
        }
        moto::finishPart(m, 0, local, .17f);
        return;
    }
    int n = detail ? 12 : 8;
    auto oval = [&](V p, float w, float h, float d, V c, float mat) {
        m.ellipsoid(p, X * w, Y * h, Z * d, c, mat, n, n / 2);
    };
    oval(V{}, .136, .156, .162, t.paint, 2);
    oval(V{0, -.055, .034}, .133, .088, .151, ivory, 2);
    oval(V{0, .008, -.006}, .144, .033, .167, ink, 3);
    oval(V{0, .006, .124}, .141, .064, .068, coal, 3);
    oval(V{0, .007, .142}, .129, .05, .059, gold, 8);
    for (float s : {-1.f, 1.f}) {
        V peak{.118f * s, .066, .231}, root{.133f * s, .063, .049};
        m.quad({0, .131, 0}, root, peak, {0, .104, .277}, t.trim, 2);
        m.quad({0, .104, .277}, peak, peak - .011f * Y, {0, .093, .277}, ivory, 2);
        m.quad({.127f * s, -.031, .084}, {.041f * s, -.045, .216}, {.033f * s, -.135, .196},
               {.116f * s, -.1, .076}, t.paint, 2);
        if (detail) {
            m.tube({.14f * s, .01, .005}, {.146f * s, .01, .005}, .027, .023, ivory, 2);
            m.tri({.113f * s, .058, -.103}, {.03f * s, .159, -.026}, {.013f * s, .066, -.157}, t.trim, 2);
            m.tube({.097f * s, .034, -.122}, {.026f * s, .041, -.158}, .007, .011, ivory, 2, 6);
        }
    }
    m.box({0, -.086, .201}, .044f * X, .04f * Y + .009f * Z, .013f * Z, slate, 3);
    moto::finishPart(m, 0, local, .17f);
}

// Cache rigid assemblies in joint space. The rear linkage and limb segments
// are built after posing because their lengths and axes depend on contact.
struct Kit {
    Mesh front, rear, frame, bars, body, head;
    Kit(Team t, int level) {
        wheel(front, t, true, level);
        wheel(rear, t, false, level);
        motor(frame, t, level);
        cockpit(bars, t, level);
        gear(body, t, level);
        helmet(head, t, level);
    }
};
inline void draw(Mesh& m, const Bike& b, int index, float distance) {
    static const Kit models[3][4] = {{{teams[0], 0}, {teams[1], 0}, {teams[2], 0}, {teams[3], 0}},
                                     {{teams[0], 1}, {teams[1], 1}, {teams[2], 1}, {teams[3], 1}},
                                     {{teams[0], 2}, {teams[1], 2}, {teams[2], 2}, {teams[3], 2}}};
    int level = distance < 11 ? 2 : distance < 36 ? 1 : 0;
    const auto& kit = models[level][index];
    Team t = teams[index];
    Frame f = b.crashed ? b.chassis : moto::mounted(b);
    Frame body = b.crashed ? b.torso : moto::torso(b, f);
    Frame rear = f.lift(-b.rearAngle), fork = f.turn(moto::barAngle(b)), front = fork.lift(-b.frontAngle);
    rear.o = f.at(0, b.rear, -.74);
    front.o = f.at(0, b.front, .74);
    fork.o = f.at(0, .79, .395);
    moto::appendPart(m, kit.front, front);
    moto::appendPart(m, kit.rear, rear);
    moto::appendPart(m, kit.bars, fork);
    moto::appendPart(m, kit.frame, f);
    moto::appendPart(m, kit.body, body);
    moto::appendPart(m, kit.head, moto::helmetFrame(b, body));
    int n = level == 2 ? 10 : 6;
    auto start = m.vertices.size();
    for (float s : {-1.f, 1.f}) {
        V bottom = front.o + fork.x * (.083f * s), top = fork.o + fork.x * (.083f * s);
        V join = bottom + (top - bottom) * .43f;
        m.tube(bottom, join, .024, .024, alloy, 1, n);
        m.tube(join, top, .032, .033, gold, 1, n);
        if (level == 2) {
            m.tube(top, top + .045f * f.y, .033, .034, slate, 1, 8);
            m.tube(top + .045f * f.y, top + .051f * f.y, .026, .024, alloy, 1, 8);
        }
        if (level) {
            m.tube(bottom, bottom + (join - bottom) * .65f, .034, .035, ivory, 2, n);
            m.tube(join, join + (top - join) * .071f, .037, .037, ink, 3, n);
        }
        V arm = rear.o + f.x * (.095f * s), pivot = f.at(.095f * s, .133, -.105);
        m.box((arm + pivot) * .5f, .022f * f.x, normalize(cross(f.x, arm - pivot)) * .034f,
              .51f * (arm - pivot), alloy, 1);
        if (level == 2) {
            V side = f.x * s;
            V strip = (arm + pivot) * .5f + side * .023f;
            V along = arm - pivot;
            m.box(strip, .003f * side, .019f * f.y, .397f * along, slate, 1);
            m.box(strip + .004f * side, .002f * side, .006f * f.y, .271f * along, t.paint, 2);
            m.tube(arm, arm + .032f * side, .022, .022, steel, 1, 8);
            m.tube(arm + .032f * side, arm + .039f * side, .014, .014, alloy, 1, 6);
            V end = f.at(0, .125f + .23f * b.rear, -.285);
            m.tube(arm * .27f + pivot * .73f, end, .024, .019, steel, 1, 8);
            if (s < 0)
                m.tube(end, f.at(0, .204, -.285), .029, .029, slate, 1, 8);
        }
        if (level == 2 && s < 0) {
            V side = -.029f * f.x;
            for (float sign : {-1.f, 1.f})
                m.tube(arm + side + .11f * sign * f.y, pivot + side + .038f * sign * f.y, .011, .011, coal, 3,
                       5);
        }
    }
    moto::finishPart(m, start, f, .88f);

    start = m.vertices.size();
    Frame feet = b.crashed ? body : f;
    for (float s : {-1.f, 1.f}) {
        auto [shoulder, elbow, hand, thigh, knee, foot] = moto::limbs(b, f, body, s);
        auto round = [&](V p, float r, V c, float mat) {
            m.ellipsoid(p, body.x * r, body.y * r, body.z * r, c, mat, n, n / 2);
        };
        m.tube(shoulder, elbow, .09, .061, t.paint, textile, n);
        round(elbow, .07, ink, leather);
        V wrist = hand + (elbow - hand) * .29f;
        m.tube(elbow, wrist, .065, .047, t.trim, textile, n);
        m.tube(wrist, hand, .049, .035, ink, leather, n);
        round(hand, .055, slate, leather);
        m.tube(thigh, knee, .106, .079, ink, leather, n);
        round(knee, .089, slate, 3);
        V shin = knee + (foot - knee) * .21f;
        m.tube(knee, shin, .074, .084, t.paint, textile, n);
        m.tube(shin, foot, .085, .058, ivory, 2, n);
        m.ellipsoid(foot + .05f * feet.z - .019f * feet.y, .067f * feet.x, .08f * feet.y, .149f * feet.z, ivory,
                    2, n, n / 2);
        if (level) {
            m.tube(shoulder + (elbow - shoulder) * .53f, shoulder + (elbow - shoulder) * .64f, .077, .075,
                   ivory, textile, n);
            m.tube(thigh + (knee - thigh) * .57f, thigh + (knee - thigh) * .7f, .094, .092, t.paint, textile,
                   n);
            m.ellipsoid(foot + .05f * feet.z - .073f * feet.y, .07f * feet.x, .025f * feet.y, .15f * feet.z,
                        coal, 3, n, 4);
            if (level == 2) {
                V side = feet.x * s;
                m.tube(knee + side * .069f, knee + side * .089f, .052, .048, ink, 3);
                m.tube(knee + side * .089f, knee + side * .092f, .029, .024, t.paint, 2);
                m.tube(elbow + side * .058f, elbow + side * .075f, .035, .032, slate, 3);
                m.tube(elbow + side * .075f, elbow + side * .079f, .022, .019, t.paint, 2);
                for (float u : {.69f, .78f, .87f})
                    m.tube(shoulder + (elbow - shoulder) * u, shoulder + (elbow - shoulder) * (u + .035f),
                           .093f - .029f * u, .092f - .029f * u, ink, 3, n);
                for (float p : {.27f, .48f, .7f}) {
                    V buckle = foot + (shin - foot) * (p + .036f) + side * (.064f + p * .026f);
                    m.box(buckle, .008f * side, .019f * feet.y, .033f * feet.z, alloy, 1);
                    m.box(buckle + .009f * side, .003f * side, .009f * feet.y, .022f * feet.z, t.paint, 2);
                }
                V toe = foot + .144f * feet.z - .027f * feet.y;
                m.ellipsoid(toe, .061f * feet.x, .045f * feet.y, .063f * feet.z, slate, 3, n, 5);
            }
            for (float p : {.27f, .48f, .7f})
                m.tube(foot + (shin - foot) * p, foot + (shin - foot) * (p + .07f), .062f + p * .026f,
                       .064f + p * .026f, ink, 3, n);
        }
    }
    moto::finishPart(m, start, body, .55f);
}
} // namespace rivals

inline V rivalColor(int index) { return rivals::teams[index].paint; }
inline int rivalNumber(int index) { return rivals::teams[index].number; }
inline void drawRival(Mesh& m, const Bike& b, int index, float distance) {
    rivals::draw(m, b, index, distance);
}
} // namespace red
