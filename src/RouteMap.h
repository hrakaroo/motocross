#pragma once
#import <Cocoa/Cocoa.h>
#include "Race.h"
#include "Rivals.h"

namespace red::route {
// The overview exaggerates bends across the trail. The riding map uses
// the same scale on both axes so that heading and changes of line agree.
inline CGPoint overviewPoint(float x, float y, float span, float z, float lane) {
    return {x + span * z / finish, y - lane * span / 480};
}
// The trail weaves and descends. Integrate each centreline once at metre
// intervals so that a gap in metres includes the bends between riders.
struct Distances {
    std::array<float, int(finish) + 1> metres{};
    Distances() {
        V previous = {};
        for (int i = 0; i <= int(finish); i++) {
            float x = center(i);
            V p = {x, height(x, i), float(i)};
            if (i)
                metres[i] = metres[i - 1] + length(p - previous);
            previous = p;
        }
    }
    float at(float z) const {
        z = std::clamp(z, 0.f, finish);
        int index = std::min(int(z), int(finish) - 1);
        return metres[index] + (z - index) * (metres[index + 1] - metres[index]);
    }
};
inline const Distances& distances() {
    if (inlet) {
        static const Distances coastRoad;
        return coastRoad;
    }
    if (glacier) {
        static const Distances pass;
        return pass;
    }
    if (blackwater) {
        static const Distances falls;
        return falls;
    }
    static const Distances ridge;
    return ridge;
}
inline NSColor* color(V c, float a = 1) { return [NSColor colorWithSRGBRed:c.x green:c.y blue:c.z alpha:a]; }
inline NSColor* team(int i) {
    V c = rivalColor(i);
    return color(c * .85f + V{.15f, .15f, .15f});
}
inline void disk(CGPoint p, float r, NSColor* color) {
    [color setFill];
    [[NSBezierPath bezierPathWithOvalInRect:NSMakeRect(p.x - r, p.y - r, 2 * r, 2 * r)] fill];
}
inline void stroke(NSBezierPath* path, NSColor* color, float thickness) {
    [color setStroke];
    path.lineWidth = thickness;
    path.lineJoinStyle = NSLineJoinStyleRound;
    path.lineCapStyle = NSLineCapStyleRound;
    [path stroke];
}
inline void flag(CGPoint p, float size) {
    auto ink = [NSColor colorWithWhite:.046 alpha:1];
    [ink setFill];
    NSRectFill(NSMakeRect(p.x - 1.5f, p.y, 3, 4 * size));
    disk(p, 4, NSColor.whiteColor);
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 3; j++) {
            [((i + j) % 2 ? ink : NSColor.whiteColor) setFill];
            NSRectFill(NSMakeRect(p.x - 4 * size + i * size, p.y + size + j * size, size, size));
        }
}
template <class Project>
inline NSBezierPath* line(float from, float to, float step, bool upper, const Project& project) {
    NSBezierPath* path = NSBezierPath.bezierPath;
    for (float z = from;; z = std::min(z + step, to)) {
        auto p = project(z, center(z) + (upper ? highLine(z) : 0));
        if (z == from)
            [path moveToPoint:p];
        else
            [path lineToPoint:p];
        if (z >= to)
            break;
    }
    return path;
}
inline void pointer(CGPoint p, float heading, float size, NSColor* accent) {
    NSBezierPath* arrow = NSBezierPath.bezierPath;
    auto point = [&](float x, float y) {
        return CGPointMake(p.x + size * (x * cosf(heading) + y * sinf(heading)),
                           p.y + size * (y * cosf(heading) - x * sinf(heading)));
    };
    [arrow moveToPoint:point(0, 1.08)];
    [arrow lineToPoint:point(.77, -.85)];
    [arrow lineToPoint:point(0, -.54)];
    [arrow lineToPoint:point(-.77, -.85)];
    [arrow closePath];
    stroke(arrow, NSColor.blackColor, 6);
    stroke(arrow, NSColor.whiteColor, 3);
    [accent setFill];
    [arrow fill];
}
template <class Draw> inline void forks(Draw draw) {
    if (glacier) {
        for (const auto& fork : ice::forks)
            draw(fork.start, fork.end);
    } else if (blackwater)
        draw(1248.f, 1407.f);
    else
        draw(1213.f, 1410.f);
}
inline void overview(float x, float y, float span, NSColor* accent, const Bike* bike = nullptr,
                     const Field* field = nullptr) {
    auto project = [&](float z, float lane) { return overviewPoint(x, y, span, z, lane); };

    auto road = line(0, finish, 3, false, project);
    auto border = [NSColor colorWithWhite:.02 alpha:.89];
    stroke(road, border, 11);
    forks([&](float a, float b) {
        auto shelf = line(a, b, 2, true, project);
        stroke(shelf, border, 8);
        stroke(shelf, accent, 3.5);
    });
    stroke(road, NSColor.whiteColor, 5);
    if (bike)
        stroke(line(0, finish * sat(bike->p.z / finish), 3, false, project), accent, 5);
    auto start = project(0, center(0));
    disk(start, 10, border);
    disk(start, 8, NSColor.whiteColor);
    disk(start, 5, accent);
    flag(project(finish, center(finish)), 6);
    if (blackwater || glacier || inlet)
        for (float z : {551.f, 1864.f}) {
            auto p = project(z, center(z));
            disk(p, 7, border);
            disk(p, 5, color(V{.3f, .83f, 1}));
        }
    if (field)
        for (int i = 0; i < int(field->riders.size()); ++i) {
            auto p = field->riders[i].b.p;
            disk(project(p.z, p.x), 7, border);
            disk(project(p.z, p.x), 5, team(i));
        }
    if (bike)
        pointer(project(bike->p.z, bike->p.x), pi * .5f, 10, accent);
}
template <class Fill, class Label>
inline void local(const Sim& sim, const Field* field, NSColor* accent, Fill fill, Label label) {
    auto& b = sim.b;
    auto white = NSColor.whiteColor;
    auto ink = [NSColor colorWithWhite:.025 alpha:.77];
    bool race = field && field->riders.size() == rivalCount;
    float x0 = race ? 1263 : 1359, w = 1549 - x0;
    float y0 = 588, h = 215, scale = 1.21f + (race ? 3.4f * smooth(40, 0, b.p.z) : 0);
    const auto& distance = distances();
    float progress = distance.at(b.p.z) / distance.metres.back();
    auto project = [&](float z, float x) {
        return CGPointMake(x0 + 95 + (x - b.p.x) * scale, y0 + 89 + (z - b.p.z) * scale);
    };
    fill(x0, y0, w, h, [ink colorWithAlphaComponent:.54]);
    fill(x0, y0 + h, w, 47, ink);
    label([NSString stringWithFormat:@"SPLIT   %d / 9", sim.checkpoint], x0 + 15, 827, 17, white);
    label([NSString stringWithFormat:@"%d%%", int(progress * 100)], 1534, 827, 18, white, 1);
    fill(x0, y0 + h - 2, w * progress, 3, accent);
    [NSGraphicsContext saveGraphicsState];
    NSRectClip(NSMakeRect(x0, y0, 190, h - 2));
    float from = std::clamp(b.p.z - 80, 0.f, finish), to = std::clamp(b.p.z + 115, 0.f, finish);
    auto road = line(from, to, 1, false, project);
    auto edge = [NSColor colorWithWhite:.01 alpha:.7];
    forks([&](float a, float end) {
        if (to <= a || from >= end)
            return;
        auto fork = line(std::max(from, a), std::min(to, end), 1, true, project);
        stroke(fork, edge, 10);
        stroke(fork, white, 5);
    });
    stroke(road, edge, 14);
    stroke(road, [white colorWithAlphaComponent:.9], 9);
    if (from < b.p.z && b.p.z > 0)
        stroke(line(from, std::min(finish, b.p.z), 1, false, project), [NSColor colorWithWhite:.49 alpha:1], 9);
    if (to == finish)
        flag(project(finish, center(finish)), 4);
    if (from == 0)
        disk(project(0, center(0)), 5, white);
    [NSGraphicsContext restoreGraphicsState];
    if (race) {
        // Keep a readable gap for each jersey even when the pack occupies
        // one pixel or another rider is beyond the local map.
        fill(x0 + 190, y0, 96, h - 2, [ink colorWithAlphaComponent:.63]);
        label(@"GAP  (M)", x0 + 238, y0 + 190, 14, white, .5);
        auto player = project(b.p.z, b.p.x);
        std::array<CGPoint, rivalCount> markers{};
        for (int i = 0; i < rivalCount; i++) {
            auto& other = field->riders[i].b;
            float dz = distance.at(raceStation(other)) - distance.at(raceStation(b));
            auto p = project(other.p.z, other.p.x);
            float y = y0 + 151 - i * 41;
            NSColor* tint = team(i);
            disk({x0 + 210., y}, 14, tint);
            label([NSString stringWithFormat:@"%d", rivalNumber(i)], x0 + 210, y, 14, NSColor.blackColor, .5);
            NSString* gap = other.done        ? @"FIN"
                            : fabsf(dz) < .5f ? @"0"
                                              : [NSString stringWithFormat:@"%+d", int(std::round(dz))];
            label(gap, x0 + 278, y, 17, white, 1);
            if (p.y < y0 + 8 || p.y > y0 + h - 10 || p.x < x0 + 8 || p.x > x0 + 182) {
                // A small coloured tick at the edge distinguishes a remote
                // rival from one sitting on the border of the local map.
                fill(x0 + 58 + 20 * i, dz > 0 ? y0 + h - 10 : y0 + 3, 15, 5, tint);
                continue;
            }
            // Spread clustered dots to the correct side of the rider.
            float sign = p.x < player.x ? -1.f : 1.f;
            if (hypot(p.x - player.x, p.y - player.y) < 17)
                p.x = player.x + sign * 17;
            for (int pass = 0; pass < i; pass++)
                for (int k = 0; k < i; k++)
                    if (hypot(p.x - markers[k].x, p.y - markers[k].y) < 13) {
                        if (fabs(p.x - player.x) < 66)
                            p.x = markers[k].x + sign * 13;
                        else
                            p.y = markers[k].y + (p.y > player.y ? -13 : 13);
                    }
            markers[i] = p;
            disk(p, 7, edge);
            disk(p, 5.5f, tint);
        }
    }
    pointer(project(b.p.z, b.p.x), b.yaw, 11, accent);
}
} // namespace red::route
