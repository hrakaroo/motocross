#pragma once
#import <MetalKit/MetalKit.h>
#include "Dynamics.h"
#include "Camera.h"
#include "World.h"
#include "Peaks.h"
#include "Roost.h"
#include "Rider.h"
#include "Race.h"
#include "Rivals.h"
#include "Ceremony.h"
namespace red {
struct Frame {
    V eye, x, y, z, sun, focus, bike, frontPatch, rearPatch;
    simd_float4 params, weather, climate, optics, exhaust, effects{}, plunge{};
    std::array<simd_float4, 16> trees{};
    // Spheres approximate how much of the sky is occluded at a surface.
    std::array<simd_float4, 16> occluders{};
    simd_float4 dusk{}, visibility{};
    std::array<simd_float4, rivalCount + 1> lamps{}, beams{};
};
struct Batch {
    id<MTLBuffer> verts, inds;
    int count = 0;
    void upload(id<MTLDevice> gpu, const Mesh& mesh) {
        count = mesh.indices.size();
        verts = [gpu newBufferWithBytes:mesh.vertices.data()
                                 length:mesh.vertices.size() * sizeof(Vertex)
                                options:MTLResourceStorageModeShared];
        inds = [gpu newBufferWithBytes:mesh.indices.data()
                                length:count * 4
                               options:MTLResourceStorageModeShared];
    }
    void draw(id<MTLRenderCommandEncoder> e, int first = 0, int size = 0) const {
        [e setVertexBuffer:verts offset:0 atIndex:1];
        [e drawIndexedPrimitives:MTLPrimitiveTypeTriangle
                      indexCount:(size ? size : count)indexType:MTLIndexTypeUInt32
                     indexBuffer:inds
               indexBufferOffset:first * sizeof(unsigned)];
    }
};
// Keep exact world positions and trail offsets at tile boundaries. Store
// static colour and signed normal channels at byte precision. The dynamic
// meshes retain their original layout to avoid repacking on every frame.
struct LandscapeVertex {
    float x, y, z;
    simd_char4 normal;
    simd_uchar4 tint;
    simd_half2 uv;
    float mat;
};
static_assert(sizeof(LandscapeVertex) == 28);
struct Landscape : Batch {
    bool narrow = false;
    float minZ = INFINITY, maxZ = -INFINITY;
    bool overlaps(float start, float end) const { return maxZ >= start && minZ <= end; }
    void upload(id<MTLDevice> gpu, const Mesh& mesh) {
        count = int(mesh.indices.size());
        if (!count)
            return;
        verts = [gpu newBufferWithLength:mesh.vertices.size() * sizeof(LandscapeVertex)
                                 options:MTLResourceStorageModeShared];
        auto* dst = static_cast<LandscapeVertex*>(verts.contents);
        for (const auto& v : mesh.vertices) {
            simd_float4 n = {v.n.x, v.n.y, v.n.z, v.mud};
            simd_float4 c = {v.color.x, v.color.y, v.color.z, 0};
            *dst++ = {v.p.x,
                      v.p.y,
                      v.p.z,
                      __builtin_convertvector(__builtin_elementwise_round(simd_clamp(n, -1.f, 1.f) * 127.f),
                                              simd_char4),
                      __builtin_convertvector(__builtin_elementwise_round(simd_clamp(c, 0.f, 1.275f) * 200.f),
                                              simd_uchar4),
                      __builtin_convertvector(v.branch, simd_half2),
                      v.mat};
        }
        partition(gpu, mesh);
    }
    struct Group {
        V middle, extent;
        int first, count;
    };
    std::vector<Group> groups;
    // Reorder indices once, keeping original vertex sharing. Bounds use
    // actual triangle corners, plus room for wind and the wheel wake.
    void partition(id<MTLDevice> gpu, const Mesh& mesh) {
        struct Bucket {
            V lo{1e6, 1e6, 1e6}, hi{-1e6, -1e6, -1e6};
            std::vector<unsigned> indices;
        };
        std::array<Bucket, 3 * 24> bins;
        int start = int(mesh.vertices.front().p.z / 40) * 40;
        for (int i = 0; i < count; i += 3) {
            const unsigned* at = mesh.indices.data() + i;
            V p = mesh.vertices[at[0]].p;
            int bin = std::clamp(int((p.z - start) * .075f), 0, 2) * 24 + std::clamp(int(p.x / 16 + 12), 0, 23);
            auto& bucket = bins[bin];
            for (int j = 0; j < 3; j++) {
                V q = mesh.vertices[at[j]].p;
                bucket.lo = simd_min(bucket.lo, q);
                bucket.hi = simd_max(bucket.hi, q);
                bucket.indices.push_back(at[j]);
            }
        }
        narrow = mesh.vertices.size() <= 65536;
        inds = [gpu newBufferWithLength:count * (narrow ? 2 : 4) options:MTLResourceStorageModeShared];
        int n = 0;
        for (auto& bucket : bins) {
            if (bucket.indices.empty())
                continue;
            auto& idx = bucket.indices;
            if (narrow)
                std::copy(idx.begin(), idx.end(), static_cast<uint16_t*>(inds.contents) + n);
            else
                std::copy(idx.begin(), idx.end(), static_cast<unsigned*>(inds.contents) + n);
            groups.push_back(
                {(bucket.lo + bucket.hi) * .5f, (bucket.hi - bucket.lo) * .5f + 1.f, n, int(idx.size())});
            // A structure can extend well past its source tile. Include the
            // full padded bounds of every group in the coarse visibility test.
            const auto& group = groups.back();
            minZ = std::min(minZ, group.middle.z - group.extent.z);
            maxZ = std::max(maxZ, group.middle.z + group.extent.z);
            n += idx.size();
        }
    }
    int draw(id<MTLRenderCommandEncoder> e, const Frame& f, bool mainPass) const {
        V x = normalize(cross(up, f.sun)), y = cross(f.sun, x);
        auto visible = [&](const Group& g) {
            V p = g.middle - (mainPass ? f.eye : f.focus);
            if (!mainPass)
                return fabsf(dot(p, x)) <= 56 + dot(simd_abs(x), g.extent) &&
                       fabsf(dot(p, y)) <= 56 + dot(simd_abs(y), g.extent);
            auto inside = [&](V n) { return dot(n, p) + dot(simd_abs(n), g.extent) > 0; };
            if (!inside(f.z + f.x * f.params.x) || !inside(f.z - f.x * f.params.x))
                return false;
            return inside(f.z + f.y * f.params.y) && inside(f.z - f.y * f.params.y);
        };
        int n = 0, first = 0, total = 0;
        auto emit = [&] {
            if (!n)
                return;
            if (!total)
                [e setVertexBuffer:verts offset:0 atIndex:1];
            [e drawIndexedPrimitives:MTLPrimitiveTypeTriangle
                          indexCount:n
                           indexType:narrow ? MTLIndexTypeUInt16 : MTLIndexTypeUInt32
                         indexBuffer:inds
                   indexBufferOffset:first * (narrow ? 2 : 4)];
            total += n;
            n = 0;
        };
        for (auto& g : groups) {
            if (!visible(g)) {
                emit();
                continue;
            }
            if (!n)
                first = g.first;
            n += g.count;
        }
        emit();
        return total / 3;
    }
};
struct CourseScene {
    std::vector<Landscape> terrain, shrubs;
    std::vector<Obstacle> objects;
    std::vector<trail::Fan> fans;
    Bike preview, celebration;
    int course = -1;
};
struct Renderer : CourseScene {
    id<MTLDevice> gpu = MTLCreateSystemDefaultDevice();
    id<MTLCommandQueue> queue;
    id<MTLRenderPipelineState> scene, sky, shadow, overlay, plume, landscape, landscapeShadow;
    id<MTLDepthStencilState> depth, flat, blend, skyDepth;
    id<MTLComputePipelineState> sunlight;
    id<MTLTexture> air, map, detailMap, zbuf, hud, colorMS, resolved;
    int samples = 1;
    std::array<CourseScene, courseCount - 1> alternate;
    Batch mountains, sea;
    id<MTLTexture> backdrop, backdropMS, backdropZ;
    Mesh moving, people;
    int triangles = 0, renderHeight = 0;
    id<MTLTexture> texture(int w, int h, bool isDepth, bool multisample = false) {
        auto desc = [MTLTextureDescriptor
            texture2DDescriptorWithPixelFormat:isDepth ? MTLPixelFormatDepth32Float : MTLPixelFormatBGRA8Unorm
                                         width:w
                                        height:h
                                     mipmapped:NO];
        desc.storageMode = isDepth ? MTLStorageModePrivate : MTLStorageModeShared;
        desc.usage = MTLTextureUsageShaderRead | MTLTextureUsageRenderTarget;
        if (multisample && samples > 1) {
            desc.textureType = MTLTextureType2DMultisample;
            desc.sampleCount = samples;
            desc.usage = MTLTextureUsageRenderTarget;
            desc.storageMode = MTLStorageModeMemoryless;
        }
        return [gpu newTextureWithDescriptor:desc];
    }
    bool init() {
        if (!gpu) {
            fprintf(stderr, "Metal unavailable\n");
            return false;
        }
        NSLog(@"GPU %@", gpu.name);
        samples = [gpu supportsTextureSampleCount:4] ? 4 : 1;
        queue = [gpu newCommandQueue];
        NSError* err = nil;
        NSString* src = [NSString stringWithContentsOfFile:[NSBundle.mainBundle pathForResource:@"Light"
                                                                                         ofType:@"metal"]
                                                  encoding:NSUTF8StringEncoding
                                                     error:&err];
        if (!src) {
            NSLog(@"%@", err);
            return false;
        }
        auto lib = [gpu newLibraryWithSource:src options:nil error:&err];
        if (!lib) {
            NSLog(@"%@", err);
            return false;
        }
        auto pipe = [&](NSString* vs, NSString* fs) {
            auto d = [MTLRenderPipelineDescriptor new];
            d.vertexFunction = [lib newFunctionWithName:vs];
            bool post = [fs isEqual:@"overlay"];
            if (!post)
                d.depthAttachmentPixelFormat = MTLPixelFormatDepth32Float;
            if (fs) {
                d.rasterSampleCount = post ? 1 : samples;
                d.fragmentFunction = [lib newFunctionWithName:fs];
                auto c = d.colorAttachments[0];
                c.pixelFormat = MTLPixelFormatBGRA8Unorm;
                if ([fs isEqual:@"plume"]) {
                    c.blendingEnabled = YES;
                    c.sourceRGBBlendFactor = MTLBlendFactorOne;
                    c.destinationRGBBlendFactor = MTLBlendFactorOneMinusSourceAlpha;
                    c.sourceAlphaBlendFactor = MTLBlendFactorOne;
                    c.destinationAlphaBlendFactor = MTLBlendFactorOneMinusSourceAlpha;
                }
            }
            auto p = [gpu newRenderPipelineStateWithDescriptor:d error:&err];
            if (!p)
                NSLog(@"%@", err);
            return p;
        };
        scene = pipe(@"scene", @"paint");
        sky = pipe(@"screen", @"sky");
        shadow = pipe(@"shadow", nil);
        overlay = pipe(@"screen", @"overlay");
        plume = pipe(@"scene", @"plume");
        landscape = pipe(@"landscape", @"paint");
        landscapeShadow = pipe(@"landscapeShadow", nil);
        if (!landscape || !landscapeShadow || !plume || !sky || !shadow || !scene || !overlay)
            return false;
        sunlight = [gpu newComputePipelineStateWithFunction:[lib newFunctionWithName:@"sunlight"] error:&err];
        auto volume = [MTLTextureDescriptor new];
        volume.textureType = MTLTextureType3D;
        volume.pixelFormat = MTLPixelFormatR16Float;
        volume.width = 256;
        volume.height = 144;
        volume.depth = 33;
        volume.usage = MTLTextureUsageShaderRead | MTLTextureUsageShaderWrite;
        volume.storageMode = MTLStorageModePrivate;
        air = [gpu newTextureWithDescriptor:volume];
        if (!sunlight || !air) {
            NSLog(@"Sunlight volume unavailable %@", err);
            return false;
        }
        auto d = [MTLDepthStencilDescriptor new];
        flat = [gpu newDepthStencilStateWithDescriptor:d];
        d.depthCompareFunction = MTLCompareFunctionLessEqual;
        skyDepth = [gpu newDepthStencilStateWithDescriptor:d];
        d.depthCompareFunction = MTLCompareFunctionLess;
        blend = [gpu newDepthStencilStateWithDescriptor:d];
        d.depthWriteEnabled = YES;
        depth = [gpu newDepthStencilStateWithDescriptor:d];
        mountains.upload(gpu, peaks());
        Mesh water;
        constexpr float y = coast::sea;
        water.quad({-84, y, 1170}, {-84, y, 3600}, {1600, y, 3600}, {1600, y, 1170}, V{.13, .24, .29}, 14);
        sea.upload(gpu, water);
        map = texture(2048, 2048, true);
        detailMap = texture(1024, 1024, true);
        hud = texture(1600, 900, false);
        // All scenes are complete before accepting input. No new meshes,
        // collider generation or GPU uploads on a title-screen switch.
        const int selected = courseIndex();
        dispatch_apply(courseCount, DISPATCH_APPLY_AUTO, ^(size_t i) {
            @autoreleasepool {
                int previous = courseIndex();
                setCourse((selected + i) % courseCount);
                buildScene(i ? alternate[i - 1] : static_cast<CourseScene&>(*this));
                setCourse(previous);
            }
        });
        return true;
    }
    void selectCourse() {
        for (auto& cached : alternate)
            if (cached.course == courseIndex()) {
                std::swap(static_cast<CourseScene&>(*this), cached);
                break;
            }
    }
    void buildScene(CourseScene& data) {
        data.course = courseIndex();
        Sim pose;
        pose.place(inlet ? 2000.f : glacier ? 1496.f : blackwater ? 1846.f : 1450.f);
        data.preview = pose.b;
        pose.place(2281);
        data.celebration = pose.b;
        Mesh pending;
        size_t groundCount = 0;
        for (int i = -40; i <= 2400; i += 40)
            @autoreleasepool {
                Mesh current;
                if (i < 2400)
                    groundMesh(current, i, i + 40);
                auto count = current.vertices.size();
                if (i < 2400)
                    scenery(current, data.objects, i, i + 40, &data.fans);
                if (i > -40) {
                    shadeGround(pending, groundCount, i - 40, data.objects);
                    data.terrain.emplace_back().upload(gpu, pending);
                    auto patch = understory(i - 40);
                    auto& batch = data.shrubs.emplace_back();
                    if (!patch.indices.empty())
                        batch.upload(gpu, patch);
                }
                groundCount = count;
                pending = std::move(current);
            }
    }
    // Fit a steering lamp above the number plate. The cutoff follows the
    // filtered grade at speed, so fork travel doesn't strobe the road.
    static void lights(Frame& f, Mesh& m, const Bike& b, int slot) {
        auto chassis = b.crashed ? b.chassis : moto::mounted(b);
        auto head = chassis.turn(moto::barAngle(b));
        V mount = chassis.at(0, .79f, .395f);
        V bulb = mount + head.z * .153f + head.y * .087f;
        V tail = chassis.at(0, .728f, -1.038f);
        m.box(bulb - head.z * .048f, head.x * .106f, head.y * .027f, head.z * .053f, V{.13, .15, .16}, 2);
        for (int i : {-1, 1})
            m.box(bulb + head.x * (i * .049f) + head.z * .008f, head.x * .043f, head.y * .016f, head.z * .006f,
                  V{1, .94, .81}, 15);
        m.box(tail, chassis.x * .059f, chassis.y * .022f, chassis.z * .03f, V{.068, .055, .066}, 2);
        m.box(tail - chassis.z * .033f, chassis.x * .052f, chassis.y * .014f, chassis.z * .006f,
              V{1, .085, .023}, 15);
        if (b.crashed)
            return;
        V aim = forward(b.yaw + .63f * moto::barAngle(b));
        float z = b.p.z;
        aim.y = (camera::trail(z + 13 * aim.z) - camera::trail(z)) / 13 - .086f;
        aim = normalize(aim + (head.z - aim) * (.18f + .82f * smooth(.06f, .34f, b.air)));
        f.lamps[slot] = {bulb.x, bulb.y, bulb.z, slot ? .56f : 1.f};
        f.beams[slot] = {aim.x, aim.y, aim.z, 0};
    }
    Frame camera(const Bike& b, int mode, int w, int h, const std::deque<Bike>* path = nullptr,
                 size_t cursor = SIZE_MAX) {
        camera::Ride ride(b, mode, path, cursor);
        float speed = ride.speed, yaw = ride.yaw;
        V ahead = forward(yaw), side = right(yaw), at = b.p;
        V eye = at - ahead * (mode == 1 ? 7.15f : 5.1f) + up * (mode == 1 ? 4.16f : 2.02f);
        V target = at + ahead * 6 + up * .81f;
        float fov = 54 + speed * .31f;
        if (b.crashed) {
            V rider = b.torso.at(0, .2f, 0), bike = b.chassis.at(0, .33f, 0);
            float span = length(rider - bike);
            target = (rider + bike) * .5f;
            float sweep = mode == 3 ? 1.f : smooth(0, .57f, b.crashTime);
            float sign = b.roll < 0 ? 1.f : -1.f;
            float angle = sweep * (mode == 3 ? 1.33f : .85f) * (1 - .69f * smooth(4, 10, span));
            V arm = side * (sign * sinf(angle)) - ahead * cosf(angle);
            eye = target + arm * (4.1f + .29f * span) + up * (1.24f + .57f * span);
            fov = (mode == 3 ? 43 : 51) + 12 * smooth(2, 10, span);
            if (mode == 3 && b.crashTime >= .76f) {
                // Reverse three-quarter view after first impact, then crane
                // up to keep both independent bodies in the replay.
                float rise = smooth(.76f, 2.4f, b.crashTime);
                eye = target - side * sign * (4.1f + .31f * span) + ahead * 2.9f +
                      up * (1.8f + .41f * span + 5.3f * rise);
            }
        } else if (b.mount > 0 && mode == 3) {
            // Stay inside the shoulder while the rider climbs on. Pull back
            // toward chase view as the boot settles onto the peg.
            float sideView = smooth(0, .44f, b.mount);
            float angle = -1.13f * sideView;
            float radius = 4.78f - 1.43f * sideView;
            eye = at + radius * (side * sinf(angle) - ahead * cosf(angle)) + up * (1.88f - .65f * sideView);
            target = at + up * .70f + ahead * (6 * (1 - sideView));
            fov = 52 - 12 * sideView;
        } else if (mode == 6) {
            eye = at + ride.head;
            V gaze = normalize(ahead * .88f + ride.gaze * .12f);
            float grade = (camera::trail(at.z + 9) - camera::trail(at.z - 9)) / 18;
            target = eye + gaze * 10 + up * (10 * (.21f * tanhf(grade / .24f) - .257f));
            fov = 77 + .15f * speed;
        } else if (mode == 5) {
            // Rear tracking view for checking rider movement through a bend.
            eye = at - ahead * 3.64f + up * 1.13f;
            target = at + up * .61f + side * (b.roll * .45f);
            fov = 39;
        } else if (mode == 4) {
            // Close drive-side inspection for mesh and suspension proofs.
            eye = at - side * 3.68f - ahead * 1.16f + up * .58f;
            target = at + up * .58f;
            fov = 35;
        } else if (mode == 7) {
            float pan = .34f * sinf(b.time * .56f);
            eye = at - ahead * 5.45f + up * 1.26f + side * pan;
            target = at + up * 1.12f - side * 1.19f;
            fov = 36.5f;
        } else if (mode == 2) {
            float pan = sinf(b.time * .33f);
            float angle = inlet ? -.526f + .038f * pan : (blackwater ? -.58f : -.74f) + .115f * pan;
            eye = at + (side * sinf(angle) - ahead * cosf(angle)) * 4.05f + up * 1.09f;
            target = at + up * .69f - normalize(cross(up, at - eye)) * 1.29f;
            fov = 40;
        } else if (mode == 3) {
            eye = at + (side * sinf(1.34f) - ahead * cosf(1.34f)) * 5.2f + up * .89f;
            bool rotating = b.trick == 1 || b.trick == 2;
            target = at + up * (rotating ? .1f : .64f);
            fov = rotating ? 49 : 39;
        } else {
            float aheadZ = at.z + 13;
            float rise = camera::trail(aheadZ) - camera::trail(at.z);
            if (b.trick == 1 || b.trick == 2)
                target.y -= 1.45f * sinf(pi * b.progress);
            target.y += std::clamp(rise * .42f, -1.65f, 1.f);
            target += side * std::clamp((center(aheadZ) - at.x - ahead.x * 13) * .18f, -1.25f, 1.25f);
            // Leave room ahead of the rider and let the chase view see
            // through the turn without banking the horizon or following every tap.
            if (mode == 0) {
                float follow = 1 - ride.flight;
                eye += follow * (ahead * .32f - up * .135f + side * (.32f * ride.balance));
                target += follow * (side * (.68f * ride.balance) - up * .14f);
                fov -= 2.2f * follow;
            }
            if (mode == 1) {
                // Let the long boom clear the gantries before rising to trail height.
                float open = smooth(17, 42, at.z) * smooth(finish - 4, finish - 36, at.z);
                eye -= up * (1.57f * (1 - open));
                target = at + ahead * 4.25f + up * (.42f + std::clamp(rise * .30f, -.98f, .95f));
                target += side * std::clamp((center(at.z + 17) - at.x - ahead.x * 17) * .23f, -1.7f, 1.7f);
                fov = 54.f + speed * .23f;
            }
            // Negative display time is the stationary gate clock. Swing around
            // the rider, then settle into the
            // chosen chase camera just before the first live physics tick.
            if (b.time < 0) {
                float t = smooth(-.08f, -3.f, b.time);
                // A longer boom needs a longer constant-speed middle section.
                if (mode == 1) {
                    float u = sat((-.08f - b.time) / 2.92f);
                    t = u < .2f ? u * u / .32f : u > .8f ? 1 - (1 - u) * (1 - u) / .32f : (u - .1f) / .8f;
                }
                float distance = dot(at - eye, ahead);
                V focus = eye + (target - eye) * (distance / dot(target - eye, ahead));
                float a = 1.25f * t;
                float radius = distance + t * (3.87f - distance);
                float depth = mode == 1 ? distance * (1 - t) + 3.87f * cosf(1.25f) * t : cosf(a) * radius;
                eye =
                    at + side * sinf(a) * 3.87f - ahead * depth + up * (dot(eye - at, up) * (1 - t) + .78f * t);
                target = focus + t * (at + up * .727f + ahead * .09f - focus);
                fov += t * (36.3f - fov);
            }
        }
        eye.y += ride.lift;
        target.y += ride.lift;
        // Contract the boom if a trunk or boulder intervenes.
        V anchor = b.crashed ? target : at + up * .83f;
        V boom = eye - anchor;
        float limit = 1;
        float boomLength = length(boom);
        for (auto& o : objects) {
            if (!collision::near(o, anchor, boomLength + .35f))
                continue;
            float step = .14f / boomLength;
            for (float u = step; u <= limit + step; u += step) {
                if (collision::contact(o, anchor + boom * std::min(u, limit), .24f).depth > 0) {
                    limit = std::min(limit, std::max(.22f, u - step));
                    break;
                }
            }
        }
        eye = anchor + boom * limit;
        eye.y = std::max(eye.y, height(eye.x, eye.z) + .62f);
        if (b.crashed && limit < .95f)
            eye.y += length(boom) * (.95f - limit);
        V z = normalize(target - eye), x = normalize(cross(up, z)), y = cross(z, x);
        if (mode == 6 && !b.crashed) {
            float tilt = .18f * ride.roll;
            x = x * cosf(tilt) - y * sinf(tilt);
            y = cross(z, x);
        }
        float zoom = 1 / tanf(fov * pi / 360);
        // Fit both bodies after obstruction correction, including the
        // nearer end of the bike when the trail slopes away from the eye.
        if (b.crashed) {
            for (V q : {b.chassis.at(0, .33f, 0), b.torso.at(0, .15f, 0)}) {
                V delta = q - eye;
                float depth = std::max(.8f, dot(delta, z) - .5f);
                zoom = std::min(zoom, .88f * depth / (fabsf(dot(delta, y)) + 1.12f));
                zoom = std::min(zoom, .91f * (float(w) / h) * depth / (fabsf(dot(delta, x)) + 1.12f));
            }
        }
        return {eye,
                x,
                y,
                z,
                normalize(V{-.79f, .88f - .56f * b.evening(), .36f + .33f * b.evening()}),
                at + ahead * 15,
                at,
                b.contacts & 1 ? b.frontPatch : at - up * 40,
                b.contacts & 2 ? b.rearPatch : at - up * 40,
                {zoom * h / w, zoom, float(w), float(h)},
                {b.weather(), b.time, b.spatter, 0},
                {b.wetness(), b.evening(), b.drops, b.dirt},
                {speed, mode == 6 ? 1.f : 0.f, b.crashed ? 0.f : sat(b.rpm / 9000), 0},
                {}};
    }
    id<MTLCommandBuffer> draw(id<MTLTexture> out, const Bike& input, int mode, bool ui,
                              const std::deque<Bike>* path = nullptr, size_t cursor = SIZE_MAX,
                              const RaceTape* pack = nullptr, const Ruts* liveBed = nullptr,
                              const std::array<int, 5>* podium = nullptr) {
        Bike title;
        if (mode == 7 && podium) {
            title = celebration;
            title.time = input.time;
            title.kit = input.kit;
            pack = nullptr;
            path = nullptr;
        }
        if (mode == 2) {
            title = preview;
            title.kit = input.kit;
            title.rain = input.rain;
            title.changing = input.changing;
            title.time = input.time;
        }
        const Bike& b = (mode == 2 || mode == 7) ? title : input;
        int w = out.width, h = out.height;
        if (renderHeight && h > renderHeight) {
            w = std::lround(float(w) * renderHeight / h);
            h = renderHeight;
        }
        if (!zbuf || zbuf.width != w || zbuf.height != h) {
            zbuf = texture(w, h, true, true);
            resolved = texture(w, h, false);
            // Keep a continuous mountain and sky layer behind the near world.
            // Its softer detail can use a smaller target than the riding surface.
            int bw = (w * 2 + 2) / 3, bh = (h * 2 + 2) / 3;
            backdrop = texture(bw, bh, false);
            backdropZ = texture(bw, bh, true, true);
            if (samples > 1)
                backdropMS = texture(bw, bh, false, true);
            if (samples > 1)
                colorMS = texture(w, h, false, true);
        }
        if (mode == 6 && (b.trick == 1 || b.trick == 2))
            mode = 0;
        Frame f = camera(b, mode, w, h, path, cursor);
        if (pack && mode == 0 && !b.crashed && b.time < 2.6f) {
            float open = smooth(-2.15f, -.52f, b.time) * smooth(2.6f, .9f, b.time);
            f.params.x *= 1 - .148f * open;
            f.params.y *= 1 - .148f * open;
        }
        if (pack && (mode == 0 || mode == 1) && !b.crashed && b.time > 1.75f) {
            float pressure = 0;
            for (auto& track : *pack) {
                if (track.empty())
                    continue;
                size_t last = std::min(cursor, track.size() - 1);
                float amount = 0;
                for (int i = 0; i < 8; i++) {
                    int n = int(last) - 6 * i;
                    if (n < 0 || track[n].done)
                        continue;
                    V d = track[n].p - b.p;
                    float near = smooth(8, 1, length(d));
                    amount += near * smooth(.5f, 1.85f, fabsf(dot(d, f.x)));
                }
                pressure = std::max(pressure, amount / 8);
            }
            float gain = 1 - .134f * pressure * smooth(1.75f, 2.45f, b.time);
            f.params.x *= gain;
            f.params.y *= gain;
        }
        if (mode == 7)
            f.sun = normalize(V{-.57f, .73f, -.69f});
        auto body = b.crashed ? b.torso : moto::torso(b, moto::mounted(b));
        auto chassis = b.crashed ? b.chassis : moto::mounted(b);
        f.optics.w = ui ? 1 : 0;
        V pipe = chassis.at(.148f, .56f, -.95f) - f.eye;
        float depthAtPipe = std::max(.1f, dot(pipe, f.z));
        f.exhaust = {.5f + .5f * f.params.x * dot(pipe, f.x) / depthAtPipe,
                     .5f - .5f * f.params.y * dot(pipe, f.y) / depthAtPipe, depthAtPipe,
                     float(blackwater || glacier || inlet)};
        f.effects = {b.soilLoad, b.tireLoad, float(b.kit), float(glacier)};
        if (inlet) {
            f.dusk = {1, smooth(1050, 1280, b.p.z), 0, 0};
            f.sun = normalize(V{.66f, .154f, 1});
            f.climate.x = std::max(.38f, f.climate.x);
        }
        if (blackwater)
            for (auto& fall : falls::reaches)
                if (fabsf(fall.station - b.p.z) < 65) {
                    V point = fall.plunge(fall.station) + up * 1.28f;
                    f.plunge = {point.x, point.y, point.z, 1};
                }
        // Nearest visible grove for puddle reflections. Retain world
        // positions so individual tree silhouettes stay fixed on the bank.
        if (f.climate.x > 0 || b.p.z > 460) {
            float ranges[16];
            std::fill_n(ranges, 16, 1e6f);
            for (const auto& obj : objects) {
                if (!obj.tree || fabsf(obj.p.z - f.eye.z) > 48)
                    continue;
                V delta = obj.p - f.eye;
                float range = dot(delta, delta);
                if (dot(delta, f.z) < -2 || range > 1800 || range >= ranges[15])
                    continue;
                int i = 15;
                while (i && range < ranges[i - 1]) {
                    f.trees[i] = f.trees[i - 1];
                    ranges[i] = ranges[i - 1];
                    --i;
                }
                ranges[i] = range;
                f.trees[i] = {obj.p.x, obj.p.y, obj.p.z, obj.height};
            }
        }
        if (b.time <= 0 || mode == 2) {
            f.frontPatch = chassis.at(0, -bike::radius, bike::halfBase);
            f.rearPatch = chassis.at(0, -bike::radius, -bike::halfBase);
        }
        int index = 0;
        auto sphere = [&](V p, float radius) { f.occluders[index++] = {p.x, p.y, p.z, radius}; };
        sphere(body.at(0, .65f, .06f), .171f);
        sphere(body.at(0, .41f, 0), .172f);
        sphere(body.at(0, .21f, 0), .154f);
        sphere(body.o, .155f);
        for (float s : {-1.f, 1.f}) {
            auto limbs = moto::limbs(b, chassis, body, s);
            sphere(limbs.shoulder, .093f);
            sphere(limbs.elbow, .083f);
            sphere((limbs.thigh + limbs.knee) * .5f, .112f);
            sphere(limbs.knee, .091f);
        }
        sphere(chassis.at(0, .27f, 0), .23f);
        sphere(chassis.at(0, .55f, .12f), .196f);
        sphere(chassis.at(0, b.front, .74f), .241f);
        sphere(chassis.at(0, b.rear, -.74f), .25f);
        moving.vertices.clear();
        moving.indices.clear();
        if (mode == 7 && podium)
            ceremony::stage(moving, b, *podium);
        else
            drawBike(moving, b, mode == 6 && !b.crashed);
        if (inlet && mode != 7)
            lights(f, moving, b, 0);
        trail::birds(moving, b.time, b.p.z);
        Mesh dust;
        falls::spray(dust, b, f.x, f.y);
        size_t packStart = moving.indices.size();
        if (pack) {
            for (int i = 0; i < rivalCount; i++) {
                const auto& history = (*pack)[i];
                if (history.empty())
                    continue;
                size_t end = std::min(cursor, history.size() - 1);
                const Bike& rival = history[end];
                V delta = rival.p - f.eye;
                float dist = length(delta), depth = dot(delta, f.z);
                if (rival.done || dist > 110 || depth < -1.6f)
                    continue;
                // Cut away a rider directly between the chase boom and pilot.
                // This also protects the gate pan from crossing through a helmet.
                if (mode != 6 && depth < dot(b.p - f.eye, f.z) - .4f &&
                    (dist < 1.65f ||
                     (fabsf(dot(delta, f.x)) < .87f && fabsf(dot(delta + up * .8f, f.y)) < 1.2f)))
                    continue;
                drawRival(moving, rival, i, dist);
                if (inlet)
                    lights(f, moving, rival, i + 1);
                if (dist < 35)
                    roost(moving, dust, history, end, f.x, f.y, true);
            }
        }
        size_t packSize = moving.indices.size() - packStart;
        if (path)
            roost(moving, dust, *path, cursor == SIZE_MAX ? path->size() - 1 : cursor, f.x, f.y);
        if (b.weather() > .004f)
            rainfall(dust, b, f.eye, f.x, f.y, f.z);
        // Rebuild only up to the displayed tick, including on replay seeks.
        static const Ruts empty;
        std::unique_ptr<Ruts> restored;
        if (!liveBed && path && !path->empty()) {
            restored = std::make_unique<Ruts>();
            auto& cuts = *restored;
            liveBed = &cuts;
            size_t end = std::min(cursor, path->size() - 1);
            for (size_t i = 0; i <= end; ++i) {
                if (fabsf((*path)[i].p.z - b.p.z) < 70)
                    cuts.record((*path)[i]);
                if (pack)
                    for (auto& history : *pack)
                        if (i < history.size() && fabsf(history[i].p.z - b.p.z) < 70)
                            cuts.record(history[i]);
            }
        }
        const Ruts& cuts = liveBed ? *liveBed : empty;
        auto bed = [gpu newBufferWithBytes:cuts.bed.data()
                                    length:cuts.bed.size()
                                   options:MTLResourceStorageModeShared];
        auto tracks = [gpu newBufferWithLength:sizeof(Track::Window) options:MTLResourceStorageModeShared];
        cuts.track.window(*static_cast<Track::Window*>(tracks.contents), b.p.z);
        Batch particles;
        if (!dust.indices.empty())
            particles.upload(gpu, dust);
        people.vertices.clear();
        people.indices.clear();
        for (const auto& fan : fans)
            if (fabsf(fan.p.z - b.p.z) < 135)
                trail::spectator(people, fan, b);
        Batch spectators;
        if (!people.indices.empty())
            spectators.upload(gpu, people);
        Batch bike;
        bike.upload(gpu, moving);
        float range = 330 - 123 * f.weather.x - 27 * f.exhaust.w;
        if (inlet)
            range = std::min(range, 198.f + 105.f * f.dusk.y);
        // The edge of the CPU draw list must always be fully transparent.
        f.visibility = {range * .64f, range - 3, coast::sea, finish};
        auto cb = [queue commandBuffer];
        triangles = (bike.count + spectators.count) / 3;
        // Isolate the moving geometry at roughly 4 mm per shadow texel.
        // Reuse the directional shadow pipeline with a tighter projection.
        {
            auto desc = [MTLRenderPassDescriptor renderPassDescriptor];
            desc.depthAttachment.texture = detailMap;
            desc.depthAttachment.clearDepth = 1;
            desc.depthAttachment.loadAction = MTLLoadActionClear;
            desc.depthAttachment.storeAction = MTLStoreActionStore;
            auto e = [cb renderCommandEncoderWithDescriptor:desc];
            Frame local = f;
            local.weather.w = 1;
            [e setVertexBytes:&local length:sizeof(local) atIndex:0];
            [e setDepthBias:.00004 slopeScale:1.2 clamp:.00055];
            [e setDepthStencilState:depth];
            [e setRenderPipelineState:shadow];
            bike.draw(e);
            [e endEncoding];
        }
        // The nearest surface writes premultiplied colour and how much
        // of the horizon it covers. The separate horizon depth test lets
        // all layers of a distant forest fade together without sorting.
        enum Pass { ShadowMap, Trail, Horizon };
        for (Pass pass : {ShadowMap, Trail, Horizon}) {
            if (pass == Trail && b.weather() < 1) {
                auto compute = [cb computeCommandEncoder];
                [compute setComputePipelineState:sunlight];
                [compute setBytes:&f length:sizeof(f) atIndex:0];
                [compute setTexture:map atIndex:0];
                [compute setTexture:air atIndex:1];
                [compute dispatchThreads:MTLSizeMake(air.width, air.height, 1)
                    threadsPerThreadgroup:MTLSizeMake(8, 8, 1)];
                [compute endEncoding];
            }
            auto desc = [MTLRenderPassDescriptor renderPassDescriptor];
            auto dz = desc.depthAttachment;
            dz.texture = pass == Horizon ? backdropZ : pass == Trail ? zbuf : map;
            dz.clearDepth = 1;
            dz.loadAction = MTLLoadActionClear;
            dz.storeAction = pass ? MTLStoreActionDontCare : MTLStoreActionStore;
            if (pass) {
                auto c = desc.colorAttachments[0];
                bool far = pass == Horizon;
                if (far) {
                    f.params.z = backdrop.width;
                    f.params.w = backdrop.height;
                }
                auto target = far ? backdrop : resolved;
                c.texture = samples > 1 ? (far ? backdropMS : colorMS) : target;
                if (samples > 1)
                    c.resolveTexture = target;
                c.loadAction = far ? MTLLoadActionDontCare : MTLLoadActionClear;
                c.clearColor = MTLClearColorMake(0, 0, 0, 0);
                c.storeAction = samples > 1 ? MTLStoreActionMultisampleResolve : MTLStoreActionStore;
            }
            auto e = [cb renderCommandEncoderWithDescriptor:desc];
            [e setVertexBytes:&f length:sizeof(f) atIndex:0];
            if (pass) {
                [e setFragmentBytes:&f length:sizeof(f) atIndex:0];
                [e setVertexBuffer:bed offset:0 atIndex:2];
                [e setVertexBuffer:tracks offset:0 atIndex:3];
                [e setFragmentBuffer:tracks offset:0 atIndex:2];
                [e setFragmentBuffer:bed offset:0 atIndex:1];
                [e setFragmentTexture:map atIndex:0];
                [e setFragmentTexture:detailMap atIndex:1];
                [e setFragmentTexture:air atIndex:2];
            } else
                [e setDepthBias:.00009 slopeScale:1.45 clamp:.001];
            [e setDepthStencilState:depth];
            [e setRenderPipelineState:pass ? scene : shadow];
            if (pass != Horizon) {
                if (spectators.count)
                    spectators.draw(e);
                if (pass || b.crashed || mode == 7)
                    bike.draw(e);
                else if (packSize)
                    bike.draw(e, packStart, packSize);
                [e setRenderPipelineState:pass ? landscape : landscapeShadow];
                float reach = pass ? range : 86;
                float origin = pass ? f.eye.z : b.p.z;
                for (int i = 0; i < int(terrain.size()); i++) {
                    if (!terrain[i].overlaps(origin - reach, origin + reach))
                        continue;
                    int drawn = terrain[i].draw(e, f, pass);
                    float d = i * 40 - 20 - b.p.z;
                    if (fabsf(d) < (pass ? 62 : 48) && shrubs[i].count)
                        drawn += shrubs[i].draw(e, f, pass);
                    if (pass)
                        triangles += drawn;
                }
            } else {
                if (inlet)
                    sea.draw(e);
                int size = mountains.count / sectors;
                for (int i = 0; i < sectors; i++) {
                    float a = (i + .5f) * 2 * pi / sectors;
                    V dir = right(-a);
                    // Conservative horizontal frustum test including peak elevation.
                    float margin = (1 + f.params.x) * pi / sectors + fabsf(f.z.y) * .65f;
                    if (dot(dir, f.z) + margin < fabsf(dot(dir, f.x)) * f.params.x)
                        continue;
                    mountains.draw(e, i * size, size);
                    triangles += size / 3;
                }
                // Only shade the sky samples left uncovered by opaque geometry.
                [e setRenderPipelineState:sky];
                [e setDepthStencilState:skyDepth];
                [e drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
            }
            if (pass == Trail && !dust.indices.empty()) {
                [e setDepthStencilState:blend];
                [e setRenderPipelineState:plume];
                particles.draw(e);
            }
            [e endEncoding];
        }
        auto post = [MTLRenderPassDescriptor renderPassDescriptor];
        post.colorAttachments[0].texture = out;
        post.colorAttachments[0].loadAction = MTLLoadActionDontCare;
        post.colorAttachments[0].storeAction = MTLStoreActionStore;
        auto e = [cb renderCommandEncoderWithDescriptor:post];
        [e setRenderPipelineState:overlay];
        f.params.z = out.width;
        f.params.w = out.height;
        [e setFragmentBytes:&f length:sizeof(f) atIndex:0];
        [e setFragmentTexture:hud atIndex:0];
        [e setFragmentTexture:resolved atIndex:1];
        [e setFragmentTexture:backdrop atIndex:2];
        [e drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
        [e endEncoding];
        return cb;
    }
};
} // namespace red
