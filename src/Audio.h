#pragma once
#include "Core.h"
#include <atomic>
#include <memory>
#include <cstdio>
#import <AVFoundation/AVFoundation.h>

namespace red {
namespace sound {
// Fixed internal rate. The engine's mixer handles the output device's rate.
constexpr int rate = 48000;
static_assert(std::atomic<float>::is_always_lock_free);

struct Control {
    std::atomic<float> rpm{1700}, throttle{0}, speed{0}, slip{0}, rough{0}, ground{1};
    std::atomic<float> canyon{0}, rain{0}, mud{0};
    std::atomic<float> suspension{0}, wreck{0}, gain{0};
    std::atomic<float> strike{0}, crash{0}, shift{0};

    // Only accessed by the game thread.
    Bike previous{};
    void publish(const Bike& b, float roughness, bool muted) {
        rpm = std::clamp(b.rpm, 900.f, 15000.f);
        throttle = sat(b.throttle);
        speed = sat(length(b.v) / 34.f);
        slip = sat(fabsf(b.slip) * 1.6f + .25f * b.brake);
        rough = sat(roughness);
        rain = b.weather();
        canyon = smooth(640, 751, b.p.z) * smooth(985, 895, b.p.z) +
                 .8f * smooth(1210, 1350, b.p.z) * smooth(1790, 1650, b.p.z);
        mud = b.crashed ? 0 : std::max(b.frontMud, b.rearMud);
        ground = b.air > 0 ? 0.f : 1.f;
        wreck = b.crashed ? 1.f : 0.f;
        float elapsed = std::max(.004f, b.time - previous.time);
        suspension = sat((fabsf(b.front - previous.front) + fabsf(b.rear - previous.rear)) / (elapsed * 2.5f));
        if (!muted && b.time >= previous.time) {
            if (b.impact > previous.impact + .06f)
                strike = sat(.12f + .13f * b.impact);
            if (b.crashed && !previous.crashed)
                crash = 1;
            if (b.gear != previous.gear)
                shift = 1;
        }
        gain = muted ? 0.f : 1.f;
        previous = b;
    }
};

struct Low {
    float y = 0;
    float step(float x, float a) { return y += a * (x - y); }
    float high(float x, float a) { return x - step(x, a); }
};

// A pressure inversion at the open end gives odd quarter-wave modes.
// Each round trip loses high frequencies to the pipe and packing.
template <int N> struct Tube {
    float delay[N] = {};
    int pos = 0;
    Low wall;
    float step(float x, float reflect) {
        float y = x - reflect * wall.step(delay[pos], .25f);
        delay[pos] = y;
        if (++pos == N)
            pos = 0;
        return y;
    }
};

// Separate noise stream for water, independent of engine timing.
struct WaterAudio {
    RNG random{91429};
    Low rainMix, mudMix, rainLeft, rainRight, sprayLeft, sprayRight;
    float drip[2] = {}, splat = 0, lastDepth = 0;
    void sample(float rainfall, float depth, float velocity, float slip, float& left, float& right) {
        float rain = rainMix.step(rainfall, .001f);
        float wet = mudMix.step(depth, .0025f);
        float push = velocity * (.7f + .8f * slip);
        float entry = std::max(0.f, depth - lastDepth);
        lastDepth = depth;
        splat = std::min(1.f, splat + entry * velocity * 2);
        if (random.unit() < wet * push * .0018f)
            splat = std::max(splat, random.range(.18f, .72f) * wet);
        splat *= .9986f;
        for (int i = 0; i < 2; i++) {
            float n = random.range(-1, 1);
            auto& drizzle = i ? rainRight : rainLeft;
            auto& spray = i ? sprayRight : sprayLeft;
            if (random.unit() < .00096f)
                drip[i] = random.range(.025f, .18f);
            drip[i] *= .987f;
            float patter = (.064f + .056f * velocity) * drizzle.step(n, .27f) + drip[i] * n;
            float rush = spray.step(n, .072f) * (.9f * splat + 1.28f * wet * push + rain * .22f * velocity);
            (i ? right : left) += rain * patter + rush + n * .055f * wet * push;
        }
    }
};

// Two low-pass returns from the existing engine voice, with staggered
// wall distances and a smaller late return from the far side of the valley.
struct Valley {
    std::array<float, 16384> history{};
    unsigned cursor = 0;
    Low send, wall;
    void mix(float motor, float amount, float& l, float& r) {
        float gain = send.step(amount, .00065f);
        auto tap = [&](unsigned delay) { return history[(cursor - delay) & 16383]; };
        float late = tap(14372) * .092f;
        l += gain * (.27f * tap(5239) + late);
        r += gain * (.24f * tap(8053) + late);
        history[cursor++ & 16383] = wall.step(motor, .09f);
    }
};
struct Synth {
    Valley valley;
    WaterAudio water;
    Control input;
    RNG random{7001};
    Tube<182> exhaust;
    Tube<112> intake;
    Tube<41> chain;
    Low engineDC, pipe, head, hiss, gravel, skid, tire, rumble, gust, windL, windR, leafL, leafR;
    Low thud, compression, frame, debris, masterL, masterR;
    Low rpm{1700}, gas, speed, slip, rough, ground, suspension, wreck, gain;
    float phase = 0, jitter = 1, burst = 0, inhale = 0, tappet = 0, burn = 0;
    float hit = 0, crash = 0, shift = 0, stone = 0, pan = 0;
    int cycle = 0;

    float engine(float n, float load, float noise) {
        // One exhaust opening per 720 crank degrees. The next intake and
        // valve closure follow at distinct offsets in that same cycle.
        float prev = phase;
        phase += jitter * n / (120 * rate);
        if (phase >= 1) {
            phase -= 1;
            ++cycle;
            jitter = 1 + random.range(-.013f, .013f) * (1.15f - load);
            bool cut = (n > 11750 && (cycle & 1)) || shift > .54f;
            burn = cut ? .07f : (.37f + .77f * load) * random.range(.87f, 1.13f);
            if (load < .08f && n > 5200 && random.unit() < .075f)
                burn += .52f; // occasional afterfire on overrun
            burst = burn;
            tappet = .7f;
        }
        if (prev < .32f && phase >= .32f)
            inhale = .4f + load;
        if (prev < .61f && phase >= .61f)
            tappet = 1;
        burst *= .990f;
        inhale *= .992f;
        tappet *= .976f;
        float wave = exhaust.step(burst * (1 + noise * (.19f + .48f * load)), .58f);
        float induction = intake.step(inhale * (.42f + noise), .47f);
        float motor = pipe.step(wave, .24f) + head.step(induction, .16f) * .46f;
        float metal = hiss.high(noise, .18f) * (.13f * tappet + .023f * load);
        float gear = sinf(phase * (16 * pi)) * (.009f + n * .000002f);
        return engineDC.high(motor, .0047f) + metal + gear;
    }

    static float soft(float x) { return x / sqrtf(1 + x * x); }

    void render(float* left, float* right, unsigned count) {
        const float n0 = input.rpm, g0 = input.throttle, v0 = input.speed, d0 = input.rough;
        const float s0 = input.slip, contact = input.ground, c0 = input.wreck, a0 = input.gain,
                    f0 = input.suspension;
        const float rain = input.rain, mud = input.mud, canyon = input.canyon;
        hit = std::max(hit, input.strike.exchange(0));
        crash = std::max(crash, input.crash.exchange(0));
        shift = std::max(shift, input.shift.exchange(0));
        for (unsigned i = 0; i < count; ++i) {
            float v = speed.step(v0, .001f), c = wreck.step(c0, .0004f);
            float g = gas.step(g0, .0015f) * (1 - c);
            float n = rpm.step(n0 * (1 - c) + 1550 * c, .0015f);
            float d = rough.step(d0, .001f), s = slip.step(s0, .001f);
            float road = ground.step(contact, .004f) * sqrtf(v);
            float travel = suspension.step(f0, .002f);
            float l = random.range(-1, 1), r = random.range(-1, 1);
            float motor = engine(n, g, random.range(-1, 1)) * (1 - .65f * c);
            // Rubber and gravel separate as the contact patch breaks loose.
            float earth = rumble.step(l, .021f) * (.65f + .95f * d) + tire.step(r, .16f) * (.06f + .27f * d) +
                          skid.step(l, .44f) * s * .36f;
            if (random.unit() < road * (.00015f + .0018f * d + .0021f * s)) {
                stone = random.range(.05f, .36f) * (.17f + d + s);
                pan = random.range(-.88f, .88f);
            }
            stone *= .993f;
            float tick = gravel.high(r, .15f) * stone;
            float clank =
                chain.step(l * (.09f * travel * road + .4f * shift + .28f * hit + .28f * crash), .72f);
            float slam = thud.step(l, .013f) * (hit * 3 + crash * 3) + compression.step(r, .073f) * hit * .72f +
                         debris.step(l, .31f) * crash * .67f + frame.step(clank, .57f);
            hit *= .99946f;
            crash *= .99988f;
            shift *= .99934f;
            float breeze = v * v * (1.25f + gust.step(r, .00016f) * 11);
            float wind1 = windL.step(l, .048f) * breeze + leafL.step(l, .28f) * .008f;
            float wind2 = windR.step(r, .048f) * breeze + leafR.step(r, .28f) * .008f;
            valley.mix(motor, canyon, wind1, wind2);
            water.sample(rain, mud, v, s, wind1, wind2);
            float level = gain.step(a0, .003f);
            if (level < .00001f && a0 == 0)
                level = gain.y = 0;
            float shared = road * earth * (1 - .71f * mud) + slam;
            left[i] = level * soft(masterL.high(.62f * motor + shared + wind1 + tick * (1 - pan), .003f));
            right[i] = level * soft(masterR.high(.66f * motor + shared + wind2 + tick * (1 + pan), .003f));
        }
    }
};
} // namespace sound

class Audio {
    AVAudioEngine* engine = nil;
    std::shared_ptr<sound::Synth> synth = std::make_shared<sound::Synth>();

  public:
    Audio() = default;
    Audio(const Audio&) = delete;
    Audio& operator=(const Audio&) = delete;
    ~Audio() { [engine stop]; }

    bool start() {
        if (engine.running)
            return true;
        AVAudioEngine* next = [[AVAudioEngine alloc] init];
        AVAudioFormat* device = [next.outputNode outputFormatForBus:0];
        if (!device.channelCount || device.sampleRate <= 0)
            return false;
        AVAudioFormat* format = [[AVAudioFormat alloc] initStandardFormatWithSampleRate:sound::rate channels:2];
        // The block retains only the synthesizer. Stopping or destroying the
        // game cannot invalidate storage still in use by the render thread.
        auto source = synth;
        AVAudioSourceNode* node = [[AVAudioSourceNode alloc]
            initWithFormat:format
               renderBlock:^OSStatus(BOOL* silence, const AudioTimeStamp*, AVAudioFrameCount count,
                                     AudioBufferList* data) {
                   if (data->mNumberBuffers != 2)
                       return kAudio_ParamError;
                   *silence = NO;
                   source->render((float*)data->mBuffers[0].mData, (float*)data->mBuffers[1].mData, count);
                   return noErr;
               }];
        [next attachNode:node];
        [next connect:node to:next.mainMixerNode format:format];
        NSError* error = nil;
        if (![next startAndReturnError:&error]) {
            NSLog(@"REDLINE audio unavailable: %@", error);
            return false;
        }
        engine = next;
        return true;
    }

    void update(const Bike& b, float roughness, bool muted) { synth->input.publish(b, roughness, muted); }
};
} // namespace red
