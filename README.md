<p align="center">
  <img src="docs/helmet.png" width="112" height="112" alt="">
</p>

<h1 align="center">REDLINE</h1>

<p align="center">
  <strong>Mountain motocross for Apple silicon Macs.</strong><br>
  Race four rivals through the mountains of British Columbia. Finish on the coast at sunset.
</p>

<p align="center">
  <a href="#build-and-ride">Play</a> ·
  <a href="#the-bc-cup">Courses</a> ·
  <a href="#controls">Controls</a> ·
  <a href="#replays">Replays</a> ·
  <a href="#why">Why</a> ·
  <a href="PROMPT.md">Project prompt</a> ·
  <a href="HISTORY.md">Project history</a>
</p>

<p align="center">
  <picture>
    <source media="(prefers-reduced-motion: reduce)" srcset="docs/cedar.jpg">
    <img src="docs/cedar-jump.webp" width="800" alt="Two riders launch side by side over Cedar Inlet at sunset. The rider in red lands a backflip.">
  </picture>
  <br>
  <sub>Cedar Inlet · Backflip · 2.11 seconds in the air · 784 points</sub>
</p>

## Why

REDLINE was inspired by [Downhill](https://github.com/ethanplusai/downhill), a snowboarding game for the Mac by [Ethan](https://github.com/ethanplusai). The project began as an experiment to see what current AI models could build.

REDLINE was built over two days with **Astra 6.3**, using a mix of **High** and **Extra High**.

The game uses **no third-party libraries or game engines**. The physics, renderer and race logic were written from scratch in C++ and Objective-C++, with Apple’s Metal API for graphics.

The [project prompt](PROMPT.md) and [illustrated project history](HISTORY.md) show how one solo trail grew into a four-course championship.

## Build and ride

You’ll need an **Apple silicon Mac with macOS 14 or later** and Xcode or the Command Line Tools. If needed, run `xcode-select --install`. Run these commands from the repository folder.

```sh
./scripts/build.sh
open build/REDLINE.app
```

Press **Return** to start. Hold **↑** through the countdown to rev against the gate and lift the front wheel at launch. Steer with **← →**, brake with **↓** and press **Tab** twice for the helmet camera.

<details>
<summary>Signing, graphics and local saves</summary>

REDLINE runs offline. The build packages the [helmet icon](assets/README.md) and Metal shader, signs the app and verifies it before replacing the previous build. You can move the finished app and launch it on its own.

The build uses an Apple Development identity from Keychain when available. For ad hoc signing, run `REDLINE_SIGN_IDENTITY=- ./scripts/build.sh`. With multiple identities, set `REDLINE_SIGN_IDENTITY` to the name or hash shown by `security find-identity -v -p codesigning`. A first build without a development identity uses ad hoc signing. If Keychain access is unavailable later, the script protects the existing developer-signed build.

A fresh build uses `com.example.redline`. To keep an earlier installation’s preferences, put its bundle identifier on one line in `.local/bundle-id` at the project root. Git ignores that file.

**G** at the title or pause screen cycles Auto, 900p and 1080p. Auto adjusts the 3D resolution between 720p and 1080p while keeping the HUD at full output resolution.

Personal bests are separate for each course, weather, race mode and difficulty. Completed cup rounds, gear, sound and graphics settings stay on your Mac. Quitting discards the current ride and replay.

</details>

## The BC Cup

Press **H** for the championship or use **← →** to pick a single course. **N** switches between racing and solo time trials. **T** changes the weather for a single ride. The four trails cover about **9.9 km**.

| 01 · Timberline Ridge | 02 · Blackwater Falls |
| --- | --- |
| ![The first forest bend on Timberline Ridge](docs/timberline.jpg) | ![Three bikes crossing the stream below Blackwater Falls](docs/blackwater.jpg) |
| **Clear.** After the rollers, follow the orange markers left for an extra jump or take the teal line below. Both routes count toward split five. | **Rain.** Brake before the second landing, turn right across the stream and straighten up on the slick exit. |
| **03 · Glacier Pass** | **04 · Cedar Inlet** |
| ![Snowy peaks above the suspension bridge on Glacier Pass](docs/glacier.jpg) | ![A headlight illuminates the coastal trail beside the lighthouse at Cedar Inlet](docs/lighthouse.jpg) |
| **Changing weather.** Choose between three high lines, cross two timber bridges and follow the last lake downhill to the finish. | **Dusk.** Watch for roots in the forest, clear the long jump above the inlet and look for the lighthouse before the final bend. |

Press **L** before the first round to choose **Rookie** for the most steering help, **Sport** for lighter assistance or **Pro** for the fastest rivals and the least help. Finish a round to save your progress. Press **Return** to see the standings and again to start the next race.

<details>
<summary>Cup scoring, unlocks and resuming a series</summary>

The five places earn **10, 7, 5, 3 and 1 points**. When you finish, riders ahead of you rank by finish time and riders behind you rank by distance. The latest round breaks a tie in the standings. Tricks earn a separate score.

Finishing round one locks the difficulty and unlocks the cyan **Polar** kit. Win the cup to earn **Crown** in black and gold. Press **K** on either menu to change kits.

Press **B** from pause or results to return to the course selector. **H** reopens a saved cup, even after quitting. Older three-round cups keep their original schedule. Press **Return** on the final standings to start a fresh series with your gear intact.

</details>

<details>
<summary>Reading the map, passing rivals and finding grip</summary>

The course preview runs from the start dot to the chequered flag. Red marks alternate trails and blue dots mark stream crossings. During a ride, the orange arrow shows your bike. The coloured dots match each rival’s jersey. A tick at the edge means the rider is beyond the map. Positive gaps in metres mean a rider is ahead. **Esc** shows everyone on the full route.

Chen (#14) brakes late, Duval (#63) guards the inside, Reyes (#82) looks for high lines and Kim (#35) goes for tricks. Riding close behind can throw dirt and water across the lens. The centre stays clear and the droplets drain away.

Grass slows the bike beyond the stakes. Watch for rocks, trees and rails. If you see **RETURN TO TRAIL**, steer back within three seconds. Otherwise the game resets you to the last safe approach. Missing the finish gate also triggers a reset.

On Timberline the right edge of the first mud patch and the left edge of the second are firmer. Enter deep mud straight and roll on the power as the tires reach firmer dirt. In Dynamic weather the track stays slick for a while after the rain stops.

</details>

## Controls

| On the bike | Keyboard | Xbox | PlayStation |
| --- | --- | --- | --- |
| Accelerate / brake | ↑ / ↓ or W / S | RT / LT | R2 / L2 |
| Steer on the ground or in the air | ← / → or A / D | Left stick | Left stick |
| Preload, then release at the lip | Space | RB | R1 |
| Wheelie | E + throttle | Pull right stick back + RT | Pull right stick back + R2 |
| Scrub height over a crest | Q | Right stick forward | Right stick forward |
| Lower / raise the nose in flight | ↑ / ↓ after takeoff | LB shifts forward | L1 shifts forward |
| Frontflip / backflip | Shift + ↑ / ↓ | Y / A | Triangle / Cross |
| Whip | Shift + ← / → | X | Square |
| Tabletop | Option + ← / → | B | Circle |
| Cycle chase, high trail and helmet views | Tab | D-pad up | D-pad up |
| Recover | R | D-pad down | D-pad down |
| Replay | P | D-pad left | D-pad left |
| Pause / resume | Esc | Menu | Options |

**Try a brake slide.** At speed, hold **↓ + →** for about half a second. The rear swings left. Release **↓** and keep steering through the exit. For a power slide, hold **↑** instead and turn hard. Watch for a red brake slide cue or a gold power slide cue.

**Try the backflip above.** Approach the long jump past split six at about 85 km/h. Release the throttle as you leave the ground, hold **Shift** and tap **↓**. To lift the nose for landing, release Shift while keeping ↓ held. Let go of ↓ before touchdown or you’ll brake.

<details>
<summary>Menus, sound and Mac shortcuts</summary>

| Action | Keyboard | Xbox | PlayStation |
| --- | --- | --- | --- |
| Start from title or advance from results | Return | Menu | Options |
| Choose course | ← / → or C | X | Square |
| Enter or leave BC Cup | H | D-pad down | D-pad down |
| Difficulty | L | D-pad up | D-pad up |
| Change gear colours | K | D-pad left | D-pad left |
| Race / solo | N | A | Cross |
| Clear / Rain / Dynamic | T | Y | Triangle |
| Back to courses from pause or results | B | B | Circle |
| Toggle sound | M | D-pad right | D-pad right |

Press **Return** during a ride to restart. Click **Quit** on either title screen or press **⌘Q** anywhere. Closing the game window with **⌘W** also quits. Use **⌘H** to hide, **⌘M** to minimize and the green window button for full screen. Losing focus pauses an active race.

</details>

<details>
<summary>Steering, slides and wheelies</summary>

Tap to adjust your line or hold to tighten a turn. When two directions overlap, the newest press wins. Watch the strip under the speedometer to see the input the game received. Rookie and Sport add steering help at speed, including on short hops.

Tap ↓ to slow down. A long straight stop can lock the rear tire. In a turn the rear breaks loose sooner on wet ground. The rider eases off the extra brake pressure near sharp jump lips and timber bridges. For a power slide, ease off the throttle to regain grip.

To lift the front on a straight, coast briefly in first gear below 40 km/h and open the throttle fully. Hold E with the throttle for a longer wheelie at low to medium speed. Release E to bring the front down.

</details>

<details>
<summary>Tricks, landings and crashes</summary>

Press ↑ or ↓ **after takeoff** to adjust pitch. If you carried the throttle into the jump, release ↑ and press it again to lower the nose. A fresh ↓ press slides the rider back on the seat and lifts the front.

For a whip or tabletop, hold the modifier before tapping a direction. If you’re already steering, lift the arrow and tap it again. You can start just before the lip. Release the modifier to steer with the same arrow. Control and Command stay available to macOS.

Shorter jumps allow smaller tricks. **NEED MORE AIR** means there’s too little flight time left. On a long jump, try a whip followed by a tabletop. Wait for the bike to straighten between tricks. Both wheels must settle to bank the combo. Ease off the gas and straighten the bars to save a sketchy landing.

After a crash, press **P** to watch the tumble or **R** to recover. The other bikes keep moving during the three-second penalty. Scratches and bent controls are cosmetic.

</details>

## Replays

![Side view of a backflip above the ravine on Timberline Ridge](docs/replay.jpg)

Press **P** during a ride to watch the last few seconds. After a race, press **P** on the results screen for highlights from the run and the finish. The camera moves alongside the bike for big jumps and crashes. Press **P** or **Esc** to return.

<details>
<summary>Render a sample ride as a video</summary>

After building the game, run this from the repository folder.

```sh
build/REDLINE.app/Contents/MacOS/REDLINE --preview
```

The automated rider demos a revved launch, a rainy helmet view, the upper trail, a flip and a slow-motion crash. The game writes a 1080p MP4 with stereo sound to `build/`. Use `--start` for the countdown and launch or `--controls` for the cameras, rear slide and whip. These commands use scripted rides. Your own replay stays in memory.

</details>

## Under the hood

REDLINE runs natively in Objective-C++ and Metal. The [bike simulation](src/Sim.h) reads controls 120 times per second. The [suspension and tire model](src/Dynamics.h) takes four smaller steps each time. All five bikes leave [ruts](src/Ruts.h) that can change the grip under the next rider.

The [renderer](src/Render.h) and the tires use the same [course geometry](src/Course.h). The [camera](src/Camera.h) follows a smoothed path through recent bike positions, and the [engine sound](src/Audio.h) responds to the ride. REDLINE uses original game code and procedural scenery. No Downhill code or assets are bundled.

[Architecture](ARCHITECTURE.md) · [Run the tests](TESTING.md) · [Development log](PROGRESS.md) · [Next playtests](PLAN.md) · [Artwork and captures](assets/README.md)

<details>
<summary>Sharing a build or the source</summary>

The [playtest history](HISTORY.md) documents the development milestones. The first commit uses a project identity. Check the author details of any new commits before publishing. Keep signing keys in Keychain. A signed app can identify its signer.

To package the latest commit without Git metadata, local preferences or build products, run `python3 scripts/share.py` in a Git checkout. Review `build/REDLINE-source.zip` before sharing. See the [source and privacy checks](TESTING.md#source-and-privacy-checks) for verification steps.

</details>

## License

REDLINE is released under the [MIT License](LICENSE). The license is included in the source archive and in `REDLINE.app/Contents/Resources/LICENSE`.
