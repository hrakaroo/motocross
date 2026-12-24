#pragma once
// A repeatable motion proof. Use the same poses and replay draw
// path as interactive play, rendering only the selected parts of each run.
namespace red {
// One block of game audio per encoded video frame. Rendering offline
// keeps the sound locked to each recorded pose, independent of GPU time.
struct PreviewAudio {
    static constexpr int count = sound::rate / 30;
    sound::Synth synth;
    AVAudioFormat* format = [[AVAudioFormat alloc] initWithCommonFormat:AVAudioPCMFormatFloat32
                                                             sampleRate:sound::rate
                                                               channels:2
                                                            interleaved:YES];
    AVAssetWriterInput* track = [AVAssetWriterInput assetWriterInputWithMediaType:AVMediaTypeAudio
                                                                   outputSettings:@{
                                                                       AVFormatIDKey : @(kAudioFormatMPEG4AAC),
                                                                       AVSampleRateKey : @(sound::rate),
                                                                       AVNumberOfChannelsKey : @2,
                                                                       AVEncoderBitRateKey : @160000
                                                                   }];

    bool append(const Bike& pose, CMTime pts, bool fade) {
        float left[count], right[count], stereo[2 * count];
        synth.input.publish(pose, soil(surface(pose.p.x, pose.p.z)).rough, false);
        synth.render(left, right, count);
        for (int i = 0; i < count; i++) {
            float gain = fade ? smooth(count, 0, i) : 1;
            stereo[2 * i] = left[i] * gain;
            stereo[2 * i + 1] = right[i] * gain;
        }
        CMBlockBufferRef data = nullptr;
        CMSampleBufferRef buffer = nullptr;
        if (CMBlockBufferCreateWithMemoryBlock(nullptr, nullptr, sizeof(stereo), nullptr, nullptr, 0,
                                               sizeof(stereo), 0, &data))
            return false;
        bool ok = CMBlockBufferReplaceDataBytes(stereo, data, 0, sizeof(stereo)) == noErr &&
                  CMAudioSampleBufferCreateReadyWithPacketDescriptions(nullptr, data, format.formatDescription,
                                                                       count, pts, nullptr, &buffer) == noErr &&
                  [track appendSampleBuffer:buffer];
        if (buffer)
            CFRelease(buffer);
        CFRelease(data);
        return ok;
    }
};
// Hold the pedal, turn right as the rear slows, then release both.
inline Input skidApproach(const Bike& b, int tick) {
    if (tick < 148)
        return {0, 1, tick < 57 ? 0.f : 1.f};
    return tick < 193 ? Input{} : pilot(b);
}
inline int preview(Renderer& renderer, bool startOnly, bool controls = false) {
    constexpr int width = 1920, height = 1080;
    NSString* name = [NSString stringWithFormat:@"build/%@-%.0f.mp4",
                                                controls    ? @"Controls"
                                                : startOnly ? @"Start"
                                                            : @"Timberline",
                                                NSDate.date.timeIntervalSince1970];
    NSURL* url = [NSURL fileURLWithPath:name];
    NSError* error = nil;
    auto writer = [[AVAssetWriter alloc] initWithURL:url fileType:AVFileTypeMPEG4 error:&error];
    if (!writer) {
        NSLog(@"%@", error);
        return 1;
    }
    auto input = [AVAssetWriterInput
        assetWriterInputWithMediaType:AVMediaTypeVideo
                       outputSettings:@{
                           AVVideoCodecKey : AVVideoCodecTypeH264,
                           AVVideoWidthKey : @(width),
                           AVVideoHeightKey : @(height),
                           AVVideoCompressionPropertiesKey : @{AVVideoAverageBitRateKey : @(16000000)}
                       }];
    auto adaptor = [AVAssetWriterInputPixelBufferAdaptor
        assetWriterInputPixelBufferAdaptorWithAssetWriterInput:input
                                   sourcePixelBufferAttributes:@{
                                       (NSString*)
                                       kCVPixelBufferPixelFormatTypeKey : @(kCVPixelFormatType_32BGRA),
                                       (NSString*)kCVPixelBufferWidthKey : @(width),
                                       (NSString*)kCVPixelBufferHeightKey : @(height)
                                   }];
    PreviewAudio audio;
    [writer addInput:input];
    [writer addInput:audio.track];
    if (![writer startWriting]) {
        NSLog(@"%@", writer.error);
        return 1;
    }
    [writer startSessionAtSourceTime:kCMTimeZero];
    auto out = renderer.texture(width, height, false);
    // AVAssetWriter can require one track to advance while blocking the
    // other. Keep the same timeline for both, with independent read heads.
    std::deque<Bike> paths[5];
    struct Shot {
        const std::deque<Bike>& path;
        size_t cursor;
        int camera, checkpoint = 0, score = 0;
        const Bike& pose() const { return path[cursor]; }
    };
    std::vector<Shot> shots;
    size_t frame = 0, soundFrame = 0;
    Sim display;
    auto video = [&](const Shot& shot) {
        if (startOnly) {
            display.b = shot.pose();
            display.checkpoint = shot.checkpoint;
            display.score = shot.score;
            hud(renderer, display, display.b.time < 0 ? Countdown : Race, -display.b.time, 0, false, false);
        }
        auto cb = renderer.draw(out, shot.pose(), shot.camera, startOnly, &shot.path, shot.cursor);
        [cb commit];
        [cb waitUntilCompleted];
        if (cb.error) {
            NSLog(@"%@", cb.error);
            return false;
        }
        CVPixelBufferRef pixel = nullptr;
        if (CVPixelBufferPoolCreatePixelBuffer(nullptr, adaptor.pixelBufferPool, &pixel) != kCVReturnSuccess)
            return false;
        CVPixelBufferLockBaseAddress(pixel, 0);
        [out getBytes:CVPixelBufferGetBaseAddress(pixel)
            bytesPerRow:CVPixelBufferGetBytesPerRow(pixel)
             fromRegion:MTLRegionMake2D(0, 0, width, height)
            mipmapLevel:0];
        CVPixelBufferUnlockBaseAddress(pixel, 0);
        CMTime pts = CMTimeMake(frame++, 30);
        bool ok = [adaptor appendPixelBuffer:pixel withPresentationTime:pts];
        CVPixelBufferRelease(pixel);
        return ok;
    };
    auto& path = paths[0];
    Sim launch(&renderer.objects);
    for (int i = -360; i < (startOnly ? 960 : 240); i++) {
        if (i < 0)
            launch.gate({float(i > -320 && (i < -257 || (i > -211 && i < -162) || i > -124))});
        else
            launch.step(i < 325 ? Input{1} : pilot(launch.b));
        path.push_back(launch.b);
        if (i < 0)
            path.back().time = i * dt;
        if (i % (startOnly || i < 0 || i > 150 ? 4 : 2) == 0) {
            int view = !startOnly || i < 390 ? 0 : i < 696 ? 6 : 5;
            if (controls)
                view = i < 125 ? 0 : i < 428 ? 1 : 6;
            shots.push_back({path, path.size() - 1, view});
        }
    }
    if (controls) {
        Sim s(&renderer.objects);
        auto& track = paths[1];
        auto add = [&](int camera, int stride) {
            track.push_back(s.b);
            if (s.ticks % stride == 0)
                shots.push_back({track, track.size() - 1, camera, s.checkpoint, s.score});
        };
        while (!s.b.crashed && s.b.p.z < 208 && s.b.time < 20) {
            s.step(pilot(s.b));
            if (s.b.p.z > 186)
                add(0, 4);
        }
        for (int i = 0; i < 320 && !s.b.crashed; i++) {
            s.step(skidApproach(s.b, i));
            add(0, i > 70 && i < 225 ? 2 : 4);
        }
        if (s.b.crashed)
            return 1;
        Sim jump(&renderer.objects);
        while (!jump.b.crashed && jump.b.time < 150 && jump.b.p.z < 1690) {
            auto u = pilot(jump.b);
            if (jump.b.air > .11f && jump.b.p.z > 1629 && jump.b.p.z < 1640)
                u.trick = 3;
            jump.step(u);
            if (jump.b.p.z > 1618) {
                paths[2].push_back(jump.b);
                if (jump.ticks % 4 == 0)
                    shots.push_back({paths[2], paths[2].size() - 1, 0, jump.checkpoint, jump.score});
            }
        }
        if (!jump.score || jump.b.crashed)
            return 1;
    }
    auto shelf = [&]() {
        auto& path = paths[4];
        Sim s(&renderer.objects, false, true);
        s.place(1205);
        s.ticks = 120 * 65;
        while (!s.b.crashed && s.b.p.z < 1370 && s.b.time < 95) {
            s.step(shelfPilot(s.b));
            path.push_back(s.b);
            int angle = s.b.p.z < 1296 ? 0 : (s.b.p.z < 1326 ? 3 : 6);
            if (s.ticks % 4 == 0 && s.b.p.z > 1230)
                shots.push_back({path, path.size() - 1, angle});
        }
        return !s.b.crashed;
    };
    auto sequence = [&](bool rain, bool wipeout) {
        auto& path = paths[wipeout ? 3 : rain ? 2 : 1];
        Sim sim(&renderer.objects, rain, !rain && !wipeout);
        auto& b = sim.b;
        while (!b.done && b.time < 150 && b.crashTime < 1.96f)
            @autoreleasepool {
                auto u = pilot(b);
                if ((wipeout && b.p.z > 375) || (!wipeout && !rain && b.p.z > 1624 && b.p.z < 1650))
                    u.trick = 1;
                sim.step(u);
                path.push_back(b);
                if (b.crashed && !wipeout)
                    return false;
                int angle = -1, stride = 4;
                if (wipeout) {
                    if (b.p.z > 385 || b.crashed)
                        angle = 3;
                    if (b.crashed)
                        stride = 2;
                } else if (rain) {
                    if (b.p.z > 815)
                        break;
                    if (b.p.z > 763)
                        angle = b.p.z < 795 ? 5 : 0;
                } else {
                    if (b.p.z > 2118)
                        break;
                    if (b.p.z > 1613 && b.p.z < 1690)
                        angle = b.p.z < 1625 ? 0 : 3;
                    if (b.p.z > 1845 && b.p.z < 2105)
                        angle = b.p.z < 1858 ? 0 : 6;
                    if (b.p.z > 13 && b.p.z < 44)
                        angle = 0;
                    if (b.p.z > 183 && b.p.z < 245)
                        angle = b.p.z < 204 ? 0 : 5;
                    if (b.p.z > 249 && b.p.z < 324)
                        angle = 6;
                    if (b.p.z > 515 && b.p.z < 609)
                        angle = b.p.z < 559 ? 6 : 0;
                    if (b.p.z > 974 && b.p.z < 1033)
                        angle = b.p.z < 1006 ? 0 : 3;
                    if (b.p.z > 1413 && b.p.z < 1512)
                        angle = 0;
                    if (b.p.z > 1205 && paths[4].empty() && !shelf())
                        return false;
                }
                if (angle >= 0 && sim.ticks % stride == 0)
                    shots.push_back({path, path.size() - 1, angle});
                if (b.crashed && b.crashTime > 1.9f)
                    break;
            }
        return !wipeout || b.crashed;
    };
    if (!startOnly && (!sequence(false, false) || !sequence(true, false) || !sequence(false, true))) {
        NSLog(@"Preview failed %@", writer.error);
        [writer cancelWriting];
        return 1;
    }
    double deadline = CACurrentMediaTime() + 10;
    while (frame < shots.size() || soundFrame < shots.size())
        @autoreleasepool {
            bool ok = writer.status == AVAssetWriterStatusWriting;
            if (ok && frame < shots.size() && input.readyForMoreMediaData) {
                ok = video(shots[frame]);
                if (frame == shots.size())
                    [input markAsFinished];
            } else if (ok && soundFrame < shots.size() && audio.track.readyForMoreMediaData) {
                auto pts = CMTimeMake(soundFrame * PreviewAudio::count, sound::rate);
                ok = audio.append(shots[soundFrame].pose(), pts, soundFrame + 1 == shots.size());
                if (++soundFrame == shots.size())
                    [audio.track markAsFinished];
            } else if (ok && CACurrentMediaTime() < deadline) {
                [NSThread sleepForTimeInterval:.002];
                continue;
            } else
                ok = false;
            if (!ok) {
                NSLog(@"Preview stalled at video %zu audio %zu %@", frame, soundFrame, writer.error);
                [writer cancelWriting];
                return 1;
            }
            deadline = CACurrentMediaTime() + 10;
        }
    auto done = dispatch_semaphore_create(0);
    [writer finishWritingWithCompletionHandler:^{
        dispatch_semaphore_signal(done);
    }];
    if (dispatch_semaphore_wait(done, dispatch_time(DISPATCH_TIME_NOW, 30 * NSEC_PER_SEC)) ||
        writer.status != AVAssetWriterStatusCompleted) {
        NSLog(@"%@", writer.error);
        return 1;
    }
    printf("Wrote %zu frames at 30 fps to %s\n", frame, name.UTF8String);
    return 0;
}
} // namespace red
