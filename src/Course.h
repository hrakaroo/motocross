#pragma once
#include "Core.h"
#include "Glacier.h"
#include "Inlet.h"
namespace red {
// Analytic centreline. Ramp the curvature down on the long jump approach.
inline float spine(float z) {
    float bends = smooth(42, 195, z) * (1 - smooth(1370, 1570, z) + smooth(1690, 1900, z));
    return 36 * sinf(z * .011f) + bends * (14 * sinf(.027f * z) + 5 * sinf(.051f * z));
}
// Blend into a straight before takeoff. A bike cannot follow a bend
// while it is airborne, and a ramp oblique to the route kicks it sideways.
inline float center(float z) {
    if (inlet)
        return coast::line(z);
    if (glacier)
        return ice::line(z);
    if (blackwater) {
        // A different drainage, with a cut across the oxbow and a straight
        // run along the lip of the gorge. Keep each landing on its approach axis.
        float bend = smooth(28, 126, z) * (1 - smooth(923, 1010, z) * smooth(1250, 1120, z));
        float x = 24 * sinf(.0135f * z) + bend * (12 * sinf(.034f * z) - 3.2f * sinf(.061f * z));
        // Both lips throw along the same tangent. Pull the switchback
        // upstream of the takeoff, clear of the second landing.
        if (z > 308 && z < 545)
            x += smooth(308, 382, z) * smooth(545, 481, z) * (-7 + .11f * (z - 394) - x);
        x += 12 * smooth(1205, 1290, z) * smooth(1415, 1330, z) +
             11 * smooth(1250, 1323, z) * smooth(1406, 1342, z);
        x += smooth(1455, 1582, z) * smooth(1820, 1670, z) * (14 - x);
        return x;
    }
    float x = spine(z);
    if (z > 953 && z < 1190) {
        float k = smooth(953, 1033, z) * smooth(1190, 1098, z);
        x += k * (-22 + .065f * (z - 1075) - x);
    }
    if (z > 1470 && z < 1780) {
        float k = smooth(1470, 1595, z) * smooth(1780, 1660, z);
        x += k * (-26 - x);
    }
    return x;
}
inline float heading(float z) { return atanf((center(z + 1) - center(z - 1)) * .5f); }
// The high line branches onto a shelf above the valley, then rejoins
// before the cliff. Use the same two corridors for tires and ground cover.
inline float highLine(float z) {
    if (glacier)
        return ice::upper(z);
    if (blackwater)
        return -11.f * smooth(1248, 1316, z) * smooth(1407, 1340, z);
    return -9.6f * smooth(1213, 1275, z) * smooth(1410, 1344, z);
}
inline float cliff(float z) { return smooth(1378, 1433, z) * smooth(1560, 1510, z); }
inline float width(float z) {
    if (inlet)
        return 5.35f + 2.25f * smooth(90, 15, z) + 1.85f * smooth(1510, 1600, z) * smooth(1740, 1680, z) -
               .58f * coast::shore(z);
    if (glacier)
        return 5.1f + 2.3f * smooth(87, 13, z) + 1.6f * smooth(1560, 1605, z) * smooth(1711, 1668, z) +
               .55f * smooth(1879, 1920, z) * smooth(2054, 2010, z);
    if (blackwater)
        return 4.85f + 2.2f * (1 - smooth(22, 80, z)) - 1.36f * cliff(z) -
               .95f * smooth(594, 674, z) * smooth(980, 890, z) +
               1.4f * smooth(1550, 1610, z) * smooth(1760, 1690, z) + .4f * sinf(.043f * z);
    return 4.6f - 1.54f * cliff(z) + 2.4f * (1 - smooth(20, 85, z)) -
           1.15f * smooth(680, 760, z) * smooth(980, 900, z) +
           1.3f * smooth(1550, 1610, z) * smooth(1760, 1690, z) + .35f * sinf(.036f * z);
}
inline float edgeDistance(float d, float z) {
    return std::min(fabsf(d) - width(z), fabsf(d - highLine(z)) - 2.85f);
}
inline float margin(float z, float sign) {
    return sign > 0 ? width(z) : std::max(width(z), 2.85f - highLine(z));
}
inline float creek(float z) {
    if ((blackwater || glacier || inlet) && z < 1000)
        return smooth(540, 545, z) * smooth(562, 557, z);
    return smooth(1854, 1859, z) * smooth(1874, 1869, z);
}
inline float timber(float d, float z) {
    if (inlet)
        return coast::rootHeight(d, z);
    if (glacier || z < 245 || z > 340)
        return 0;
    float fall = smooth(.4f, 2.6f, d) * smooth(6, 4, d) * (1 - smooth(.06f, .31f, fabsf(z - 309 - .24f * d)));
    float root = 1 - smooth(.025f, .21f, fabsf(z - 268 + .36f * d - .14f * sinf(d * 3)));
    return (.088f + .116f * smooth(2.55f, 3.5f, d)) * fall + .047f * root;
}
inline float ridge(float z) { return smooth(1200, 1360, z) * smooth(1860, 1710, z); }
inline float ramp(float z, float lip, float run, float h) {
    float d = z - lip;
    return d < 0 ? h * powf(sat(1 + d / run), 2.f) : h * (1 - smooth(0, run * 1.15f, d));
}
inline float elevation(float z) {
    float y = -.082f * z + 2.2f * sinf(.023f * z) + 1.3f * sinf(.009f * z);
    if (inlet) {
        y = coast::grade(z) + ramp(z, 394, 16, 1.62f) + ramp(z, 698, 18, 1.63f) + ramp(z, 1005, 18, 2.02f) +
            ramp(z, 1190, 16, 1.36f) + ramp(z, 1630, 25, 4.85f) + ramp(z, 2050, 17, 1.86f);
    } else if (glacier) {
        y = ice::grade(z) + ramp(z, 394, 16, 1.11f) + ramp(z, 1005, 16, 1.65f) + ramp(z, 1630, 25, 4.85f) +
            ramp(z, 2050, 17, 1.48f);
    } else if (blackwater) {
        y = -.097f * z + 3.1f * sinf(.018f * z) + 1.45f * sinf(.041f * z);
        // Twin drops above the first crossing and a step-up in the spruce.
        y += ramp(z, 394, 14, 1.75f) + ramp(z, 453, 14, 1.42f) + ramp(z, 835, 17, 1.53f) +
             ramp(z, 1005, 17, 2.25f) + ramp(z, 1190, 15, 1.52f) + ramp(z, 1630, 25, 4.85f) +
             ramp(z, 2050, 18, 2.2f);
    } else
        y += ramp(z, 394, 12, 1.25f) + ramp(z, 1005, 15, 2.08f) + ramp(z, 1190, 14, 1.32f) +
             ramp(z, 1630, 25, 4.85f) + ramp(z, 2050, 16, 1.27f);
    // Raised landing table with a down-slope that catches the wheels
    // after the lip and guides the rider into the whoops.
    if (z > 1005 && z < 1035)
        y += .90f * smooth(1005, 1018, z) * smooth(1035, 1020, z);
    if (!glacier)
        y += .213f * sinf(.61f * z) * smooth(1035, 1060, z) * smooth(1140, 1110, z);
    // The far bank starts with a rounded crest and then steepens over
    // the landing window. Its runout joins the forest on a smooth grade.
    float drop = std::max(0.f, z - 1651);
    float bend = std::min(drop, 22.f);
    float bank =
        4.8f * smooth(1640, 1651, z) - (.10f * drop + .005f * bend * (2 * drop - bend)) * smooth(1651, 1656, z);
    return y - 4 * smooth(1631, 1640, z) * smooth(1651, 1640, z) + bank * smooth(1750, 1682, z);
}
inline float hash2(int x, int z) {
    unsigned h = unsigned(x) * 0x9E3779B1u + unsigned(z) * 0x85ebca77u;
    h = (h ^ (h >> 16)) * 0x7feb352du;
    h = (h ^ (h >> 15)) * 0x846ca68bu;
    return (h ^ (h >> 16)) / 4294967296.f;
}
inline float noise(float x, float z) {
    int i = floorf(x), j = floorf(z);
    float u = smooth(0, 1, x - i), v = smooth(0, 1, z - j);
    return (1 - v) * ((1 - u) * hash2(i, j) + u * hash2(i + 1, j)) +
           v * ((1 - u) * hash2(i, j + 1) + u * hash2(i + 1, j + 1));
}
// A wind-scoured centre, with snow tongues crossing the packed line.
inline float snowCover(float x, float z) {
    if (!glacier || ice::span(z) || creek(z) > 0)
        return 0;
    float d = x - center(z), edge = edgeDistance(d, z);
    float patch = .65f * noise(.21f * x, .103f * z) + .35f * noise(.73f * x, .46f * z);
    float drift = smooth(-2.3f, .9f, edge) + .4f * smooth(5, 31, edge);
    float tongue = 0;
    for (float station : {51, 168, 290, 352, 484, 881, 932, 1244, 1359, 1498, 1707})
        tongue = std::max(tongue, smooth(12, 3, fabsf(z - station + .73f * d)));
    float melt = .6f * (1 - ice::snowline(z)) + .17f * smooth(25, 100, fabsf(d));
    return smooth(.61f, .91f, patch + .46f * drift + .58f * tongue - melt);
}
enum Surface { Packed, Loose, Gravel, Mud, Grass, Stone, Rut, Root, Snow, Timber };
struct Soil {
    float grip, drag, rough;
};
inline Soil soil(Surface s) {
    constexpr Soil table[] = {{1, .018, .14},   {.74, .038, .45}, {.68, .035, .82}, {.54, .066, .45},
                              {.57, .075, .52}, {.87, .015, .68}, {.86, .031, .36}, {.65, .04, .97},
                              {.62, .049, .35}, {.88, .014, .12}};
    return table[s];
}
// Saturation across two washes. The first drains on the right, the
// second on the left. Keep the packed shoulder usable as a faster line.
inline float mudDepth(float x, float z) {
    bool first = z < 1000;
    float start = first ? 530 : 1843, end = first ? 571 : 1891;
    if (z <= start || z >= end)
        return 0;
    float d = x - center(z), w = width(z);
    float side = d * (first ? 1 : -1);
    float channel = side + .42f * sinf(.43f * z) + .7f * (noise(.77f * d, .5f * z) - .5f);
    float pool = noise(.63f * d, .24f * z);
    float lip = 2.8f * pool + 1.3f * sinf(1.8f * d);
    float edge = smooth(start, start + 5, z - lip) * smooth(end, end - 6, z + lip);
    if (blackwater || glacier || inlet)
        channel -= .52f + creek(z);
    return edge * smooth(w, w - 1, fabsf(d)) * smooth(3.6f, 1.25f, channel) * (.72f + .28f * pool);
}
inline Surface surface(float x, float z) {
    float d = x - center(z), w = width(z);
    if (glacier) {
        if (ice::span(z) && fabsf(d) < ice::deckHalf)
            return Timber;
        if (edgeDistance(d, z) > 0)
            return z > 1800 ? Grass : Stone;
        if (mudDepth(x, z) > .12f)
            return Mud;
        if (snowCover(x, z) > .5f)
            return Snow;
        if (d < -w)
            return fabsf(d - highLine(z)) < 2.f ? Packed : Gravel;
        if (fabsf(fabsf(d) - 1.08f) < .18f)
            return Rut;
        return fabsf(d) > w * .7f ? Gravel : Packed;
    }
    if (edgeDistance(d, z) > 0)
        return z > 700 && z < 960 ? Stone : Grass;
    if (timber(d, z) > .012f)
        return Root;
    if (d < -w)
        return fabsf(d - highLine(z)) < 1.95f ? Packed : Loose;
    if (mudDepth(x, z) > .12f)
        return Mud;
    if (z > 700 && z < 960)
        return d > 1.7 ? Stone : Gravel;
    if (z > 240 && z < 340 && sinf(1.3f * z + d) > .95f)
        return Root;
    if (fabsf(fabsf(d) - 1.08f) < .21f)
        return Rut;
    return fabsf(d) > w * .63f ? Loose : Packed;
}
// Positive bank runs upstream, toward the falls. Follow a water particle
// across the road at constant (z + .18 * bank). The channel cuts through
// both berms, with a steeper outlet beyond the downhill shoulder.
inline float fordBed(float y, float d, float z) {
    float bank = z < 1000 ? -d : d;
    float across = z + .18f * bank - (z < 1000 ? 551 : 1864);
    float cut = smooth(19, 10, fabsf(across)) * smooth(23, 16, fabsf(bank));
    if (!cut)
        return y;
    float outlet = std::max(0.f, -bank - 5);
    float floor = elevation(z) - .16f + .073f * bank - .009f * outlet * outlet;
    return y + (floor - y) * cut;
}
inline float alpineHeight(float x, float z, bool deck = true) {
    float d = x - center(z), u = fabsf(d), edge = edgeDistance(d, z);
    float y = elevation(z);
    const auto* span = ice::span(z);
    if (deck && span && u <= ice::deckHalf)
        return y + .0022f * sinf(z * 5 * pi);
    float turn = (heading(z + 5) - heading(z - 5)) * .1f;
    float terrace = -highLine(z);
    float shelf = smooth(2.5f, 13.4f, terrace) * smooth(2.4f, std::max(5.f, terrace - 1.f), -d);
    float bank = std::clamp(9 * turn, -.17f, .17f);
    float trail = d + shelf * terrace;
    y -= bank * std::clamp(trail, -5.f, 5.f);
    y += shelf * (z < 500 ? 1.52f : z < 1100 ? .74f : 2.23f);
    y += .008f * sinf(1.14f * z + .81f * d) * sinf(.76f * z);
    y -= .023f * smooth(.31f, 0, fabsf(fabsf(trail) - 1.08f));
    y += smooth(-1.72f, 1.3f, edge) * (.26f + .52f * sat(-trail * turn * 9));
    if (edge > 0) {
        float foot = smooth(1.3f, 21, edge);
        float talus = noise(.23f * x, .29f * z) - .5f;
        float cliff = noise(.057f * x, .048f * z) - .5f;
        float spur = noise(.018f * x, .021f * z);
        float wall = d < 0 ? .33f + .24f * sinf(.013f * z) : -.10f + .21f * cosf(.017f * z);
        y += foot * (1.35f * talus + 8 * cliff + edge * (wall + .58f * (spur - .36f)));
        if (d > 6.5f)
            for (const auto& lake : ice::tarns) {
                float along = lake.length - fabsf(z - lake.z);
                if (along < -33 || d > 136)
                    continue;
                // Join a gently undulating shoreline to the raised outer
                // moraine, closing the far side and both ends of the basin.
                float near = ice::shore(lake, z);
                float inlet = d - near;
                float rim = 95 - d + 8 * sinf(.052f * z) + 7 * cliff;
                float interior = std::min({inlet, along, rim});
                float k = smooth(-19, 1, along) * smooth(-29, 3, rim) *
                          smooth(std::max(6.5f, near - 24), near + 8, d);
                float bottom = lake.level - 7 + 2.4f * talus + 6 * cliff;
                float rock = .74f * std::max(0.f, 10 - interior);
                float apron = (6 + 8 * cliff) * smooth(-8, -21, std::min(along, rim));
                y += k * (bottom + rock + apron - y);
                // Keep the water mesh below ground at its perimeter.
                float barrier =
                    smooth(92, 110, d) * smooth(136, 115, d) * smooth(-30, -10, along) * smooth(6, 12, d);
                barrier = std::max(barrier, smooth(-2, -13, along) * smooth(-30, -15, along) *
                                                smooth(4, 20, d) * smooth(136, 115, d));
                y += std::max(0.f, lake.level + 3 + cliff * 3 - y) * barrier;
            }
    }
    if (span) {
        // The channel has a flat bed but meanders into jointed walls.
        // Fade the rock displacement to zero at both abutments.
        float inset = std::min(z - span->start, span->end - z);
        float face = smooth(0, 7, inset) * smooth(21, 12, inset) * smooth(6, 24, u);
        float fractures = noise(.19f * x, .075f * z);
        float jog = face * (8 * (fractures - .5f) + 3 * (noise(.43f * x, .19f * z) - .5f));
        float canyon = ice::chasm(*span, z + jog);
        float bed = ice::grade((span->start + span->end) * .5f) - span->depth;
        y += canyon * (bed - .061f * d - y + 2 * noise(.45f * x, .31f * z));
        y += face * (1.4f * sinf(.64f * y + .13f * x + fractures) + 1.8f * (noise(x, z) - .5f));
    }
    if (fabsf(z - 551) < 24 || fabsf(z - 1864) < 24)
        return fordBed(y, d, z);
    return y;
}
inline float height(float x, float z) {
    if (glacier)
        return alpineHeight(x, z);
    float d = x - center(z), u = fabsf(d), w = width(z), edge = edgeDistance(d, z);
    float y = elevation(z) + .007f * sinf(1.7f * z + .63f * d) * sinf(.69f * z) + .003f * sinf(3.1f * z - d);
    y -= .029f * smooth(.31f, 0, fabsf(u - 1.08f));
    if (z > 240 && z < 340)
        y += .034f * smooth(.84f, 1, sinf(1.3f * z + d));
    float turn = (heading(z + 3) - heading(z - 3)) * .16667f;
    y -= std::clamp(11 * turn, -.19f, .19f) * std::clamp(d, -w, w);
    y += smooth(-2.2f, .9f, edge) * (.24f + .35f * sat(-d * turn * 15));
    // Raise the outer face of banked corners, with a flatter low line.
    float outside = sat(-d * turn * 18);
    y += outside * .36f * smooth(w - 2.6f, w + .25f, u);
    y += timber(d, z);
    if (z > 1213 && z < 1410) {
        float lane = highLine(z);
        float shelf = smooth(-1, -8, lane) * smooth(-1.9f, -6.9f, d);
        y += shelf * (1.46f + ramp(z, 1302, 16, 1.68f));
    }
    // Retain a rideable apron beyond the stakes, including at the ridge.
    y -= cliff(z) * smooth(5.1f, 14.f, d - w) * 14.f;
    if ((z > 1852 && z < 1877) || ((blackwater || inlet) && z > 539 && z < 563)) {
        float k = creek(z);
        y -= k * (.16f + .025f * sinf(3.7f * z + d * 2));
        y += k * smooth(w - 2, w + .3f, u) * .27f;
    }
    if (edge > 0) {
        float k = smooth(5, 16, edge);
        y +=
            smooth(0, 5, edge) * (.075f * sinf(.5f * z + .43f * x) + .096f * (noise(.44f * x, .38f * z) - .5f));
        y += k * (.9f * (noise(.45f * x, .45f * z) - .4f) + 3 * (noise(.09f * x, .09f * z) - .4f) +
                  edge * (.54f * (noise(.017f * x, .017f * z) - .28f) + .17f * sinf(.012f * z + d * .018f) -
                          (d > 0 ? .94f * ridge(z) : 0)));
    }
    if (inlet && d > 12) {
        // A rideable apron ends at the split rails. Beyond it the headland
        // falls away to a fixed ocean datum, exposing a band of basalt.
        float beach = 18 + 5 * noise(.027f * z, .32f) + 8 * smooth(2030, 2250, z);
        float shelf = coast::sea - 4 + 4.6f * noise(.07f * x, .065f * z);
        y += coast::shore(z) * smooth(12, beach + 9, d) * (shelf - y);
    }
    if ((blackwater || inlet) && (fabsf(z - 551) < 24 || fabsf(z - 1864) < 24))
        return fordBed(y, d, z);
    return y;
}
inline V normal(float x, float z, float e = .14f) {
    return normalize(V{height(x - e, z) - height(x + e, z), 2 * e, height(x, z - e) - height(x, z + e)});
}
} // namespace red
