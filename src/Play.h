#pragma once
#import <GameController/GameController.h>
#include <array>
#include <atomic>
#include <deque>
#include <numeric>
#include <mutex>
#include <mach/mach.h>
namespace red {
constexpr int leftKey = 123, rightKey = 124, downKey = 125, upKey = 126;
inline int steeringSide(int key) {
    return key == leftKey || key == 0 ? -1 : key == rightKey || key == 2 ? 1 : 0;
}
inline Input keyboard(const std::array<bool, 128>& keys, bool airborne, int pitchKey = 0, Input u = {},
                      int lastSide = 0) {
    // Resolve at each physics tick, including a takeoff or touchdown
    // halfway through a display frame. WASD and the pad retain direct drive.
    bool brake = keys[1] || (!airborne && keys[downKey]);
    if (brake)
        u.brake = 1;
    else if (keys[13] || (!airborne && keys[upKey]))
        u.throttle = 1;
    // A brief loss of contact must never interrupt a turn. Also let an
    // explicit keyboard press override a drifting controller stick.
    bool right = keys[2] || keys[rightKey], left = keys[0] || keys[leftKey];
    if (left || right)
        u.steer = left && right ? lastSide : int(right) - int(left);
    u.preload |= keys[49];
    u.wheelie |= keys[14]; // E
    u.scrub |= keys[12];   // Q
    if (airborne && pitchKey)
        u.weight = pitchKey == upKey ? 1.f : -1.f;
    return u;
}
inline bool rainDemo = false, dynamicDemo = false;
struct Run {
    Sim sim;
    Event event;
    bool freeRace = true;
    int freeCourse = 0, raceNumber = 0;
    int lastPlace = 1;
    Order podium{};
    float passClock = 0;
    // A race highlight can include a pass, the best jump and the flag.
    // Use tape indices, including the gaps in race time caused by recovery.
    std::deque<std::pair<size_t, size_t>> clips;
    size_t passAt = 0;
    bool racing = false;
    Field field;
    RaceTape opponents, grid;
    const RaceTape* pack() const {
        return !racing || mode == Title                    ? nullptr
               : mode == Countdown || opponents[0].empty() ? &grid
                                                           : &opponents;
    }
    int camera(const Bike& b) const {
        if (mode == Title)
            return 2;
        if (mode == Result && event.series)
            return 7;
        if (b.mount > 0)
            return 3;
        if (mode == Replay && (b.crashed || b.air > .35f))
            return 3;
        return view == 2 ? 6 : view;
    }
    Mode mode = Title, prior = Title;
    bool mute = false, low = false, demo = false;
    float best = 0, clock = 0;
    int view = 0, gateTicks = 0;
    std::array<bool, 128> keys{};
    // Arrow and A/D presses can overlap as a rider changes direction.
    // Remember the newest side, and retain a complete tap that AppKit
    // delivered between two simulation updates.
    int lastSide = 0, unsampledKey = -1, tapTicks = 0;
    double pressTime = 0;
    void clearTap() {
        unsampledKey = -1;
        tapTicks = 0;
    }
    // Only vertical arrows pressed during this flight can control pitch.
    // Keep the older press too so releasing a counter-input restores it.
    int heldPitch = 0, previousPitch = 0;
    bool shiftHeld = false;
    int pitchKey() const { return shiftHeld ? 0 : heldPitch; }
    // Only an arrow pressed as part of a trick chord is reserved in flight.
    // Adding a modifier to an existing turn leaves that turn alone.
    std::array<int, 2> sideChord{};
    void modifiers(bool shift, bool tabletop) {
        shiftHeld = shift;
        for (int& move : sideChord)
            if ((move == 3 && !shift) || (move == 4 && !tabletop))
                move = 0;
    }
    Input rideInput(Input pad) const {
        auto held = keys;
        if (sim.b.air > 0) {
            if (sideChord[0])
                held[leftKey] = false;
            if (sideChord[1])
                held[rightKey] = false;
        }
        Input u = keyboard(held, sim.b.air > 0, pitchKey(), pad, lastSide);
        if (tapTicks)
            u.steer = lastSide;
        u.steeringHelp = event.steeringHelp();
        u.player = true;
        return u;
    }
    int pendingTrick = 0, pendingSide = 1;
    int lipTicks = 0, lipMove = 0;
    float pendingScale = 1;
    // Estimate remaining clearance at the time of commitment. Scale the
    // angle and duration together so a short tabletop never spins faster.
    void requestTrick(int move, int side) {
        const auto& b = sim.b;
        if (pendingTrick || (b.trick && b.progress < 1) || sim.landing.trick)
            return;
        bool flip = move <= 2;
        float duration = flip ? Sim::flipDuration : Sim::sideDuration;
        float wait = std::max(0.f, .07f - b.air);
        float margin = flip ? 0.f : .048f;
        float usable = duration;
        V heading = forward(b.yaw);
        for (int i = 1; i <= 48; ++i) {
            float t = wait + (duration + margin) * i / 48;
            V p = b.p + b.v * t - up * (.5f * bike::gravity * t * t);
            bool contact = p.y < height(p.x, p.z) + bike::radius + .04f;
            // On a crest a tire can meet the slope well before the axle
            // midpoint. Project both wheels at full suspension extension.
            if (!flip && t > .18f) {
                float angle = b.pitch + sim.pitchRate * t;
                V axle = bike::halfBase * (heading * cosf(angle) + up * sinf(angle));
                for (V hub : {p - axle, p + axle})
                    contact |= hub.y < height(hub.x, hub.z) + bike::radius + bike::sag;
            }
            if (contact) {
                usable = t - wait - margin;
                if (flip || usable < .28f) {
                    sim.shortJump = .64f;
                    return;
                }
                break;
            }
        }
        pendingTrick = move;
        pendingSide = side;
        pendingScale = usable / duration;
    }
    void clearAir() {
        heldPitch = previousPitch = pendingTrick = lipTicks = 0;
        shiftHeld = false;
        sideChord = {};
        pendingSide = 1;
        pendingScale = 1;
    }
    // Tricks are one-shot actions. Pitch follows a held arrow as soon as
    // Shift is released, even if there was too little airtime for a flip.
    void keyDown(int key, bool shifted, bool tabletop = false, double time = 0) {
        if (key < 0 || key >= int(keys.size()) || keys[key])
            return;
        if (mode == Title && (key == leftKey || key == rightKey)) {
            action(key == rightKey ? 8 : leftKey);
            return;
        }
        keys[key] = true;
        if (int side = steeringSide(key)) {
            clearTap();
            lastSide = side;
            if (mode == Race && !sim.b.crashed && (key < leftKey || (!shifted && !tabletop))) {
                unsampledKey = key;
                pressTime = time;
            }
        }
        if (key < leftKey || key > upKey) {
            action(key);
            return;
        }
        const auto& b = sim.b;
        if (mode != Race || b.crashed)
            return;
        modifiers(shifted, tabletop);
        if (key == upKey || key == downKey) {
            if (!b.air)
                return;
            previousPitch = heldPitch;
            heldPitch = key;
            if (shifted)
                requestTrick(key == upKey ? 2 : 1, 1);
            return;
        }
        if (!shifted && !tabletop)
            return;
        int side = key == leftKey ? -1 : 1;
        int move = shifted ? 3 : 4;
        sideChord[key - leftKey] = move;
        if (b.air > Sim::airborneDelay) {
            requestTrick(move, side);
        } else if (b.air || b.v.z > 6) {
            // The front wheel may be up while the rear is still on the lip.
            // Downhill takeoffs can have negative vertical speed. Require
            // actual flight within the buffer, never a particular climb rate.
            lipTicks = 22; // ~115 ms before takeoff plus 65 ms clear of the ground
            lipMove = side * move;
        }
    }
    void keyUp(int key, double time = 0) {
        if (key == unsampledKey && key >= 0) {
            // Preserve the measured duration, bounded to one game frame's
            // maximum catch-up. Never extend an already sampled hold.
            double duration = std::clamp(time - pressTime, 1. / 30, .1);
            tapTicks = int(std::lround(duration / dt));
            unsampledKey = -1;
        }
        if (key >= 0 && key < int(keys.size()))
            keys[key] = false;
        if (key == leftKey || key == rightKey)
            sideChord[key - leftKey] = 0;
        if (key == heldPitch) {
            heldPitch = previousPitch;
            previousPitch = 0;
        } else if (key == previousPitch)
            previousPitch = 0;
    }
    double acc = 0;
    std::deque<Bike> reel, gateHistory;
    size_t cursor = 0, highlight = 0, replayEnd = 0;
    float interest = 0;
    // A following rider crosses the expanding cone of dirt behind
    // a driven wheel. Lateral offset, separation and grip limit exposure.
    void traffic() {
        auto& b = sim.b;
        if (b.crashed || b.done)
            return;
        for (auto& rival : field.riders) {
            auto& other = rival.b;
            if (other.done || other.crashed || !(other.contacts & 2))
                continue;
            V offset = other.rearPatch - b.p;
            float gap = dot(offset, forward(other.yaw));
            if (gap < .4f || gap > 10 || fabsf(offset.y) > 2)
                continue;
            float side = dot(offset, right(other.yaw)) + .21f * gap * other.rearThrow;
            float cone =
                smooth(.89f + .21f * gap, .18f, fabsf(side)) * smooth(10, 2, gap) * sat(length(other.v) / 12);
            float mud = other.rearMud + .33f * other.wetness();
            float spray = cone * (.18f + 1.46f * mud + .64f * other.driveSlip);
            b.dirt = sat(b.dirt + dt * spray * .38f * (1 - b.dirt));
            b.drops = sat(b.drops + dt * spray * mud * (1 - b.drops));
            b.soilLoad = sat(b.soilLoad + dt * .35f * spray * (1 - b.soilLoad));
        }
        passClock = std::max(0.f, passClock - dt);
        if (field.position != lastPlace) {
            if (b.p.z > 35 && field.position < lastPlace) {
                passClock = 1.15f;
                passAt = reel.size();
                if (interest < 1.94f) {
                    interest = 1.94f;
                    highlight = reel.size();
                }
            }
            lastPlace = field.position;
        }
    }
    void record() {
        if (racing)
            Field::record(opponents, field.riders, 120 * 240);
        const Bike& b = sim.b;
        reel.push_back(b);
        float value = b.crashed ? 1.1f : b.air * (b.trick ? 2 : 1) + fabsf(b.roll) * .32f;
        if (value > interest) {
            interest = value;
            highlight = reel.size() - 1;
        }
        if (reel.size() > 120 * 240) {
            reel.pop_front();
            if (passAt)
                --passAt;
            if (highlight)
                highlight--;
            else
                interest = 0;
        }
    }
    NSString* bestKey() const {
        NSString* key = sim.b.changing ? @"bestChanging" : sim.b.rain ? @"bestRain" : @"best";
        if (inlet)
            key = [@"inlet-" stringByAppendingString:key];
        if (glacier)
            key = [@"glacier-" stringByAppendingString:key];
        if (blackwater)
            key = [@"falls-" stringByAppendingString:key];
        if (event.level() != 1)
            key = [levelName(event.level()) stringByAppendingFormat:@"-%@", key];
        return racing ? [@"race-" stringByAppendingString:key] : key;
    }
    explicit Run(bool test) : sim(&renderer.objects, test && rainDemo), demo(test) {
        auto d = NSUserDefaults.standardUserDefaults;
        mute = [d boolForKey:@"mute"];
        if (test) {
            sim.b.changing = dynamicDemo;
            best = [d floatForKey:bestKey()];
            mode = Race;
        } else {
            racing = ![d boolForKey:@"solo"];
            event.read(d);
            low = event.quality == 1;
            choose(courseIndex());
        }
    }
    void choose(int index) {
        clearTap();
        auto d = NSUserDefaults.standardUserDefaults;
        setCourse(index);
        if (renderer.queue)
            renderer.selectCourse();
        bool rain = blackwater, changing = glacier && event.series;
        if (!event.series && !demo) {
            if (blackwater) {
                rain = ![d boolForKey:@"fallsDry"];
                changing = !rain && [d boolForKey:@"fallsChanging"];
            } else {
                rain = [d boolForKey:inlet ? @"inletRain" : glacier ? @"glacierRain" : @"rain"];
                changing = !rain && [d boolForKey:inlet     ? @"inletChanging"
                                                  : glacier ? @"glacierChanging"
                                                            : @"changing"];
            }
        }
        sim = Sim(&renderer.objects, rain, changing);
        sim.b.kit = event.kit;
        mode = Title;
        clock = acc = 0;
        clearAir();
        reel.clear();
        gateHistory.clear();
        grid = {};
        opponents = {};
        field = {};
        best = [d floatForKey:bestKey()];
    }
    void toggleCup() {
        if (!event.series) {
            freeCourse = courseIndex();
            freeRace = racing;
            racing = true;
            event.series = true;
            if (!event.cup.rounds)
                event.cup.level = event.skill;
            choose(std::min(event.cup.rounds, event.cup.stages - 1));
        } else {
            racing = freeRace;
            event.series = false;
            choose(freeCourse);
        }
    }
    void action(int key) {
        if (key == 36 || key == 76 || key == 15 || key == 53 || key == 35)
            clearTap(); // restart, recovery, pause or replay
        auto d = NSUserDefaults.standardUserDefaults;
        if (key == 46) {
            mute = !mute;
            if (!demo)
                [d setBool:mute forKey:@"mute"];
        }
        if (key == 5 && (mode == Pause || mode == Title)) {
            event.quality = (event.quality + 1) % 3;
            low = event.quality == 1;
            if (!demo)
                event.save(d);
        }
        if (mode == Title) {
            if (key == 4 || (event.series && (key == 53 || key == 11))) {
                toggleCup();
                return;
            }
            if (key == 40) {
                event.kit = (event.kit + 1) % (event.unlocked + 1);
                sim.b.kit = event.kit;
                if (!demo)
                    event.save(d);
            }
            if (key == 37 && (!event.series || !event.cup.rounds)) {
                event.skill = (event.skill + 1) % 3;
                if (event.series)
                    event.cup.level = event.skill;
                if (!demo)
                    event.save(d);
                best = [d floatForKey:bestKey()];
            }
            if (!event.series) {
                if (key == 8 || key == leftKey) {
                    choose((courseIndex() + (key == 8 ? 1 : courseCount - 1)) % courseCount);
                    return;
                }
                if (key == 45) {
                    racing = !racing;
                    if (!demo)
                        [d setBool:!racing forKey:@"solo"];
                    best = [d floatForKey:bestKey()];
                }
                if (key == 17) {
                    bool clear = !sim.b.rain && !sim.b.changing;
                    sim.b.changing = sim.b.rain;
                    sim.b.rain = clear;
                    if (!demo) {
                        [d setBool:blackwater ? !sim.b.rain : sim.b.rain
                            forKey:inlet        ? @"inletRain"
                                   : blackwater ? @"fallsDry"
                                   : glacier    ? @"glacierRain"
                                                : @"rain"];
                        [d setBool:sim.b.changing
                            forKey:inlet        ? @"inletChanging"
                                   : blackwater ? @"fallsChanging"
                                   : glacier    ? @"glacierChanging"
                                                : @"changing"];
                    }
                    best = [d floatForKey:bestKey()];
                }
            }
        }
        if (key == 11 && (mode == Pause || mode == Result)) {
            if (event.series)
                toggleCup();
            else
                choose(courseIndex());
            return;
        }
        if ((key == 36 || key == 76) && mode != Replay) {
            if (mode == Result && event.series) {
                choose(std::min(event.cup.rounds, event.cup.stages - 1));
                return;
            }
            if (mode == Title && event.series && event.cup.complete()) {
                event.cup = {};
                event.cup.level = event.skill;
                choose(0);
                if (!demo)
                    event.save(d);
                return;
            }
            sim = Sim(&renderer.objects, sim.b.rain, sim.b.changing);
            sim.b.kit = event.kit;
            event.reward = 0;
            field = {};
            opponents = {};
            grid = {};
            passClock = 0;
            passAt = 0;
            clips.clear();
            lastPlace = 1;
            if (racing) {
                field.start(sim, event.level(), event.series ? event.cup.rounds : raceNumber++ % 6);
                Field::record(grid, field.riders, 72, -3);
            }
            mode = Countdown;
            sim.b.launchBrace = 1;
            clock = 3;
            gateTicks = 360;
            clearAir();
            reel.clear();
            gateHistory.clear();
            highlight = 0;
            interest = 0;
            acc = 0;
        }
        if (key == 48)
            view = (view + 1) % 3;
        if (key == 15 && mode == Race) {
            clearAir();
            // While the marshal resets the bike the rest of the field
            // rides on. Keep their race clock and the three second cost aligned.
            if (racing)
                for (int i = 0; i < 360; i++)
                    field.step(sim, true);
            sim.recover();
        }
        if (key == 53) {
            if (mode == Pause)
                mode = Race;
            else if (mode == Race)
                mode = Pause;
            else if (mode == Replay)
                mode = prior;
        }
        if (key == 35) {
            if (mode == Replay)
                mode = prior;
            else if ((mode == Race || mode == Result || mode == Pause) && !reel.empty()) {
                prior = mode;
                mode = Replay;
                acc = 0;
                size_t peak = prior == Result ? highlight : reel.size() - 1;
                if (sim.b.crashed && prior != Result) {
                    while (peak && reel[peak - 1].crashed)
                        --peak;
                    cursor = peak > 230 ? peak - 230 : 0;
                } else
                    cursor = peak > 720 ? peak - 720 : 0;
                replayEnd = std::min(reel.size(), peak + 361);
                clips.clear();
                if (racing && prior == Result && reel.size() > 1320) {
                    size_t finishStart = reel.size() - 348;
                    auto add = [&](size_t focus) {
                        if (focus < 180 || focus + 324 >= finishStart)
                            return;
                        if (!clips.empty() && focus < clips.back().second + 245)
                            return;
                        clips.emplace_back(focus > 277 ? focus - 277 : 0, focus + 324);
                    };
                    if (!passAt || std::max(passAt, highlight) - std::min(passAt, highlight) < 620)
                        add(highlight);
                    else {
                        add(std::min(passAt, highlight));
                        add(std::max(passAt, highlight));
                    }
                    clips.emplace_back(finishStart, reel.size());
                    std::tie(cursor, replayEnd) = clips.front();
                    clips.pop_front();
                }
            }
        }
    }
    Bike update(double elapsed, Input input) {
        if (mode == Result)
            clock += elapsed;
        if (mode == Title) {
            Bike b = sim.b;
            b.time = clock += elapsed;
            return b;
        }
        if (mode == Race || mode == Countdown || mode == Replay)
            acc += elapsed * (mode == Replay && (reel[cursor].air > .15f ||
                                                 (reel[cursor].crashed && reel[cursor].crashTime < 1.45f))
                                  ? .48
                              : mode == Race && !demo && !sim.b.crashed && sim.b.air > .5f &&
                                      sim.b.p.y - height(sim.b.p.x, sim.b.p.z) > 2.3f
                                  ? .64
                                  : 1.);
        constexpr double tick = 1. / 120;
        while (acc + 1e-10 >= tick) {
            acc = std::max(0., acc - tick);
            if (mode == Countdown) {
                // The gate only spins the engine. Resolve held keys here too
                // so a throttle press carries straight through the start.
                sim.gate(demo ? input : rideInput(input));
                clock = --gateTicks / 120.f;
                if (racing) {
                    field.gate(-clock);
                    Field::record(grid, field.riders, 72, -clock);
                }
                gateHistory.push_back(sim.b);
                gateHistory.back().time = -clock;
                if (gateHistory.size() > 72)
                    gateHistory.pop_front();
                if (!gateTicks)
                    mode = Race;
                continue;
            }
            if (mode == Replay) {
                cursor++;
                if (cursor >= replayEnd) {
                    if (!clips.empty()) {
                        std::tie(cursor, replayEnd) = clips.front();
                        clips.pop_front();
                    } else {
                        mode = prior;
                        acc = 0;
                    }
                }
                continue;
            }
            Input tickInput = demo ? pilot(sim.b) : rideInput(input);
            unsampledKey = -1;
            if (tapTicks)
                --tapTicks;
            if (lipTicks > 0) {
                --lipTicks;
                if (sim.b.air > Sim::airborneDelay) {
                    requestTrick(std::abs(lipMove), lipMove < 0 ? -1 : 1);
                    lipTicks = 0;
                }
            }
            if (pendingTrick && sim.b.air > Sim::airborneDelay) {
                if (!tickInput.trick) {
                    tickInput.trick = pendingTrick;
                    tickInput.trickSide = pendingSide;
                    tickInput.trickScale = pendingScale;
                }
                pendingTrick = 0;
            }
            bool wasAir = sim.b.air > 0;
            sim.step(tickInput);
            if (sim.b.crashed)
                clearTap();
            if (racing) {
                field.step(sim);
                traffic();
            }
            if ((wasAir && sim.b.air <= 0) || sim.b.crashed)
                clearAir();
            record();
            if (sim.b.done) {
                if (event.series && event.award(flagOrder(sim.b, field)) && !demo)
                    event.save(NSUserDefaults.standardUserDefaults);
                if (event.series)
                    podium =
                        event.cup.complete() ? event.cup.standings() : event.cup.results[event.cup.rounds - 1];
                mode = Result;
                clock = 0;
                acc = 0;
                if (!demo && (!best || best > sim.b.time)) {
                    best = sim.b.time;
                    [NSUserDefaults.standardUserDefaults setFloat:best forKey:bestKey()];
                }
            }
        }
        Bike pose = mode == Replay ? reel[cursor] : sim.b;
        if (mode == Countdown)
            pose.time = -clock;
        if (mode == Result && event.series)
            pose.time = clock;
        return pose;
    }
};
struct Timings {
    std::mutex lock;
    std::vector<double> displays, cpus, gpus;
    size_t occluded = 0, noTimestamp = 0;
    double start = 0, end = 0;
    static void stats(const char* name, std::vector<double> t) {
        if (t.empty())
            return;
        std::sort(t.begin(), t.end());
        printf("%s mean %.2f ms p50 %.2f p95 %.2f p99 %.2f n=%zu\n", name,
               std::accumulate(t.begin(), t.end(), 0.) / t.size(), t[t.size() / 2], t[t.size() * 95 / 100],
               t[t.size() * 99 / 100], t.size());
    }
    void report() {
        std::lock_guard<std::mutex> guard(lock);
        std::sort(displays.begin(), displays.end());
        std::vector<double> lengths;
        for (size_t i = 1; i < displays.size(); i++)
            lengths.push_back(1000 * (displays[i] - displays[i - 1]));
        if (end > start) {
            printf("Submitted %zu over %.2f s (%.2f fps), %zu occluded\n", cpus.size(), end - start,
                   (cpus.size() - 1) / (end - start), occluded);
            printf("Presented timestamps %zu/%zu (%.2f%%), %zu zero, %zu gaps >25 ms\n", displays.size(),
                   cpus.size(), 100. * displays.size() / cpus.size(), noTimestamp,
                   size_t(std::count_if(lengths.begin(), lengths.end(), [](double d) { return d > 25; })));
        }
        if (!lengths.empty())
            printf("Presented %.2f fps\n", lengths.size() / (displays.back() - displays.front()));
        stats("Display", lengths);
        stats("CPU", cpus);
        stats("GPU", gpus);
        mach_task_basic_info_data_t info{};
        mach_msg_type_number_t n = MACH_TASK_BASIC_INFO_COUNT;
        if (task_info(mach_task_self(), MACH_TASK_BASIC_INFO, (task_info_t)&info, &n) == KERN_SUCCESS)
            printf("Resident %.1f MiB\n", info.resident_size / 1048576.);
        fflush(stdout);
    }
};
// All quality modes composite the HUD at full output resolution.
// Hysteresis favours a quick reduction under sustained load and a
// gradual return to full resolution when the trail opens up again.
struct FrameBudget {
    float ms = 13;
    int step = 0, slow = 0, fast = 0, wait = 0;
    int height() const { return 1080 - step * 90; }
    void observe(float sample) {
        if (!(sample > 0 && sample < 120))
            return;
        ms += .23f * (sample - ms);
        if (wait) {
            --wait;
            return;
        }
        slow = ms > 14.9f ? slow + 1 : 0;
        fast = ms < 10.7f ? fast + 1 : 0;
        if (slow >= 5 && step < 4) {
            step = std::min(4, step + (ms > 19.5f ? 2 : 1));
            wait = 9;
            fast = slow = 0;
        } else if (fast >= 54 && step > 0) {
            --step;
            wait = 16;
            fast = slow = 0;
        }
    }
};
inline bool adaptiveBench = false, packDemo = false;
inline std::atomic<float> gpuDuration{0};
inline Timings timeset;
inline bool fullTour = false;
} // namespace red
// The HUD supplies the artwork. AppKit handles tracking, drag cancellation
// and accessibility, including when the window is resized or full screen.
@interface QuitButton : NSButton
@end
@implementation QuitButton
- (void)resetCursorRects {
    [self addCursorRect:self.bounds cursor:NSCursor.pointingHandCursor];
}
- (void)drawRect:(NSRect)dirtyRect {
    if (self.highlighted) {
        [[NSColor colorWithWhite:1 alpha:.22] setFill];
        NSRectFill(self.bounds);
    }
}
@end
@interface RideView : MTKView <MTKViewDelegate, NSWindowDelegate>
- (instancetype)initDemo:(BOOL)demo;
@end
@implementation RideView {
    std::unique_ptr<Run> run;
    QuitButton* quitButton;
    Audio audio;
    bool draining;
    int missedArrow;
    unsigned buttons;
    double last, hudTime;
    int frames;
    Mode hudMode;
    FrameBudget budget;
}
- (instancetype)initDemo:(BOOL)demo {
    if ((self = [super initWithFrame:NSMakeRect(0, 0, 1280, 720) device:renderer.gpu])) {
        run = std::make_unique<Run>(demo);
        if (demo && packDemo) {
            run->racing = true;
            run->action(36);
            run->update(3, {1});
        }
        self.autoResizeDrawable = NO;
        self.preferredFramesPerSecond = 60;
        quitButton = [[QuitButton alloc] initWithFrame:quitFrame(self.bounds, self.isFlipped)];
        quitButton.bordered = NO;
        quitButton.title = @"Quit REDLINE";
        quitButton.toolTip = @"Quit REDLINE (⌘Q)";
        quitButton.target = NSApp;
        quitButton.action = @selector(terminate:);
        quitButton.hidden = run->mode != Title;
        [self addSubview:quitButton];
        self.delegate = self;
        audio.start();
    }
    return self;
}
- (void)layout {
    [super layout];
    quitButton.frame = quitFrame(self.bounds, self.isFlipped);
}
- (BOOL)acceptsFirstResponder {
    return YES;
}
- (void)keyDown:(NSEvent*)e {
    if (run->demo)
        return;
    // Leave Command shortcuts and Control-arrow desktop switching to macOS.
    if (e.modifierFlags & (NSEventModifierFlagCommand | NSEventModifierFlagControl)) {
        [super keyDown:e];
        return;
    }
    bool shift = e.modifierFlags & NSEventModifierFlagShift;
    bool table = e.modifierFlags & NSEventModifierFlagOption;
    // A repeat can restore a missing held steering key. Never let a
    // repeat change direction priority, fire a trick or operate a menu.
    if (e.isARepeat &&
        (run->mode != Race || !steeringSide(e.keyCode) || shift || table || run->keys[e.keyCode]))
        return;
    run->keyDown(e.keyCode, shift, table, e.timestamp);
    quitButton.hidden = run->mode != Title;
    hudTime = 0;
}
- (void)keyUp:(NSEvent*)e {
    run->keyUp(e.keyCode, e.timestamp);
}
- (void)flagsChanged:(NSEvent*)e {
    run->modifiers((e.modifierFlags & NSEventModifierFlagShift) != 0,
                   (e.modifierFlags & NSEventModifierFlagOption) != 0);
}
- (void)windowDidResignKey:(NSNotification*)n {
    missedArrow = 0;
    run->keys.fill(false);
    run->clearTap();
    run->clearAir();
    if (!run->demo && (run->mode == Race || (run->mode == Replay && run->prior == Race)))
        run->mode = Pause;
}
- (void)windowWillClose:(NSNotification*)n {
    [NSApp terminate:nil];
}
- (void)mtkView:(MTKView*)v drawableSizeWillChange:(CGSize)s {
}
- (Input)controls {
    Input u;
    auto pad = GCController.controllers.firstObject.extendedGamepad;
    if (pad) {
        unsigned now = 0;
        auto edge = [&](bool on, int bit, int key) {
            if (on) {
                now |= bit;
                if (!(buttons & bit)) {
                    run->action(key);
                    hudTime = 0;
                }
            }
        };
        edge(pad.buttonMenu.pressed, 1, run->mode == Title || run->mode == Result ? 36 : 53);
        edge(pad.dpad.down.pressed, 2, run->mode == Title ? 4 : 15);
        edge(pad.dpad.up.pressed, 4, run->mode == Title ? 37 : 48);
        edge(pad.dpad.left.pressed, 8, run->mode == Title ? 40 : 35);
        edge(pad.dpad.right.pressed, 16, 46);
        edge(pad.buttonY.pressed, 32, 17);
        edge(pad.buttonX.pressed, 128, 8);
        edge(pad.buttonA.pressed, 256, 45);
        edge(pad.buttonB.pressed, 64, 11);
        buttons = now;
        float x = pad.leftThumbstick.xAxis.value;
        if (fabsf(x) > .08f)
            u.steer = std::copysign((fabsf(x) - .08f) / .92f, x);
        u.throttle = std::max(u.throttle, pad.rightTrigger.value);
        u.brake = std::max(u.brake, pad.leftTrigger.value);
        u.preload |= pad.rightShoulder.pressed;
        u.wheelie = pad.rightThumbstick.yAxis.value < -.5f;
        u.scrub = pad.rightThumbstick.yAxis.value > .5f;
        u.weight = pad.leftShoulder.pressed;
        if (!u.trick)
            u.trick = pad.buttonA.pressed   ? 1
                      : pad.buttonY.pressed ? 2
                      : pad.buttonX.pressed ? 3
                      : pad.buttonB.pressed ? 4
                                            : 0;
    }
    // Only polled in the focused game. If AppKit missed a press entirely,
    // recover a sustained arrow from the game keyboard. Require two samples
    // to ignore event delivery skew on release. Never infer a trick here.
    int arrow = 0;
    const auto& keys = run->keys;
    if (run->mode == Race && !keys[leftKey] && !keys[rightKey] && !keys[0] && !keys[2] &&
        !(NSEvent.modifierFlags & (NSEventModifierFlagShift | NSEventModifierFlagControl |
                                  NSEventModifierFlagOption | NSEventModifierFlagCommand))) {
        GCKeyboardInput* kb = GCKeyboard.coalescedKeyboard.keyboardInput;
        arrow = int([kb buttonForKeyCode:GCKeyCodeRightArrow].pressed) -
                int([kb buttonForKeyCode:GCKeyCodeLeftArrow].pressed);
    }
    if (arrow && arrow == missedArrow)
        u.steer = arrow;
    missedArrow = arrow;
    return u;
}
- (void)drawInMTKView:(MTKView*)view {
    @autoreleasepool {
        if (draining)
            return;
        double now = CACurrentMediaTime();
        double elapsed = last ? std::min(.1, now - last) : 0;
        last = now;
        auto size = view.bounds.size;
        if (size.width < 1 || size.height < 1)
            return;
        bool adaptive = run->demo ? adaptiveBench : run->event.quality == 0;
        if (adaptive)
            budget.observe(gpuDuration.exchange(0));
        renderer.renderHeight = adaptive ? budget.height() : run->low ? 900 : 1080;
        float scale = std::min(1920. / size.width, 1080. / size.height);
        CGSize target = CGSizeMake(round(size.width * scale), round(size.height * scale));
        if (!CGSizeEqualToSize(self.drawableSize, target))
            self.drawableSize = target;
        auto drawable = self.currentDrawable;
        if (!drawable)
            return;
        double begin = CACurrentMediaTime();
        bool focus = run->demo || self.window.isKeyWindow;
        Bike b = run->update(focus ? elapsed : 0, run->demo || !focus ? Input{} : [self controls]);
        audio.update(b, soil(surface(b.p.x, b.p.z)).rough,
                     !focus || run->mute || run->demo || run->mode == Pause || run->mode == Title ||
                         run->mode == Result);
        if (!hudTime || run->mode != hudMode ||
            ((run->mode == Race || run->mode == Countdown) && now - hudTime > .049)) {
            quitButton.hidden = run->mode != Title;
            hud(renderer, run->sim, run->mode, run->clock, run->best, run->mute, run->low,
                run->racing ? run->field.position : 0, run->racing ? &run->field : nullptr, run->event,
                run->passClock);
            hudTime = now;
            hudMode = run->mode;
        }
        int camera = run->camera(b);
        auto cb = renderer.draw(drawable.texture, b, camera, true,
                                run->mode == Countdown ? &run->gateHistory : &run->reel,
                                run->mode == Replay ? run->cursor : SIZE_MAX, run->pack(),
                                run->mode == Replay ? nullptr : &run->sim.ruts, &run->podium);
        if (run->demo && frames >= 30) {
            if (!(self.window.occlusionState & NSWindowOcclusionStateVisible))
                timeset.occluded++;
            if (frames == 30)
                timeset.start = begin;
            timeset.end = begin;
            [drawable addPresentedHandler:^(id<MTLDrawable> d) {
                std::lock_guard<std::mutex> guard(timeset.lock);
                if (d.presentedTime > 0)
                    timeset.displays.push_back(d.presentedTime);
                else
                    timeset.noTimestamp++;
            }];
            [cb addCompletedHandler:^(id<MTLCommandBuffer> c) {
                std::lock_guard<std::mutex> guard(timeset.lock);
                timeset.gpus.push_back((c.GPUEndTime - c.GPUStartTime) * 1000);
            }];
            timeset.cpus.push_back((CACurrentMediaTime() - begin) * 1000);
        }
        if (adaptive)
            [cb addCompletedHandler:^(id<MTLCommandBuffer> c) {
                gpuDuration.store(float(1000 * (c.GPUEndTime - c.GPUStartTime)));
            }];
        [cb presentDrawable:drawable];
        [cb commit];
        frames++;
        if (run->demo && (fullTour ? (b.done || b.crashed || b.time > 155) : frames == 390)) {
            NSLog(@"Drawable %dx%d, z=%.2f", int(drawable.texture.width), int(drawable.texture.height), b.p.z);
            // Drain the last presentation callbacks without blocking the window's event loop.
            draining = true;
            self.paused = YES;
            dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 200 * NSEC_PER_MSEC), dispatch_get_main_queue(), ^{
                timeset.report();
                [NSApp terminate:nil];
            });
        }
    }
}
@end
static void installMenus() {
    auto menu = [NSMenu new];
    auto app = [[NSMenu alloc] initWithTitle:@"REDLINE"];
    [menu addItemWithTitle:@"REDLINE" action:nil keyEquivalent:@""].submenu = app;
    [app addItemWithTitle:@"About REDLINE" action:@selector(orderFrontStandardAboutPanel:) keyEquivalent:@""];
    [app addItem:NSMenuItem.separatorItem];
    [app addItemWithTitle:@"Hide REDLINE" action:@selector(hide:) keyEquivalent:@"h"];
    [app addItemWithTitle:@"Hide Others" action:@selector(hideOtherApplications:) keyEquivalent:@"h"]
        .keyEquivalentModifierMask = NSEventModifierFlagCommand | NSEventModifierFlagOption;
    [app addItemWithTitle:@"Show All" action:@selector(unhideAllApplications:) keyEquivalent:@""];
    [app addItem:NSMenuItem.separatorItem];
    [app addItemWithTitle:@"Quit REDLINE" action:@selector(terminate:) keyEquivalent:@"q"].target = NSApp;
    auto window = [[NSMenu alloc] initWithTitle:@"Window"];
    [menu addItemWithTitle:@"Window" action:nil keyEquivalent:@""].submenu = window;
    [window addItemWithTitle:@"Minimize" action:@selector(performMiniaturize:) keyEquivalent:@"m"];
    [window addItemWithTitle:@"Zoom" action:@selector(performZoom:) keyEquivalent:@""];
    [window addItemWithTitle:@"Close" action:@selector(performClose:) keyEquivalent:@"w"];
    NSApp.mainMenu = menu;
    NSApp.windowsMenu = window;
}
static int play(bool demo) {
    [NSApplication sharedApplication];
    [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
    installMenus();
    auto view = [[RideView alloc] initDemo:demo];
    NSWindow* w =
        [[NSWindow alloc] initWithContentRect:view.bounds
                                    styleMask:NSWindowStyleMaskTitled | NSWindowStyleMaskClosable |
                                              NSWindowStyleMaskResizable | NSWindowStyleMaskMiniaturizable
                                      backing:NSBackingStoreBuffered
                                        defer:NO];
    w.title = @"REDLINE   /   British Columbia";
    w.contentView = view;
    w.delegate = view;
    w.contentAspectRatio = NSMakeSize(16, 9);
    w.contentMinSize = NSMakeSize(640, 360);
    [w center];
    [w makeFirstResponder:view];
    [w makeKeyAndOrderFront:nil];
    [NSApp activateIgnoringOtherApps:YES];
    [NSApp run];
    return 0;
}
