#pragma once
#include "Livery.h"
#include "Pose.h"

namespace red::moto {
inline void Frame::oval(Mesh& m, V p, float w, float h, float l, V color, float mat) const {
    // Small vents and fasteners need far fewer bands than the shell.
    float extent = std::max({w, h, l});
    int n = extent < .04f ? 12 : extent < .104f ? 18 : 28;
    m.ellipsoid(p, w * x, h * y, l * z, color, mat, n, n / 2 + 2);
}
// Moving parts reuse the material coordinates for local scuffs and mud.
// Fabric already has coordinates that deform with the jersey and sleeves.
inline void finishPart(Mesh& m, size_t first, Frame f, float exposure) {
    V u = f.x + .69f * f.z, v = f.y - .43f * f.z;
    for (size_t i = first; i < m.vertices.size(); i++) {
        auto& point = m.vertices[i];
        point.mud = exposure;
        if (point.branch.x == 0) {
            V d = point.p - f.o;
            point.branch = {dot(d, u) - 4, dot(d, v)};
        }
    }
}
// Hollow cross sections let the tires, disc brakes and rims share an axle.
inline void buildWheel(Mesh& m, Frame f, bool front, const Livery& kit) {
    auto first = m.vertices.size();
    V axle = f.x;

    constexpr int count = 64;
    auto radial = [&](float a) -> V { return f.y * cosf(a) + f.z * sinf(a); };
    float w = front ? .047f : .064f;
    auto ring = [&](float x0, float r0, float x1, float r1, V c, float mat) {
        unsigned start = m.vertices.size();
        for (int i = 0; i <= count; ++i) {
            V r = radial(i * 2 * pi / count);
            V n = normalize((x1 - x0) * r - (r1 - r0) * axle);
            m.point(f.o + x0 * axle + r * r0, n, c, mat);
            m.point(f.o + x1 * axle + r * r1, n, c, mat);
            if (i) {
                unsigned k = start + 2 * i;
                m.face(k - 2, k - 1, k);
                m.face(k, k - 1, k + 1);
            }
        }
    };
    ring(-w * .59f, .325, w * .59f, .325, dark, 3);
    for (float s : {-1.f, 1.f}) {
        float h = w * s;
        ring(h * .59f, .325, h, .304, dark, 3);
        ring(h, .304, h * .93f, .269, coal, 3);
        ring(h * .93f, .269, h * .62f, .248, dark, 3);
        ring(h * .62f, .248, h * .68f, .243, kit.trim, 2);
        ring(h * .68f, .243, h * .62f, .238, ink, 1);
        ring(h * .975f, .284, h * .982f, .281, slate, 3);
        ring(h * .974f, .281, h * .965f, .278, coal, 3);
        ring(h * .95f, .273, h * .96f, .271, slate, 3);
        for (int i = 0; i < 9; ++i) {
            V r = radial(i * 2 * pi / 9);
            m.tube(f.o + r * .231f + axle * h * .19f, f.o + r * .217f + axle * h * .19f, .004, .003,
                   i ? steel : gold, 1, 6);
        }
        ring(h * .62f, .238, h * .45f, .229, alloy, 1);
        for (int i = 0; i < 18; i++) {
            float a = (i + .25f * s) * 2 * pi / 18;
            m.tube(f.o + axle * (s * .036f) + radial(a) * .034f,
                   f.o + axle * (s * .009f) + radial(a + ((i % 2) ? .38f : -.38f)) * .232f, .0023, .0023, alloy,
                   1, 4);
        }
    }
    ring(-.45f * w, .229, .45f * w, .229, steel, 1);
    for (int i = 0; i < 36; ++i) {
        float a = i * 2 * pi / 36;
        V r = radial(a), t = cross(axle, r);
        for (float s : {1.f, -1.f}) {
            float stagger = i % 2 ? .006f : -.006f;
            V block = f.o + r * .33f + axle * s * w * .302f;
            // Split blocks leave a narrow groove and a lighter worn leading edge.
            for (float half : {-1.f, 1.f})
                m.box(block + t * (half * .0077f), axle * w * .27f + t * stagger * s, r * .009f, t * .0062f,
                      dark * (1.19f + .11f * half), 3);
            if (i % 12 < 3) {
                V root = f.o + r * .292f + axle * s * w;
                for (int j = -1; j <= 1; j++) {
                    V middle = root + t * (.011f * j);
                    m.box(middle, axle * .0012f, r * .006f + t * .003f, t * .0028f,
                          i % 12 == 0 ? kit.trim * .59f : steel, 3);
                }
            }
        }
        for (float s : {1.f, -1.f}) {
            V r2 = radial(a + s * .068f), n = normalize(r2 + axle * (s * .62f));
            V t2 = cross(axle, r2);
            m.box(f.o + r2 * .32f + axle * (s * w * .78f), cross(n, t2) * w * .36f, n * .012f, t2 * .013f, dark,
                  3);
        }
    }
    m.tube(f.o - .067f * axle, f.o + .067f * axle, .043, .043, steel, 1, 14);
    float d = front ? -.057f : .057f;
    ring(d, .093, d, .122, alloy, 1);
    if (!front) {
        ring(-.078, .098, -.078, .119, gold, 1);
        ring(-.078, .088, -.078, .098, slate, 1);
        for (int i = 0; i < 48; ++i) {
            V r = radial(i * 2 * pi / 48);
            m.box(f.o - .078f * axle + .12f * r, axle * .004f, r * .006f, cross(axle, r) * .004f, gold, 1);
        }
    }
    for (int i = 0; i < 8; ++i) {
        V r = radial(i * pi * .25f), t = cross(axle, r);
        for (float x : {d, front ? -d : -.078f}) {
            if (front && x > 0)
                continue;
            m.box(f.o + x * axle + .069f * r, axle * .004f, r * .041f, t * .011f, steel, 1);
        }
    }
    for (int i = 0; i < 20; ++i) {
        V r = radial(i * pi * .1f);
        m.tube(f.o + (d - .002f) * axle + .109f * r, f.o + (d + .002f) * axle + .109f * r, .005, .005, coal, 0,
               5);
    }
    finishPart(m, first, f, 1);
    for (auto& v : m.vertices) {
        // Separate tread from the cleaner hub and braking surface.
        float radius = length(v.p - f.o);
        v.mud = .26f + .74f * smooth(.222f, .306f, radius);
        v.branch.x -= 8;
    }
}

inline void wheel(Mesh& m, Frame f, const Bike& b, bool front) {
    struct Set {
        Mesh rear, front;
        explicit Set(int kit) {
            buildWheel(rear, identity, false, livery(kit));
            buildWheel(front, identity, true, livery(kit));
        }
    };
    static const Set sets[] = {Set(0), Set(1), Set(2)};
    const auto& set = sets[kitIndex(b.kit)];
    f = f.lift(front ? -b.frontAngle : -b.rearAngle);
    appendPart(m, front ? set.front : set.rear, f);
    if (b.tireLoad <= 0)
        return;
    // Compact wet earth into the grooves between adjacent pairs of blocks.
    Deposits dirt{{front ? 3461u : 1901u}, b.tireLoad, b.wetness()};
    float w = front ? .047f : .064f;
    for (int i = 0; i < 36; i++) {
        float a = (i + .5f) * (2 * pi / 36);
        V r = cosf(a) * f.y + sinf(a) * f.z, along = cross(f.x, r);
        for (float side : {-1.f, 1.f}) {
            V offset = f.x * w * side;
            V p = f.o + r * .324f + offset * dirt.rng.range(.23f, .39f);
            dirt.patch(m, p, f.x * w * .42f, along * .019f, r, .013f);
            V edge = f.o + offset * .946f + r * .306f;
            dirt.patch(m, edge, r * .019f, along * .026f, normalize(f.x * side + .63f * r), .01f);
        }
    }
}

// The upper and return runs are tangent to both sprockets. Link phase
// follows the rear axle, even under suspension compression or wheelspin.
inline void chain(Mesh& m, Frame rear, V pivot, float rotation) {
    constexpr float large = .122f, small = .044f;
    V axle = rear.x;
    V a = rear.o - axle * .078f, b = pivot - axle * .078f;
    V along = normalize(b - a), normal = normalize(cross(along, axle));
    float d = length(b - a), alpha = asinf((large - small) / d);
    float span = d * cosf(alpha), frontArc = small * (pi - 2 * alpha),
          perimeter = 2 * span + frontArc + large * (pi + 2 * alpha);
    auto radial = [&](float t) -> V { return normal * cosf(t) + along * sinf(t); };
    auto path = [&](float t) -> V {
        float s = t - floorf(t / perimeter) * perimeter;
        if (s < span)
            return a + large * radial(alpha) + s * radial(pi * .5f + alpha);
        s -= span;
        if (s < frontArc)
            return b + small * radial(alpha + s / small);
        s -= frontArc;
        if (s < span)
            return b + small * radial(pi - alpha) + s * radial(1.5f * pi - alpha);
        return a + large * radial(pi - alpha + (s - span) / large);
    };
    constexpr int links = 108;
    float step = perimeter / links, phase = fmodf(rotation * large, step * 2);
    V prev = path(phase);
    for (int j = 1; j <= links; ++j) {
        V next = path(phase + j * step);
        V wide = normalize(cross(next - prev, axle));
        m.tube(prev - axle * .01f, prev + axle * .01f, .005f, .005f, steel, 1, 6);
        for (float side : {-1.f, 1.f}) {
            V offset = axle * side * (j % 2 ? .007f : .009f);
            V left = prev + offset, right = next + offset;
            V edge = wide * .0056f;
            m.quad(left - edge, right - edge, right + edge, left + edge, j % 2 ? gold : dark, 1);
        }
        prev = next;
    }
    m.tube(b - axle * .006f, b + axle * .006f, .043, .043, steel, 1, 18);
    m.tube(a + axle * .031f, a - axle * .005f, .041, .041, slate, 1, 18);
}

inline void digits(Mesh& m, V o, V x, V y, V c) {
    // Angular race numerals. x and y are half-extents.
    x = -x; // numeral template is measured from the right edge
    auto stripe = [&](float u, float v, float w, float h) {
        auto p = [&](float a, float b) { return o + x * (a - b * .12f) + y * b; };
        m.quad(p(u - w, v - h), p(u + w, v - h), p(u + w, v + h), p(u - w, v + h), c);
    };
    for (float v : {-.84f, 0.f, .84f})
        stripe(.49f, v, .41, .16);
    stripe(.214f, .445f, .134, .33);
    stripe(.766f, -.445f, .134, .33);
    stripe(-.49f, .84f, .41, .16);
    m.quad(o - x * .96f + y * .69f, o - x * .64f + y * .69f, o - x * .06f - y, o - x * .39f - y, c);
}

// Handguards wrap back around the bar ends. A rolled lip and recessed
// slots are visible from both sides of the moulding.
inline void handguard(Mesh& m, Frame bars, float s, float damage, const Livery& kit) {
    auto panel = [&](float u, float v, float relief = 0.f) {
        float wrap = smooth(.67f, 1.04f, u);
        float width = .049f * sqrtf(std::max(.035f, 1 - powf(fabsf(2 * u - 1), 4.f)));
        float rise = .069f + .009f * sinf(pi * u) - .014f * wrap;
        float depth = .085f - .024f * u - .103f * wrap - .023f * v * v - .012f * v + relief;
        return bars.at(s * (.21f + .222f * u), rise + v * width, depth);
    };
    constexpr int steps = 32;
    for (int i = 0; i < steps; i++) {
        float u = i / float(steps), v = (i + 1) / float(steps);
        for (int j = -6; j < 6; j++) {
            float lo = j / 6.f, hi = (j + 1) / 6.f;
            bool vent = ((i >= 5 && i < 10) || (i >= 11 && i < 16) || (i >= 17 && i < 22)) && j >= 1 && j < 3;
            V a = panel(u, lo), b = panel(v, lo), c = panel(v, hi), d = panel(u, hi);
            if (vent) {
                if (j == 1)
                    m.tube(a, b, .002, .002, ink, 3, 5);
                if (j == 2)
                    m.tube(d, c, .002, .002, ink, 3, 5);
                continue;
            }
            V col = j >= 5 ? kit.paint : j < -4 ? kit.shadow : kit.trim;
            if (j >= 0 && j <= 3 && i >= 4 && i < 23)
                col = ink;
            if (damage > 0 && u > .62f && fabsf(lo + 1.8f * u - 1.48f) < .58f * damage)
                col += ((j % 2 ? steel : dark) - col) * sat(1.35f * damage);
            m.quad(a, b, c, d, col, 2);
            if (j == 5 || j == -6)
                m.tube(j == 5 ? d : a, j == 5 ? c : b, .003, .003, kit.paint, 2, 7);
        }
        if (i > 2 && i < 26) {
            float lo = -.59f + .18f * u, hi = lo + .24f * (1 - u);
            for (float face : {-.001f, .001f})
                m.quad(panel(u, lo, face), panel(v, lo, face), panel(v, hi, face), panel(u, hi, face), ivory,
                       2);
        }
    }
    for (float v : {0.f, 1.f})
        m.tube(panel(v, -1), panel(v, 1), .004, .004, kit.paint, 2, 8);
    V root = bars.at(.22f * s, .053f, -.021f);
    V stub = bars.at(.413f * s, .06f, -.051f);
    m.tube(stub, panel(1, 0), .014, .01, slate, 1, 12);
    m.tube(root, panel(.15, -.37), .012, .009, slate, 1, 12);
    m.tube(stub, stub + bars.x * (.014f * s), .022, .019, dark, 3, 16);
    for (float u : {.12f, .79f}) {
        V p = panel(u, -.09f);
        m.tube(p - bars.z * .005f, p + bars.z * .006f, .008, .008, steel, 1, 10);
        m.tube(p - bars.z * .006f, p + bars.z * .007f, .004, .004, coal, 3, 6);
    }
}

inline void cockpit(Mesh& m, Frame bars, V fork, const Bike& b) {
    const auto& kit = livery(b.kit);
    V x = bars.x, y = bars.y, z = bars.z;
    V normal = normalize(y * .67f - z), rise = cross(x, normal);
    auto bolt = [&](V p, V n, float r) {
        m.tube(p, p + n * .003f, r, r, slate, 1, 14);
        m.tube(p + n * .003f, p + n * .006f, r * .76, r * .68, alloy, 1, 6);
        m.tube(p + n * .006f, p + n * .0068f, r * .37, r * .37, coal, 3, 6);
    };
    // A shaped number plate with a dark inner skin, curled sides and
    // visible mounting straps behind the front-facing race numerals.
    auto plate = [&](float u, float v, float layer) {
        float w = .137f - .038f * smooth(.1f, 1.f, -v) - .008f * smooth(.6f, 1.f, v);
        float h = .13f * v - .016f * powf(fabsf(u), 4.f) * v;
        return fork + x * (w * u) + y * h + z * (.104f - .33f * h - .027f * u * u + layer);
    };
    for (int i = -10; i < 10; i++)
        for (int j = -6; j < 6; j++) {
            float u = i * .1f, v = (i + 1) * .1f, lo = j / 6.f, hi = (j + 1) / 6.f;
            for (float layer : {-.009f, 0.f}) {
                V c = layer < 0 ? slate : kit.plate;
                if (i == 9 || i == -10)
                    c = kit.paint;
                if (j == 5)
                    c = layer < 0 ? ink : kit.trim;
                m.quad(plate(u, lo, layer), plate(v, lo, layer), plate(v, hi, layer), plate(u, hi, layer), c,
                       layer < 0 ? 3 : 2);
            }
            if (j == 5 || j == -6) {
                float edge = j == 5 ? 1 : -1;
                m.quad(plate(u, edge, 0), plate(v, edge, 0), plate(v, edge, -.009f), plate(u, edge, -.009f),
                       kit.paint, 2);
            }
            if (i == -10 || i == 9) {
                float edge = i == 9 ? 1 : -1;
                m.quad(plate(edge, lo, 0), plate(edge, hi, 0), plate(edge, hi, -.009f), plate(edge, lo, -.009f),
                       kit.trim, 2);
            }
        }
    digits(m, fork + z * .106f, -x * .081f, (y - z * .33f) * .081f, kit.legend);
    for (float s : {-1.f, 1.f}) {
        V side = x * s;
        Frame grip = gripFrame(b, bars, s);
        handguard(m, grip, s, s < 0 ? b.leftBend : b.rightBend, kit);
        V top = fork + side * .084f;
        m.tube(top, top + y * .032f, .034, .034, slate, 1, 24);
        m.tube(top + y * .032f, top + y * .04f, .031, .03, alloy, 1, 20);
        m.tube(top + y * .04f, top + y * .047f, .021, .019, gold, 1, 8);
        bolt(top + y * .047f, y, .011f);
        m.tube(top + y * .017f, plate(s * .76f, .64f, -.012f), .012, .009, coal, 3, 10);
        bolt(plate(s * .76f, .64f, -.012f), -z, .008);
        bolt(plate(s * .76f, .64f, 0), z, .008);
        // Cast lever perch, anodised reach adjuster and bar switches.
        V sideArm = grip.x * s;
        V base = grip.at(s * .224f, .061f, -.028f);
        m.tube(base - sideArm * .026f, base + sideArm * .012f, .024, .026, dark, 1, 20);
        for (float d : {-.022f, .008f})
            m.tube(base + d * sideArm, base + (d + .003f) * sideArm, .0265, .0265, steel, 1, 20);
        bolt(base + normal * .025f, normal, .008f);
        V pivot = base + z * .032f;
        m.tube(base, pivot, .017, .014, slate, 1, 14);
        bolt(pivot + y * .015f, y, .009);
        V mid = pivot + sideArm * .053f + z * (.031f - (s > 0 ? .009f * b.brake : 0));
        V end = grip.at(.378 * s, .066f, .019f - (s > 0 ? .017f * b.brake : 0));
        m.tube(pivot, mid, .011, .008, steel, 1, 14);
        m.tube(mid, end, .008, .005, alloy, 1, 12);
        m.ellipsoid(end, x * .011f, y * .009f, z * .009f, alloy, 1);
        V button = base - sideArm * .044f;
        m.tube(button - sideArm * .011f, button + sideArm * .011f, .026, .026, coal, 3, 16);
        m.tube(button + normal * .022f, button + normal * .028f, .009, .008, s > 0 ? kit.paint : gold, 2, 14);
        if (s > 0) {
            V cap = base + y * .027f + z * .026f;
            m.tube(cap - y * .024f, cap, .024, .024, slate, 1, 20);
            m.tube(cap, cap + .007f * y, .025, .024, ink, 3, 24);
            for (float d : {-.015f, .015f})
                bolt(cap + y * .007f + x * d, y, .0045f);
            for (int i = -1; i <= 1; i++)
                m.box(cap + y * .0075f + z * (.005f * i), x * .008f, y * .0007f, z * .001f, steel, 1);
        }
        // Hose ferrules and locking clips.
        V last = base;
        for (int k = 1; k <= 28; k++) {
            float t = k / 28.f;
            V to = bars.at(s * .044f, -.042f, .047f);
            V next =
                base + (to - base) * t + (y * (.097f + .018f * s) + z * .056f - side * .018f) * sinf(pi * t);
            bool ferrule = k <= 3 || k == 8 || k == 18;
            float r = ferrule ? .0064f : .0041f;
            m.tube(last, next, r, r, ferrule ? (k == 8 ? kit.trim : alloy) : coal, ferrule ? 1 : 3, 10);
            last = next;
        }
    }
    // Rubber-isolated shift light, tucked behind the foam pad.
    V gauge = bars.at(0, .056f, .067f);
    m.box(gauge, x * .077f, rise * .018f, normal * .008f, ink, 3);
    for (float s : {-1.f, 1.f}) {
        V end = gauge + x * (s * .077f);
        m.tube(end - normal * .008f, end + normal * .008f, .018, .018, ink, 3, 16);
        bolt(end + normal * .008f, normal, .006);
        m.tube(fork + x * (.06f * s), gauge + x * (.06f * s), .008, .008, slate, 1);
    }
    for (int i = 0; i < 12; i++) {
        V p = gauge + x * ((i - 5.5f) * .011f) + normal * .009f;
        V light = i < 7 ? V{.19f, 1.f, .58f} : i < 10 ? V{1.f, .63f, .06f} : V{1.f, .12f, .045f};
        bool on = b.rpm > 1350 + i * 840;
        m.box(p, x * .004f, rise * .006f, normal * .001f, on ? light : slate, on ? 10 : 3);
    }
}

inline void machine(Mesh& m, Frame f, const Bike& b, Frame& bars) {
    const auto& kit = livery(b.kit);
    V x = f.x, y = f.y, z = f.z;
    auto a = [&](float u, float v, float w) { return f.at(u, v, w); };
    Frame rear = f, head = f.turn(barAngle(b));
    rear.o = a(0, b.rear, -.74);
    head.o = a(0, b.front, .74);
    wheel(m, rear, b, false);
    wheel(m, head, b, true);
    auto first = m.vertices.size();
    V fork = a(0, .79, .395), pivot = a(0, .135, -.105);
    bars = handlebars(b, f);
    V rearTop = a(0, .59, -.285), rearLow = a(0, .115f + b.rear * .26f, -.285);
    m.tube(rearLow, rearTop, .021, .021, alloy, 1, 14);
    m.tube(rearTop, rearTop - y * .244f, .038, .038, gold, 1, 14);
    m.tube(rearLow, rearLow + y * .048f, .057, .057, slate, 1, 14);
    m.tube(rearTop, rearTop - y * .037f, .058, .058, slate, 1, 14);
    V prev = rearLow + .053f * x;
    for (int i = 1; i <= 56; ++i) {
        V p =
            rearLow + (rearTop - rearLow) * (i / 56.f) + .053f * (x * cosf(i * pi / 4) + z * sinf(i * pi / 4));
        m.tube(prev, p, .009, .009, kit.trim, 2, 5);
        prev = p;
    }
    V block = a(0, .16, .087);
    // Intake, airbox and radiator sit behind the spars.
    m.box(a(0, .448, -.125), x * .119f, y * .12f, z * .122f, coal, 3);
    for (float s : {-1.f, 1.f}) {
        V side = x * s;
        V low = a(.126f * s, .305, -.128), back = a(.126f * s, .374, -.265);
        V high = a(.13f * s, .493, -.208), front = a(.13f * s, .466, .035);
        m.quad(low, back, high, front, slate, 3);
        m.tri(low, front, a(.121f * s, .289, -.015), ink, 3);
        m.tube(low, back, .009, .009, ink, 3, 8);
        m.tube(back, high, .009, .008, ink, 3, 8);
        for (int j = 0; j < 6; j++) {
            V p = back + side * .004f + z * (.031f + .022f * j) - y * (.011f + .007f * j);
            m.tube(p, p + y * (.039f + .012f * j) + z * .038f, .007, .005, coal, 3, 6);
        }
        for (V p : {low, back, high})
            m.tube(p, p + side * .006f, .008f, .008f, alloy, 1, 6);
        V support = a(.075f * s, .337f, .298f);
        m.tube(support, support - y * .082f - z * .027f, .023, .022, ink, 3, 10);
        m.tube(support - y * .082f - z * .027f, a(.095f * s, .174f, .171f), .021, .02, coal, 3, 10);
        m.tube(support - y * .023f, support - y * .034f, .025, .025, alloy, 1, 10);
    }
    m.tube(a(0, .42, -.143), a(0, .376, .113), .079, .067, dark, 3);
    m.box(a(0, .477, .266), x * .121f, y * .146f + z * .058f, z * .052f, steel, 1);
    for (int j = 0; j < 11; ++j)
        m.box(a(0, .35 + .025 * j, .275 + .01 * j), x * .119f, y * .008f, z * .058f, coal);
    m.box(a(0, .016, .087), x * .128f, y * .021f, z * .163f, steel, 1);
    m.box(a(0, .065, .265), x * .128f, y * .058f + z * .036f, z * .017f, alloy, 1);
    for (int i = -3; i <= 3; i++) {
        V g = a(.032 * i, .064, .282);
        m.tube(g - .033f * y - .02f * z, g + .029f * y + .018f * z, .007, .007, ink, 3, 8);
    }
    for (float s : {-1.f, 1.f}) {
        V rail = a(.117 * s, .028, -.079);
        m.tube(rail, rail + z * .301f, .019f, .019f, steel, 1, 10);
        for (int j = 0; j < 5; ++j) {
            V p = rail + z * (.018f + .063f * j);
            m.tube(p, p + x * (s * .025f), .007, .007, dark, 1, 6);
        }
    }
    m.tube(block - x * .113f, block + x * .113f, .14, .14, steel, 1, 16);
    for (int i = 0; i < 9; ++i)
        m.box(a(0, .25 + .022 * i, .075 + .008 * i), x * (i % 2 ? .09f : .097f), y * .011f, z * .092f,
              i % 2 ? steel : dark, 1);
    for (float s : {-1.f, 1.f}) {
        V side = s * x, barSide = s * head.x;
        V pin = rear.o + side * .086f, base = pivot + side * .091f;
        V arm = pin - base;
        V dir = normalize(arm), topArm = normalize(cross(x, arm));
        auto section = [&](float t, float u, float v) {
            float depth = .051f - .018f * t;
            return base + arm * t + side * (.024f * u) + topArm * (depth * v);
        };
        auto wall = [&](float u, float v, float U, float W, V tint) {
            m.quad(section(0, u, v), section(1, u, v), section(1, U, W), section(0, U, W), tint, 1);
        };
        wall(1, -.74, 1, .74, alloy);
        wall(-1, -.74, -1, .74, steel);
        for (float edge : {-1.f, 1.f}) {
            wall(1, edge * .74, .64, edge, steel * 1.27f);
            wall(.64, edge, -.64, edge, alloy);
            wall(-.64, edge, -1, edge * .74, steel);
        }
        m.quad(section(.14, 1.04, -.47), section(.81, 1.04, -.44), section(.87, 1.04, .42),
               section(.23, 1.04, .52), slate, 1);
        m.quad(section(.18, 1.09, -.23), section(.73, 1.09, -.23), section(.76, 1.09, .08),
               section(.21, 1.09, .08), kit.shadow, 2);
        V slider = pin - dir * .018f;
        m.box(slider, side * .027f, topArm * .034f, dir * .053f, steel, 1);
        m.box(slider + side * .028f, side * .002f, topArm * .018f, dir * .046f, dark, 1);
        for (int j = 0; j < 6; ++j) {
            V stamp = slider + dir * (.018f - .011f * j) + side * .028f + topArm * .027f;
            m.box(stamp, dir * .0015f, topArm * .004f, side * .001f, ivory);
        }
        m.tube(pin + side * .028f, pin + side * .038f, .026, .026, alloy, 1, 16);
        m.tube(pin + side * .038f, pin + side * .047f, .018, .018, ink, 1, 6);
        m.tube(pin + side * .047f, pin + side * .05f, .011, .011, steel, 1, 10);
        // The chain guide belongs on the drive side only. The other
        // side carries the floating caliper and a clipped hydraulic line.
        if (s < 0) {
            V guide = pin - dir * .109f + topArm * .049f;
            m.box(guide, dir * .058f, side * .021f, topArm * .031f, ink, 3);
            for (int j = 0; j < 3; ++j)
                m.box(guide + side * .022f + dir * ((j - 1) * .026f), dir * .008f, side * .001f, topArm * .018f,
                      slate, 2);
        } else {
            V caliper = pin - dir * .08f + topArm * .073f;
            m.box(caliper, dir * .048f, side * .026f, topArm * .031f, slate, 1);
            for (float q : {-1.f, 1.f}) {
                V cylinder = caliper + dir * (q * .024f);
                m.tube(cylinder, cylinder + side * .03f, .025, .024, steel, 1, 12);
                m.tube(cylinder + side * .03f, cylinder + side * .038f, .014, .012, dark, 1, 8);
            }
            m.tube(caliper, section(.18, .51, 1.11), .006, .005, coal, 3, 8);
            for (float t : {.26f, .66f})
                m.box(section(t, .56, 1.14), dir * .009f, side * .008f, topArm * .012f, steel, 1);
        }
        m.tube(base, a(.087 * s, .025, .227), .023, .022, steel, 1);
        m.tube(a(.087 * s, .025, .227), fork + side * .032f, .022, .038, alloy, 1);
        m.tube(base, fork + side * .045f, .04, .032, steel, 1);
        m.tube(base, a(.075 * s, .65, -.66), .017, .014, steel, 1);
        m.tube(a(.075 * s, .51, -.065), a(.075 * s, .65, -.66), .015, .015, steel, 1);
        m.tube(block + .097f * side, block + .139f * side, .105, .095, dark, 1, 18);
        m.tube(block + .139f * side, block + .142f * side, .065, .065, steel, 1, 18);
        V clutch = block + z * .065f - y * .008f;
        m.tube(clutch + .096f * side, clutch + .137f * side, .113, .106, steel, 1, 20);
        m.tube(clutch + .137f * side, clutch + .142f * side, .083, .082, slate, 1, 20);
        m.tube(clutch + .142f * side, clutch + .15f * side, .062, .057, steel, 1, 20);
        for (int j = 0; j < 8; ++j) {
            V spoke = y * cosf(pi * j / 4) + z * sinf(pi * j / 4);
            V fin = clutch + side * .143f;
            m.tube(fin + spoke * .055f, fin + spoke * .082f, .004, .002, alloy, 1, 6);
            V bolt = clutch + .094f * (y * cosf(pi * j / 4) + z * sinf(pi * j / 4));
            m.tube(bolt + side * .136f, bolt + side * .146f, .009, .009, ivory, 1, 6);
        }
        for (int j = -1; j <= 1; ++j)
            m.box(clutch + side * .151f + y * (j * .018f), x * .003f, y * .004f, z * .036f, dark, 1);
        m.box(a(.157 * s, .055, -.081), x * .063f, y * .014f, z * .036f, coal, 1);

        V tip = head.o + barSide * .084f, top = fork + barSide * .084f;
        m.tube(tip, top, .022, .023, alloy, 1);
        m.tube(top, top + normalize(tip - top) * .52f, .032, .031, gold, 1);
        m.tube(tip, tip + normalize(top - tip) * .201f, .042, .033, ivory, 2);
        m.tube(tip, tip + barSide * .012f, .042, .042, steel, 1);
        m.tube(fork, top, .034, .034, steel, 1);
        V shaft = normalize(top - tip);
        // The seals and collars stay on the upper fork. A bright steel
        // slider disappears into them as the wheel rises over a bump.
        V seal = top - shaft * .502f;
        m.tube(seal, seal - shaft * .029f, .038, .036, ink, 3, 16);
        m.tube(seal, seal + shaft * .009f, .039, .039, alloy, 1, 16);
        m.tube(tip + shaft * .177f, seal, .025, .025, ivory, 1, 18);
        for (float h : {.473f, .27f, .096f}) {
            V collar = top - shaft * h;
            m.tube(collar, collar + shaft * .018f, .036, .036, slate, 1);
        }
        V leading = normalize(cross(head.x, shaft));
        auto guard = [&](float t, float v, float lift = 0.f) {
            float arc = t * 1.79f, radius = .044f + lift;
            return tip + radius * (leading * cosf(arc) + barSide * sinf(arc)) +
                   shaft * (.019f + v * (.239f - .056f * t * t));
        };
        for (int j = -8; j < 8; j++) {
            float t = j * .125f, T = t + .125f;
            m.quad(guard(t, 0), guard(T, 0), guard(T, .53), guard(t, .53), kit.boot, 2);
            m.quad(guard(t, .53), guard(T, .53), guard(T, .81), guard(t, .81), kit.paint, 2);
            m.quad(guard(t, .81), guard(T, .81), guard(T, .91), guard(t, .91), kit.trim, 2);
            m.quad(guard(t, .91), guard(T, .91), guard(T, 1), guard(t, 1), ink, 2);
            m.tube(guard(t, 1), guard(T, 1), .002, .002, steel, 1, 5);
        }
        for (int j = 0; j < 3; j++) {
            float v = .086f + j * .121f;
            for (int k = 0; k < 8; k++) {
                float t = .14f + .1f * k, h = v + .01375f * k;
                m.quad(guard(t, h, .001), guard(t + .1, h + .01375, .001), guard(t + .1, h + .06375, .001),
                       guard(t, h + .05, .001), j == 0 ? kit.trim : ink, 2);
            }
        }
        V caliper = tip + shaft * .094f - head.z * .038f;
        m.box(caliper, barSide * .032f, shaft * .045f, head.z * .035f, dark, 1);
        if (s < 0)
            for (float d : {-.023f, .023f}) {
                V p = caliper + shaft * d;
                m.tube(p, p + barSide * .033f, .024f, .021f, steel, 1, 12);
                m.tube(p + barSide * .033f, p + barSide * .039f, .013, .011, alloy, 1, 6);
            }
        if (b.soilLoad > 0) {
            Deposits dirt{{s > 0 ? 811u : 421u}, b.soilLoad, b.wetness()};
            for (int j = 0; j < 16; j++) {
                float t = dirt.rng.range(-.75f, .8f), v = dirt.rng.range(.047f, .52f);
                V n = leading * cosf(1.79f * t) + barSide * sinf(1.79f * t);
                dirt.patch(m, guard(t, v), cross(shaft, n) * .012f, shaft * .021f, n, .008f);
            }
        }
        Frame grip = gripFrame(b, bars, s);
        V hose = tip + shaft * .127f - head.z * .046f;
        for (int j = 1; j <= 13; ++j) {
            float u = j / 13.f;
            V point = hose + (grip.at(.25 * s, .051, -.02) - hose) / (14 - j) +
                      head.z * (.021f * cosf(u * 2 * pi)) - .009f * barSide;
            m.tube(hose, point, .005, .005, coal, 3, 5);
            hose = point;
        }
        V elbow = bars.at(s * .185, .054, -.022);
        m.tube(bars.o, elbow, .018, .014, steel, 1);
        m.tube(elbow, grip.at(s * .4, .06, -.055), .014, .014, alloy, 1);
        m.tube(grip.at(s * .25, .06, -.034), grip.at(s * .4, .06, -.055), .021, .021, coal, 3);
        // Moulded radiator scoop. Its folded cheek carries the same
        // accent and team badge as the rider's gear and crossbar.
        auto scoop = [&](float t, float v, float lift = 0.f) {
            float curl = smooth(.67f, 1, t);
            float height = .436f - .048f * t + .035f * sinf(t * pi) + v * (.212f + .148f * t - .095f * curl);
            float depth = -.064f + .36f * t + v * (t * .107f - .039f);
            float width = .13f + .054f * sinf(t * 2.46f) - .027f * v + .009f * sinf(pi * v);
            return a(s * (width + lift), height, depth);
        };
        for (int i = 0; i < 12; i++) {
            float t = i / 12.f, T = t + 1 / 12.f;
            for (int j = 0; j < 8; j++) {
                float v = j / 8.f, W = v + .125f;
                V color = j == 0 ? kit.shadow : kit.paint;
                m.quad(scoop(t, v), scoop(t, W), scoop(T, W), scoop(T, v), color, 2);
                if (i == 11 || i == 0) {
                    float edge = i ? 1.f : 0.f;
                    m.quad(scoop(edge, v), scoop(edge, W), scoop(edge, W, -.024), scoop(edge, v, -.024),
                           kit.shadow, 2);
                }
            }
            m.quad(scoop(t, 0), scoop(T, 0), scoop(T, 0, -.022), scoop(t, 0, -.022), ink, 3);
            m.quad(scoop(t, 1), scoop(T, 1), scoop(T, 1, -.084), scoop(t, 1, -.084), kit.paint, 2);
            float a = .25f + .35f * t, b = .25f + .35f * T;
            m.quad(scoop(t, a, .002), scoop(T, b, .002), scoop(T, b + .216, .002), scoop(t, a + .216, .002),
                   ink, 2);
            m.quad(scoop(t, a + .23, .002), scoop(T, b + .23, .002), scoop(T, b + .307, .002),
                   scoop(t, a + .307, .002), kit.trim, 2);
        }
        for (float t : {.17f, .92f}) {
            V fastener = scoop(t, .875);
            m.tube(fastener, fastener + side * .007f, .008, .008, alloy, 1, 10);
            m.tube(fastener + side * .007f, fastener + side * .008f, .004, .004, coal, 3, 6);
        }
        V badge = scoop(.755, .618, .006);
        insignia(m, kit, badge, s * .125f * (scoop(.99, .70) - scoop(.51, .52)),
                 .147f * (scoop(.755, .84) - scoop(.755, .39)));
        for (int j = 0; j < 4; j++) {
            float v = .113f + j * .074f;
            V a = scoop(.693f, v, .003), d = scoop(.942f, v + .076f, .003);
            m.tube(a, d, .007f, .004f, ink, 3, 8);
            m.tube(a + y * .006f, d + y * .003f, .002, .001, kit.trim, 2, 5);
        }
        // Wraparound side cover, recessed fasteners and an inset race panel.
        V p = a(.144 * s, .495, -.289);
        auto panel = [&](float u, float v, float depth = 0) -> V { return p + z * u + y * v + side * depth; };
        V tail = panel(-.38, .157, -.038), shoulder = panel(.19, .106), lower = panel(.137, -.09),
          corner = panel(-.152, -.062), sill = panel(-.25, .011);
        m.quad(tail, shoulder, lower, sill, ink, 2);
        m.tri(lower, corner, sill, ink, 2);
        V back = panel(-.194, .095), upper = panel(.15, .078), end = panel(.112, -.069),
          foot = panel(-.14, -.044);
        m.quad(back + side * .001f, upper + side * .001f, end + side * .001f, foot + side * .001f, kit.plate,
               2);
        m.tri(tail, back, foot, kit.paint, 2);
        m.tri(tail, back, shoulder, kit.paint, 2);
        m.tri(tail, foot, sill, kit.shadow, 2);
        m.quad(back + side * .002f, upper + side * .002f, panel(.153, .093, .002), panel(-.214, .115, .002),
               kit.trim, 2);
        for (int k = 0; k < 3; k++) {
            float u = -.174f + .023f * k;
            m.quad(panel(u, .095, .003), panel(u + .012, .095, .003), panel(u + .069, -.042, .003),
                   panel(u + .056, -.042, .003), k == 2 ? kit.paint : kit.legend);
        }
        if (b.damage > 0) {
            // Tapered gouges cross the number and catch the exposed
            // plastic underneath. Positions stay fixed in part space.
            RNG paint{s > 0 ? 391u : 230u};
            for (int j = 0; j < 13; ++j) {
                float u = paint.range(-.12f, .055f), v = paint.range(-.023f, .067f);
                V mark = panel(u, v, .0055f);
                V scrape = z * paint.range(.044f, .093f) + y * paint.range(-.034f, -.013f);
                V width = y * paint.range(.001f, .004f) * sqrtf(b.damage);
                V end = mark + scrape * sqrtf(b.damage);
                m.tri(mark, mark + width, end, j % 3 ? dark : kit.shadow, 3);
                m.tri(mark, end, mark - width * .48f, alloy, 2);
            }
        }
        digits(m, p + side * .004f + z * .019f + y * .009f, s * z * .081f, .062f * y, kit.legend);
        for (V fix : {panel(.135, .067), panel(-.134, -.032), panel(.101, -.055)}) {
            m.tube(fix, fix + side * .005f, .008, .007, steel, 1, 10);
            m.tube(fix + side * .005f, fix + side * .006f, .004, .004, ink, 3, 6);
        }
        m.tube(base, base + side * .066f, .026, .022, slate, 1, 12);
        m.tube(base + side * .066f, base + side * .073f, .015, .014, alloy, 1, 6);
        for (int j = 0; j < 4; ++j) {
            V pos = base + arm * (.53f + j * .045f) + side * .03f;
            m.box(pos, side * .002f, topArm * .011f + dir * .008f, dir * .007f, j == 0 ? kit.trim : ivory);
        }
    }
    chain(m, rear, pivot, b.rearAngle);
    // Swept header leaving the cylinder and curling past the crankcase.
    V pipe = a(.026, .317, .216);
    for (V next :
         {a(.039, .306, .328), a(.076, .278, .38), a(.129, .229, .388), a(.158, .204, .344), a(.161, .205, .28),
          a(.129, .296, .043), a(.108, .314, -.16), a(.109, .318, -.318), a(.148, .414, -.49)}) {
        V d = normalize(next - pipe);
        m.tube(pipe - .008f * d, next + .008f * d, .027, .027, gold * .77f, 1, 10);
        m.tube(pipe, pipe + .009f * d, .029, .029, steel, 1, 14);
        m.tube(pipe + .009f * d, pipe + .021f * d, .0275, .0275, {.41, .36, .53}, 1, 14);
        pipe = next;
    }
    V end = a(.148, .538, -.85);
    V axis = normalize(end - pipe);
    m.tube(pipe, pipe + axis * .074f, .033, .061, steel, 1, 16);
    m.tube(pipe + axis * .074f, end, .061, .057, alloy, 1, 16);
    for (float h : {.093f, .142f, .33f}) {
        V band = pipe + axis * h;
        float r = .065f - h * .013f;
        m.tube(band, band + axis * .014f, r, r, slate, 1, 16);
    }
    V mount = pipe + axis * .241f + x * .059f;
    V across = normalize(cross(x, axis));
    m.box(mount, x * .002f, across * .027f, axis * .065f, ink, 1);
    insignia(m, kit, mount + x * .003f, -axis * .042f, across * .018f);
    for (float s : {1.f, -1.f}) {
        V p = mount + s * axis * .057f;
        m.tube(p, p + x * .004f, .004, .004, steel, 1, 6);
    }
    for (int j = 0; j < 3; ++j) {
        V p = end - axis * (.028f + j * .013f);
        m.tube(p, p + axis * .006f, .059, .059, j == 1 ? kit.trim : ink, 1, 24);
    }
    V lip = end + axis * .041f;
    m.tube(end, lip, .059, .036, slate, 1, 24);
    m.tube(lip, lip + axis * .016f, .036, .038, alloy, 1, 24);
    m.tube(lip + axis * .016f, lip + axis * .017f, .031, .031, coal, 3, 24);
    V vertical = normalize(cross(x, axis));
    for (int j = 0; j < 8; ++j) {
        V screw = end + .05f * (x * cosf(j * pi / 4) + vertical * sinf(j * pi / 4));
        m.tube(screw, screw + axis * .014f, .004, .004, alloy, 1, 6);
    }
    m.tube(end - axis * .076f, end - axis * .074f, .061, .061, gold, 1, 20);
    m.tube(end - axis * .12f, a(.087, .662, -.651), .017, .014, slate, 1, 10);
    // Tapered splash flap, relief ribs and a retaining strip sit above
    // the rear tyre. Mud cakes along the folded bottom lip first.
    auto flap = [&](float u, float t, float lift = 0.f) {
        float w = .064f + .023f * t;
        return a(w * u, .478f + .207f * t + .021f * u * u * (1 - t),
                 -.815f + .077f * t + .012f * u * u - .014f * sinf(t * pi) - lift);
    };
    for (int i = -6; i < 6; i++) {
        float u = i / 6.f, v = (i + 1) / 6.f;
        for (int j = 0; j < 8; j++) {
            float h = j / 8.f, k = h + .125f;
            m.quad(flap(u, h), flap(v, h), flap(v, k), flap(u, k), j == 7 ? slate : coal, 3);
            if (i % 2 == 0)
                m.tube(flap(u, h), flap(u, k), .003f, .003f, dark, 3, 5);
        }
        m.quad(flap(u, 0), flap(v, 0), flap(v, .041, .002), flap(u, .041, .002), ink, 3);
    }
    for (float s : {-1.f, 1.f}) {
        m.tube(a(.088 * s, .652, -.652), a(.075 * s, .709, -.848), .012, .008, slate, 3, 8);
        V p = flap(.68f * s, .94f);
        m.tube(p, p - z * .008f, .009f, .009f, alloy, 1, 6);
        m.tube(p - z * .008f, p - z * .009f, .004f, .004f, coal, 3, 6);
        m.tube(a(.032 * s, .704, -.979), a(.041 * s, .673, -.791), .005, .007, ink, 3, 8);
    }
    if (b.soilLoad > 0) {
        Deposits dirt{{7821}, b.soilLoad, b.wetness()};
        for (int j = 0; j < 38; j++) {
            float t = dirt.rng.unit();
            V p = flap(dirt.rng.range(-.87f, .87f), t * t, .002);
            dirt.patch(m, p, x * .016f, (y + .26f * z) * .021f, -z, .012f);
        }
    }
    // Foam crossbar pad, end caps, clamp and the hydraulic lines seen
    // between the gloves from the rider's seat.
    finishPart(m, first, f, .73f);
    first = m.vertices.size();
    auto pad = [&](float u) { return bars.at(u, .048f, -.024f); };
    m.tube(pad(-.187f), pad(.187f), .009, .009, steel, 1, 12);
    m.tube(pad(-.128f), pad(.128f), .04, .04, ink, 3, 28);
    for (float s : {-1.f, 1.f}) {
        m.tube(pad(.118f * s), pad(.128f * s), .041, .041, kit.trim, 2, 24);
        m.tube(pad(.128f * s), pad(.134f * s), .04, .036, coal, 3, 24);
        V clamp = bars.at(s * .06, -.018, 0);
        m.box(clamp, bars.x * .017f, y * .038f, bars.z * .024f, slate, 1);
        auto patch = [&](float d, float t, float lift = 0.f) {
            return pad(s * d) + (.041f + lift) * (y * sinf(t) - bars.z * cosf(t));
        };
        // Wrap the slash or crest transfer around the foam. This keeps
        // the lower edges from hovering over the pad in helmet view.
        for (int i = 0; i < 16; i++) {
            float t = .04f + i * .083f, next = t + .083f;
            for (int j = 0; j < 3; j++) {
                auto stripe = [&](float u, float w) {
                    float d = .025f + .026f * j + .013f * u;
                    if (kit.mark == Livery::Ridge)
                        d += .009f * fabsf(u - .53f);
                    return patch(d + w, u);
                };
                V dye = j == 0 ? kit.trim : j == 1 ? kit.paint : kit.mark == Livery::Crown ? kit.trim : ivory;
                m.quad(stripe(t, 0), stripe(next, 0), stripe(next, .014), stripe(t, .014), dye, 3);
            }
        }
        // Cover seam, piping and individual stitches.
        m.tube(patch(.004f, 1.46f), patch(.115f, 1.46f), .0016, .0016, slate, 3, 6);
        for (int i = 0; i < 14; i++) {
            float v = .002f + .008f * i;
            m.tube(patch(v, 1.46f, .0017), patch(v + .004f, 1.46f, .0017), .00055, .00055, ivory, 0, 5);
        }
        for (float u : {.108f, .113f})
            m.tube(pad(s * u), pad(s * (u + .002f)), .0405, .0405, slate, 3, 32);
    }
    V logo = pad(0) + (y - bars.z) * .0295f;
    if (kit.mark == Livery::Slash)
        digits(m, logo, bars.x * .022f, (y + bars.z) * .011f, ivory);
    else
        insignia(m, kit, logo, bars.x * .023f, (y + bars.z) * .011f);
    cockpit(m, bars, fork, b);
    finishPart(m, first, bars, .52f);
    first = m.vertices.size();
    // Continuous tapered, crowned plastic and seat sections.
    struct Station {
        float u, v, w, t;
        V color;
    };
    auto shell = [&](Frame q, std::initializer_list<Station> profile) {
        Station last = *profile.begin();
        auto lip = [&](Station i, float s, float dh) { return q.at(s * i.w, i.v + dh, i.u); };
        for (auto k = profile.begin() + 1; k != profile.end(); ++k) {
            auto i = last, j = *k;
            for (float s : {-1.f, 1.f}) {
                m.quad(lip(i, s, 0), lip(j, s, 0), lip(j, 0, .019), lip(i, 0, .019), i.color, 2);
                m.quad(lip(i, s, 0), lip(j, s, 0), lip(j, s * .85, -j.t), lip(i, s * .85, -i.t),
                       i.color * .74f);
            }
            m.quad(lip(i, .85, -i.t), lip(j, .85, -j.t), lip(j, -.85, -j.t), lip(i, -.85, -i.t), coal);
            last = j;
        }
    };
    shell(f, {{-1.068, .748, .057, .006, kit.trim},
              {-.923, .741, .099, .032, kit.paint},
              {-.67, .692, .111, .064, kit.paint},
              {-.272, .604, .11, .09, kit.paint},
              {.295, .633, .093, .126, kit.paint}});
    shell(f, {{-.72, .694, .086, .018, coal},
              {-.437, .676, .109, .104, dark},
              {-.117, .644, .108, .098, coal},
              {.107, .666, .089, .104, dark},
              {.27, .752, .071, .067, coal}});
    for (int i = 0; i < 7; i++) {
        float q = -.64f + i * .06f;
        float seat = .708f - (q + .64f) * .084f;
        V mid = a(0, seat, q);
        for (float s : {1.f, -1.f})
            m.tube(mid, a(.089 * s, seat - .015, q + .012), .006, .006, i < 2 ? kit.paint : slate, 3, 8);
    }
    for (float s : {1.f, -1.f}) {
        V p = a(.045 * s, .758, -1.033);
        V q = a(.078 * s, .746, -.92);
        V r = a(.086 * s, .698, -.674);
        m.quad(p, q, r, r - x * s * .026f, ink);
        m.tri(p - x * s * .014f, p, r - x * s * .026f, ivory);
    }
    m.tube(a(0, .739, .224), a(0, .763, .224), .037, .038, ink, 3, 18);
    m.tube(a(0, .763, .224), a(0, .775, .224), .029, .028, gold, 1, 12);
    V cap = a(0, .777f, .224f);
    m.tube(cap - y * .009f, cap, .039, .039, slate, 1, 28);
    m.tube(cap, cap + y * .006f, .034, .032, gold, 1, 28);
    for (int j = 0; j < 12; ++j) {
        float angle = j * pi / 6;
        V r = x * cosf(angle) + z * sinf(angle);
        m.box(cap + .036f * r, r * .006f, y * .008f, cross(y, r) * .005f, coal, 3);
    }
    m.tube(cap + y * .006f, cap + y * .017f, .009, .008, steel, 1, 12);
    V vent = cap + y * .016f;
    for (int j = 1; j <= 15; j++) {
        float t = j / 15.f;
        V q = cap + y * (.016f + .046f * sinf(pi * t)) + z * (.15f * t) + x * (.044f * sinf(pi * t));
        m.tube(vent, q, .004, .004, coal, 3, 9);
        vent = q;
    }
    finishPart(m, first, f, .73f);
    first = m.vertices.size();
    head.o = fork;
    // Crown and curved leading edge of the front mudguard.
    auto fender = [&](float t, float u) {
        float w = .102f - .04f * t + .011f * sinf(4 * t);
        float h = -.143f + .044f * sinf(pi * t) - .021f * t - .16f * powf(1 - t, 9.f);
        float q = .69f * t - .06f - .061f * u * u * smooth(.72f, 1.f, t);
        return head.at(w * u, h - .028f * u * u + .006f * cosf(6 * u), q);
    };
    for (int i = 0; i < 24; i++)
        for (int j = -10; j < 10; j++) {
            float t = i / 24.f, T = (i + 1) / 24.f, u = j * .1f, U = (j + 1) * .1f;
            V a = fender(t, u), b = fender(T, u), c = fender(T, U), d = fender(t, U);
            int k = j >= 0 ? j : -1 - j;
            V tint = k == 9                      ? kit.shadow
                     : k == 7 && i > 8 && i < 22 ? ivory
                     : k == 6 && i > 5 && i < 21 ? ink
                     : k < 2                     ? kit.trim
                                                 : kit.paint;
            m.quad(a, b, c, d, tint, 2);
            if (i == 23)
                m.quad(b, c, c - .01f * y, b - .01f * y, kit.shadow, 2);
            if (k == 9) {
                if (j > 0) {
                    a = d;
                    b = c;
                }
                m.quad(a, b, b - .014f * y, a - .014f * y, kit.shadow, 2);
            }
        }
    if (b.soilLoad > 0) {
        Deposits dirt{{961}, b.soilLoad, b.wetness()};
        for (int j = 0; j < 32; j++) {
            float t = dirt.rng.range(.23f, .85f), s = (j % 2 ? 1.f : -1.f) * dirt.rng.range(.61f, .97f);
            dirt.patch(m, fender(t, s) - y * .003f, head.x * .014f, head.z * .024f, -y, .015f);
        }
    }
    finishPart(m, first, head, .88f);
}

inline void helmet(Mesh& m, Frame f, const Livery& kit) {
    auto p = [&](float x, float y, float z) { return f.at(x, y, z); };
    V x = f.x, y = f.y, z = f.z;
    V shellColor = kit.mark == Livery::Crown ? kit.paint : ivory;
    f.oval(m, f.o, .136, .151, .161, shellColor, 2);
    f.oval(m, p(0, -.068, .009), .129, .085, .146, ink, 3);
    f.oval(m, p(0, .076, -.004), .126, .083, .151, kit.paint, 2);
    f.oval(m, p(0, .007, -.007), .141, .034, .16, ink);
    // A swept, continuous lens sits in a deep rubber seal. Recess the
    // machine-cut bridge over the nose instead of intersecting the chin.
    auto lens = [&](float u, float v, float offset) {
        float w = 1 - .054f * v * v;
        float arc = u * 1.36f;
        float nose = .027f * smooth(.24f, 0, fabsf(u)) * smooth(-.22f, -1.f, v);
        float h = .008f + v * (.057f - .017f * u * u) + nose;
        return p((.147f + offset) * sinf(arc) * w, h, .052f + (.148f + offset) * cosf(arc) * w);
    };
    constexpr int steps = 48;
    constexpr int rows = 14;
    for (int j = 0; j <= steps; j++) {
        float u = (j * 2.f / steps - 1) * .9f;
        for (int k = 0; k <= rows; k++) {
            float v = (k * 2.f / rows - 1) * .84f;
            V normal = normalize(cross(lens(u + .001f, v, 0) - lens(u - .001f, v, 0),
                                       lens(u, v + .001f, 0) - lens(u, v - .001f, 0)));
            V tint = kit.lens * (.81f + .15f * cosf(u * 6) + v * .21f);
            unsigned n = m.point(lens(u, v, 0), normal, tint, 8);
            if (k && j) {
                m.face(n - rows - 2, n - rows - 1, n);
                m.face(n - rows - 2, n, n - 1);
            }
        }
    }
    for (int j = 0; j < steps; ++j) {
        float u = j * 2.f / steps - 1, v = (j + 1) * 2.f / steps - 1;
        for (float side : {-1.f, 1.f}) {
            V a = lens(u, side, 0), b = lens(v, side, 0);
            m.quad(a, b, lens(v * .9f, side * .84f, 0), lens(u * .9f, side * .84f, 0), ink, 3);
            m.quad(a, b, lens(v, side, -.053f), lens(u, side, -.053f), coal, 3);
            m.tube(a, b, .0025, .0025, kit.trim, 2, 6);
        }
    }
    for (float s : {-1.f, 1.f}) {
        for (int k = 0; k < rows; k++) {
            float v = k * 2.f / rows - 1, t = (k + 1) * 2.f / rows - 1;
            m.quad(lens(s, v, 0), lens(s, t, 0), lens(s * .9f, t * .84f, 0), lens(s * .9f, v * .84f, 0), ink,
                   3);
            m.quad(lens(s, v, 0), lens(s, t, 0), lens(s, t, -.025), lens(s, v, -.025), slate, 3);
        }
    }
    // Curved peak sweeps down from the centre to the temple fasteners.
    auto visor = [&](float u, float t, float rise) {
        float edge = fabsf(u);
        float nose = .268f - .053f * edge * edge;
        return p(u * (.133f - .016f * t), .113f - .019f * t - .035f * edge * edge + rise,
                 .039f + (nose - .039f) * t);
    };
    for (int i = -12; i < 12; ++i) {
        float u = i / 12.f, v = (i + 1) / 12.f;
        for (int j = 0; j < 8; ++j) {
            float t = j / 8.f, next = t + .125f;
            float band = fabsf((u + v) * .5f);
            V dye = band > .82f ? ink : band > .65f ? kit.legend : band < .2f ? kit.trim : kit.paint;
            if (j < 3 && band > .27f && band < .56f)
                dye = coal;
            if (kit.mark == Livery::Crown && j == 7)
                dye = kit.trim;
            m.quad(visor(u, t, 0), visor(v, t, 0), visor(v, next, 0), visor(u, next, 0), dye, 2);
            m.quad(visor(u, t, -.008f), visor(v, t, -.008f), visor(v, next, -.008f), visor(u, next, -.008f),
                   coal);
        }
        m.quad(visor(u, 1, 0), visor(v, 1, 0), visor(v, 1, -.008f), visor(u, 1, -.008f), kit.trim);
        if (i == -12 || i == 11) {
            float side = i < 0 ? -1 : 1;
            for (int j = 0; j < 8; ++j) {
                float t = j / 8.f;
                m.quad(visor(side, t, 0), visor(side, t, -.008), visor(side, t + .125, -.008),
                       visor(side, t + .125, 0), kit.trim, 2);
            }
        }
    }
    // Paint ribbons across the crown and around the curved goggle strap.
    for (float s : {-1.f, 1.f}) {
        auto shell = [&](float a, float h) {
            float r = cosf(h);
            return p(s * .129f * r * sinf(a), .076f + .085f * sinf(h), -.004f - .154f * r * cosf(a));
        };
        auto strap = [&](float a, float h) {
            return p(s * .143f * sinf(a), .006f + h, -.007f - .163f * cosf(a));
        };
        for (int j = 0; j < 32; j++) {
            float a = j * .053f, b = a + .053f;
            auto ribbon = [&](float t) {
                if (kit.mark == Livery::Ridge)
                    return .18f + .74f * fabsf(cosf(t * 3.1f));
                if (kit.mark == Livery::Crown)
                    return .49f - .35f * cosf(t * 2.2f);
                return .63f - .54f * sinf(t * 2.9f);
            };
            float u = ribbon(a), v = ribbon(b);
            for (float d : {0.f, .11f, .34f}) {
                float e = d == 0 ? .11f : d < .3f ? .34f : .4f;
                m.quad(shell(a, u + d), shell(b, v + d), shell(b, v + e), shell(a, u + e),
                       d == 0    ? (kit.mark == Livery::Slash ? ivory : kit.trim)
                       : d < .3f ? ink
                                 : kit.trim,
                       2);
            }
            m.quad(strap(a, -.017), strap(b, -.017), strap(b, .017), strap(a, .017), j % 5 == 0 ? slate : ink,
                   3);
            m.quad(strap(a, -.022), strap(b, -.022), strap(b, -.017), strap(a, -.017), kit.trim);
        }
    }
    // Raised, tapered vent housings follow the moulded crown.
    for (float side : {-1.f, 1.f}) {
        auto rib = [&](float t, float w, float height) {
            float offset = .335f + .061f * sinf(pi * t) + w;
            float r = sqrtf(1 - offset * offset);
            float a = -1.1f + 2.2f * t;
            return p(.126f * offset * side, .076f + (.084f + height) * r * cosf(a),
                     -.004f + (.153f + height) * r * sinf(a));
        };
        for (int j = 0; j < 32; j++) {
            float a = j / 32.f, b = (j + 1) / 32.f;
            float ha = .005f + .003f * sinf(pi * a), hb = .005f + .003f * sinf(pi * b);
            m.quad(rib(a, -.069, ha), rib(b, -.069, hb), rib(b, .069, hb), rib(a, .069, ha),
                   j < 13 ? kit.trim : ink, 2);
            for (float k : {-1.f, 1.f})
                m.quad(rib(a, .069 * k, ha), rib(b, .069 * k, hb), rib(b, .119 * k, -.004),
                       rib(a, .119 * k, -.004), j % 6 == 0 ? kit.shadow : kit.paint, 2);
        }
        for (float t : {0.f, 1.f})
            m.quad(rib(t, -.069, .005), rib(t, .069, .005), rib(t, .119, -.004), rib(t, -.119, -.004), ink, 3);
        auto vent = [&](float t, float h, float offset) {
            float height = (h - .076f) / .083f;
            float mainR = sqrtf(1 - h * h / (.151f * .151f));
            float topR = sqrtf(1 - height * height);
            float w = std::max(.136f * mainR, .126f * topR);
            float d = std::max(.161f * mainR, .004f + .151f * topR);
            return p(side * (w + offset) * sinf(t), h, -(d + offset) * cosf(t));
        };
        for (int j = 0; j < 3; ++j) {
            float h = .03f + .013f * j;
            for (int k = 0; k < 7; ++k) {
                float a = .203f + .054f * k + .029f * j, b = a + .055f;
                m.quad(vent(a, h, .002), vent(b, h, .002), vent(b, h + .009, .003), vent(a, h + .009, .003),
                       coal, 3);
                m.quad(vent(a, h + .006, .006), vent(b, h + .006, .006), vent(b, h + .011, .001),
                       vent(a, h + .011, .001), slate, 2);
            }
        }
    }
    // The team clasp and lower neck gasket face the chase camera.
    m.box(p(0, .005, -.172), x * .042f, y * .019f, z * .004f, ink, 3);
    insignia(m, kit, p(0, .005, -.177), x * .027f, y * .014f);
    for (float s : {-1.f, 1.f}) {
        V l = x * s;
        m.box(p(.039f * s, .005, -.175), l * .002f, y * .019f, z * .002f, kit.trim, 2);
        for (int j = 0; j < 14; ++j) {
            float t = j * .103f, next = t + .103f;
            auto band = [&](float a, float v) {
                return p(s * (.134f + .004f * v) * sinf(a), -.054f + .013f * v, -(.154f + .004f * v) * cosf(a));
            };
            m.quad(band(t, 0), band(next, 0), band(next, 1), band(t, 1), j < 10 ? kit.paint : ink, 2);
            m.tube(band(t, 0), band(next, 0), .002, .002, kit.trim, 2, 5);
        }
        // Tapered chin guard. Slanted ribs around the mouth vent feed
        // into a broad cheek panel and a two-layer wraparound lower lip.
        auto chin = [&](float t, float v, float offset = 0.f) {
            float arc = t * 1.69f;
            float cut = smooth(.48f, .86f, t);
            float width = .124f + .009f * v - .007f * cut;
            float h = -.129f + .084f * v + .022f * t + .016f * cut * v;
            float depth = .045f + .159f * cosf(arc) + .009f * v;
            return p(s * (width + offset) * sinf(arc), h, depth + offset * cosf(arc));
        };
        for (int j = 0; j < 24; ++j) {
            float a = j / 24.f, b = (j + 1) / 24.f;
            auto band = [&](float low, float high, V color, float mat) {
                m.quad(chin(a, low), chin(b, low), chin(b, high), chin(a, high), color, mat);
            };
            band(0, .116, ink, 3);
            band(.116, .195, kit.trim, 2);
            band(.195, .78, j < 6 ? ink : shellColor, 2);
            band(.78, 1, j < 6 ? slate : shellColor, 2);
            m.quad(chin(a, 0), chin(b, 0), chin(b, .04, -.026), chin(a, .04, -.026), coal, 3);
            m.quad(chin(a, 1), chin(b, 1), chin(b, .86, -.031), chin(a, .86, -.031), ink, 3);
            if (j < 6 && j % 2 == 1)
                m.quad(chin(a, .178, .002), chin(b, .178, .002), chin(b + .022, .81, .002),
                       chin(a + .022, .81, .002), slate, 2);
            if (j >= 6 && j <= 20) {
                auto accent = [&](float t, float w) { return chin(t, .232f + .45f * (t - .25f) + w, .0014f); };
                m.quad(accent(a, 0), accent(b, 0), accent(b, .135), accent(a, .135), kit.paint, 2);
                m.quad(accent(a, .135), accent(b, .135), accent(b, .20), accent(a, .20), kit.trim, 2);
                if (j > 8 && j < 18)
                    m.quad(accent(a, .25), accent(b, .25), accent(b, .375), accent(a, .375), ink, 3);
            }
        }
        m.box(p(.14 * s, .006, .015), l * .006f, y * .022f, z * .055f, kit.trim, 2);
        m.box(p(.148 * s, .006, .021), l * .002f, y * .016f, z * .039f, ink, 3);
        insignia(m, kit, p(.151 * s, .006, .021), z * s * .031f, y * .012f);
        m.tube(p(.12 * s, .066, .054), p(.14 * s, .066, .054), .018, .018, kit.trim, 2, 16);
        m.tube(p(.14 * s, .066, .054), p(.144 * s, .066, .054), .012, .012, steel, 1, 12);
        m.tube(p(.144 * s, .066, .054), p(.146 * s, .066, .054), .006, .006, ink, 3, 6);
        m.tube(p(.119 * s, .077, .061), p(.108 * s, .067, .162), .013, .009, ink, 2, 10);
    }
}

inline const Mesh& helmetMesh(int kit) {
    auto build = [](int index) {
        Mesh part;
        helmet(part, identity, livery(index));
        finishPart(part, 0, identity, .22f);
        return part;
    };
    static const Mesh heads[] = {build(0), build(1), build(2)};
    return heads[kitIndex(kit)];
}

// Flexible materials use the normal rider lighting with separate roughness,
// stitching and local wear in the surface shader.
inline void glove(Mesh& m, const Bike& b, Frame bars, V hand, V forearm, float side) {
    const auto& kit = livery(b.kit);
    auto first = m.vertices.size();
    // Rotate the right glove around the grip as the throttle rolls open.
    float throttle = b.throttle;
    Frame g = bars.lift(b.crashed ? 0 : .14f + (side > 0 ? .34f * throttle : .04f));
    g.o = hand;
    V x = g.x * side, y = g.y, z = g.z;
    auto p = [&](float a, float h, float d) { return hand + x * a + y * h + z * d; };
    const V hide = {.122, .128, .144}, oxy = b.kit == 2 ? kit.trim : kit.paint, palm = {.26, .222, .185};
    // Palm, thenar pad and wrapped thumb under the bar.
    m.ellipsoid(p(0, .012f, -.009f), x * .055f, y * .036f, z * .047f, hide, leather, 22, 12);
    m.ellipsoid(p(-.036f, .002f, -.022f), x * .024f, y * .03f, z * .032f, oxy, leather);
    V joint = p(-.052f, -.023f, -.001f);
    m.tube(p(-.041f, .01f, -.029f), joint, .021, .016, hide, leather, 12);
    m.tube(joint, p(-.032f, -.034f, .026f), .016, .013, palm, leather, 12);
    // Separate proximal, middle and distal segments curve around the grip.
    // The inner pair straighten onto the lever under braking.
    for (int j = 0; j < 4; ++j) {
        float a = (j - 1.5f) * .023f, w = j == 3 ? .0099f : .0118f;
        float k = .047f - .0031f * std::abs(j - 1) - .004f * (j == 3);
        float open = !b.crashed && side > 0 && j < 2 ? b.brake : 0.f;
        V base = p(a, k, .003f), middle = p(a, k * .69f + .009f * open, .032f),
          tip = p(a, .005f + .03f * open, .041f + .012f * open),
          nail = p(a, -.02f + .032f * open, .026f + .025f * open);
        m.tube(base, middle, w * 1.13f, w, oxy, leather, 10);
        m.tube(middle, tip, w, w * .96f, hide, leather, 10);
        m.tube(tip, nail, w * .96f, w * .83f, palm, leather, 10);
        for (V v : {middle, tip, nail})
            m.ellipsoid(v, x * w, y * w, z * w, hide, leather, 10, 6);
        // Split knuckle armour, perforated backs and inset pull stripes.
        m.ellipsoid(base - z * .005f, x * w, y * .0115f, z * .024f, oxy, leather, 14, 8);
        m.ellipsoid(base - z * .005f + y * .006f, x * (w * .86f), y * .008f, z * .017f, hide, 3, 14, 8);
        for (int n = -1; n <= 1; n++)
            m.ellipsoid(base + y * .0134f + z * (.007f * n - .005f), x * .005f, y * .0016f, z * .0016f, slate,
                        3, 8, 4);
        m.tube(base - z * .017f, base - z * .031f - y * .006f, .003, .002, j < 2 ? ivory : kit.trim, textile,
               7);
    }
    // Reinforced cuff wraps the wrist. Its tab, contrasting stitching
    // and narrow gussets should remain visible in the helmet view.
    V r = normalize(forearm);
    V top = y - r * dot(r, y);
    if (dot(top, top) < .001f)
        top = z - r * dot(r, z);
    top = normalize(top);
    V across = normalize(cross(r, top)) * side;
    V wrist = hand - r * .067f;
    m.tube(hand - r * .099f, hand - r * .028f, .050, .044, hide, leather, 20);
    m.tube(hand - r * .093f, hand - r * .084f, .052, .052, oxy, leather, 20);
    m.tube(hand - r * .079f, hand - r * .052f, .052, .05, slate, leather, 20);
    // A curved, stitched hook-and-loop fastener follows the cuff.
    auto tab = [&](float a, float v, float offset = 0.f) {
        return wrist + r * v + (top * cosf(a) + across * sinf(a)) * (.0525f - .075f * v + offset);
    };
    for (int i = -8; i < 8; i++) {
        float a = i * .082f, da = .082f;
        m.quad(tab(a, -.013), tab(a + da, -.013), tab(a + da, .013), tab(a, .013), hide, leather);
        for (float s : {-1.f, 1.f})
            m.tube(tab(a, s * .011f, .0003), tab(a + da * .7f, s * .011f, .0003), .00056, .00056, slate,
                   textile, 5);
    }
    if (kit.mark != Livery::Slash)
        insignia(m, kit, tab(0, 0, .001), across * .02f, r * .009f);
    else
        for (int i = -1; i <= 1; i++) {
            float a = i * .205f;
            m.quad(tab(a - .137f, -.008f, .0007), tab(a - .015f, -.008f, .0007), tab(a + .137f, .008f, .0007),
                   tab(a + .015f, .008f, .0007), i < 1 ? ivory : kit.trim, textile);
        }
    for (float sign : {-1.f, 1.f}) {
        auto piping = [&](float angle) {
            return hand - r * .028f + (top * cosf(angle) + across * sinf(angle)) * .044f;
        };
        for (int j = 1; j <= 9; j++)
            m.tube(piping(sign * (j - 1) * .155f), piping(sign * j * .155f), .0016, .0016, kit.trim, leather,
                   6);
    }
    finishPart(m, first, g, .35f);
}

// Store the cloth profile in cylindrical coordinates. Each sleeve uses the
// same cut on both sides, but its normals are transformed by the actual
// elbow-to-wrist or shoulder-to-elbow distance at the current simulation tick.
struct Cloth {
    static constexpr int sides = 32, rows = 36;
    struct Sample {
        float radius, dr, da;
    };
    Sample points[rows + 1][sides];
    float cosine[sides], sine[sides];
    float trim, material;
    Cloth(float r0, float r1, float fullness, float stripe, float surface) : trim(stripe), material(surface) {
        constexpr float step = 2 * pi / sides;
        float grid[rows + 3][sides];
        for (int i = 0; i < sides; i++) {
            float a = step * i;
            cosine[i] = cosf(a);
            sine[i] = sinf(a);
            for (int j = -1; j <= rows + 1; j++) {
                float t = float(j) / rows;
                float wave = t * 41 + 1.8f * sinf(2 * a + 3 * t);
                float gather = (.34f + .66f * smooth(.08f, .66f, t)) * (.79f + .21f * cosf(a + .7f));
                float wrinkle = .0064f * sinf(wave) + .0036f * sinf(58 * t - 3.4f * cosine[i] + .7f);
                wrinkle -= .0055f * smooth(.48f, 1.f, cosf(25 * t + 4.f * cosf(a - t)));
                grid[j + 1][i] = r0 + (r1 - r0) * t + fullness * sinf(pi * t) + wrinkle * gather +
                                 .0021f * cosf(8 * a + 1.4f * t);
            }
        }
        for (int row = 0; row <= rows; row++) {
            auto radii = grid[row + 1];
            for (int i = 0; i < sides; i++) {
                float dr = (grid[row + 2][i] - grid[row][i]) * (.5f * rows);
                float da = (radii[(i + 1) % sides] - radii[(i + sides - 1) % sides]) / (2 * step * radii[i]);
                points[row][i] = {radii[i], dr, da};
            }
        }
    }
    void draw(Mesh& m, V start, V end, V outside, V color, V stripe) const {
        float span = length(end - start);
        V axis = (end - start) / span, u = normalize(outside - axis * dot(axis, outside)), v = cross(axis, u);
        auto ring = [&](int row, V dye) {
            float t = float(row) / rows;
            V center = start + (end - start) * t;
            for (int i = 0; i <= sides; i++) {
                int k = i % sides;
                auto p = points[row][k];
                V radial = u * cosine[k] + v * sine[k];
                V n = normalize(radial - axis * (p.dr / span) - cross(axis, radial) * p.da);
                V tint = cosine[k] < -.54f ? dye * .54f : dye;
                auto id = m.point(center + radial * p.radius, n, tint, material);
                m.vertices[id].branch = {1 + i * (2 * pi / sides), span * t};
            }
        };
        bool striped = false;
        for (int j = 0; j < rows; j++) {
            float t = float(j) / rows;
            bool next = t >= trim && t < trim + .11f;
            V dye = next ? stripe : color;
            if (!j || next != striped)
                ring(j, dye);
            striped = next;
            unsigned base = m.vertices.size();
            ring(j + 1, dye);
            for (int i = 0; i < sides; i++) {
                unsigned k = base + i;
                m.face(k - sides - 1, k, k - sides);
                m.face(k - sides, k, k + 1);
            }
        }
    }
};

inline void rider(Mesh& m, Frame f, Frame bars, const Bike& b, bool helmetView = false) {
    const auto& kit = livery(b.kit);
    static const Cloth sleeve(.09f, .059f, .014f, .4375f, textile), forearm(.063f, .041f, .01f, .625f, textile),
        pants(.108f, .074f, .012f, .6875f, leather);
    Frame body = b.crashed ? b.torso : torso(b, f);
    auto first = m.vertices.size();
    V hip = body.o;
    if (b.crashed)
        bars = f = body;
    V x = body.x, y = body.y, z = body.z;
    auto a = [&](float u, float v, float w) { return body.at(u, v, w); };
    if (!helmetView) {
        body.oval(m, hip, .163, .116, .132, ink, leather);
        // Ribbed stretch insert between the waistband and leather seat.
        auto seat = [&](float u, float v, float rise) {
            float t = v / .116f;
            float k = sqrtf(1 - t * t);
            return a((.164f + rise) * sinf(u) * k, v, -(.133f + rise) * cosf(u) * k);
        };
        for (int i = -12; i < 12; i++) {
            float u = i * .095f, v = u + .095f;
            auto seam = [](float t) { return -.048f + .036f * t * t; };
            for (int j = 0; j < 5; j++) {
                float y = j * .0105f;
                V A = seat(u, seam(u) + y, .002f), B = seat(v, seam(v) + y, .002f);
                m.tube(A, B, .0045, .0045, j ? slate * .81f : kit.paint, j ? textile : leather, 6);
            }
            if (i % 2 == 0)
                m.tube(seat(u, seam(u) - .008f, .001f), seat(v, seam(v) - .008f, .001f), .001, .001,
                       ivory * .6f, textile, 5);
        }
        body.oval(m, a(0, .445, 0), .202, .097, .131, kit.trim, textile);
        m.tube(a(0, .439, 0), a(0, .608, .048), .086, .076, coal, 3, 22);
        body.oval(m, a(0, .49, .009), .151, .044, .119, ink, 3);
        body.oval(m, a(0, .505, .009), .143, .035, .112, slate, 2);
        for (float s : {-1.f, 1.f}) {
            // The shoulder cap is one curved panel. Its coloured welt
            // follows the same topology, preventing gaps as the arms lift.
            constexpr int count = 24;
            auto ring = [&](float elevation, V color) {
                for (int i = 0; i <= count; i++) {
                    float t = i * pi / count, v = elevation + .096f * cosf(2 * t);
                    float u = sin(t) * cosf(v), h = sinf(v), w = -cosf(t) * cosf(v);
                    V norm = normalize(x * (s * u / .109f) + y * (h / .084f) + z * (w / .128f));
                    auto id =
                        m.point(a(s * (.164f + .131f * u), .441f + .084f * h, .128f * w), norm, color, textile);
                    m.vertices[id].branch = {1.f + t, v * .084f};
                }
            };
            auto band = [&](float start, float end, int bands, V color) {
                ring(start, color);
                for (int i = 1; i <= bands; i++) {
                    unsigned first = m.vertices.size();
                    ring(start + (end - start) * i / bands, color);
                    for (int k = 0; k < count; ++k) {
                        unsigned q = first + k;
                        m.face(q - count - 1, q - count, q);
                        m.face(q - count, q + 1, q);
                    }
                }
            };
            band(-1.23f, -.35f, 4, ink);
            band(-.35f, .2f, 4, kit.paint);
            band(.2f, .254f, 1, kit.shadow);
            band(.254f, .39f, 1, kit.mark == Livery::Slash ? ivory : kit.trim);
            band(.39f, 1.48f, 8, kit.paint);
            body.oval(m, a(.147f * s, .439, 0), .073, .083, .121, kit.paint, textile);
            // Split front guard fitted around the neck brace, with
            // overlapping protection panels and recessed cooling slots.
            auto chest = [&](float t, float v, float height = 0.f) {
                float w = .101f + .081f * v - .023f * smooth(.76f, 1, v);
                float h = .239f + .232f * v + .022f * t - .035f * v * v * (1 - t);
                float d = .132f + .035f * sinf(v * pi * .8f) - .054f * t * t;
                return a(s * t * w, h, d + height);
            };
            for (int j = 0; j < 8; j++) {
                float u = j * .125f, v = u + .125f;
                for (int k = 0; k < 8; k++) {
                    float t = k * .125f, n = t + .125f;
                    V dye = k == 7 ? kit.trim : k < 3 ? ink : slate;
                    if (j == 7)
                        dye = kit.shadow;
                    m.quad(chest(u, t), chest(v, t), chest(v, n), chest(u, n), dye, 3);
                }
                for (int k = 0; k < 4; k++) {
                    float h = .077f * k + .038f;
                    m.quad(chest(u, h, .003), chest(v, h, .003), chest(v, h + .04, .003),
                           chest(u, h + .04, .003), slate, 3);
                }
                if (j == 1 || j == 3 || j == 5) {
                    m.quad(chest(u, .72, .002), chest(v, .72, .002), chest(v, .82, .002), chest(u, .82, .002),
                           ink, 3);
                }
            }
        }
        V badge = a(0, .334f, .17f);
        m.box(badge, x * .057f, y * .03f, z * .004f, ink, 3);
        insignia(m, kit, badge + z * .005f, -x * .044f, y * .023f);
        // Fitted jersey follows a tapered elliptical torso; the back print uses the same coordinates.
        auto strip = [&](float h, float w, float r, float H, float W, float R, V c) {
            int rows = std::max(2, int((H - h) * 127));
            for (int j = 0; j <= rows; j++) {
                float t = float(j) / rows, level = h + (H - h) * t;
                for (int i = 0; i <= 48; i++) {
                    float angle = i * pi / 24, u = cosf(angle), v = sinf(angle);
                    // Compression folds at the kidney belt and diagonal
                    // lines of tension between the shoulder and waist.
                    float gather = smooth(.46f, .145f, level);
                    float pull = .85f + .24f * u * b.balance + .17f * fabsf(b.weightBlend);
                    float wave = level * 92 + 4.5f * u + 1.8f * sinf(3 * angle + level * 8) + u * 2 * b.balance;
                    float crease = level * 145 - 5 * u + 2 * cosf(5 * angle);
                    float fold = (.0064f * sinf(wave) + .0026f * sinf(crease)) * gather * pull;
                    float drift = (.589f * cosf(wave) + .377f * cosf(crease)) * gather * pull;
                    float line = level * 48 + 6.3f * fabsf(u) + u * b.balance;
                    float tension = smooth(.1f, .32f, level) * smooth(.52f, .38f, level);
                    // The jersey bunches under the shoulder blades. Darken
                    // the compressed valleys even when the rider is in shade.
                    float pinch = level * 76 - 6 * fabsf(u) + 2 * sinf(angle * 4) + b.weightBlend;
                    float valley = smooth(.25f, 1, cosf(pinch)) * tension;
                    fold += tension * (.006f * sinf(line) - .007f * valley);
                    drift += tension * (.288f * cosf(line) + .53f * sinf(pinch) * valley);
                    V n = normalize(x * u + z * v * 1.39f - y * (drift + (R - r) / (H - h)));
                    V tint = c * (1 - .24f * valley);
                    if (fabsf(v) < .37f)
                        tint = ink * 1.25f;
                    if (fabsf(v) > .37f && fabsf(v) < .44f)
                        tint = ivory;
                    // Angular side gussets and a small check pattern
                    // distinguish the two unlockable cuts at chase distance.
                    if (kit.mark == Livery::Ridge && level > .16f && level < .45f) {
                        float shard = fabsf(u) - fabsf(.29f - level) * 2;
                        if (shard > .59f)
                            tint = shard > .71f ? kit.shadow : kit.trim;
                    } else if (kit.mark == Livery::Crown && fabsf(u) > .76f && level > .24f && level < .445f) {
                        bool check = (int(level * 32) + int(angle * 5)) % 2;
                        tint = check ? kit.shadow : kit.paint;
                    }
                    if (b.damage > 0) {
                        // Scuffed right shoulder and a dragged stripe on the lower back.
                        float smear =
                            smooth(.089f, .017f, fabsf(level - .207f - .094f * u + .012f * sinf(36 * u)));
                        float abrasion = smooth(.40f, .55f, level + u * .11f);
                        float strength = sat(b.damage * (smear + abrasion) * (.73f + .24f * sinf(crease)));
                        tint += (V{.31f, .205f, .144f} - tint) * strength;
                    }
                    unsigned q = m.point(a(u * (w + (W - w) * t + fold), level, v * (r + (R - r) * t + fold)),
                                         n, tint, level < .13f ? leather : textile);
                    m.vertices[q].branch = {10 + angle, level};
                    if (j && i) {
                        m.face(q - 50, q - 49, q);
                        m.face(q - 50, q, q - 1);
                    }
                }
            }
        };
        strip(0, .158, .13, .093, .152, .117, ink);
        strip(.093, .152, .117, .126, .165, .127, b.kit == 2 ? kit.trim : ivory);
        strip(.126, .165, .127, .165, .158, .119, kit.paint);
        strip(.165, .158, .119, .39, .209, .143, kit.jersey);
        strip(.39, .209, .143, .45, .208, .129, kit.paint);
        strip(.45, .208, .129, .505, .121, .076, b.kit == 2 ? kit.trim : ivory);
        m.box(a(0, .075, -.129), x * .082f, y * .021f, z * .009f, coal);
        m.box(a(0, .074, -.145), x * .044f, y * .023f, z * .004f, ink, 3);
        insignia(m, kit, a(0, .074, -.150), x * .034f, y * .016f);
        for (int j = 0; j < 3; ++j)
            m.box(a(0, .059 + .014 * j, -.14), x * .069f, y * .003f, z * .004f, slate);
        // Segmented kidney belt and piping wrap around the hips.
        for (float s : {-1.f, 1.f}) {
            auto curve = [&](float a, float h, float r) {
                return body.at(s * .164f * sinf(a) * r, h, -.135f * cosf(a) * r);
            };
            for (int j = 0; j < 16; ++j) {
                float u = .094f * j, v = u + .094f;
                auto seam = [&](float t) { return .012f + .047f * t; };
                m.quad(curve(u, seam(u), 1), curve(v, seam(v), 1), curve(v, seam(v) + .026f, 1),
                       curve(u, seam(u) + .026f, 1), slate, 3);
                m.tube(curve(u, seam(u), 1.01), curve(v, seam(v), 1.01), .003, .003, kit.trim, 2, 6);
                if (j % 2 == 0)
                    m.tube(curve(u, .10, 1), curve(v, .10, 1), .002, .002, ivory, 0, 5);
            }
        }
        finishPart(m, first, body, .42f);
        appendPart(m, helmetMesh(b.kit), helmetFrame(b, body));
    }

    for (float s : {-1.f, 1.f}) {
        first = m.vertices.size();
        auto l = limbs(b, f, body, s);
        auto [shoulder, elbow, hand, thigh, knee, foot] = l;
        auto cut = [](V p, V q, float fraction) -> V { return p + (q - p) * fraction; };

        V humerus = normalize(elbow - shoulder), radius = normalize(hand - elbow);
        V outside = normalize(cross(humerus, radius)) * s;
        if (!helmetView) {
            body.oval(m, shoulder, .081, .074, .084, kit.paint, leather);
            V tip = elbow - normalize(radius - humerus) * .029f;
            body.oval(m, tip, .054, .05, .051, ink, 3);
            sleeve.draw(m, shoulder, elbow, outside, kit.paint, b.kit == 2 ? kit.trim : ivory);
            m.tube(cut(shoulder, elbow, .69f), elbow, .077, .064, ink, 3, 18);
            for (float u : {.7f, .75f, .8f}) {
                float r = .079f - (u - .7f) * .04f;
                m.tube(cut(shoulder, elbow, u), cut(shoulder, elbow, u + .018f), r, r - .001f,
                       u > .77f ? ivory : slate, 3, 18);
            }
            m.ellipsoid(elbow + outside * .025f, humerus * .081f, outside * .062f,
                        cross(humerus, outside) * .07f, slate, leather, 20, 12);
            body.oval(m, elbow, .06, .059, .061, ink);
            V outward = normalize(humerus - radius + .55f * s * body.x);
            V edge = normalize(cross(outward, body.y)), rise = cross(edge, outward);
            V shield = elbow + outward * .071f;
            m.ellipsoid(shield, edge * .052f, rise * .061f, outward * .021f, slate, 3, 14, 10);
            m.ellipsoid(shield + outward * .012f, edge * .043f, rise * .054f, outward * .011f, ink, 3, 14, 10);
            for (float sign : {-1.f, 1.f}) {
                V p = shield + outward * .017f + edge * sign * .038f;
                m.tube(p - rise * .018f, p + rise * .015f, .003f, .003f, kit.trim, 2, 6);
            }
            insignia(m, kit, shield + outward * .024f, edge * .025f, rise * .018f);
        }
        forearm.draw(m, elbow, hand - radius * .115f, outside, kit.jersey, b.kit == 2 ? kit.trim : kit.paint);
        m.tube(hand - radius * .136f, hand - radius * .037f, .037, .035, coal, leather, 18);
        m.tube(hand - radius * .128f, hand - radius * .092f, .06, .052, ink, textile, 24);
        m.tube(hand - radius * .12f, hand - radius * .115f, .06, .059, kit.trim, leather, 24);

        finishPart(m, first, body, .35f);
        glove(m, b, b.crashed ? bars : gripFrame(b, bars, s), hand, radius, s);
        if (helmetView)
            continue;
        first = m.vertices.size();
        pants.draw(m, thigh, knee, f.x * s, .108f * kit.paint + ink, b.kit == 2 ? kit.trim : kit.paint);
        V quads = normalize(knee - thigh);
        V pad = normalize(cross(f.x, quads));
        m.ellipsoid(cut(thigh, knee, .49f) + f.x * s * .089f, quads * .122f, cross(quads, pad) * .021f,
                    pad * .064f, slate, leather, 22, 12);
        for (int j = 0; j < 3; j++) {
            V p = cut(thigh, knee, .38f + .088f * j) + f.x * s * .107f;
            m.tube(p - pad * .032f, p + pad * .032f, .005, .006, ivory, 2, 8);
        }
        m.tube(cut(thigh, knee, .68), cut(thigh, knee, .74), .089, .086, kit.paint);
        f.oval(m, knee, .083, .086, .091, coal);
        f.oval(m, knee + f.z * .043f, .081, .069, .061, slate, 3);
        m.tube(knee + f.x * s * .076f, knee + f.x * s * .093f, .045, .039, ink, 3, 12);
        m.tube(knee + f.x * s * .093f, knee + f.x * s * .096f, .026, .023, steel, 1, 8);
        m.tube(knee + f.x * s * .096f, knee + f.x * s * .099f, .014, .012, kit.trim, 2, 6);
        // Segmented knee armour wraps around the flex joint.
        for (int j = 0; j < 3; ++j) {
            V root = knee + f.z * (.099f - .006f * abs(j - 1)) + f.y * ((1 - j) * .028f);
            m.ellipsoid(root, f.x * (.069f - .008f * j), f.y * .016f, f.z * .013f, j == 0 ? kit.trim : ink, 3,
                        12, 6);
        }
        finishPart(m, first, body, .62f);
        first = m.vertices.size();
        m.tube(knee, foot, .064, .044, ink);
        m.tube(cut(foot, knee, .77), cut(foot, knee, .87), .083, .084, kit.trim);
        m.tube(foot, cut(foot, knee, .77), .061, .084, kit.boot, 2);
        // Level the sole on the leading leg. During recovery turn the
        // toe away from the rear plastics, then set it back on the peg.
        float out = b.crashed ? 0 : sat(s * b.foot);
        float over = !b.crashed && s > 0 ? sinf(pi * Remount(b.mount).across) : 0;
        Frame boot = f.turn(s * (.34f * out + .44f * over)).bank(-out * b.roll).lift(.18f * out - 1.29f * over);
        V shin = normalize(knee - foot);
        V lateral = boot.x - shin * dot(shin, boot.x);
        lateral = normalize(dot(lateral, lateral) > .001f ? lateral : cross(shin, boot.z));
        V toe = cross(lateral, shin);
        for (float u : {.18f, .39f, .62f}) {
            m.tube(cut(foot, knee, u), cut(foot, knee, u + .045), .067 + .025 * u, .069 + .025 * u, ink);
            V buckle = cut(foot, knee, u + .022) + lateral * s * (.069f + .025f * u);
            m.box(buckle, lateral * .007f, shin * .019f, toe * .031f, alloy, 1);
            m.box(buckle + lateral * s * .008f, lateral * .003f, shin * .011f, toe * .019f, kit.trim, 2);
            for (float edge : {-1.f, 1.f}) {
                V pin = buckle + toe * (.024f * edge);
                m.tube(pin + lateral * s * .007f, pin + lateral * s * .012f, .004f, .004f, slate, 1, 6);
            }
        }
        m.ellipsoid(cut(foot, knee, .46) + toe * .071f, lateral * .048f, shin * .13f, toe * .02f, kit.boot, 2);
        boot.oval(m, foot + boot.z * .048f - boot.y * .012f, .068, .074, .145, kit.boot, 2);
        V sole = foot + boot.z * .057f - boot.y * .064f;
        boot.oval(m, sole, .069, .026, .151, coal, 3);
        for (int j = -4; j <= 4; ++j) {
            float w = .062f - .0014f * j * j;
            m.box(sole + boot.z * (j * .029f) - boot.y * .017f, boot.x * w, boot.y * .009f, boot.z * .009f,
                  dark, 3);
        }
        V side = s * boot.x;
        m.ellipsoid(foot + side * .058f + boot.y * .013f, boot.x * .016f, boot.y * .046f, boot.z * .062f, slate,
                    3, 16, 10);
        m.tube(foot + side * .071f, foot + side * .078f, .024, .021, kit.trim, 2, 14);
        m.tube(foot + side * .078f, foot + side * .081f, .012, .012, steel, 1, 6);
        // TPU heel cup and overlapping spine follow the moving ankle.
        auto heelCup = [&](float a, float v, float lift) {
            float r = .066f + .006f * cosf(pi * v);
            return l.foot + lateral * (r * sinf(a)) - toe * ((r * 1.3f + lift) * cosf(a)) +
                   shin * (.008f + .085f * v);
        };
        for (int j = -8; j < 8; ++j) {
            float a = j * .162f, v = (j + 1) * .162f;
            m.quad(heelCup(a, 0, 0), heelCup(v, 0, 0), heelCup(v, .86, .003), heelCup(a, .86, .003), kit.paint,
                   2);
            m.quad(heelCup(a, .86, .003), heelCup(v, .86, .003), heelCup(v, 1, 0), heelCup(a, 1, 0), kit.trim,
                   2);
        }
        m.box(foot - toe * .092f + shin * .043f, lateral * .039f, shin * .022f, toe * .003f, ink, 3);
        insignia(m, kit, foot - toe * .096f + shin * .043f, lateral * .03f, shin * .016f);
        for (int j = 0; j < 5; j++) {
            V heel = cut(foot, knee, .16f + .046f * j) - toe * .059f;
            m.ellipsoid(heel, lateral * .04f, shin * .011f, toe * .016f, ink, 3, 12, 6);
        }
        m.ellipsoid(foot + boot.z * .137f - boot.y * .016f, boot.x * .063f, boot.y * .041f, boot.z * .067f,
                    slate, 3, 18, 8);
        m.tube(foot + boot.z * .099f + boot.y * .014f - side * .052f,
               foot + boot.z * .099f + boot.y * .014f + side * .052f, .009, .009, kit.trim, 2, 10);
        for (int j = 0; j < 3; j++) {
            V tab = cut(foot, knee, .55f + .081f * j) - toe * .078f;
            m.ellipsoid(tab, side * .047f, shin * .022f, toe * .01f, j == 2 ? kit.paint : slate, 3, 14, 8);
            m.tube(tab - side * .027f - toe * .01f, tab + side * .027f - toe * .01f, .003, .003, ivory, 2, 6);
        }
        if (b.soilLoad > 0) {
            Deposits dirt{{s > 0 ? 803u : 274u}, b.soilLoad, b.wetness()};
            for (int i = 0; i < 21; i++) {
                float angle = dirt.rng.range(-1.16f, 1.16f);
                float height = dirt.rng.range(0, .117f);
                V n = lateral * sinf(angle) - toe * cosf(angle);
                V p = foot + n * (height < .085f ? .081f : .064f) + shin * height;
                dirt.patch(m, p, cross(shin, n) * .016f, shin * .017f, n, .008f);
            }
        }
        finishPart(m, first, {foot, lateral, shin, toe}, .95f);
    }
}
} // namespace red::moto

namespace red {
inline void drawBike(Mesh& m, const Bike& b, bool helmetView = false) {
    auto f = b.crashed ? b.chassis : moto::mounted(b);
    moto::Frame bars;
    moto::machine(m, f, b, bars);
    moto::rider(m, f, bars, b, helmetView);
}
} // namespace red
