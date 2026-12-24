#import <Cocoa/Cocoa.h>
#include "Render.h"
#include "Sim.h"
#include "Audio.h"
#include "HUD.h"
using namespace red;
static Renderer renderer;
static bool save(id<MTLTexture> t, NSString* path) {
    int w = t.width, h = t.height;
    NSBitmapImageRep* image = [[NSBitmapImageRep alloc] initWithBitmapDataPlanes:nil
                                                                      pixelsWide:w
                                                                      pixelsHigh:h
                                                                   bitsPerSample:8
                                                                 samplesPerPixel:4
                                                                        hasAlpha:YES
                                                                        isPlanar:NO
                                                                  colorSpaceName:NSDeviceRGBColorSpace
                                                                     bytesPerRow:w * 4
                                                                    bitsPerPixel:32];
    auto ptr = image.bitmapData;
    [t getBytes:ptr bytesPerRow:w * 4 fromRegion:MTLRegionMake2D(0, 0, w, h) mipmapLevel:0];
    for (int i = 0; i < w * h * 4; i += 4) {
        std::swap(ptr[i], ptr[i + 2]);
        ptr[i + 3] = 255;
    }
    return [[image representationUsingType:NSBitmapImageFileTypePNG properties:@{}] writeToFile:path
                                                                                     atomically:YES];
}
#include "Play.h"
#include "Preview.h"
static int proof(bool bench) {
    Sim sim(&renderer.objects, rainDemo, dynamicDemo);
    std::deque<Bike> path;
    auto out = renderer.texture(1920, 1080, false);
    auto shot = [&](const Sim& sample, NSString* name, Mode mode, int angle) {
        if (dynamicDemo)
            name = [@"dynamic-" stringByAppendingString:name];
        if (rainDemo)
            name = [@"rain-" stringByAppendingString:name];
        hud(renderer, sample, mode, mode == Countdown ? -sample.b.time : 0, 0, false, false);
        int frames = bench ? 32 : 1;
        for (int i = 0; i < frames; i++)
            @autoreleasepool {
                double start = CACurrentMediaTime();
                auto cb = renderer.draw(out, sample.b, angle, true, &path);
                double cpu = 1000 * (CACurrentMediaTime() - start);
                [cb commit];
                [cb waitUntilCompleted];
                if (cb.error) {
                    NSLog(@"%@", cb.error);
                    return false;
                }
                double gpu = 1000 * (cb.GPUEndTime - cb.GPUStartTime);
                if (i == frames - 1)
                    printf("%s %.2f ms GPU %d triangles\n", name.UTF8String, gpu, renderer.triangles);
                if (i >= 2) {
                    timeset.gpus.push_back(gpu);
                    timeset.cpus.push_back(cpu);
                }
            }
        return bench || save(out, [NSString stringWithFormat:@"build/%@.png", name]);
    };
    Sim launch = sim;
    for (int i = -360; i < 0; i++) {
        launch.gate({1});
        launch.b.time = i * dt;
        path.push_back(launch.b);
        if (i == -349 && !shot(launch, @"count-3", Countdown, 0))
            return 2;
        if (i == -180 && !shot(launch, @"count-2", Countdown, 0))
            return 2;
        if (i == -60 && !shot(launch, @"rev", Countdown, 0))
            return 2;
    }
    launch.b.time = 0;
    if (!shot(launch, @"go", Race, 0))
        return 2;
    for (int i = 1; i <= 150; i++) {
        launch.step({1});
        path.push_back(launch.b);
        if (i == 28 && !shot(launch, @"grip", Race, 6))
            return 2;
        if (i == 69 && (!shot(launch, @"wheelie", Race, 0) || !shot(launch, @"drive", Race, 4)))
            return 2;
    }
    path.clear();
    Sim skid = sim;
    while (!skid.b.crashed && skid.b.p.z < 208 && skid.b.time < 20)
        skid.step(pilot(skid.b));
    for (int i = 0; i <= 225; i++) {
        skid.step(skidApproach(skid.b, i));
        path.push_back(skid.b);
        if (i == 144) {
            if (skid.b.brakeSlide < .55f || skid.b.crashed)
                return 8;
            if (!shot(skid, @"lock", Race, 0) || !shot(skid, @"lever", Race, 6))
                return 2;
        }
    }
    if (skid.b.crashed || skid.b.brakeSlide > .08f)
        return 8;
    if (!shot(skid, @"release", Race, 0) || !shot(skid, @"paused", Pause, 0))
        return 2;
    path.clear();
    Sim compression = sim, landing = sim;
    float maxTravel = -1, maxStrike = -1;
    for (int z : {-1,  0,    12,   100,  210,  262,  300,  540,  550,  583,  650,  760,  788, 800,
                  980, 1014, 1100, 1201, 1246, 1450, 1630, 1641, 1648, 1678, 1862, 2290, 2300}) {
        while (sim.b.p.z < z && !sim.b.crashed && !sim.b.done && sim.b.time < 160) {
            Input u = pilot(sim.b);
            if (sim.b.p.z > 1624 && sim.b.p.z < 1650)
                u.trick = 1;
            sim.step(u);
            path.push_back(sim.b);
            float travel = sim.b.front + sim.b.rear;
            if (sim.b.p.z > 1050 && sim.b.p.z < 1150 && travel > maxTravel) {
                maxTravel = travel;
                compression = sim;
            }
            if (sim.b.p.z > 1650 && sim.b.p.z < 1690 && sim.b.contacts && sim.b.impact > maxStrike) {
                maxStrike = sim.b.impact;
                landing = sim;
            }
        }
        if (sim.b.crashed || sim.b.time >= 160)
            return 4;
        if (!shot(sim, [NSString stringWithFormat:@"%d", z],
                  z < 0        ? Title
                  : sim.b.done ? Result
                               : Race,
                  z < 0                    ? 2
                  : z == 1641 || z == 1648 ? 3
                                           : 0))
            return 2;
        if ((z == 210 || z == 760) && !shot(sim, z == 210 ? @"right" : @"left", Race, 5))
            return 2;
        if (z == 100 && (!shot(sim, @"helmet", Race, 6) || !shot(sim, @"trail", Race, 1)))
            return 2;
        if (z == 550 && !shot(sim, @"spray", Race, 6))
            return 2;
        if (z == 650 && !shot(sim, @"clearance", Race, 6))
            return 2;
        if (z == 300 && !shot(sim, @"timber", Race, 6))
            return 2;
        if (z == 1862 && !shot(sim, @"ford", Race, 6))
            return 2;
        if (z == 550 && !shot(sim, @"splash", Replay, 3))
            return 2;
        if (z == 1648 && !shot(sim, @"replay", Replay, 3))
            return 2;
    }
    if (!sim.b.done || !sim.score || maxStrike <= 0)
        return 3;
    path.clear();
    if (!shot(compression, @"compression", Race, 3) || !shot(landing, @"landing", Race, 3))
        return 2;
    Sim shelf(&renderer.objects, rainDemo, dynamicDemo);
    shelf.place(1205);
    shelf.ticks = 120 * 65;
    for (int z : {1243, 1280, 1309, 1366, 1415}) {
        while (shelf.b.p.z < z && !shelf.b.crashed && shelf.b.time < 95) {
            shelf.step(shelfPilot(shelf.b));
            path.push_back(shelf.b);
        }
        if (shelf.b.crashed || shelf.b.p.z < z)
            return 7;
        if (!shot(shelf, [NSString stringWithFormat:@"shelf-%d", z], Race, z == 1309 ? 3 : 0))
            return 2;
    }
    path.clear();
    Sim crash(&renderer.objects, rainDemo, dynamicDemo);
    while (!crash.b.crashed && crash.b.time < 27) {
        auto u = pilot(crash.b);
        if (crash.b.p.z > 375)
            u.trick = 1;
        crash.step(u);
    }
    if (!crash.b.crashed)
        return 5;
    for (int i = 1; i <= 560; i++) {
        crash.step({});
        path.push_back(crash.b);
        if (i == 24 && !shot(crash, @"eject", Race, 0))
            return 2;
        if (i == 65 && !shot(crash, @"crash", Race, 3))
            return 2;
        if (i == 110 && !shot(crash, @"roll", Race, 0))
            return 2;
        if (i == 560 && !shot(crash, @"rest", Race, 3))
            return 2;
    }
    crash.recover();
    for (int i = 0; i < 146; i++) {
        crash.step({});
        path.push_back(crash.b);
        if (i == 10 && !shot(crash, @"mount", Race, 3))
            return 2;
        if (i == 67 && !shot(crash, @"mount-boot", Race, 3))
            return 2;
        if (i == 119 && !shot(crash, @"mount-chase", Race, 3))
            return 2;
        if (i == 145 && !shot(crash, @"damaged", Race, 6))
            return 2;
    }
    path.clear();
    Sim granite(&renderer.objects, rainDemo, dynamicDemo);
    granite.place(765);
    granite.b.v = forward(granite.b.yaw) * 20;
    granite.spin[0] = granite.spin[1] = 20 / bike::radius;
    while (!granite.b.crashed && granite.b.time < 3) {
        granite.step({.7f, 0, 1});
        path.push_back(granite.b);
    }
    if (granite.failure != Fall::Obstacle)
        return 6;
    for (int i = 0; i < 55; i++) {
        granite.step({});
        path.push_back(granite.b);
    }
    if (!shot(granite, @"granite", Race, 0))
        return 2;
    if (bench)
        timeset.report();
    return 0;
}
// Exercise the same countdown, grid, camera, replays, and HUD as the window.
static int fieldProof(bool bench) {
    Run r(true);
    FrameBudget budget;
    int levels[5]{};
    r.racing = true;
    r.mode = Title;
    auto out = renderer.texture(1920, 1080, false);
    auto shot = [&](NSString* label, int camera = -1) {
        NSString* name = [NSString stringWithFormat:@"build/%@-%@%@.png",
                                                    inlet        ? @"inlet"
                                                    : glacier    ? @"glacier"
                                                    : blackwater ? @"falls"
                                                                 : @"ridge",
                                                    rainDemo      ? @"rain-"
                                                    : dynamicDemo ? @"dynamic-"
                                                                  : @"",
                                                    label];
        Bike b = r.update(0, {});
        hud(renderer, r.sim, r.mode, r.clock, 0, false, false, r.field.position, &r.field, r.event,
            r.passClock);
        for (int i = 0; i < (bench ? 26 : 1); i++)
            @autoreleasepool {
                if (adaptiveBench)
                    renderer.renderHeight = budget.height();
                double start = CACurrentMediaTime();
                auto cb = renderer.draw(out, b, camera < 0 ? r.camera(b) : camera, true,
                                        r.mode == Countdown ? &r.gateHistory : &r.reel,
                                        r.mode == Replay ? r.cursor : SIZE_MAX, r.pack(),
                                        r.mode == Replay ? nullptr : &r.sim.ruts, &r.podium);
                double cpu = 1000 * (CACurrentMediaTime() - start);
                [cb commit];
                [cb waitUntilCompleted];
                if (cb.error)
                    return false;
                double gpu = 1000 * (cb.GPUEndTime - cb.GPUStartTime);
                if (adaptiveBench) {
                    if (i >= 2)
                        levels[budget.step]++;
                    budget.observe(gpu);
                }
                if (i >= 2) {
                    timeset.cpus.push_back(cpu);
                    timeset.gpus.push_back(gpu);
                }
                if (i == 0)
                    printf("%s z=%.1f GPU %.2f ms CPU %.2f ms\n", name.UTF8String, b.p.z, gpu, cpu);
            }
        fflush(stdout);
        return bench || save(out, name);
    };
    if (!bench) {
        // Exercise real title actions and an actual draw from the other
        // scene. Both GPU geometry and collision storage must survive.
        int initial = courseIndex();
        auto mesh = renderer.terrain.front().verts;
        auto collider = renderer.objects.data();
        double switching = 0;
        for (int i = 0; i < 3 * courseCount; i++) {
            double start = CACurrentMediaTime();
            r.action(8);
            switching += CACurrentMediaTime() - start;
            if (renderer.course != courseIndex() || courseIndex() != (initial + i + 1) % courseCount ||
                r.sim.objects != &renderer.objects || renderer.objects.empty())
                return 10;
            if (!i && (renderer.terrain.front().verts == mesh || !shot(@"alternate")))
                return 10;
        }
        if (renderer.terrain.front().verts != mesh || renderer.objects.data() != collider)
            return 10;
        printf("Mean course selection %.3f ms (%d switches, excluding rendering)\n",
               switching * 1000 / (3 * courseCount), 3 * courseCount);
        r.sim.b.rain = rainDemo;
        r.sim.b.changing = dynamicDemo;
    }
    if (!shot(@"title"))
        return 2;
    r.action(36);
    for (int k = 0; k < 360; k++) {
        r.update(1. / 120, {1});
        if (k == 15 && !shot(@"gate"))
            return 2;
        if (k == 156 && !shot(@"pan"))
            return 2;
        if (k == 338 && !shot(@"grid"))
            return 2;
    }
    auto& b = r.sim.b;
    std::vector<int> views = {1,    9,    22,   62,   110,  210,  390,  518,  531,  541,  548,  653, 790,
                              1100, 1300, 1450, 1630, 1647, 1679, 1836, 1848, 1858, 1865, 2059, 2300};
    if (inlet && !bench) {
        views.insert(views.end(), {212, 395, 695, 705, 850, 1005, 1390, 1490, 1722, 1900, 2020, 2130, 2240});
        std::sort(views.begin(), views.end());
    }
    if (glacier && !bench) {
        // Each entire span uploads with the tile containing its first plank.
        // Its draw bounds must still include the far abutment.
        for (auto span : ice::spans) {
            const auto& tile = renderer.terrain.at(1 + int(span.start / 40));
            if (!tile.overlaps(span.end, span.end)) {
                fprintf(stderr, "Bridge bounds end at %.1f before exit %.1f\n", tile.maxZ, span.end);
                return 11;
            }
        }
        views.insert(views.end(), {415, 433, 468, 702, 1724, 1748, 1790, 2250});
        std::sort(views.begin(), views.end());
    }
    for (int z : views) {
        while (b.p.z < z && !b.done && !b.crashed && b.time < 182)
            r.update(1. / 120, {});
        if (b.crashed || b.time >= 182) {
            fprintf(stderr, "Stopped at %.1f with fall %d\n", b.p.z, int(r.sim.failure));
            shot(@"stopped");
            return 9;
        }
        if (!shot([NSString stringWithFormat:@"%d", z]))
            return 2;
        if (!bench && ((glacier && (z == 468 || z == 1790)) || (inlet && (z == 210 || z == 2020)))) {
            if (!shot([NSString stringWithFormat:@"%d-high", z], 1) ||
                !shot([NSString stringWithFormat:@"%d-helmet", z], 6))
                return 2;
        }
        if (z == 9 && !shot(@"helmet", 6))
            return 2;
        if (z == 210 && !shot(@"bend", 5))
            return 2;
        if (z == 541 && !shot(@"water", 6))
            return 2;
        if (!bench && z == 1300) {
            r.action(53);
            if (!shot(@"pause-map"))
                return 2;
            r.action(53);
        }
        if (z == 1647 && !shot(@"air", 3))
            return 2;
    }
    if (!b.done)
        return 3;
    r.action(35);
    r.update(1., {});
    if (!shot(@"replay"))
        return 2;
    if (bench && adaptiveBench)
        printf("Auto counts at 1080, 990, 900, 810, 720: %d %d %d %d %d\n", levels[0], levels[1], levels[2],
               levels[3], levels[4]);
    if (bench)
        timeset.report();
    return 0;
}
// Run the production menu and pilot with an isolated event. No settings,
// personal bests or real cup progress are written during proof runs.
static int cupProof() {
    Run r(true);
    r.mode = Title;
    r.racing = true;
    auto out = renderer.texture(1920, 1080, false);
    auto frame = [&](NSString* name) {
        @autoreleasepool {
            Bike b = r.update(0, {});
            hud(renderer, r.sim, r.mode, r.clock, 0, false, false, r.field.position, &r.field, r.event,
                r.passClock);
            auto cb = renderer.draw(out, b, r.camera(b), true, &r.reel, r.mode == Replay ? r.cursor : SIZE_MAX,
                                    r.pack(), r.mode == Replay ? nullptr : &r.sim.ruts, &r.podium);
            [cb commit];
            [cb waitUntilCompleted];
            if (cb.error || !save(out, [NSString stringWithFormat:@"build/cup-%@.png", name]))
                return false;
            printf("cup-%s %.1fm, %.2fs, place %d, kit %d\n", name.UTF8String, b.p.z, r.sim.b.time,
                   r.field.position, b.kit);
            fflush(stdout);
            return true;
        }
    };
    r.action(37);
    if (r.event.level() != 2 || !frame(@"pro"))
        return 1;
    r.action(37);
    if (r.event.level() != 0 || !frame(@"rookie"))
        return 1;
    r.action(37);
    r.action(4);
    if (r.event.level() != 1 || !frame(@"start"))
        return 1;
    for (int round = 0; round < courseCount; round++) {
        if (courseIndex() != round || r.mode != Title)
            return 2;
        if (round == 1)
            r.action(40);
        r.action(36);
        r.update(3, {1});
        while (r.mode == Race && !r.sim.b.crashed && r.sim.b.time < 200)
            r.update(1. / 60, {});
        if (r.mode != Result || r.event.cup.rounds != round + 1)
            return 3;
        r.update(2.1, {});
        if (!frame([NSString stringWithFormat:@"round%d", round + 1]))
            return 4;
        r.action(35);
        r.update(2.6, {});
        if (!frame([NSString stringWithFormat:@"replay%d", round + 1]))
            return 5;
        r.action(35);
        r.action(36);
        if (!frame([NSString stringWithFormat:@"board%d", round + 1]))
            return 6;
    }
    r.action(4);
    r.event.unlocked = 2;
    r.action(40);
    if (!frame(@"crown"))
        return 7;
    timeset.report();
    return 0;
}
int main(int argc, char** argv) {
    @autoreleasepool {
        for (int i = 1; i < argc; i++)
            if (!strcmp(argv[i], "--rain"))
                rainDemo = true;
            else if (!strcmp(argv[i], "--dynamic"))
                dynamicDemo = true;
            else if (!strcmp(argv[i], "--auto"))
                adaptiveBench = true;
            else if (!strcmp(argv[i], "--pack"))
                packDemo = true;
            else if (!strcmp(argv[i], "--falls"))
                setCourse(1);
            else if (!strcmp(argv[i], "--inlet"))
                setCourse(3);
            else if (!strcmp(argv[i], "--glacier"))
                setCourse(2);
        if (!renderer.init())
            return 1;
        if (argc > 1 && (!strcmp(argv[1], "--preview") || !strcmp(argv[1], "--start")))
            return preview(renderer, !strcmp(argv[1], "--start"));
        if (argc > 1 && !strcmp(argv[1], "--cup"))
            return cupProof();
        if (argc > 1 && !strcmp(argv[1], "--controls"))
            return preview(renderer, true, true);
        if (argc > 1 && (!strcmp(argv[1], "--field") || !strcmp(argv[1], "--field-bench")))
            return fieldProof(!strcmp(argv[1], "--field-bench"));
        if (argc > 1 && !strcmp(argv[1], "--proof"))
            return courseIndex() ? fieldProof(false) : proof(false);
        if (argc > 1 && !strcmp(argv[1], "--bench"))
            return courseIndex() ? fieldProof(true) : proof(true);
        fullTour = argc > 1 && !strcmp(argv[1], "--tour");
        return play(fullTour || (argc > 1 && !strcmp(argv[1], "--display")));
    }
}
