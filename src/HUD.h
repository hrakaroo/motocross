#pragma once
#import <Cocoa/Cocoa.h>
#include "Sim.h"
#include "RouteMap.h"
#include "Championship.h"
namespace red {
enum Mode { Title, Countdown, Race, Pause, Result, Replay };
// AppKit and the Metal title captures share the same upper-right control.
inline NSRect quitFrame(NSRect bounds, bool flipped = false) {
    CGFloat x = bounds.size.width / 1600, y = bounds.size.height / 900;
    CGFloat top = 57 * y, height = 60 * y;
    return NSMakeRect(NSMaxX(bounds) - 262 * x, flipped ? NSMinY(bounds) + top : NSMaxY(bounds) - top - height,
                      180 * x, height);
}
inline NSString* clockText(float t) {
    int cs = lroundf(t * 100);
    return [NSString stringWithFormat:@"%02d:%02d.%02d", cs / 6000, (cs / 100) % 60, cs % 100];
}
inline void hud(Renderer& render, const Sim& sim, Mode mode, float timer, float best, bool muted, bool low,
                int place = 0, const Field* field = nullptr, const Event& event = {}, float passClock = 0) {
    const Bike& b = sim.b;
    const int w = 1600, h = 900;
    auto texture = render.texture(w, h, false);
    static std::vector<uint32_t> pixels(w * h);
    std::fill(pixels.begin(), pixels.end(), 0);
    CGColorSpaceRef cs = CGColorSpaceCreateDeviceRGB();
    auto ctx = CGBitmapContextCreate(pixels.data(), w, h, 8, w * 4, cs,
                                     kCGBitmapByteOrder32Little | kCGImageAlphaPremultipliedFirst);
    CGColorSpaceRelease(cs);
    [NSGraphicsContext saveGraphicsState];
    NSGraphicsContext.currentContext = [NSGraphicsContext graphicsContextWithCGContext:ctx flipped:NO];
    auto white = NSColor.whiteColor, red = [NSColor colorWithSRGBRed:1 green:.24 blue:.085 alpha:1];
    auto black = [NSColor colorWithWhite:.028 alpha:.82];
    auto fill = [&](CGFloat x, CGFloat y, CGFloat a, CGFloat d, NSColor* c) {
        [c setFill];
        NSRectFill(NSMakeRect(x, y, a, d));
    };
    auto label = [&](NSString* text, float x, float y, float size, NSColor* color, float align = 0,
                     bool italic = false) {
        NSFont* face = italic ? [NSFont fontWithName:@"HelveticaNeue-CondensedBlack" size:size]
                              : [NSFont monospacedDigitSystemFontOfSize:size weight:NSFontWeightBold];
        if (!face)
            face = [NSFont boldSystemFontOfSize:size];
        auto attrs = @{
            NSFontAttributeName : face,
            NSForegroundColorAttributeName : color,
            NSKernAttributeName : @(italic ? -size * .022 : 0.4),
            NSObliquenessAttributeName : @(italic ? .18 : 0)
        };
        auto extent = [text sizeWithAttributes:attrs];
        [text drawAtPoint:NSMakePoint(x - extent.width * align, y - extent.height * .5) withAttributes:attrs];
    };
    auto shade = [&](float end) {
        auto g = [[NSGradient alloc] initWithStartingColor:[NSColor colorWithWhite:.02 alpha:.86]
                                               endingColor:[NSColor colorWithWhite:.015 alpha:0]];
        [g drawFromPoint:NSMakePoint(0, 0) toPoint:NSMakePoint(end, 0) options:0];
    };
    const Cup& cup = event.cup;
    auto gold = [NSColor colorWithSRGBRed:1 green:.77 blue:.33 alpha:1];
    auto soft = [NSColor colorWithWhite:.84 alpha:1];
    NSString* steering =
        (@[ @"Steering assist  High", @"Steering assist  Light", @"Steering assist  Off" ])[event.level()];
    auto difficulty = [&](float x, float y, float height) {
        float mid = y + height * .5f;
        bool locked = event.series && cup.rounds;
        fill(x, y, 241, height, black);
        if (!locked)
            label(@"L", x + 19, mid, 20, red);
        float left = x + (locked ? 16 : 39);
        label(locked ? (cup.complete() ? @"FINAL" : @"LOCKED") : @"DIFFICULTY", left, mid + 10, 18, white, 0,
              true);
        label(levelName(event.level()), x + 223, mid + 10, 20, white, 1, true);
        label(steering, left, mid - 11, 13, soft);
        for (int i = 0; i < 3; i++)
            fill(x + 195 + 11 * i, mid - 14, 8, 5,
                 i <= event.level() ? red : [white colorWithAlphaComponent:.25]);
    };
    auto entry = [&](int id, float x, float y) {
        NSColor* tint = id ? route::team(id - 1) : red;
        fill(x, y - 14, 6, 28, tint);
        label([NSString stringWithFormat:@"%02d", id ? rivalNumber(id - 1) : 27], x + 21, y, 21, tint);
        label(id ? [NSString stringWithUTF8String:rivalName(id - 1)] : @"YOU", x + 72, y, 23, white);
    };
    if (mode == Title && event.series) {
        shade(1180);
        fill(83, 810, 60, 5, gold);
        label(@"BRITISH COLUMBIA    /    CHAMPIONSHIP", 162, 813, 17, white);
        label(@"BC CUP", 72, 731, 110, white, 0, true);
        label(cup.complete() ? @"SERIES COMPLETE"
                             : [NSString stringWithFormat:@"ROUND   %d / %d", cup.rounds + 1, cup.stages],
              802, 712, 26, gold, 1, true);
        for (int i = 0; i < cup.stages; i++) {
            float cell = 732.f / cup.stages, x = 82 + i * cell;
            bool active = i == cup.rounds;
            fill(x, 571, cell - 6, 84, active ? red : black);
            label(courseName(i), x + 11, 624, 19, white, 0, true);
            NSString* weather = (@[ @"CLEAR", @"RAIN", @"DYNAMIC", @"DUSK" ])[i];
            label(i < cup.rounds
                      ? [NSString
                            stringWithFormat:@"WON BY    %@",
                                             cup.results[i][0]
                                                 ? [NSString
                                                       stringWithUTF8String:rivalName(cup.results[i][0] - 1)]
                                                 : @"YOU"]
                      : weather,
                  x + 11, 591, 14, i < cup.rounds ? gold : white);
        }
        fill(82, 257, 726, 299, black);
        label(@"STANDINGS", 110, 527, 17, soft);
        label(@"RIDING STYLE", 440, 527, 17, soft);
        label(@"PTS", 766, 527, 17, soft, 1);
        Order standing = cup.standings();
        for (int i = 0; i < 5; i++) {
            float y = 478 - 47 * i;
            int id = standing[i];
            label([NSString stringWithFormat:@"%d", i + 1], 112, y, 21, i ? white : gold);
            entry(id, 161, y);
            label(id ? [NSString stringWithUTF8String:rivalStyle(id - 1)] : kitName(event.kit), 440, y, 17,
                  soft);
            label([NSString stringWithFormat:@"%d", cup.points(id)], 765, y, 22, gold, 1);
        }
        label(@"10   /   7   /   5   /   3   /   1  PTS     •     Ties go to the latest result", 84, 227, 18,
              white);
        fill(82, 128, 303, 67, red);
        label(cup.complete() ? @"RETURN   /   NEW CUP" : @"RETURN   /   RACE", 233, 162, 26, white, .5, true);
        difficulty(392, 128, 67);
        fill(640, 128, 168, 67, black);
        label(@"H", 660, 162, 20, gold);
        label(@"COURSES", 699, 162, 22, white, 0, true);
        label(event.unlocked == 0
                  ? @"Finish round one to unlock Polar. Win the cup to unlock Crown."
                  : [NSString stringWithFormat:@"K    %@    /    %@", kitName(event.kit),
                                               event.unlocked == 1 ? @"Win the cup to unlock Crown."
                                                                   : @"All kits unlocked."],
              84, 78, 19, gold);
    } else if (mode == Title) {
        shade(1150);
        fill(83, 810, 60, 5, red);
        label(@"BRITISH COLUMBIA    /    CANADA", 162, 813, 17, white);
        label(@"REDLINE", 66, 712, 152, white, 0, true);
        label(@"SELECT COURSE", 82, 598, 18, white);
        fill(623, 579, 195, 37, black);
        label(@"←  →    /    C   SWITCH", 721, 598, 16, white, .5);
        for (int i = 0; i < courseCount; i++) {
            float cell = 744.f / courseCount, x = 82 + cell * i;
            bool active = courseIndex() == i;
            fill(x, 501, cell - 7, 63, active ? red : black);
            label([NSString stringWithFormat:@"%02d", i + 1], x + 9, 533, 14, active ? white : red);
            label(courseName(i), x + 34, 533, 18, white, 0, true);
        }
        fill(82, 288, 737, 205, [black colorWithAlphaComponent:.64]);
        route::overview(110, 409, 674, red);
        label([NSString stringWithFormat:@"%@    /    %.2f KM",
                                         inlet        ? @"COASTAL DUSK"
                                         : glacier    ? @"GLACIAL"
                                         : blackwater ? @"RAINFOREST"
                                                      : @"ALPINE",
                                         route::distances().metres.back() / 1000],
              105, 317, 17, white);
        if (best > 0)
            label([@"BEST    " stringByAppendingString:clockText(best)], 792, 317, 17, white, 1);
        auto option = [&](float x, float y, NSString* key, NSString* title) {
            fill(x, y, 241, 55, black);
            label(key, x + 20, y + 28, 20, red);
            label(title, x + 59, y + 28, 21, white, 0, true);
        };
        fill(82, 220, 241, 55, red);
        label(@"RETURN   /   RIDE", 201, 248, 25, white, .5, true);
        option(330, 220, @"N", place ? @"RACE   /   5" : @"SOLO");
        option(578, 220, @"T", b.changing ? @"DYNAMIC" : b.rain ? @"RAIN" : @"CLEAR");
        fill(82, 158, 241, 55, black);
        label(@"H", 101, 186, 20, gold);
        label(cup.complete() ? @"CUP RESULTS"
              : cup.rounds   ? @"RESUME CUP"
                             : @"BC CUP",
              139, 186, 22, gold, 0, true);
        difficulty(330, 158, 55);
        option(578, 158, @"K", [NSString stringWithFormat:@"%@   %d/3", kitName(event.kit), event.kit + 1]);
        label(@"↑  Gas    ↓  Brake    ← →  Steer    SPACE  Preload    TAB  Camera    E  Wheelie", 84, 121, 16,
              white);
        label(@"Air   ↑↓  Pitch    ←→  Steer    Shift + ↑↓  Flip    Shift + ←→  Whip    Option + ←→  Tabletop",
              84, 88, 16, white);
        label([NSString
                  stringWithFormat:@"G  Graphics  %@     R  Recover     P  Replay     M  Sound     ESC  Pause",
                                   graphicsName(event.quality)],
              84, 55, 16, white);
    } else if (mode == Result && event.series) {
        shade(950);
        fill(83, 811, 60, 5, gold);
        label([NSString stringWithFormat:@"BC CUP    /    %@    /    %@    /    ROUND   %d   OF   %d",
                                         levelName(cup.level), courseName(courseIndex()), cup.rounds,
                                         cup.stages],
              162, 813, 17, white);
        label(cup.complete() ? @"FINAL STANDINGS" : @"ROUND RESULTS", 68, 709, 87, white, 0, true);
        label([NSString stringWithFormat:@"%@   /   %d TRICK PTS   /   %d CRASHES", clockText(b.time),
                                         sim.score, sim.crashes],
              85, 638, 21, white);
        fill(82, 264, 566, 337, black);
        label(@"RIDER", 155, 567, 17, soft);
        label(@"ROUND", 481, 567, 17, soft, 1);
        label(@"CUP PTS", 615, 567, 17, soft, 1);
        auto order = cup.complete() ? cup.standings() : cup.results[cup.rounds - 1];
        for (int i = 0; i < 5; i++) {
            int id = order[i];
            float y = 514 - i * 52;
            label([NSString stringWithFormat:@"%d", i + 1], 106, y, 24, i ? white : gold);
            entry(id, 150, y);
            auto& result = cup.results[cup.rounds - 1];
            int rank = int(std::find(result.begin(), result.end(), id) - result.begin());
            label([NSString stringWithFormat:@"+%d", Cup::scores[rank]], 479, y, 21, white, 1);
            label([NSString stringWithFormat:@"%d", cup.points(id)], 615, y, 25, gold, 1);
        }
        if (event.reward)
            label([NSString
                      stringWithFormat:@"%@ KIT UNLOCKED    /    K  TO EQUIP IN MENU", kitName(event.reward)],
                  84, 222, 20, gold);
        fill(82, 119, 300, 67, red);
        label(cup.complete() ? @"RETURN   /   CUP" : @"RETURN   /   NEXT", 232, 153, 26, white, .5, true);
        label(@"P    HIGHLIGHT", 411, 153, 20, white);
        label(@"B    Back to courses", 84, 77, 19, white);
    } else if (mode == Pause || mode == Result) {
        shade(1100);
        label(mode == Pause ? @"PAUSED" : @"FINISH", 82, 637, 118, white, 0, true);
        label(clockText(b.time), 94, 506, 53, red);
        label(b.changing ? @"DYNAMIC" : b.rain ? @"RAIN" : @"CLEAR", 380, 506, 22, white);
        label(!event.series ? @"B    Courses & difficulty" : @"B    Back to courses", 94, 122, 20, white);
        if (place)
            label([NSString stringWithFormat:@"POSITION   %d / 5", place], 545, 506, 22, white);
        if (mode == Pause)
            label(@"E + GAS    Wheelie       Q    Scrub over lip       SPACE    Preload", 94, 76, 18, white);
        label([NSString stringWithFormat:@"%d TRICK PTS     /     %d CRASHES", sim.score, sim.crashes], 94, 438,
              23, white);
        if (best > 0)
            label([@"PERSONAL BEST    " stringByAppendingString:clockText(best)], 94, 393, 20, white);
        if (mode == Pause) {
            fill(860, 374, 672, 259, black);
            label(courseName(courseIndex()), 890, 590, 28, white, 0, true);
            label([@"DIFFICULTY    " stringByAppendingString:levelName(event.level())], 1500, 590, 20, gold, 1);
            label(steering, 1500, 563, 17, soft, 1);
            route::overview(896, 465, 600, red, &b, field);
            fill(860, 256, 672, 106, black);
            label(@"↓ + ← / →", 890, 326, 22, white);
            label(@"BRAKE SLIDE", 1023, 326, 22, red, 0, true);
            label(@"↑ + ← / →", 1216, 326, 22, white);
            label(@"POWER SLIDE", 1349, 326, 22, gold, 0, true);
            label(@"Hold through a fast turn. Ease off the brake or gas to regain grip.", 890, 286, 18, white);
            for (int row = 0; row < 2; row++) {
                float y = 353 - 33 * row;
                label(row ? @"+ SHIFT" : @"AIR", 94, y, 18, red);
                label(row ? @"↑  Frontflip" : @"↑  Nose down", 205, y, 20, white);
                label(row ? @"↓  Backflip" : @"↓  Nose up", 380, y, 20, white);
                label(row ? @"← →  Whip" : @"← →  Steer", 536, y, 20, white);
            }
            label(@"+ OPTION", 94, 287, 18, red);
            label(@"← →  Tabletop", 205, 287, 20, white);
            label(@"Release Shift or Option to steer or adjust pitch with the same arrow.", 94, 256, 16, white);
            label(
                [NSString stringWithFormat:
                              @"G  Graphics  %@     M  Audio  %@     TAB  Camera     P  Replay     R  Recover",
                              graphicsName(event.quality), muted ? @"Off" : @"On"],
                94, 215, 17, white);
        }
        if (mode == Result && field && field->riders.size() == rivalCount) {
            Order order = flagOrder(b, *field);
            auto rider = [&](int i) -> const Bike& { return i ? field->riders[i - 1].b : b; };
            fill(1030, 275, 480, 372, black);
            label(@"AT THE LINE", 1064, 602, 28, white, 0, true);
            label([@"DIFFICULTY    " stringByAppendingString:levelName(event.level())], 1477, 602, 20, gold, 1);
            for (int row = 0; row <= rivalCount; row++) {
                int i = order[row];
                const auto& a = rider(i);
                float y = 540 - 53 * row;
                label([NSString stringWithFormat:@"%d", row + 1], 1060, y, 21, white);
                entry(i, 1104, y);
                label(a.done ? clockText(a.time)
                             : [NSString
                                   stringWithFormat:@"%d M LEFT", int(ceilf(route::distances().metres.back() -
                                                                            route::distances().at(a.p.z)))],
                      1477, y, 20, white, 1);
            }
        }
        label(mode == Pause ? @"ESC    Resume       RETURN    Restart"
                            : @"RETURN    Race again       P    Replay",
              94, 183, 26, white);
    } else if (mode == Replay) {
        fill(52, 784, 157, 56, black);
        fill(52, 784, 6, 56, red);
        label(@"REPLAY", 79, 813, 27, white, 0, true);
        fill(1410, 784, 137, 56, black);
        label(@"P    EXIT", 1460, 810, 20, white);
    } else {
        fill(47, 781, 236, 72, black);
        fill(47, 781, 6, 72, red);
        label(clockText(std::max(0.f, b.time)), 72, 817, 39, white);
        fill(47, 774, 236 * route::distances().at(b.p.z) / route::distances().metres.back(), 7, red);
        if (place && mode != Countdown) {
            fill(47, 714, 125, 50, black);
            label([NSString stringWithFormat:@"%d / 5", place], 108, 739, 32, white, .5, true);
        }
        if (mode == Race && passClock > 0 && !b.crashed)
            label(@"PASS  +1", 197, 739, 23, gold, 0, true);
        fill(1326, 49, 223, 98, black);
        label([NSString stringWithFormat:@"%03d", int(length(b.v) * 3.6f)], 1442, 97, 65, white, 1, true);
        label(@"KM/H", 1460, 79, 17, white);
        label([NSString stringWithFormat:@"G %d", b.gear], 1460, 114, 23, red);
        fill(1326, 147, 223 * sat(b.rpm / 11600), 6, red);
        if (mode == Race && !b.crashed) {
            // Show the control the bike received, independent of its current
            // lean. A short fade keeps a quick correction visible.
            fill(1326, 26, 223, 23, black);
            float mid = 1437.5f;
            auto dim = [white colorWithAlphaComponent:.32];
            fill(mid - 1, 32, 2, 12, dim);
            for (int side : {-1, 1}) {
                float held = sat(side * sim.steerCue);
                float x = mid + side * 95;
                float span = 77;
                float start = side < 0 ? mid - 5 - span : mid + 5;
                fill(start, 36, span, 4, dim);
                if (held)
                    fill(side < 0 ? mid - 5 - span * held : start, 35, span * held, 6, red);
                auto marker = [NSBezierPath bezierPath];
                [marker moveToPoint:NSMakePoint(x + side * 7, 38)];
                [marker lineToPoint:NSMakePoint(x - side * 5, 46)];
                [marker lineToPoint:NSMakePoint(x - side * 5, 30)];
                [marker closePath];
                [(held ? gold : dim) setFill];
                [marker fill];
            }
        }
        if (b.brakeSlide > .5f && !b.crashed) {
            fill(1326, 163, 223, 44, black);
            label(fabsf(b.skid) > .9f ? @"BRAKE SLIDE" : @"REAR LOCK", 1437, 185, 26, red, .5, true);
        } else if (b.powerSlide && !b.crashed && b.brake < .1f && b.rearSlide() > .22f) {
            float fade = smooth(.22f, .56f, b.rearSlide());
            fill(1326, 163, 223, 44, [black colorWithAlphaComponent:.82f * fade]);
            label(@"POWER SLIDE", 1437, 185, 26, [gold colorWithAlphaComponent:fade], .5, true);
        }
        if (mode == Race)
            route::local(sim, field, red, fill, label);
        if (b.crashed) {
            fill(644, 781, 312, 72, black);
            fill(644, 781, 6, 72, red);
            label(@"R   /   RECOVER", 800, 817, 37, white, .5, true);
            if (b.crashTime > 1.f) {
                fill(678, 729, 244, 45, black);
                label(@"P    CRASH REPLAY", 800, 751, 19, white, .5);
            }
        } else if (sim.outsideTime > 0) {
            fill(594, 775, 412, 77, black);
            label([NSString stringWithFormat:@"RETURN TO TRAIL    %d", int(ceilf(3 - sim.outsideTime))], 800,
                  814, 30, white, .5, true);
        } else if (mode == Countdown) {
            int count = std::clamp(int(ceilf(timer)), 1, 3);
            float beat = timer - count + 1;
            fill(622, 728, 356, 125, black);
            fill(622, 728, 356 * sat(b.rpm / 10800), 6, red);
            label(@"REV   ↑  /  W  /  RT", 758, 815, 21, white);
            label([NSString stringWithFormat:@"%d RPM", int(b.rpm / 100) * 100], 758, 779, 26, red);
            label([NSString stringWithFormat:@"%d", count], 683, 795, 103 + 14 * smooth(.68f, 1, beat), white,
                  .5, true);
            for (int i = 0; i < 3; i++)
                fill(757 + i * 67, 748, 60, 7, i < 4 - count ? red : [NSColor colorWithWhite:.6 alpha:.37]);
        } else if (b.time < 1.05f && b.launchBrace > 0 && !b.trick) {
            float alpha = 1 - smooth(.66f, 1.05f, b.time);
            auto green = [NSColor colorWithSRGBRed:.24 green:1 blue:.55 alpha:alpha];
            fill(688, 742, 224, 111, [black colorWithAlphaComponent:.85 * alpha]);
            fill(688, 742, 224, 7, green);
            label(@"GO!", 800, 802, 91, green, .5, true);
        } else if (b.trick || (b.air > .07f && b.weight)) {
            if (b.trick) {
                fill(620, 758, 360, 83, black);
                NSArray* names = @[ @"", @"BACKFLIP", @"FRONTFLIP", @"WHIP", @"TABLETOP" ];
                NSString* name = names[b.trick];
                if (b.trick >= 3)
                    name = [name stringByAppendingString:b.trickSide < 0 ? @" LEFT" : @" RIGHT"];
                if (b.chain > 1)
                    name = [name stringByAppendingFormat:@"  ×%d", b.chain];
                label(name, 800, b.weight ? 815 : 800, b.weight ? 34 : 40, white, .5, true);
            } else
                fill(710, 792, 180, 40, black);
            if (b.weight)
                label(b.weight < 0 ? @"NOSE UP" : @"NOSE DOWN", 800, b.trick ? 779 : 812, 20, gold, .5);
        } else if (sim.shortJump > 0) {
            fill(681, 783, 238, 59, black);
            label(@"NEED MORE AIR", 800, 812, 24, gold, .5, true);
        } else if (sim.gradeAge < 1.52f && sim.grade != NoJump) {
            NSArray* grades = @[ @"", @"PERFECT", @"CLEAN", @"HEAVY", @"SKETCHY" ];
            NSString* detail = sim.recovery > 0 ? @"EASE OFF  /  STRAIGHTEN"
                               : sim.points > 0
                                   ? [NSString stringWithFormat:@"%d TRICK%@    +%d", sim.combo,
                                                                sim.combo > 1 ? @"S" : @"", sim.points]
                                   : [NSString stringWithFormat:@"%.2f S   /   AIR", sim.flightTime];
            fill(656, 755, 288, 90, black);
            label(grades[sim.grade], 800, 816, 35, white, .5, true);
            label(detail, 800, 778, 16, sim.recovery > 0 ? red : white, .5);
        } else if (fabsf(b.scrub) > .36f || b.manual > .46f) {
            label(b.manual > .46f ? @"WHEELIE" : @"SCRUB", 800, 814, 34, white, .5, true);
        } else if (sim.score) {
            fill(681, 783, 238, 59, black);
            label([NSString stringWithFormat:@"%d PTS", sim.score], 800, 812, 31, white, .5, true);
        }
    }
    if (mode == Title) {
        NSRect rect = quitFrame(NSMakeRect(0, 0, w, h));
        float x = NSMinX(rect), y = NSMidY(rect);
        [black setFill];
        NSRectFill(rect);
        label(@"QUIT", x + 25, y, 25, white, 0, true);
        label(@"⌘Q", NSMaxX(rect) - 24, y, 21, red, 1);
    }
    [NSGraphicsContext restoreGraphicsState];
    CGContextRelease(ctx);
    [texture replaceRegion:MTLRegionMake2D(0, 0, w, h) mipmapLevel:0 withBytes:pixels.data() bytesPerRow:w * 4];
    render.hud = texture;
}
} // namespace red
