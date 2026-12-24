# REDLINE development log · 23–24 December 2026

This is a chronological engineering record. Each entry describes the build at that point. Older controls, timings, course counts and handoff notes remain here for comparison. Follow the [playtest history](HISTORY.md) for the design decisions, the [README](README.md) for today's controls and the [plan](PLAN.md) for remaining work. Paths under `build/` refer to local test output and may be absent from a fresh checkout.

## First playable build

The generated app is build/REDLINE.app. All implementation and assets are original. The app includes one 2.48 km route, procedural bike and rider, 120 Hz dynamics, eight surface categories, timed splits, crashes and recovery, four assisted tricks, keyboard and GameController input, two chase distances, procedural stereo sound, mute, pause, results, best time, a recorded highlight, dust and short-lived tire marks. Visual checks drove changes to the distant mountains, evergreens, rider equipment, exhaust and engine construction, replay framing and contrast.

## Measurements

- Normal controls completed all nine splits in 114.06 s without crashing against 5,955 obstacle proxies. Maximum lateral deviation was 3.51 m and longest airtime 2.03 s. All four tricks completed independently at the ravine. The proof ride landed a backflip for 1,004 points.
- The ride tests passed, including 400 random stress cases with 302 intentionally permitted falls. The initial suite passed AddressSanitizer and UndefinedBehaviorSanitizer. Race state and replay tests passed. Five of eight digital cadences finished. The 4 and 14 tick cases fell near z=1083 and 1090. The 16 tick case fell at z=420.
- Inspected 18 proof views and rechecked changes. The separate 1080p offscreen benchmark recorded mean CPU encoding 0.50 ms and GPU 2.32 ms, GPU p95 2.98 ms over 540 warmed samples. These are repeated fixed poses.
- Apple M1 Max, windowed 1920×1080, muted full tour to z=2300.01. CPU mean 3.22 ms and p95 9.56 ms. GPU mean 6.68 ms and p95 8.05 ms. Resident memory 743.5 MiB. The presentation callbacks measured 59.94 fps over 5,193 intervals for 6,803 measured CPU frames. The missing timestamps prevent a claim of uninterrupted presentation across the course. A short repeat returned 59.95 fps over 356 intervals for 360 CPU frames. Measure wall duration, callback coverage, occlusion and missed frames explicitly next time.

## Prior handoff, superseded by the dynamics pass below

The user wants a heads-up before using Extra High to conserve tokens. Recommended next for the coupled dynamics review. Return to High for ordinary work.

1. Instrument front and rear contact loads, wheel speed and slip, pitch rate, energy and suspension bottoming near the failed digital cases. Peak travel already reaches the 210 mm clamp. Resolve the cause with controlled tests. Review yaw assist, load transfer, launch and rider weight. Gear selection currently affects RPM and sound more than torque. Flip rotation is assisted and separate from chassis contact calculations. Avoid guaranteed touchdowns. Check recovery around every lip.
2. Playtest on keys and analog controls. The automated rider has precise track knowledge. Human steering difficulty and sound quality remain unknown. Verify controller mappings on hardware and add supported haptics. Resolve camera jitter and replay cuts. Crashes use procedural poses and sliding, with limited separation.
3. Improve distant valley transitions, surface blending, foliage edges, contact shadows, anti-aliasing, route alternatives, results presentation and cinematic direction. Add adaptive quality based on measurements, with manual override. No MP4 export yet. Improve HUD allocation costs and frame reporting. Keep generated proofs and binaries out of Git.

## Dynamics pass

The Extra High pass is complete. Resume on High. The signed app was rebuilt in build/REDLINE.app. All work remains original and offline.

Baseline instrumentation found a maximum requested compression of 286 mm behind the old 210 mm visual limit and peak rear spin of about 282 rad/s. The three failed digital rides landed nose first, with pitches of −0.95, −1.57 and −0.97 rad. The previous yaw model directly followed the handlebar request. Braking could stop both airborne wheels and the display limiter did not limit motor torque.

Dynamics.h now solves independent unsprung masses and chassis pitch at 480 Hz. See ARCHITECTURE.md for assumptions. The same 120 Hz control stream drives the pilot and the player. The pilot now eases off over jumps, avoids chasing the rotational part of a trick and limits speed through the rollers. The course itself changed too. Small ripples are shallower, the rollers have a straighter line, the ravine has a longer approach ramp and a curved landing slope, and recovery preserves a 60 m run-up. The revised centreline measures 2,470 m. Results reflect all of those changes together.

- Reference run 121.94 s, nine splits, no crashes, 2.44 m maximum offset, 2.16 s longest flight and 157 mm peak compression without hitting the travel stop. All eight standard digital runs completed. The extended sweep finished 24/24 analog and 23/24 digital cases. At 24 ticks between digital decisions the pilot landed misaligned near z=1673. This remains a useful challenge case.
- All four tricks scored. A deliberately short flip failed. Repeated deterministic inputs reproduced the same transforms and wheel states. All 400 random stability trials had finite states and bounded travel, including 314 falls. These intentionally erratic inputs do not estimate human success. The ride and dynamics tests passed under AddressSanitizer and UndefinedBehaviorSanitizer.
- Drop tests exercised 39, 158 and 210 mm travel. A 12 m fall triggered an impact crash. The ravine fixtures cleared at approach targets of 20–26 m/s when coasting in flight. The 18 m/s undershoot and 26 m/s sustained throttle case crashed. Stationary recovery before every lip passed.
- Inspected new forest, rhythm, takeoff, flip, impact, compression, exit, crash and finish frames. Updated landing capture selection, rider weight shift, contact shadows and fading tread imprints. A single offscreen crash capture took 19.4 ms during concurrent testing. Check for repeatable crash frame spikes before final optimization.
- M1 Max, muted 1920×1080 tour to z=2300.10. After warmup the app submitted 7,281 frames over 121.45 s. All had presentation timestamps. Mean display rate 59.95 fps with no intervals over 25 ms. CPU mean 1.41 ms, p95 3.01 ms. GPU mean 6.88 ms, p95 7.88 ms. Resident memory 736.1 MiB. A second finish draw was submitted during shutdown. Added a drain guard and confirmed a single shutdown with 360/360 timestamps at 59.95 fps in the short display run. The separate warmed 540-frame offscreen rerun measured 4.27 ms mean GPU and 7.50 ms p99. Its last crash frame was 3.53 ms.

## Weather and mud on High

T on the title changes weather. B from pause or results returns there. Clear and rain use separate personal bests. Two washes at z=530–571 and 1843–1891 have a firmer line on opposite sides. Both wheels produce spray. Mud builds up on the rider and bike, fading faster under rain. Replay uses the same recorded contact depths and weather.

- Automated reference times were 122.68 s clear and 133.27 s rainy, with all nine checkpoints. First wash speeds at z=528, 558 and 588 were 63.7, 54.8 and 73.3 km/h clear and 57.8, 47.2 and 66.6 km/h in rain. The pilot brakes earlier and looks farther ahead in rain, so the full time difference includes strategy.
- All eight standard keyboard cadences finished in each weather mode. In the extended 1–24 tick sweep, analog passed 24/24 in both. Digital passed 21/24 clear and 23/24 rainy. Clear 13, 17 and 22 and rainy 22 failed on landing or exit from the ravine. The 400 seeded trials stayed within bounds. The ride suite also passed with AddressSanitizer and UndefinedBehaviorSanitizer.
- Both proof sets completed including a scored backflip. Inspected the washes, side spray, ridge, title, finish and wet flip. Listened to an offline downmix through the first wash in each condition. Audio tests also exercised wet effects and mute. Hardware listening and controller playtesting remain open.
- M1 Max, 1920×1080 muted rain tour to z=2300.12. Submitted 7,950 frames over 133 s at 59.77 fps. CPU mean 2.75 ms, p95 6.33 ms. GPU mean 8.41 ms, p95 9.72 ms. Resident memory 745 MiB. The window was occluded for 4,184 frames. Only 3,763 presentation timestamps were available with five intervals above 25 ms. The short display check also had only 46% coverage. Repeat with an unobstructed window to verify sustained presentation. Separate rain benchmark over 630 offscreen samples measured mean CPU 1.87 ms and GPU 7.04 ms, p99 GPU 10.15 ms.

## Arrow controls, crashes and scenery on High

The title now advertises arrow keys alongside WASD. The previous center-point check missed wheel and rider impacts, then stopped testing obstacles on the crash path. The new model checks the bike and rider throughout a wipeout. See ARCHITECTURE.md for contact approximations. Crashes now feature separate airborne motion, tumbling, ground impacts, dust, slow-motion replay and a camera that fits the two bodies. Use R for immediate recovery.

Granite has rounded, eroded forms, rock strata and moss. The forest has finer branch silhouettes, bark and fewer buried trunks. Rider and wheel curves have more segments and reflective highlights. Metal uses four samples on the M1 Max. All additions are generated locally.

- Passed the CPU suite with 5,732 colliders, both weather modes, all eight standard digital cadences per mode, all four successful tricks, 400 seeded stress trials and arrow key state checks. All eight scripted boulder impacts passed, including a separate AddressSanitizer and UndefinedBehaviorSanitizer run. Reviewed both proof sets, including the crash and granite captures.
- M1 Max 1080p rain benchmark, 750 offscreen samples. GPU mean 7.04 ms, p95 10.82 ms, p99 14.11 ms. CPU mean 1.36 ms. Resident memory 709 MiB. Both short display tests submitted 360 frames at 51.24 fps. On the second, 156 frames were occluded, 200 had timestamps, 59.35 fps over the reported timestamps and two gaps above 25 ms. GPU p95 was 12.99 ms. Check pacing again with a fully visible window. Try G at pause for 900p if needed.
- Focus further testing on glancing impacts between several rocks, rider limbs near the bike, slide behavior, camera clearance and direct input. The terrain and distant trees still show some angular shapes. Consider Extra High if moving to a fully jointed ragdoll.

## Rider motion, roost and lighting on High

- The rider has 39,596 generated vertices and 62,336 triangles, up from 11,344 vertices and 16,080 triangles. The mesh now includes gathered jersey and sleeve panels, shoulder guards, articulated leg armor, a neck roll and finer helmet and goggle surfaces. A dedicated 1024² shadow map and analytic ambient occlusion give the rider and bike finer self-shadowing. No ray tracing or external assets are used.
- Hands and boots follow their own damped motion and respond to rider spin, impact, drag and gravity. The two-bone solver preserves limb lengths. Slides have a lower launch and leave a dust trail. The simplified limb motion still allows some bike overlap.
- Filtered lateral force directs chips, water, mud and dust toward the outside of each turn. Rear wheelspin under power increases spray. Check the new 12, 760 and 788 captures. The landscape gained undergrowth, contact shading, more relief in the foothills, cooler shadows and atmospheric depth. The renderer skips mountain sectors outside the horizontal view and draws the sky after opaque objects.
- Verified a 605-frame, 20.17-second silent 1080p MP4 generated with `--preview` by decoding and inspecting frames from all five sequences. It is an automated showcase. Exporting a player-selected replay remains future work.
- CPU tests passed for all eight digital cadences in both conditions, full analog runs (122.68 s clear, 133.27 s rain), 400 seeded stability trials, rock impacts, asymmetric limb motion and lengths, directional spray and mountain sector coverage. The crash test also passed under AddressSanitizer and UndefinedBehaviorSanitizer.
- M1 Max 1080p rain benchmark with 840 warmed offscreen samples. GPU mean 10.47 ms, p95 14.54 ms, p99 15.83 ms. CPU mean 3.36 ms, p95 4.42 ms. Resident memory 825.6 MiB. Some single-frame captures at startup exceeded 16.7 ms. The six-second clear display test presented 360/360 frames with timestamps at 59.78 fps, one interval over 25 ms and GPU p95 13.82 ms.
- Full rainy 1920×1080 tour finished at z=2300.12. Submitted 7,950 frames over 133.01 s at 59.76 fps. The window was occluded for 430 frames. 7,515 frames had presentation timestamps (94.53% coverage), giving 56.49 measured presentations per second across the interval with 11 gaps above 25 ms. GPU mean 10.30 ms, p95 14.58 ms, p99 15.57 ms. CPU mean 3.40 ms, p95 4.95 ms. Resident memory 869.8 MiB. This does not establish uninterrupted 60 fps.

## Playtest priorities after the first scenery pass

The bike is playable but still needs human handling feedback. Focus on keys, controller hardware, camera movement and audio first. Watch for oscillation, poor corner readability, overly abrupt crash poses and replay cuts. The pilot knows the centreline. Manual tests will reveal where the bike needs better feedback. Next improve the environment, including close vegetation, valley depth, terrain transitions and aliasing. Haptics, adaptive quality and player-selected replay export are outstanding. Revisit assisted trick mechanics or remaining coarse-input instability on Extra High only if the work warrants it.

### Gate launch

Added countdown revs and a damped launch with a three-quarter start camera. A full dry start lifted the front about 18 cm and restored both contacts by one second. A local sweep of 8,568 early control changes in both weather modes produced no crashes over the first 200 ticks. State tests check that the gate consumes no race time, the throttle responds, braking cancels the launch and both wheels settle. The CPU suite and 30 clear Metal captures passed. Moved the countdown above the helmet after reviewing the start.

### Granite and soil

Rebuilt the boulders from tilted fracture planes with independent mineral patterns, seams and lichen. Added gravel fields, irregular tread impressions, stones along the trail margins and contact shading at rest. The new test boulder exposed a skid plate corner and front tread clipping during two glancing impacts. Added corner probes and increased the wheel circumference sampling to 16. All eight impacts now pass the original 5 mm vertex clearance check. Both weather runs and state tests pass.

### Rider, drivetrain and sound preview

Replaced the flat number board on the jersey with a print that follows the torso. Shaped the peak and crown graphics, added glove and boot protection, and updated reflective materials. The bike has staggered tread blocks, rotating chain links, sprocket teeth, a reshaped side cover, a ribbed seat and exhaust trim. The base pose has 46,812 rider vertices and 30,120 motorcycle vertices. The trees and mountain assets are unchanged.

The signed app passed scripts/test.sh. The automated full-throttle gate starts finished in 122.54 seconds clear and 133.10 seconds in rain with zero crashes. Both weather modes also finished all eight digital control cadences. Reviewed the gate, front lift, drive side, rain, trail and rock collision captures from the 31-view proofs. The exported 706-frame movie has 23.533 seconds of H.264 and 23.533 seconds of stereo AAC. Checked decoded frames and listened to the opening revs and launch.

Apple M1 Max, 1920×1080, clear opening window test over six seconds measured 59.78 fps, 360 of 360 timestamps and one gap over 25 ms. Rainy offscreen benchmark across 930 samples measured GPU mean 10.63 ms, p95 15.27 ms and p99 16.86 ms. The slowest frames can exceed the 60 Hz budget. No full-length windowed timing run on this revision.

### Progressive turn-in and rider balance

Measured clear 20 m/s starts with 20% throttle and right steering. Peak bike roll on a 100 ms press changed from 15.3° to 7.3°. On a 250 ms press it changed from 32.0° to 19.3°. A held press can still reach about 30° on this approach. Roll now follows curvature and tire support. Pose and replay track the anticipation and counterbalance separately. Both digital sweeps passed, along with the new reversal, pose and peg checks. Inspected close rear views of right and left turns and adjusted chase framing to show the rider and bend.

### Forest lighting and gear in motion

Clear skies use a shadow-sampled light volume, with reduced haze over open ground. Branch tips move in the wind. Boots and pants gained heel plates and a wraparound belt. Tire and panel coordinates keep dirt aligned with moving parts. Mud deposits are lighter on the number panel to help it stay legible after the first wash.

The CPU suite passed including both full-course revved starts, 16 digital runs, steering checks and all eight granite impacts. Generated 34 Metal views per weather mode and checked representative close turns, the opening, ridge and mud. Inspected the 814-frame H.264 preview at multiple points through both bends. Audio and video both measured 27.133 seconds.

On the M1 Max, the six-second 1920×1080 windowed opening presented 59.95 fps with 360/360 timestamps and no gaps over 25 ms. GPU mean was 7.92 ms and p99 was 15.81 ms. The clear offscreen benchmark measured GPU mean 5.68 ms and p99 9.21 ms across 1,020 samples. The short windowed measurement does not establish sustained presentation through an entire run.

## Dynamic weather, riding lines and helmet view

The rider rises on rough ground, braces in a turn and moves the sprung centre of mass. Grip now changes under power and during the drying phase of a storm. In the straight roll-on fixture the front tire lifted 9.0 cm on dry soil and 3.3 cm in rain. In the cornering fixture peak rear lateral speed was 0.45 m/s dry and 1.56 m/s in rain. Both recovered after the throttle closed.

The fork at z=1213 now offers an orange high line with a separate jump and a teal low line. Both trigger split five. A recovery on the upper approach now stays on that route. Raised berms, timber, a landing table, cliff and rocky ford change the shared riding surface. An early timber profile disrupted a coarse keyboard run. Moving the highest section to the shoulder restored all 24 finishes across Clear, Rain and Dynamic. Continuous high-line rides including all nine splits took 125.04, 134.53 and 128.52 seconds respectively.

The C key now reaches the helmet view. Reviewed the sightline and kept upper arms out of the near camera. Added control cables, pad, levers, tread and engine detail, more arm shaping, weather-dependent materials, reflections from nearby trees, spectators, birds, a lower sun, exhaust and valley returns on the motor. Tire marks persist within the recording window. Wheel contacts can cut channels in both washes. Trees in puddles are simplified, dry tracks are visual and the high line shares the same clock and records as the low route.

The lens keeps a clear central oval and composites instruments last. In the dry air after the creek, water reached zero in 3.42 s and dirt in 14.22 s. In steady rain dirt cleared in 6.93 s while fresh droplets kept arriving. The test measures from the last contact above 1% saturation. The preview includes the runoff with spatter still on the bike. Verified equal 64.60 s audio and video durations and inspected frames decoded from the 1080p MP4.

This build passed the CPU suite, strict signature verification and all 51 proof views in each of three weather modes. The final 1920×1080 Dynamic benchmark on M1 Max retained 1,530 offscreen samples. GPU mean was 6.61 ms, p95 9.65 ms and p99 11.53 ms. CPU encoding mean was 2.68 ms, p95 3.62 ms. Resident memory was 896.5 MiB. Core Graphics reported the main display asleep and inactive during the windowed tour. Stopped the muted benchmark without a presentation result. Repeat `--tour --dynamic` with the window visible before claiming sustained 60 fps. Camera comfort and human control feel remain playtest questions.

## Gate camera, spectators and riding gear

Both chase cameras now rise from the side over the three-second gate countdown, settle behind the rider 80 ms before release and show a green GO! on launch. Helmet view stays mounted. Kept the existing bracing and throttle behaviour. Added the 11-second `--start` export with launch HUD, plus first-person and close rear inspection shots. Decoded the export and checked the last countdown frame and the first live frame. Both tracks were 11.00 seconds long.

Fans track the bike and shift weight while cheering, clapping or filming. Added cloth, leather grain, stitched panels, a flexible seat insert, articulated glove fingers and right-hand throttle and brake motion. After reviewing the helmet shot, curved the wrist tabs around the gloves and softened the sleeve pattern.

The CPU suite passed including 24 digital finishes, frame continuity at release, glove and spectator motion, replay and crash checks. All 55 images rendered in each weather mode. Strict bundle signature verification passed. The M1 Max Dynamic benchmark at 1080p retained 1,650 offscreen frames. CPU mean was 4.33 ms and GPU mean was 12.11 ms, p95 18.75 ms and p99 22.13 ms. Some scenes exceed the 16.67 ms budget. Live presentation was not measured for this revision.

## Helmet detail, rear braking and trick controls

Tab cycles chase, high trail and helmet. The elevated camera dips under the course banners. The first export revealed a gate crossing the view, so I checked the corrected launch frame by frame. Added a shaped front plate and fender, vented handguards, bar hardware, cables, switches, an animated lever and RPM lights. The 19.5-second `--controls` export shows launch, both chase angles, helmet, a rear skid and recovery, then a ravine whip.

Hard sustained braking can lock the rear wheel. At 18 m/s a 1.08 s stop input with right steering from 0.35 s reached 16.2° sideslip on dry ground and 15.7° in rain. Within 0.45 s of releasing both controls the bike was within one degree of the direction of travel. Front ABS and a deep skid limit remain active. Verify how controllable the slide feels on a keyboard and trigger during play.

Z/X/C/V trigger backflip, frontflip, whip and tabletop. P plays a replay. A fresh airborne left or right arrow press requests a whip or tabletop on a long enough jump. F while paused enables up/down flips, saved between launches. Default vertical controls keep pitch adjustment available.

The CPU suite passed including 24 digital finishes, both skid directions, all four scored arrow tricks and camera clearance. Strict bundle verification and all 180 proof renders passed. The 1080p Dynamic offscreen benchmark on M1 Max retained 1,800 frames. CPU encoding averaged 4.40 ms (p95 5.35 ms) and GPU time averaged 7.82 ms (p95 12.38 ms, p99 14.35 ms). Resident memory was 894.1 MiB. Live frame pacing remains unmeasured for this version.

## Camera motion on rough ground

All riding cameras now use cubic B-spline weights over the recent ride and the local trail profile. Removed the added vibration and smoothed the chase framing through touchdown. The helmet retains more movement, with a small vertical correction and faster fore/aft response that keeps the RPM strip in sight. The camera looks across the ravine to the far bank. No simulation or input changes.

Compared the same 60 Hz ride samples against the previous camera on the rollers from z=1050 to 1130. RMS vertical camera acceleration in m/s² fell from 112.25 to 7.41 in chase, 22.84 to 6.57 in high trail and 43.55 to 14.14 in helmet. RMS pitch rates in degrees per second fell from 5.36 to 0.33, 3.00 to 0.18 and 16.24 to 6.64 respectively. These figures describe the camera on that section only. Checked frames from the 22.08 s side-by-side 60 fps export including the ravine jump. The CPU suite passed, including 24 digital finishes, camera motion, helmet gauge visibility, replay seek consistency and recovery. Strict signature verification and all 180 proof renders passed.

The Dynamic 1080p offscreen benchmark on M1 Max retained 1,800 frames. Mean CPU encoding was 4.41 ms (p95 5.30 ms), mean GPU time 7.39 ms (p95 11.58 ms, p99 14.01 ms) and resident memory 895.4 MiB. Live presentation and subjective camera comfort still need playtesting.

## Air steering and Shift tricks

The arrow layout supersedes ZXCV, the F option and the keyboard weight modifier. In flight a fresh ↑ leans forward and lowers the nose, and ↓ shifts back and raises it. ← and → bank a tabletop to the requested side. Hold Shift before a new press to select frontflip, backflip or a left or right whip. The airborne functions ignore keys held over the lip. Driving inputs resume at touchdown. The flight-time estimate still rejects short hops. Left and right variants share the same trick category for scoring. Title, pause and in-flight labels reflect the new controls.

The state suite drove six combinations from the same ravine approach and scored all six with keyboard input after takeoff. It checked pitch and release, pose direction, short-hop rejection and carried keys. The CPU suite passed including 24 full digital rides and 400 stress scenarios. Checked title, pause and all eight moves in a separate 25.6 s, 60 fps demonstration using the keyboard handler. Both pitch shots use a side view. Physical keyboard timing still needs a playtest. Strict signature verification and all 180 proof renders passed.

The M1 Max Dynamic 1080p offscreen benchmark retained 1,800 frames. CPU encoding averaged 4.35 ms (p95 5.74 ms), GPU time averaged 7.60 ms (p95 12.09 ms, p99 16.62 ms), and resident memory was 895.4 MiB. This run did not measure windowed presentation.

## Pulling back, worn riding gear and trackside spectators

The first jump revealed the original 8° shift was too small to counter nose-down rotation. A fresh airborne ↓ press now lowers the hips, slides them about 20 cm back, opens the elbows and progressively lifts the front. It adds bounded pitch assistance around the system centroid and eases out on release. The repeatable first-jump trial at z=350 measured a 33.4° difference from the slope at touchdown while coasting and 4.3° with ↓ held. Both runs survived the rebound. The control can still overcorrect, especially on the long ravine descent. Timing remains a player choice.

Added garment folds, reinforced seams, scuffed number printing, dry grit, and less reflective textile and leather. Fabric uses a shared radius grid for the fold normals. Spectator.h replaces the simple round heads and cylindrical coats with profiled faces, jackets, insulated vests, hats, hands and accessories. Fine details are limited to 32 m, and Render.h reuses the people mesh storage. The faces are still stylized. No external assets or downloads were added.

Verified the signed build, all 24 digital finishes, 400 seeded stress cases, six scored keyboard tricks, both crowd detail levels and the landing comparison. Rendered all 180 proof views. Checked frames from a 17.13 s, 60 fps inspection clip with half-speed jump comparisons, gear, the trackside crowd and the normal chase angle.

Final 1080p Dynamic benchmark on M1 Max, 1,800 warmed offscreen samples. CPU encoding averaged 3.33 ms (p95 4.21 ms), GPU time averaged 6.47 ms (p95 9.21 ms, p99 14.94 ms), and resident memory was 894.6 MiB. Live frame pacing and keyboard feel were not measured.

## Blackwater Falls, rival racing and rider movement

Added a second 2.47 km course with a paired jump, raised shortcut, two moving waterfalls, stream crossings and its own weather selection. C switches course and N toggles five-bike racing or solo riding. Four computer-controlled bikes use the simulation, shared mud, obstacle collisions, individual steering and braking, and the recorded replay timeline. Track position, finish order and separate personal bests are visible in game. All additions are generated locally with the existing Apple SDK and original game code.

The rider now puts the inside boot out, anticipates bumps, loads the suspension and absorbs landings. E with throttle pulls a wheelie and Q scrubs a jump. Added slow motion, trick chains, landing grades and a short window to recover from a poor landing. Crash poses inherit the actual limb positions. The bike coasts and compresses each wheel separately. Accumulated scuffs and bent controls survive recovery. P reviews a crash from multiple angles and R shows the rider swinging back on at the recovery point.

Repeated test runs exposed four problems that changed the implementation. A continuous tire contact counted as multiple passes, the first waterfall approach threw a fast rider beyond the posts, releasing a wheelie could let the front rise again, and a branch hid the remount. Added pass stamps, aligned consecutive lips, damped pitch on release and moved the remount camera inside the shoulder. The final wheelie test peaked at 25.8 degrees and settled. Scrubbing reduced ravine airtime from 2.21 to 2.01 seconds. The recorded whip and tabletop earned 1,075 points on a clean landing.

The full CPU suite passed, including 48 digital course finishes, 400 seeded stress cases, all five riders finishing six races, obstacle clearance, opposing inputs, combo scoring, recovery, camera stability and replay alignment. Verified the ad hoc signature. Rendered 192 Timberline and 102 Blackwater proof frames and reviewed selected comparisons, including the repaired remount. Exported a 29.68 second silent 1080p60 comparison reel and checked decoded frames.

Final M1 Max field benchmarks used 816 warmed offscreen samples per weather mode at 1920×1080. Rain on Blackwater averaged 4.24 ms CPU encoding and 7.77 ms GPU (p95 14.41 ms, p99 19.45 ms). Dynamic averaged 3.86 ms CPU and 8.39 ms GPU (p95 17.65 ms, p99 23.26 ms). Resident memory was about 977 MiB or less. Some samples exceeded the 16.67 ms target. Window presentation and hands-on play were not measured. Race contact uses rounded proxies for mounted bikes. Damage is visual, and the rider remounts at a safe reset position. The crossings use animated shallow water over the terrain.

## Course previews, rider maps and wider shoulders

Both worlds now build in parallel at launch. Selecting a course swaps the scene, obstacle list and preview pose. The title has two labelled tabs, an animated view of the selected route and a full trail outline. The racing map follows the bike, shows nearby riders in their jersey colours and lists approximate gaps along the main trail. Escape shows the field on the full route. The overview stretches bends for readability. Starting order and gaps account for the angle of the gate.

Reshaped both Blackwater crossings and aligned the animated water with the cut through the banks. The 24 m centre paths descend by about 3.0 m and 2.6 m respectively. Broadened the grass around the marked dirt, moved trees and rocks, softened the berms and fitted wooden rails along exposed sections. The available width varies with the scenery. An early wide landing near z=1714 hit a boulder, so the ravine exit now has an extra clearing. Off-trail drag builds with speed and distance from the dirt. The old automatic fall is gone. A rider well beyond the shoulder gets three seconds to turn back before a safe return.

The complete CPU suite passed, including 48 keyboard finishes, six full five-bike races and 400 seeded stress cases. New checks cover both shoulders on both courses, grass resistance, rail contacts, the old lateral limit, automatic return, distance tables and 17 downhill profiles per crossing. Verified the app signature, rendered 108 field and 64 solo proof views, compared the old and new crossing and inspected decoded frames of a 22.9 s silent 1080p60 preview. The grass sequence slows from 55 to 33 km/h before rejoining.

On this M1 Max, renderer initialization took 2.63 s versus 2.54 s in the previous build. Course selection previously took 2.07–2.41 s and averaged 0.009 ms across eight switches per proof, excluding the draw. Both scenes stay resident. In a paired rainy Blackwater benchmark at 1080p, resident memory rose from 978 to 1,687 MiB. Across 816 warmed offscreen samples per build, mean CPU encoding went from 4.79 to 4.81 ms and mean GPU time from 13.11 to 13.60 ms. Current GPU p95 was 21.10 ms and p99 was 23.43 ms. Some frames exceed the 16.67 ms budget. These tests exclude window presentation and hands-on input latency.

## Glacier Pass, BC Cup and competitive racing

The third course descends 262 m along a 2.49 km main line. Glacier Pass has three high lines, three lakes, two stream crossings and timber bridges over two gorges. Snow affects traction and throws powder. Comparing the initial views led to a lower, more varied skyline, a new title location on snow at z=1496, shoreline fixes and better bridge approaches. The two Blackwater cascades now have drifting mist with depth along each view ray.

Four named rivals use different braking points, launch timing, overtaking decisions, defense, alternate routes and stunt choices. An early version repeatedly tried a whip on a short Glacier jump. Flight estimates and an attempt limit fixed that case. The chase view widens near other bikes. A rider following a powered rear wheel can catch its spray. The full field now presses a shared shallow layer across the trail. Water moves aside at contact, grass bends along the tire line, and gear and tires accumulate mud at different rates. Rebuilt the helmet, handguards, gear panels and boots, and cached rigid parts.

H opens the BC Cup. L cycles Rookie, Sport and Pro before round one. Completed rounds and kit rewards persist locally. K switches unlocked kits. P plays a selection of race highlights, including the finish. The podium uses the top three for that round or the final championship order. Framing was widened after the first render cut off the trophy and step. Fixed focus loss during countdown and replay and checked that starting directly on another course uses its own weather. All courses, kits and effects use original procedural content.

The 72 digital runs and 400 seeded stress cases passed. The expanded pilot sweep completed 810 finishes over 162 five-bike races with all three courses, skill levels, weather options and six different starts. The automated player averaged 1.00, 2.20 and 4.37 by level. All three alternate lines on Glacier passed together in each weather condition. State tests include replay completion, a full cup, a save and fresh preference read, point totals, kit rewards, invalid data, track compression and lens spray. Human difficulty and steering feel still need playtesting.

Three preloaded scenes use compact static vertices, smaller indices where available, and grouped camera and sun visibility checks. In development measurements the 1080p rainy field benchmark used 1,259 MiB with all three courses loaded. The previous two-course build used 1,687 MiB. At fixed 1080p, 816 warmed samples averaged 14.45 ms GPU with p95 21.68 ms. Auto reduced the mean to 11.82 ms and p95 to 18.74 ms by varying internal 3D resolution, reaching 720p for 437 samples. A separate cutout pipeline did not materially improve these numbers and was dropped.

The full muted, windowed five-bike Blackwater rain tour in Auto reached z=2300.14 on the M1 Max. The 1920×1080 output presented 8,819 of 8,819 timestamped frames in 147.29 s after warmup. Presentation averaged 59.87 fps, p95 and p99 were 16.68 ms and 12 gaps exceeded 25 ms. CPU averaged 5.76 ms and GPU averaged 11.83 ms. Resident memory at shutdown was 1,291 MiB. This measures one automated race with responsive resolution. Other hardware, fixed full resolution and different weather can miss the frame budget. Water and soil effects use local height changes and shading. Cup points use the field order when the player crosses the line.

Exported and checked a 30.82 s silent 1080p60 reel in build/BC-Cup-Preview.mp4. The movie and proof images stay outside Git.

Final signed build checks covered 114 course proof views, 64 solo views and 11 cup captures. The nine-switch timing remained 0.009 ms per selection before drawing. The reproducible `scripts/test.sh --field-sweep` run passed, with 1,127 order exchanges beyond the opening straight and ten recovered opponent falls in the extended races.

## Glacier bridge exits and difficulty controls

Reproduced both missing decks on the M1 Max. The frame at z=466.26 lost the timber bridge and the frame at z=1786.26 lost the suspension bridge. Each span belonged to the 40 m section holding its entrance. Testing that section’s centre against the rear visibility limit discarded the bridge 4 m and 8 m early. Both Metal passes now use the full extent of the grouped geometry. Collision, handling and course geometry are unchanged.

The course and BC Cup menus label Difficulty and show one, two or three bars. Pause and results identify the current race level. A saved cup shows the locked level after round one. Kept the Sport default and existing opponent tuning. The keyboard tests cover single-race selection, field initialization, best-time keys, pause and a separate saved cup level.

All 937 sampled frames across both bridge exits and three camera angles matched a reference with the rear visibility range extended to the full forward range. The original cutoff changed 318 of these frames. Reviewed the 9.97 s silent before-and-after video at build/Glacier-Bridges.mp4. The signed build passed 168 field captures, including both exits in clear weather and rain, and 13 cup and menu captures. The Glacier proof now checks the uploaded bridge bounds and saves each exit in all three riding views.

The CPU suite and extended field sweep passed. The automated rider averaged places 1.00 on Rookie, 2.20 on Sport and 4.37 on Pro over 54 races each. All 810 bikes finished. This comparison uses the pilot and does not measure a human player’s difficulty.

## Pitch control after tricks and a faster Pro field

The old handler read Shift only at arrow key-down, leaving a held direction unavailable after a flip request. The Mac view now sends modifier changes separately. Releasing Shift with a fresh airborne ↑ or ↓ still down restores pitch on the next simulation tick. This works during a whip and when a flip is declined on a short jump. The last pressed vertical arrow has priority. A carried accelerator stays neutral. The pause screen gives the release instructions, and the HUD shows NOSE UP or NOSE DOWN while correcting.

A full rearward pull from the first frame of a backflip originally over-rotated the test bike. The rider now has less leverage while tucked. Both flips scored cleanly or with a recoverable landing across early, middle and late Shift releases. On the short hop the same pull after a declined flip matched the ordinary Down input, reducing slope error from 33.3° to 4.3°. A local window test sent synthetic AppKit key and modifier events through the first responder using both Shift keys. Reviewed the short hop, both flips, a whip and a return to neutral. Moved the pitch cue into the trick panel after it obscured the helmet from the side. A silent 9.28 s slow-motion example with highlighted keys is in build/Shift-Landing.mp4. The side camera and key overlay are for the clip.

Pro riders now rev higher, react sooner and carry more speed between technical sections. A uniform speed increase caused overshoots and missed finish gates in testing. The revised pace targets preserve the difficult approaches and use the ordinary rider controls. In 54 paired races across all three courses, weather options and six starts, the fastest rival improved from 131.85 s to 128.06 s on average. Mean gains were 3.04 s on Timberline, 3.37 s on Blackwater and 4.96 s on Glacier. All 54 had a faster rival finish. Pro recoveries from falls dropped from five to three. Rookie and Sport pace settings are unchanged.

The full CPU suite including 72 digital finishes, 400 seeded stress cases and the 162-race sweep passed. All 810 riders finished. The sweep now reports the mean time of the fastest rival and checks that higher levels get faster on each course. Human input timing and difficulty remain playtest questions.

## 24 December 2026 · Takeoff timing and Cedar Inlet

Glacier Pass exposed a gap between airborne detection and trick eligibility. The pilot's first jump lasted 0.81 seconds, but the full tabletop could never start. The game now remembers a fresh lateral arrow press for 22 ticks including the initial wheel clearance check. Both tires must leave the track. A short whip or tabletop scales its angle, duration and points. The rider still needs enough air for a complete flip. A declined request briefly displays NEED MORE AIR. A held steering arrow from earlier in the approach stays neutral in flight.

The state suite checks six press times on each course, with early taps, Shift-whips, steering and late rejection. An exploratory run sampled right-arrow presses every 50 ms in flights across all four routes and three weather modes. Four attempts on the wet Glacier table failed with the original midpoint estimate. Projecting both tire positions and reserving 48 ms for landing left 1,090 accepted attempts with zero falls in the repeat run. The wet table is a regression fixture. These runs use scripted controls. Riders can still change pitch after the initial estimate.

Cedar Inlet is an original 2.49 km dusk descent of about 309 m with eight exposed root crossings, a forest jump near 698, two fords, a high trail, an inlet overlook, a shore fence and a lighthouse. The forest has heavier mist. Each visible bike carries its own beam. The sky and ocean reflect the low sun. The course is preloaded and works in race, solo and all weather modes. New BC Cups finish here. Three-stage saves keep their schedule through the last round and the next new series has four stages.

The regular and extended checks covered 96 digital finishes, 400 seeded stress runs, 216 races and 1,080 rider finishes. The fastest rival averaged 154.96 s in Rookie, 138.02 s in Sport and 129.75 s in Pro. Reviewed clear, rainy and changing Cedar captures, the Cup board and podium, and a silent 21.23 s gameplay clip at build/Cedar-Inlet.mp4. The first tabletop in the clip uses a right-arrow tap at 393.7 m before the rear wheel lifts. That section plays at half speed.

Reframed the selector to uncover the lighthouse and adjusted the water reflections. Course switches averaged 0.008 ms over twelve changes, excluding drawing. On the M1 Max, cheaper shading of distant foliage reduced the Auto benchmark mean GPU time from 12.14 to 10.51 ms across 816 warmed offscreen samples. CPU encoding averaged 3.71 ms. GPU p95 was 18.58 ms, with 402 samples at 720p and resident memory about 1.58 GiB. Recheck actual window presentation through the forest before assuming a sustained 60 fps.

## 24 December 2026 · Distant scenery and high-speed steering

The old distance transition lowered scenery by up to 165 m before culling, bringing trees and hills back up as the rider approached. The trail now fades at its original height over a separate mountain, sky and water pass. Reviewed the same stretches of Glacier Pass and Cedar Inlet in motion and checked rainy Blackwater Falls, the Timberline Ridge pause map and the BC Cup screens.

Difficulty now affects human steering alongside rival pace. In dry testing at 80 km/h, a half-second right press at full throttle changed travel direction by 14.2° on Rookie, 8.4° on Sport and 4.7° on Pro. Softening the first part of a Rookie press reduced the lateral travel from a 125 ms tap from 1.55 m to 1.14 m during the first second. Solo bests are separate per difficulty. Existing times stay under Sport.

The CPU suite passed, including 400 stress cases, steering checks in rain and clear weather, all four jump windows and the championship. On M1 Max the Cedar Inlet Auto benchmark averaged 9.64 ms GPU and 3.97 ms CPU encoding across 816 warmed offscreen samples. GPU p95 was 16.95 ms. Verify live frame pacing and controller feel in a human playtest. The local silent comparison is in build/Steering-and-Scenery.mp4.

## 24 December 2026 · Steering through bumps and jumps

Reproduced the lost right arrow on Rookie before editing the controls. At 310.09 m on Timberline Ridge, travelling at 74.6 km/h, the bike skipped about 10 cm clear of the ground. A 100 ms tap produced zero steering ticks and the exact same path as holding the accelerator alone. At 1053 m the rollers swallowed a 300 ms hold. The keyboard disabled steering on the first airborne tick and queued a tabletop, which the clearance check rejected.

Plain lateral arrows now steer continuously. Human riders can bank and make a small direction correction while airborne. The signed limit is about 5.2° on Rookie, 3.6° on Sport and 2.3° on Pro. Shift selects whips and flips. Control or Option selects tabletops, so the command remains available when macOS consumes Control + arrows. Releasing the modifier restores the held arrow. The menu, pause screen and guide show the new layout.

The original tap registered on all 12 ticks and changed peak lean by about 6° relative to the control. The 300 ms hold changed direction by 3.55° on the rollers. An exploratory sweep branched off 158 natural takeoffs across all courses and weather modes, testing both directions, three hold durations and three difficulties. All 2,844 branches passed with no unrequested tricks or falls through 0.2 s after contact. The regression tests cover both reproductions, direction changes, limits, landing resets, trick timing and combinations. Reviewed the updated Metal screens and a silent 11.8 s comparison at build/Steering-over-bumps.mp4. The clip shows matching 300 ms holds in both builds at one third speed.

## 24 December 2026 · Keyboard revs, icon and local signing

The countdown passed raw controller input to the gate. Before the fix, ↑ and W both left the engine at 1,650 RPM, the same as idle. Sharing the race input path brings each key to roughly 10,400 RPM in half a second with the bike stationary. The state tests exercise the existing stereo mix and press, release and hold through launch. Clear ↑ measured 0.028 RMS at idle and 0.149 under throttle. Rainy W measured 0.033 and 0.150. The full CPU suite and Metal proof passed.

The build packages the original helmet illustration in ten standard and Retina sizes. On this Mac, IconServices applied an extra frame to the first transparent version. The final opaque artwork fills the system mask. Verified the small icon representations and the result returned by NSWorkspace.

The build selects the available Apple Development certificate locally and verifies the app before replacing it. The bundle identifier stays stable. Three builds passed strict verification and had matching designated requirements, including after changing the icon. Keep Keychain access available for signing and verification. This is a local development build.

## 24 December 2026 · Missed steering during direction changes

The earlier airborne fix left two keyboard problems. Holding the other direction cancelled a fresh arrow press. A tap entirely between frames disappeared. The latest direction now takes priority, missed taps retain a short measured duration, and held arrows can recover via AppKit repeat or a focused GCKeyboard check. A small strip under the speedometer shows the direction the simulation receives. Rookie and Sport also change bank sooner and begin redirecting travel while the rider lifts the bike.

Sent synthetic key events through NSWindow to an offscreen RideView in wet Rookie conditions. At roughly 80 km/h with a 100 ms overlap the old build still leaned 10.1° left 200 ms after Right. The revised build leaned 13.6° right. A 65 ms tap that previously disappeared also produced a visible bank. An exploratory sweep on four courses in clear weather and rain included 248 full-throttle switches from an established left request to Right. At 200 ms, 55 were still leaning left before the change and zero afterward. This reproduces plausible input failures. The exact physical key sequence from the reported ride remains unknown.

The CPU suite, rainy Metal proof and signed build passed. Reviewed the HUD in the braking and descending shots and the 10.8 s silent comparison at build/Rookie-steering.mp4. The comparison uses matching keyboard sequences at quarter speed.

## 24 December 2026 · Visible steering at 87 km/h

Accelerated to 87 km/h on the wet opening straight of Timberline Ridge and held Right. On Rookie, 100 ms into the turn the old bars had rotated 1.5° and the shoulders tilted 4.6°. With the rider leading the bike, those angles are 7.6° and 13.8°. Effort eases back as the chassis banks and is rate limited when switching sides. The tires and difficulty assists keep their existing response. At half a second, the direction of travel had changed by 12.5° on Rookie, 6.4° on Sport and 3.0° on Pro. This reproduces weak feedback at the reported speed. The exact location and input sequence from the ride are unknown.

Compared 3,894 simulated turns with reversals and releases at entry speeds of 80–94 km/h on all four courses, dry and wet, at all three levels. The motion traces matched the previous build byte for byte in these runs without obstacles. Collision probes follow the animated rider and front end. The full CPU suite, rainy Metal proof and signed build passed. Reviewed the chase, helmet and close rear views in build/Steering-at-87.mp4. The silent 10.8 s clip renders the same ride at quarter speed with and without the new gesture.

## 24 December 2026 · Power slides and Option tabletops

A sustained hard turn under throttle now lets the player slide the driven rear wheel and tighten the line. The rider countersteers as the rear moves outward. Spray, tracks, chase framing and the gold POWER SLIDE cue follow the slip. Short steering taps, partial inputs, throttle release, braking and recovery have dedicated checks. The rider backs off on grass and before a timber bridge. Takeoff damping catches an outward spin if the front lifts during a slide.

On wet Timberline at 87 km/h the first version let the rear out but reduced the actual change in direction. With the final tuning, half a second of full throttle and Right changed the direction of travel by 14.8° on Rookie, 7.3° on Sport and 3.2° on Pro, compared with 12.5°, 6.4° and 3.0° previously. An exploratory sweep used 11,316 branches from pilot approaches on all four tracks in dry conditions and rain. It held the turn for 600 ms then released both inputs. With terrain and no obstacle meshes there were 27 falls, all in cases that also fell in the previous build, which had 29. Added permanent tests for a wet crest after the ravine and the entry to the first Glacier bridge.

Option is the only keyboard tabletop modifier. Tested both arrows with synthetic AppKit events through an offscreen RideView. Option gave tabletops, Shift gave whips and releasing the modifier restored steering. Control and Command left the game keys alone. No system shortcuts were changed. The CPU suite, rainy Metal proof, Glacier field proof and signature verification passed. Reviewed both menus and the 12.4 s silent gameplay clip at build/Power-slides-and-tabletop.mp4, including wet and dry slides and a 438-point tabletop landing.

## 24 December 2026 · Brake slides

Hold ↓ and turn hard at speed to lock the rear sooner. The front keeps rolling and the rider countersteers as the rear steps out. A red BRAKE SLIDE cue follows the measured skid. Releasing ↓ restores grip even with a steering key held. Straight braking and short taps retain their normal pressure curve. The gold power slide remains available under throttle. The pause screen shows both inputs below the map.

At 87 km/h on the Timberline opening straight, the dry Rookie right turn previously had the rear wheel still turning at 37.6 rad/s after 750 ms. In the new ride it stopped by 500 ms on dry dirt and 400 ms in rain. After 750 ms the direction of travel had changed by 20.4° dry and 19.7° wet, up from 16.3° and 11.7°. Recordings were sampled every 50 ms. The first tuning lost steering authority after lock. Keeping some grip-dependent cornering help corrected that. The rider backs off the extra brake pressure near sharp crests and timber bridges.

Compared 10,638 simulated turns from pilot approaches across all four courses, all three difficulties and both clear weather and rain. Each held full brake and a direction for 750 ms, then released both for 650 ms. With terrain and no obstacle meshes there were 13 falls, all in cases that also fell in the previous build, which had 14. This comparison covers the immediate exit only. In a separate stress test holding a turn for 1.5 s from the opening straight produced 10 falls in 48 runs, up from eight. Three long right turns at 87–100 km/h added falls and one dry left turn at 100 km/h avoided a previous fall. With a direction reversal during a 1.25 s hold, falls rose from one to two in 48 runs. The player still needs to release and steer back onto the course.

The CPU suite, rainy Metal proof and signature verification passed. Added keyboard checks for release with continued steering, rear wheel speed on a Blackwater takeoff and recovery on the first Glacier Pass bridge. Reviewed the pause hints, the skid and the return to grip in build/Brake-slides.mp4, a silent 7.3 s half-speed clip of a wet right turn and a dry left turn.

## 24 December 2026 · Mac controls and the project record

The game already had ⌘Q. The playtest showed that players could miss it. Both title screens now display a clickable Quit button, and the app menus include About, Hide, Minimize, Zoom and Close. The first layout partly covered the rear wheel. Moving Quit to the upper right left the whole bike visible.

The CPU suite and strict signature verification passed. A separate AppKit process intercepted termination requests. It checked both title screens, button hits at four window sizes from 640 × 360 to 1920 × 1080, exclusion during the countdown, ⌘Q and unmodified Q. The Metal proofs covered solo Timberline, a full field, rainy Blackwater, Cedar Inlet and the BC Cup. The Timberline benchmark measured 1,920 warmed offscreen frames on M1 Max. Mean CPU encoding was 3.34 ms and mean GPU time was 14.11 ms. GPU p95 reached 21.15 ms. Some views exceed a 60 fps frame budget. Full-screen interaction and live presentation still need hands-on testing.

Rebuilt the first playable version separately to capture the [visual comparison](HISTORY.md). The [project brief](PROMPT.md) contains the original game requirements, edited for publication. The log preserves prior results and the history summarizes player feedback. The source ZIP uses an example bundle identifier and excludes Git metadata, build products and signing material.

## 24 December 2026 · Preparing the public release

The project starts with one Git commit under the REDLINE Project identity. The [illustrated history](HISTORY.md) and this log preserve the playtests and measurements. The source archive and app bundle include the [MIT License](LICENSE). The ignore list covers common Apple signing formats, credential files, user settings and build output.

The build optionally reads an ignored local bundle identifier so an existing installation can continue to find its saved settings, cup and best times. Fresh checkouts and source archives use the example identifier. See [source and privacy checks](TESTING.md#source-and-privacy-checks) for the release checks.
