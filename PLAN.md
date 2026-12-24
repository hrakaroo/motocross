# REDLINE development plan

The current Mac build has four courses, solo time trials, five-bike races, a four-round BC Cup, three riding cameras, replay highlights and a local video exporter. The [brief](PROMPT.md) records the original goals. The [playtest history](HISTORY.md) follows the changes in direction, and the [development log](PROGRESS.md) records the tests behind them.

## Completed milestones

| Milestone | What can be demonstrated |
| --- | --- |
| First playable ride | Start on Timberline, reach all nine splits, crash, recover and replay. |
| Bike and terrain | Compare braking, airborne pitch, suspension and grip on mud, roots, snow and timber. |
| Presentation | Rev during the moving countdown, ride in helmet view, then watch a landing or crash in slow motion. |
| Competition | Select any preloaded course, track four rivals, finish a cup round and resume the series after quitting. |
| Handling | Compare Rookie and Pro at speed, steer across short hops, try Option and Shift tricks, and exit a brake slide. |
| Mac app and project record | Build and verify the app, use Quit from either title screen and export a source ZIP for a demonstration. |

## Next playtests

1. **Handling.** Ride the first Timberline bends at 60–90 km/h on Rookie and Pro. Try quick reversals, then hold ↓ into a turn and release it while still steering. Compare with full throttle. Watch the input strip, shoulder movement, spray and time to regain grip. Repeat on a physical gamepad.
2. **Comfort and visibility.** Check the helmet view through the rollers, the two Glacier Pass bridge exits and Cedar Inlet at dusk. Watch for camera bounce, distant objects moving vertically and droplets obscuring the centre of the lens.
3. **Competition and performance.** Compare all three rival levels with human riders. Run a windowed tour and a full-screen race in Auto, watching frame pacing in a closely packed field. Keep timing results separate from offscreen measurements.
4. **Mac integration.** Try hiding, minimizing, changing displays and quitting in full screen. Verify that completed rounds survive relaunch and that Command shortcuts do not trigger riding controls. Check engine, impact and rain balance through speakers.

## Development practice

Keep playable milestones in Git with an updated log and [repeatable checks](TESTING.md). Use High for ordinary work and flag unusually difficult physics or stability work before switching to Extra High. Prefer original game assets and record the source and redistribution terms of any additions. Keep local signing material, builds, recordings and temporary test results outside Git.
