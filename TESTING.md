# Validation

Run commands from the repository root. The CPU tests need the Apple SDK and compiler. Graphical runs need an active Metal device and a logged-in graphical session.

```sh
scripts/test.sh
scripts/test.sh --trace
scripts/test.sh --sweep
scripts/test.sh --field-sweep
scripts/test.sh --graphics
build/REDLINE.app/Contents/MacOS/REDLINE --proof --rain
build/REDLINE.app/Contents/MacOS/REDLINE --proof --dynamic
build/REDLINE.app/Contents/MacOS/REDLINE --preview
build/REDLINE.app/Contents/MacOS/REDLINE --bench
build/REDLINE.app/Contents/MacOS/REDLINE --display
build/REDLINE.app/Contents/MacOS/REDLINE --tour
```

## Mac controls

Check the Quit button in the upper right of both the course selector and the BC Cup. Use the smallest 640 × 360 window, a larger window and full screen. The pointing hand should follow the button. Press inside and release outside to cancel, then click normally to quit. Relaunch and confirm the last completed cup round still appears. The button should be absent from countdown, ride, replay, pause and results.

Check ⌘Q from the game and the REDLINE menu. Check ⌘W in the game window and closing with the red window button. Test ⌘H and ⌘M while riding and resume with Esc. Plain Q should still scrub over a jump and M should still toggle sound.

## Gameplay and captures

The CPU suite checks all scenery indices and finite normals, full-route progress, an exact same-build replay of recorded controls, articulated meshes, all four tricks, short-jump failure, respawn, acceleration, braking, flight, obstacle impact, surface properties and 400 seeded four-second stress scenarios. Stress inputs deliberately include high speeds and abrupt controls. A crash is an allowed outcome. A nonfinite state or out-of-range suspension travel fails the run. The tests use assertions, so keep them enabled.

Clear and Rain must finish from idle and fully revved starts, lose speed in each wash, accelerate on exit and pull away from rest in deep mud. Additional checks cover tire grip at a fixed slip, replayable wheel spray, loss of contact, weather persistence through recovery and replay, separate best-time keys and offline audio output with rain, mud and mute.

The graphics option builds the signed bundle, runs the Timberline proof, captures a rainy Blackwater race, checks Glacier Pass and Cedar Inlet and plays the BC Cup. Inspect the PNGs under build after changes. Numbered frames use longitudinal coordinates. -1 is the title, 0 the gate, 12 launch, 100, 210 and 300 the forest, 540 and 550 mud, 760 and 788 gravel corner and exit, 800 granite, 1100 whoops, 1450 the ridge, 1630 the lip, 1641 and 1648 a backflip, 1678 the exit, 1862 the second wash, 2290 the finish approach and 2300 results. Compare `right` at 210 m and `left` at 760 m with the corresponding normal chase views. Check the outer elbow, helmet tilt, knee bend, and peg contact. Inspect `count-3`, `count-2`, `rev`, `go`, `grip`, `drive` and `wheelie` for gate clearance, the RPM display and front tire lift. Other named captures show compression, landing, crash, side-on spray and replay framing. The latter uses a recorded ride pose and replay overlay. Inspect `eject`, `crash`, `roll` and `rest` for the failed flip and `granite` for a driven collision near z=781. Check the moving replay separately. Append `--rain` or `--dynamic` to `--proof`, `--bench`, `--display` or `--tour`. Captures get the corresponding prefix.

Check 262 and 300 for the root and timber, 583 and 650 for runoff, 980 and 1014 for the new table, 1201 and 1246 for the fork. The `shelf-*` captures follow the left route from entry to rejoin. Compare `helmet`, `timber`, `spray`, `clearance` and `ford`. Look for bar and glove contact, a clear centre and readable instruments. The clear-weather lens should lose the large water beads between spray and clearance. In the storm, beads keep arriving. In Dynamic, check changing cloud, drying soil and warmer ridge light.

The shelf test crosses split five, checks the lateral error and airtime, then repeats the approach from a recovery in each weather mode. The first-wash test compares replayed and simulated soil beds, checks for splatter at the crossing and confirms automatic lens clearing. Dynamics checks a minute of sustained rain, runoff after heavy exposure, underlying wetness after the storm, compacted tire support, lift, power slides and recovery. State tests check the three cameras, weather keys, countdown exhaust history and the delays on the engine signal.

Compare `trail`, `100` and `helmet` at the same position. Compare `grip` with `lever` to check the right glove and changing RPM lights. Check `lock`, `release` and `paused` for the HUD and the skid. Watch `--controls` through the start gantry. The high camera should pass below the crossbar. The brake test covers straight and mirrored skids, moderate pressure, both wheel speeds and recovery. State tests cover Tab, P, Space, signed pitch, Shift combinations, ignored legacy shortcuts, carried keys, short-hop rejection and six scored landings. They check both the bank of each tabletop and the tail direction of each whip. To check keyboard timing manually, hold ↑ through takeoff, release it, hold Shift and tap ↑ on the ravine jump. The frontflip should start on the fresh arrow press. Try a backflip with Shift + ↓ and release only Shift as the wheels come around. Check for NOSE UP and a rearward shift without another trick. Let go of ↓ before touchdown. On a smaller jump, try the same release after the flip is rejected. The state suite checks both flips at three release times, overlapping arrows, a whip followed by pitch correction and a rejected flip against an ordinary rearward pull. Check the pause screen for the complete airborne layout.

The camera test samples all three riding views at 60 Hz on the same 120 Hz pilot recording. On the rollers from z=1050 to 1130 it checks RMS vertical camera acceleration, RMS pitch rate and the position of the helmet RPM strip. It checks terrain clearance, ravine framing and pitch continuity, replay seeks and recovery. For a visual check, watch the skyline over the rollers and the landing bank after split six. The bike should be free to move beneath the camera.

The start tests send keyboard events with no controller input. They compare the stereo RMS of idle with ↑ in clear weather and W in rain, then check the return to idle, stationary wheels, the held launch and brake cancellation. In the app, press ↑ during the first count, release it during the second and hold it through GO! Verify that engine pitch and the RPM bar follow each press before the bike moves.

For a local signed build, use `codesign --verify --deep --strict --verbose=2 build/REDLINE.app` from a shell with Keychain access. Compare `codesign -dr - build/REDLINE.app` before and after a rebuild. Check the app icon in Finder and extract the packaged sizes with `iconutil -c iconset build/REDLINE.app/Contents/Resources/REDLINE.icns -o build/check.iconset`. Expect five standard and five Retina images.

Use `--start` to check the pan at normal speed. Verify that the rider stays in frame, the camera is behind the rider before GO! and the green cue disappears as the bike accelerates. Compare the clapping, waving and filming spectators as the bike passes. The state test samples every countdown tick in the three camera modes and checks continuity across release. The ride suite checks both spectator detail levels, grounded motion, replay repeatability and right-hand response to throttle and brake.

The state test repeats the first lip from z=350, coasting on one pass and pressing ↓ in flight on the other. It measures hip displacement, pitch, system centroid and first-contact angle relative to the ground. Both runs must survive the rebound. For manual review, hold ↓ when the nose drops on the first jump and release as the bike lines up with the trail. Check the sleeves in helmet view, the back panel during the countdown and spectator gestures along the fence.

The `--preview` command produces `build/Timberline-<timestamp>.mp4` with AVFoundation. It renders launch, Dynamic, upper route, rain and crash sequences at 1920×1080, 30 fps. The opening shows a throttle blip and a held launch. The launch and crash slow down to show the motion. Follow the continuous helmet shot after the ford until the dirt fades, with mud still visible on the hand guards. Review the direction of the roost, rider contact shadows, side view in rain, and left/right arm and leg movement after separation. The clip omits the HUD. Check that the stereo audio rises in pitch before the start and drops as the clutch engages.

The Timberline offscreen benchmark renders 32 frames at each of 64 fixed views. It drops two warmup frames per view. CPU timing covers render preparation and command encoding, excluding HUD generation, waiting and screenshot writes. GPU timing uses Metal command buffer timestamps. The per-scene printout is the last frame, while percentiles use all 1,920 retained samples.

The muted windowed benchmarks use normal pilot controls. Display mode samples the opening 390 frames. Tour mode runs to completion or a crash. Both exclude 30 startup frames. CPU timing starts after drawable acquisition and includes simulation and HUD updates. Display timing uses positive CAMetalDrawable presentation timestamps. The benchmark also records submission rate, window occlusion, coverage, zero timestamps and presentation gaps above 25 ms. It drains pending callbacks for 200 ms after the last submission. A timestamp rate with poor coverage cannot establish sustained presentation. Check the final z value to confirm a full run. Resident memory is a single process sample at shutdown.

Manual checks still needed include steering feel with keys, actual controller hardware, engine and impact sound through speakers, camera comfort, repeated crash recovery and fullscreen transitions.

The digital input sweep holds on/off commands for 2, 4, 6, 8, 10, 12, 14 or 16 ticks using pulse density modulation. All eight cadences must complete in each weather mode. The optional `--sweep` adds an exploratory report for every interval from 1 to 24 ticks (8.33 to 200 ms), both analog and digital. Only the standard eight are required to finish. These are idealized controls with no human perception delay. tests/state.mm exercises a three-second stationary countdown, throttle blips, launch clearance and settling in clear and rainy conditions, gate timing across a partial frame, riding, pause, replay, recovery, restart, results and highlight completion without opening a window or saving a personal best.

## Suspension and landing diagnostics

`scripts/test.sh --trace` writes build/contacts.csv with one row per 120 Hz control tick on the clear route and its eight digital runs. Period 0 is the analog pilot. Filter by period before plotting. Z is longitudinal position in metres. Contact bits 1 and 2 identify front and rear. Fall numbers follow the enum in Sim.h. Each wheel reports end-of-tick contact load, travel, chassis closing speed, pneumatic deformation, longitudinal slip, angular velocity, longitudinal and lateral tire force, and bottoming. Peak normal load and travel include all four substeps. The generated trace is excluded from Git.

`tests/dynamics.cpp` covers suspension equilibrium, progressive drop heights, full compression and severe impact, preload and release, rider weight, braking and acceleration load transfer, airborne pitch response, centroid motion, wheel and chassis angular momentum exchange, inverted rider contact, tire friction limits, gear torque, speed-sensitive steering and recovery before every jump. It also checks provisional trick scoring and sweeps the ravine from a controlled initial state 50 m before takeoff. The speeds are approach targets, not measured velocities at the lip. A short approach and a fast approach under sustained power are expected to crash.


## Crashes and controls

`tests/crash.cpp` drives a bike into a generated boulder at 15 and 26 m/s from four offsets. It checks coverage of the rock vertices, tests both bodies against the rock on each crash tick, and samples the rendered meshes with 5 mm tolerance. It also checks that both bodies invert, separate, settle and recover. A low-side fixture checks sliding contact, asymmetric movement and all four limb lengths. The ride tests steer in both directions, check the direction of gravel and splash, compare coast, brake and throttle spray and require no gravel emissions in flight. `tests/state.mm` checks arrow keys, simultaneous steering and throttle, braking and opposite keys. For manual review, drive into the granite section, wait for a tumble, use P to review the motion, then R to recover.

The dynamics tests exercise short taps, a held turn at 20 m/s, reversal and recovery to both sides in clear and rainy weather. They check that torso roll is less than bike roll, the rider faces the turn, and the arms and legs maintain their reach.

Compare the canopy and ridge in `100`, `210` and `1450`. Warm haze should be visible between sunlit trees without obscuring the trail. Rain should remain overcast. Check the number and tread in `right` before the wash and `left` after it. In the MP4 check that the rider's elbows and head move smoothly into and out of both close turns.

## Five-bike races, course proofs and the BC Cup

Run these from the project root after building.

```sh
build/REDLINE.app/Contents/MacOS/REDLINE --field
build/REDLINE.app/Contents/MacOS/REDLINE --field --falls --rain
build/REDLINE.app/Contents/MacOS/REDLINE --field --falls --dynamic
build/REDLINE.app/Contents/MacOS/REDLINE --field --glacier
build/REDLINE.app/Contents/MacOS/REDLINE --field --inlet
build/REDLINE.app/Contents/MacOS/REDLINE --field --inlet --rain
build/REDLINE.app/Contents/MacOS/REDLINE --field --inlet --dynamic
build/REDLINE.app/Contents/MacOS/REDLINE --field-bench --inlet --auto
build/REDLINE.app/Contents/MacOS/REDLINE --cup
build/REDLINE.app/Contents/MacOS/REDLINE --field-bench --falls --rain
build/REDLINE.app/Contents/MacOS/REDLINE --field-bench --falls --rain --auto
build/REDLINE.app/Contents/MacOS/REDLINE --tour --pack --falls --rain --auto
```

Each field proof records 36 standard views with additional viewpoints on Glacier Pass and Cedar Inlet. It switches twelve times, draws the alternate course and checks that the original GPU buffer and collision storage return. Selection timing excludes drawing and window presentation. Compare alternate and title for both landscapes and outlines. Check pause-map at the fork against the live map at 1300. Check the pan, grid, first 22 metres, both approaches and the results board. Blackwater frames 518, 531, 541 and 548 cover the first crossing. Frames 1836, 1848, 1858 and 1865 cover the second. The race benchmark repeats the original 34 poses 26 times each and excludes the first two, leaving 816 samples. Like the existing benchmark, CPU encoding excludes simulation, HUD creation, image export and window presentation.

The regular CPU suite now repeats the eight digital cadences for three weather modes on all four courses. The trace CSV stays on Timberline. The racing test drives all five bikes to the finish, checks the upper branch and order, and compares scrubbed and ordinary airtime, wheelie release, save and fall outcomes, contact separation and repeated rut depth. The state tests exercise course and mode selection, separate best keys, countdown and replay alignment, the three-second recovery and a two-trick keyboard combo.

The racing test steers onto each shoulder and back on Timberline, Blackwater and Cedar, compares drag at 18 m/s, crosses the old 17 m boundary in an empty scene, checks automatic return and probes rail collisions. It samples 17 streamlines across each Blackwater and Cedar ford at quarter-metre intervals for a downhill bed. State tests also check that the selection arrows do not carry through to steering, the outlines differ and the distance tables increase along all four trails.

Try ← and → on the title screen and verify the selected tab, map, weather and landscape move together. In a race compare jersey colours and numbers to the live gaps. Pause to locate distant riders. On the bend before the first split, take the grass for a few seconds, avoid the obstacles and steer back in. Check that the speed recovers on the dirt and the crash count stays unchanged.

For a manual check, switch courses with C, toggle N, start with Return and watch the countdown pan. Try E with throttle, then release at speed. Check the inside boot in tight bends. Press P after a fall, then R to check the remount framing. Compare the four extra Timberline proof frames named mount, mount-boot, mount-chase and damaged. Check that restarting clears the damage.

The extended field sweep runs 216 races with four courses, three weather modes, three skill settings and six start variants. It checks for nine splits per rider, missed finishes, unplanned resets, player crashes, trick success and race order. The report includes the average time of the fastest rival. On each course the combined time for those rivals must decrease at each higher difficulty. Use `build/racing --field-sweep` after the CPU suite to rerun only the extended check. The four workers each own their course sampler and scenery. Avoid running performance comparisons while the sweep is active.

The state tests try modified → presses at six times around the first takeoff on each course. They check pose, direction and points for tabletops and whips. A plain turn held across the lip must stay a turn. A late tabletop on a short wet jump at z=1006 on Glacier Pass must show NEED MORE AIR and land without a fall. Use Option with either horizontal arrow in the app. Control and Command shortcuts should leave game input alone. Releasing the modifier should immediately restore steering to a held arrow.

`steerOverBumps` follows the pilot to three real takeoffs on Timberline Ridge, then switches to the Rookie keyboard controls. Compare left and right against coasting at 310 m (100 ms tap), 394 m and 1053 m (300 ms holds). Check for signed lean, lateral travel and change of direction without a queued trick or rejection message. The ravine test limits a sustained turn, countersteers for 60 simulation ticks and checks the reset at touchdown. In a manual run, check that the rider stays responsive over successive rollers, including when holding ↑ throughout.

The Cedar proof includes the selector, forest helmet view at 210, extra jump at 695 and 705, coast reveal at 1450, inlet jump at 1647, and lighthouse in all riding cameras at 2020. Compare these views in clear weather and rain. Check that each bike carries its own moving headlight, that the lighthouse stays clear of the title cards and that the sea meets the far shore.

The Glacier proof checks that the uploaded bounds of each bridge include the far end of its deck. Frames 415 and 433 show the first bridge, 702 the lakeside, 1724 and 1748 the suspension bridge and 2250 the downhill finish. Inspect 468 and 1790 and their `-high` and `-helmet` variants in clear weather and with `--rain`. The planks and rails must stay in view through the exit, even as the front tire reaches dirt. Inspect the snow tracks, tire spray, cliff faces and grip transitions. The CPU suite runs all three high lines and checks the two timber spans and water elevations.

The powerSlides test in tests/dynamics.cpp accelerates to 87 km/h on rainy Timberline. It checks both directions, rear wheel spin, outward slip, opposite bar angle, dirt direction and the change in travel direction. A tap, half throttle, braking and moderate stick input must leave the extra slide inactive. The slideTransitions test in tests/state.mm checks the approach to the first timber deck on Glacier Pass and a powered left turn into the wet crest beyond Timberline’s ravine. In chase view, look for the rear moving out and the gold POWER SLIDE indicator. Ease the throttle and watch it recover. Compare with the red BRAKE SLIDE cue under braking.

The brakeSlides test in tests/state.mm starts both turns at 87 km/h in clear weather and rain at each difficulty. It checks for a rolling front wheel, stopped rear wheel, outward skid and spray, countersteering, deceleration and a change in direction of travel. It checks release with and without continued steering. Straight braking, a short tap, light steering or a partial trigger should leave the early lock inactive. The brakeApproaches test checks the rear wheel at the Blackwater lip and first Glacier bridge, followed by a pitch or steering correction. In chase view, try a fast right turn with ↓ held. Look for the rear tire to kick left, a wider skid mark and the red cue. Release ↓ first, then straighten up. Compare with a sustained straight stop and its REAR LOCK cue. Check the control hints below the map on pause.

The keyboardSteering test accelerates to 80 km/h in the rain on Rookie. It presses the opposite arrow for 100 ms before releasing the previous direction and checks the steering indicator, lean and actual course change in both directions. It also compares a 65 ms key press delivered between frames with an eight-tick hold and verifies pause cancellation. On a physical keyboard try rolling from ← to → with ↑ held. The right end of the strip should light as soon as the right arrow is pressed. If a turn is missed, record whether the strip lit, which other keys were held and the nearest landmark.

The steeringEffort test accelerates to 87 km/h on the first Timberline straight. It checks the replay pose 100 ms into both turns, in dry conditions and rain, on each difficulty. The inside elbow drops, the outside grip moves forward and both arms stay in reach. The test also covers reversal, release, rear slide countersteer, half stick and recovery. In chase view watch the jersey tilt before the bike banks. In helmet view watch the near grip come back and the far grip push forward while the horizon stays steady.

The steeringDifficulty test in `tests/state.mm` compares changes in travel direction after half a second at full throttle at 60, 80 and 100 km/h. It checks both directions on dry and rainy ground, reversals, a 125 ms tap, low speeds, flight and the cup override. For a manual comparison, ride the same clear stretch at 80 km/h on each level. Hold a direction through a bend, then try brief corrections. Check the assist label on the menu and above the paused route map.

For the distance fade, watch the far tree crowns relative to the ridgeline around 725–820 m on Glacier Pass and 1585–1690 m on Cedar Inlet. Check clear and rainy rides. Look for a gradual change in visibility at a stable elevation, especially when cresting a hill.

The cup proof cycles L through Pro, Rookie and Sport before starting. Check the level name and red bars in `cup-pro`, `cup-rookie` and `cup-start`, then the locked setting in `cup-board1`. The state test uses the L key on the course menu and checks the actual starting field, personal best key and paused level for all three settings. It also changes single-race difficulty between rounds of a saved cup.

The cup proof drives all four rounds, exports podiums, menu standings, replays and kit samples, and leaves user progress unchanged. The Crown image previews the reward regardless of pilot rank. The state suite checks a clean sweep for the unlock, invalid save data, legacy three-stage schedules, award guards, a fresh preferences reader in a temporary suite, menu transitions, a complete highlight playback and resolution hysteresis. Manually check H, L, K and G, loss of window focus in the countdown and that leaving a round before finishing retains the last completed round.

## Source and privacy checks

Before a commit, inspect `git status --short`, `git diff --cached` and `git ls-files --cached --ignored --exclude-standard`. The last command should return no paths. Use `git check-ignore --no-index` with sample names such as `signing/test.p12`, `AuthKey_example.p8`, `.env.local` and `test.keychain-db`. Confirm that `scripts/Info.plist`, the prompt, sources and intended screenshots remain visible to Git.

From a Git checkout, run `python3 scripts/share.py` after committing. The exporter reads HEAD, rejects unexpected file types or paths, checks text for private key headers and absolute home paths, and writes `build/REDLINE-source.zip` with an example bundle identifier. It omits uncommitted edits. Review the source itself, including screenshots, before distributing it. These checks catch common accidents and cannot detect every possible secret.

```sh
unzip -t build/REDLINE-source.zip
unzip -l build/REDLINE-source.zip
demo=$(mktemp -d)
unzip -q build/REDLINE-source.zip -d "$demo"
(cd "$demo/REDLINE" && REDLINE_SIGN_IDENTITY=- scripts/build.sh)
codesign --verify --deep --strict "$demo/REDLINE/build/REDLINE.app"
cmp LICENSE "$demo/REDLINE/LICENSE"
cmp LICENSE "$demo/REDLINE/build/REDLINE.app/Contents/Resources/LICENSE"
```

Ignore rules do not remove existing Git objects or prevent forced adds. For a direct Git release, review all outgoing refs and the author and committer fields, including email addresses. Use a fresh clone of the branch to run `git fsck --full --strict`, inspect the edited project brief with `git show HEAD:PROMPT.md` and build with ad hoc signing. The first commit uses a project identity. Choose your own Git identity before making new commits in a separate clone.

Verify that `git check-ignore .local/bundle-id` reports the optional override. A fresh clone should build with `com.example.redline`. For an existing installation, compare `plutil -extract CFBundleIdentifier raw build/REDLINE.app/Contents/Info.plist` with its previous value, and check the signature after rebuilding. The app build may report certificate details to the terminal. Keep signing logs and the signed bundle separate from the source package.
