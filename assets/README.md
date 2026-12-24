# REDLINE app icon

The built-in OpenAI image generation tool created [REDLINE.png](REDLINE.png) in two passes. The final 1254 × 1254 RGB PNG extends to the edges so macOS can apply its own rounded mask. The first version with transparent margins acquired a second silver frame in the Dock. The build script uses macOS tools to package the standard and Retina sizes in `build/REDLINE.app/Contents/Resources/REDLINE.icns`.

## Generation prompt

Create the finished macOS Dock app icon for REDLINE, an original British Columbia mountain motocross racing game. Square canvas, transparent outside one centered, front-facing rounded-square app tile, with an even transparent margin of about 9% on all four sides. The tile should be opaque rich midnight blue-black graphite with a subtle dimensional edge. A single iconic, very bold sculpted vermilion RED full-face off-road dirt-bike racing helmet in left-facing three-quarter profile fills the tile. Recognizable long peak, extended angular ventilated chin bar, black gasket, a single continuous luminous golden amber mirrored goggle lens with the tiny reflection of a snowy alpine ridgeline, a sweeping ivory white racing stripe, high-contrast red shell. Premium stylized 3D sports illustration. Strong visual silhouette, tangibly detailed at large scale, beautifully simple and crisp at tiny 32px size. Strong warm key and cool rim light. Keep the helmet entirely within the dark tile. No rider or body, no letters, no text, no numbers, no logos, no other objects, no scenery outside the goggles, no framing mockup, no drop shadow outside the tile.

## Final edit prompt

Use the attached illustration as the edit target. Preserve this exact beautifully sculpted red motocross helmet, ivory stripe, warm light and alpine reflection in the golden goggles. Change only the framing and background. Make the background a continuous dark midnight navy gradient all the way to the four edges and corners of the image. Remove the rounded square panel, beveled rim, shadows of the frame and transparent margin entirely. Opaque full-bleed square illustration, four solid dark navy corners and straight edges. Center the helmet with its left and right edges about 6% from the sides of the canvas, keeping the entire helmet visible. Very crisp detail. No text, no rounded corners, no border, no transparency, no background decoration.

## Gameplay captures

The gameplay images in [the project history](../HISTORY.md) and [README](../README.md) come from REDLINE’s Metal renderer. The early comparison images show the first playable build. The stills are resized JPEGs of game frames. No interface elements were added to the captures. The README header uses the 256 × 256 version of the app icon in `docs/helmet.png`.

The silent `cedar-jump.webp` loop shows a five-bike race on Cedar Inlet. The automated rider took the long jump after split six and triggered a backflip with Shift + ↓. The capture contains 108 frames at 800 × 450, including the 784-point landing. The README offers `cedar.jpg` for readers who prefer reduced motion.

| Files under `docs/` | Capture |
| --- | --- |
| `first-title.jpg`, `first-timberline.jpg` | First playable build, `--proof`, frames `-1` and `100` |
| `title.jpg` | Current `--field`, frame `ridge-title` |
| `timberline.jpg` | Current `--proof`, frame `100` |
| `blackwater.jpg` | `--field --falls --rain`, frame `falls-rain-531` |
| `glacier.jpg` | `--field --glacier`, frame `glacier-1748` |
| `cedar.jpg` | `--field --inlet`, frame `inlet-1647` |
| `lighthouse.jpg` | `--field --inlet`, frame `inlet-2020` |
| `replay.jpg` | `--proof`, frame `replay` |
| `brake-slide.jpg` | `--proof --rain`, frame `rain-lock` |

See [Validation](../TESTING.md) for commands. The screenshots are documentation only. The game uses the helmet PNG to build the Mac app icon.
