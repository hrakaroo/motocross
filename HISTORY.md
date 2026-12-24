# How REDLINE grew from one trail into a championship

On the first playable build, pressing Return started a solo ride down Timberline Ridge. In the current game, that same trail opens a four-round championship. The project owner played each build and described what felt wrong. Codex changed the game, ran repeatable rides and compared captures. The next playtest often changed the diagnosis.

This account paraphrases the project conversation and covers the playtests from 23–24 December 2026. The [project brief](PROMPT.md) is an edited version of the original prompt. The [development log](PROGRESS.md) has the measurements and the experiments that took more than one attempt.

| First playable build | Four courses and the BC Cup |
| --- | --- |
| ![Original title with one course and a side view of the rider](docs/first-title.jpg) | ![Current title with course outline, rider, difficulty and Quit](docs/title.jpg) |

## 23 December · Getting the bike to feel right

### Start with a complete ride

The brief asked how far an autonomous development effort could take a native Apple silicon game. The project owner chose the mountains of British Columbia, left the handling open to experimentation and wanted to avoid paid or uncertain assets. Development could continue across sessions, with more reasoning time reserved for difficult work like coupled suspension and pitch.

The first build brought together a Metal renderer, procedural terrain, a motorcycle, a rider, stereo sound, a race clock and replays. An automated rider used the same throttle, brake and steering inputs as a player. That made it possible to ride the same jumps repeatedly while changing the suspension, the landing slope and the rider's balance. The controls run at 120 Hz and the bike takes four smaller physics steps per tick.

| Timberline near 100 m · first build | Same stretch · current build |
| --- | --- |
| ![First rider and forest at the opening turn](docs/first-timberline.jpg) | ![Current chase view with tire marks, gravel, route map and a more detailed rider](docs/timberline.jpg) |

### Give the ground some consequences

**The request.** Mud should slow the bike, dry dirt should let it accelerate and rain should make the track slippery. A hard right turn should throw dirt to the left. A crash into a rock should leave the rider tumbling beside the bike.

Rain and mud changed traction and resistance. Tire loads and slip began directing the spray. The rider and bike acquired separate crash motion, with limbs that bend, slide and hit the ground. Tests drove into boulders at different speeds and offsets to check that neither body passed through. Later, dirt and water could reach the lens, but the middle stayed clear and droplets drained away.

### Make a key press look like a human decision

At first a small steering tap looked like a full lean. The rider needed to move independently of the motorcycle. On one repeatable 100 ms right turn, peak bank fell from 15.3° to 7.3°. A longer press still produced a deep turn. The shoulders and elbows would become important again a day later.

The feedback kept getting more specific. The cliffs felt flat, the jersey looked plastic, the spectators stood stiffly and the front of the bike looked especially blocky through the helmet camera. Successive passes added broken granite faces, light through branches, creased gear, moving spectators, jointed gloves, levers, cables and instruments.

### Show when the race starts and when the bike lands

The side view looked good at the gate, but the player could miss the start. The chase camera now moves behind the bike during the countdown. Holding the throttle can lift the front wheel at launch. Over the rollers, a smooth path through recent bike positions keeps the camera following the jump without copying every bump.

The first trick layouts used scattered keys, then a row of letters. After a controls walkthrough, the player proposed using the arrows in flight and holding Shift for flips and whips. Pulling back barely lifted the nose on the first jump. Moving the hips back about 20 cm and giving the rider more leverage reduced the measured landing angle error from about 33° to 4° on that jump.

## From a time trial to a race

![Three bikes throwing water across the first waterfall crossing at Blackwater Falls](docs/blackwater.jpg)

The first four opponents changed what the player needed to see. Choosing between two courses felt slow, the selected route was hard to recognize, and passing a rider raised a new question about the rest of the field. The game began loading the routes together, showing a full outline at the start and plotting riders on a moving map during the race. That made switching quick at the cost of keeping more scenery in memory.

At Blackwater Falls the water looked as though it climbed uphill across the road. The crossing needed a downhill outlet. Leaving the track felt like hitting an invisible wall, so the shoulders opened up. Grass now costs speed, and rocks, trees and rails give the rider something visible to avoid. Glacier Pass added timber bridges, snow, alternate trails and the BC Cup.

## 24 December · Testing what the player could see

**The disappearing bridge.** Near the far end of a deck, the bike kept riding on apparently empty space. The renderer was dropping the entire bridge when its entrance fell behind the camera. Checking the full span fixed both exits. A comparison across 937 frames and three views matched a reference with extended visibility. Later, distant trees that seemed to grow out of the ground began fading in at their full height.

**The competition.** The player could beat the field too easily, even on Pro. Difficulty became easier to find, and faster opponents got stronger starts and higher speeds on open sections. Cedar Inlet brought the fourth round to the coast at dusk, with headlights, exposed roots, fords and a lighthouse. Existing three-round cups kept their schedules.

**The quiet start.** The launch worked, yet pressing ↑ during the countdown sounded like idling. The keyboard never reached the engine through the controller-only countdown path. Sharing the race input path fixed the revs. A helmet icon and local code signing arrived in the same pass.

## Why did Right sometimes do nothing?

This issue took several playtests. Each observation pointed to a different failure.

1. **Is the bike skipping?** At 74.6 km/h on Timberline, a 10 cm hop swallowed a 100 ms tap. The game interpreted it as a tabletop, then rejected the trick for lack of airtime. Plain arrows now steer through takeoff. Tricks require a modifier.
2. **It still happens on Rookie.** A new direction could cancel against the previous one. A short press could also arrive and disappear between frames. The latest direction now wins, brief taps survive until a simulation tick, and a strip beneath the speedometer shows what the game received.
3. **At 87 km/h, show the rider trying.** Even when the tires could only change course slowly, the player expected to see effort. The rider now leads with the shoulders and hands before the bike banks. Rookie gives more turning help than Pro.
4. **Keep the Mac shortcuts free.** Control plus an arrow changed desktops. Option took over tabletops. Releasing a trick modifier also returns a held arrow to steering or pitch control.

## The slide that needed two names

![A right brake slide in rain with the rear wheel stepping left and a red cue above the speedometer](docs/brake-slide.jpg)

The initial request called it a power slide. Full throttle and a hard turn gave the rear tire enough slip to step out. The follow-up clarified the intended gesture. The player wanted to hold the **brake** and turn, locking the rear on the way into a bend.

Both moves stayed. A gold cue identifies a power slide and a red cue identifies a brake slide. At 87 km/h on the dry test approach, the rear wheel was still turning after three quarters of a second in the earlier build. In the revised build it stopped by half a second. Releasing the brake lets the tire grip while the player keeps steering. Holding too long can still take the bike off the trail.

## Putting the game on a Mac

The last playtest surfaced a small usability problem. The app already accepted ⌘Q, but there was no obvious way to leave from the main screen. Both title screens now show a clickable Quit button. The same request led to this history and a source archive.

To try the current controls, start with [Build and ride](README.md#build-and-ride). To reproduce the captures and tests, see [Validation](TESTING.md).
