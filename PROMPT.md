# Project REDLINE — A Native Mountain Motocross Game

You are the lead game developer, graphics engineer, physics engineer,
technical artist, audio engineer and quality assurance engineer for
this project.

Your assignment is to design, implement, test and polish a genuinely
impressive, fully playable 3D off-road motorcycle racing game for
Apple silicon Macs.

I want to explore how far an autonomous AI development system can
push the quality of a native video game using modern hardware,
procedural content generation and custom game technology.

I am willing to give you substantial time to accomplish this.
Prioritize quality, realism, visual fidelity and gameplay over speed
of implementation.

Treat this as a serious game development project.

## 1. TARGET PLATFORM

Primary development and execution environment:

- Apple M1 Max
- macOS
- Native ARM64 application
- Metal graphics
- C++17 or newer
- Objective-C++ where appropriate
- Xcode command-line build tools

Build a custom native game engine.

Avoid Unity, Unreal, Godot, browser-based rendering and heavyweight
external dependencies.

Prefer procedural assets, procedural animation, procedural textures
and mathematically generated geometry.

Target:

- 60 frames per second at 1920x1080 on the M1 Max
- Adaptive graphics settings when necessary
- High-quality fullscreen rendering
- Responsive, low-latency controls
- Efficient CPU and GPU utilization
- Stable frame pacing

The game must run locally and offline.

Provide a simple build script that produces a standalone, locally
signed macOS application.

## 2. GAME CONCEPT

Working title: REDLINE

The game is a realistic third-person off-road motorcycle time trial
through a spectacular mountainous wilderness.

The player rides a powerful motocross dirt bike along a rugged,
winding dirt track through dense evergreen forests, rocky mountain
outcroppings, exposed ridgelines and dramatic scenic mountain vistas.

The experience should convey:

- Speed
- Weight
- Momentum
- Mechanical suspension movement
- Tire grip and loss of traction
- The texture and irregularity of dirt
- The danger of committing to a jump
- The satisfaction of a clean landing
- The exhilaration of riding through a beautiful environment

The game should have accessible controls while rewarding skill
and practice.

Focus initially on one exceptional motorcycle, one exceptional
rider and one exceptional course.

Do not expand into multiplayer, AI opponents, career modes,
multiple motorcycles, customization systems or additional tracks
until the core experience is excellent.

## 3. ART DIRECTION

Aim for grounded, naturalistic, visually rich outdoor realism.

The game should have a cohesive cinematic appearance inspired by
real-world motocross photography and mountain enduro racing.

Avoid:

- Cartoon graphics
- Generic low-poly geometry
- Flat-colored surfaces
- Obviously repeated trees
- Plastic-looking motorcycle components
- Artificially perfect terrain
- Excessively saturated colors
- Featureless distant scenery
- Distracting arcade effects
- Generic placeholder assets

Develop a distinctive visual identity.

The bike should have recognizable mechanical construction,
color accents, detailed body panels and a visually convincing rider
wearing professional motocross equipment.

The world should feel like a real location that has been ridden,
weathered and shaped over time.

## 4. THE FIRST COURSE — TIMBERLINE RIDGE

Create a memorable mountain dirt bike course approximately
2–3 kilometers long, targeting a skilled run of roughly
90–150 seconds.

Design the course intentionally.

Use procedural generation to create detail and natural variation,
but give the course a deliberate rhythm, progression and identity.

Include sections such as:

### Starting area

A mountain clearing with a starting gate, course markers, distant
mountain scenery and an opportunity to accelerate before entering
the forest.

### Forest descent

A winding dirt track through mature pine and fir trees, alternating
sunlight and shadows, exposed roots, loose stones, uneven ground
and banked corners.

### Rocky traverse

A narrower technical section passing between large granite
outcroppings, requiring controlled speed and careful steering.

### Rhythm section

A sequence of smaller jumps, rolling hills, whoops and compression
zones that reward good throttle control and suspension management.

### Ridgeline

An exposed mountain section with a spectacular distant valley,
layered mountains, cliffs and long sightlines.

### The signature jump

A dramatic but physically plausible large jump across a natural
terrain feature, with enough airtime to perform a major trick
and a deliberately shaped landing slope.

### Final descent

A fast combination of sweeping corners, dirt berms, smaller jumps
and a final sprint to the finish.

Include occasional alternative riding lines so that experienced
players can discover faster or more challenging routes.

Use visible, intuitive course markers.

Make the course visually readable at speed.

The player should be able to anticipate corners, obstacles,
takeoffs and landing zones.

## 5. MOTORCYCLE PHYSICS

This is one of the most important parts of the project.

Develop a credible motorcycle dynamics simulation.

Do not implement the motorcycle as a rigid object simply sliding
along the terrain or rotating around a vertical axis.

Model as much of the following as is practical:

- Motorcycle chassis mass and inertia
- Front and rear wheels
- Wheel angular velocity
- Independent front and rear suspension
- Suspension compression and rebound
- Spring forces and damping
- Gravity
- Engine torque
- Automatic transmission
- Engine braking
- Front and rear braking
- Tire grip
- Longitudinal tire slip
- Lateral tire slip
- Weight transfer during acceleration and braking
- Motorcycle lean
- Steering geometry
- Rear-wheel sliding
- Surface-dependent traction
- Aerodynamic drag
- Rolling resistance
- Wheelies under hard acceleration
- Front-wheel lift over obstacles
- Suspension bottoming out
- Chassis pitch, roll and yaw
- Rider weight distribution

Use physically meaningful units and a stable fixed-timestep
simulation of at least 120 Hz, with additional substeps when needed.

Investigate suitable simplified motorcycle dynamics models that
balance physical credibility, numerical stability and playability.

The rider should provide intelligent stabilization assistance so
that controlling the motorcycle with a keyboard is enjoyable.

Steering assistance should respect speed, traction, lean,
terrain slope and available turning radius.

Maintain a convincing relationship between acceleration, steering,
body lean and tire grip.

The motorcycle should feel heavy and mechanical, while remaining
responsive and fun to control.

## 6. TERRAIN AND SURFACE PHYSICS

The physical terrain and the rendered terrain must agree.

Develop a shared terrain representation that supports visually
and mechanically distinct surfaces.

Include:

- Hard-packed dirt
- Loose dirt
- Gravel
- Deep ruts
- Mud
- Grass
- Exposed stone
- Large rocks
- Tree roots
- Banked dirt berms

Each surface should affect traction, rolling resistance,
suspension response, sound and particle generation.

The player should be able to feel and hear the difference between
riding on hard dirt, loose gravel and rock.

Include realistic wheel interaction with the terrain.

Generate tire tracks, displaced dirt, dust, small stones and
roost from the rear wheel.

Particle emission should respond to wheel slip, speed, braking,
surface material and acceleration.

Where practical, leave persistent visible tire marks on the track.

## 7. JUMPING AND AIRBORNE PHYSICS

Jumps should emerge naturally from speed, terrain geometry,
suspension compression and takeoff angle.

The motorcycle must transition continuously between grounded,
partially grounded and airborne states.

While airborne:

- Preserve linear momentum
- Preserve angular momentum where appropriate
- Apply gravity consistently
- Allow limited pitch control through throttle, braking and
  rider movement
- Simulate front and rear wheel rotation
- Allow meaningful rider body movement

Landings should depend on:

- Motorcycle orientation
- Landing slope
- Vertical velocity relative to the landing surface
- Suspension travel
- Wheel contact order
- Forward speed
- Lateral alignment

A well-executed landing should feel smooth and satisfying.

A poorly executed landing should cause instability, loss of speed,
a bounce, suspension bottoming or a crash as appropriate.

Avoid invisible corrections that magically guarantee a successful
landing.

## 8. TRICKS

Initially implement a small number of highly polished tricks.

Prioritize:

- Backflip
- Frontflip
- Whip
- Tabletop

Each trick should visibly involve both the motorcycle and rider.

Use physically inspired animation and control assistance to make
tricks achievable with simple keyboard controls.

Tricks should require sufficient airtime.

A rider attempting a backflip on a small jump should risk crashing.

The player should have to complete the trick and align the bike
before landing.

Score successful tricks based on difficulty, airtime, execution
and landing quality.

Prevent repetitive or unrealistic trick exploitation.

## 9. CRASHES AND RECOVERY

The player must be able to wipe out.

Potential causes include:

- Striking a tree
- Hitting a large rock
- Losing front-wheel traction
- Excessive lean
- Landing at an extreme angle
- Under-rotating a flip
- Excessive landing impact
- Riding off a cliff
- Losing control at high speed

Implement convincing crash animation and physics.

Where practical, allow the rider to separate from the motorcycle
and use physically simulated body articulation or a convincing
procedural alternative.

The motorcycle should tumble, slide and collide with terrain
as appropriate.

Keep crashes non-graphic.

Allow the player to recover quickly at a safe point near the
course, with an appropriate time penalty.

## 10. MOTORCYCLE AND RIDER VISUALS

Give considerable attention to the quality of the motorcycle model.

Generate a visually convincing modern off-road motocross bike.

Include recognizable details such as:

- Knobby tires
- Rims and spokes
- Brake discs
- Front suspension forks
- Rear swingarm
- Rear shock
- Engine block
- Exhaust pipe and muffler
- Frame
- Chain and sprockets
- Handlebars
- Foot pegs
- Seat
- Front and rear fenders
- Number plates
- Hand guards
- Body panels

Animate suspension components according to the physics simulation.

The wheels should rotate at the physically appropriate speed.

The front fork and handlebars should steer correctly.

Develop a believable human rider with anatomically plausible
proportions and articulated joints.

Include:

- Full-face motocross helmet
- Goggles
- Jersey
- Protective gear
- Gloves
- Motocross pants
- Boots

Use inverse kinematics where appropriate.

The rider's hands must remain attached to the handlebars and feet
must interact correctly with the foot pegs.

Animate the rider:

- Leaning into corners
- Standing on the pegs over rough terrain
- Compressing during landings
- Moving backward during braking
- Moving forward during acceleration
- Absorbing bumps with knees and elbows
- Performing tricks

Avoid a rigid mannequin appearance.

## 11. GRAPHICS ENGINE

Build a high-quality real-time Metal renderer.

Investigate and implement the most effective combination of:

- Physically based material shading
- Directional sunlight
- Dynamic shadows
- Cascaded shadow maps or equivalent techniques
- Ambient occlusion
- Atmospheric scattering
- Distance haze
- Volumetric lighting where affordable
- Procedural sky and clouds
- Terrain material blending
- Normal mapping
- Procedural surface detail
- Vegetation variation
- Wind animation
- Level-of-detail systems
- GPU instancing
- Distance-based vegetation simplification
- Frustum culling
- Efficient distant mountain rendering
- Anti-aliasing
- High-quality tone mapping
- Subtle motion blur where appropriate

Pay particular attention to:

- Contact shadows
- Tire contact with the ground
- Dirt surface detail
- The visual depth of the forest
- Atmospheric perspective
- The distinction between shaded and sunlit environments
- Visual continuity between foreground and distant scenery

The forest should feel dense, organic and varied.

The mountain landscape should extend convincingly into the
distance.

Make intelligent engineering tradeoffs based on measured GPU
performance.

## 12. CAMERA SYSTEM

Develop an exceptionally good third-person chase camera.

The camera should enhance the sensation of speed while maintaining
excellent visibility and player control.

Include:

- Smooth position tracking
- Predictive look-ahead
- Dynamic field of view based on speed
- Controlled response to acceleration and braking
- Subtle vibration from rough terrain
- Stabilization against excessive motorcycle movement
- Smooth jump tracking
- Anticipation of landing areas
- Collision avoidance
- Appropriate camera behavior during crashes

Avoid excessive camera shake, motion sickness, clipping through
terrain and sudden disorienting rotations.

Optionally implement an additional helmet-mounted first-person
camera once the primary chase camera is excellent.

## 13. AUDIO

Develop a procedural real-time sound engine.

The motorcycle should sound powerful, mechanical and responsive.

Simulate a modern four-stroke motocross engine.

Generate sound in response to:

- Engine RPM
- Throttle position
- Engine load
- Gear changes
- Acceleration
- Deceleration
- Rev limiting
- Engine braking

Include additional sound layers for:

- Tire interaction with dirt
- Gravel impacts
- Rear-wheel slip
- Suspension compression
- Chain and mechanical movement
- Wind
- Jump takeoff
- Airborne engine behavior
- Landings
- Crashes
- Forest ambience

The engine sound is critical to the experience.

Avoid a simplistic oscillator whose pitch merely follows speed.

Use appropriate synthesis techniques, harmonic structure,
combustion impulses, filtering, resonance and transient effects.

Include independent volume controls or a master mute option.

## 14. CONTROLS

Provide intuitive keyboard controls with smooth analog-like
input filtering.

Initial keyboard layout:

    W / Up Arrow       Throttle
    S / Down Arrow     Brake
    A / Left Arrow     Steer and lean left
    D / Right Arrow    Steer and lean right
    Space              Preload suspension / jump assistance
    Shift              Rider weight adjustment
    Z                  Backflip
    X                  Frontflip
    Q                  Whip
    E                  Tabletop
    C                  Change camera
    R                  Recover after crash
    V                  Watch replay
    M                  Toggle sound
    Escape             Pause
    Return             Start / restart

Adjust these mappings if a better control scheme emerges during
testing.

Support Xbox and PlayStation controllers through Apple's
GameController framework.

Provide analog throttle, brake and steering.

Include controller vibration where supported.

## 15. GAMEPLAY AND PRESENTATION

Implement a polished, cohesive presentation.

Include:

- Attractive title screen
- Cinematic view of the course
- Start sequence
- Countdown
- Course timer
- Speedometer
- Gear indicator
- Checkpoints
- Trick notifications
- Crash feedback
- Personal best time
- Results screen
- Restart functionality
- Pause menu
- Graphics quality settings
- Locally saved preferences

The primary objective is to complete the course as quickly as
possible.

Maintain separate recognition for trick performance and clean
riding.

Keep the HUD restrained, readable and professional.

Avoid filling the screen with unnecessary indicators.

## 16. CINEMATIC REPLAYS

After the core game is working well, develop an automatic
highlight system.

Continuously record recent motorcycle and rider movement,
suspension states, wheel motion and relevant environmental effects.

Identify interesting moments such as:

- Large jumps
- Successful flips
- Dramatic whips
- High-speed cornering
- Clean landings
- Spectacular crashes

Generate cinematic replays with carefully chosen camera positions,
slow motion and smooth transitions.

Check camera positions for obstruction by trees, terrain and rocks.

If practical, support local MP4 export using native Apple
frameworks.

## 17. AUTONOMOUS DEVELOPMENT AND TESTING

This is a critical requirement.

You must build tools that allow you to evaluate your own work
without requiring me to manually play every iteration.

Implement these capabilities early in development.

### Automated rider

Create an automated motorcycle controller that can ride the
course from start to finish.

It should use the actual motorcycle physics and normal control
inputs.

It must not teleport, bypass collisions, ignore traction or
artificially override the simulation.

Use this rider to evaluate:

- Course difficulty
- Steering behavior
- Jump feasibility
- Landing quality
- Physics stability
- Collision behavior
- Camera behavior
- Checkpoint progression
- Performance

### Deterministic simulation

Support repeatable simulation using fixed timesteps and seeds.

Allow automated runs with recorded input sequences.

### Screenshot generation

Implement command-line functionality to render screenshots of
the actual game at selected locations and times.

Capture at least:

- Title screen
- Starting line
- Dense forest
- High-speed straight
- Cornering
- Rocky terrain
- Suspension compression
- Jump takeoff
- Midair motorcycle and rider
- Tricks
- Landing
- Ridgeline vista
- Crash
- Finish
- Replay

Regularly inspect these images yourself using your available
image viewing capabilities.

Do not rely exclusively on compilation success or numerical tests
to assess visual quality.

Look critically for:

- Unconvincing geometry
- Poor lighting
- Floating objects
- Incorrect shadows
- Rider anatomy problems
- Motorcycle component misalignment
- Terrain clipping
- Repetitive vegetation
- Unrealistic posture
- Unreadable track boundaries
- Unattractive composition
- Generic or unfinished appearance

Fix the deficiencies you discover and render new screenshots.

Repeat this process until meaningful visual improvements have
been achieved.

### Physics testing

Develop automated tests for:

- Acceleration and braking
- Steering at different speeds
- Traction limits
- Suspension behavior
- Wheel-ground contact
- Jump trajectories
- Conservation of momentum
- Landing impact
- Motorcycle stability
- Trick completion
- Crash detection
- Recovery
- Surface material differences

Run hundreds of randomized simulations to discover edge cases,
numerical instability, exploits and unrealistic behavior.

### Performance testing

Create a benchmark mode that measures:

- GPU frame time
- CPU frame time
- Average frame rate
- Frame-time percentiles
- Memory consumption
- Geometry counts
- Rendering bottlenecks

Profile representative sections of the actual course.

Optimize based on measured results.

Distinguish offscreen rendering performance from interactive
frame pacing.

## 18. DEVELOPMENT WORKFLOW

Begin by preparing an architecture and implementation plan.

Then proceed directly to implementation.

Do not stop after presenting a plan.

Organize the project into milestones such as:

1. Architecture and implementation plan
2. Native application and rendering foundation
3. Terrain and basic motorcycle simulation
4. Playable course and automated rider
5. Detailed motorcycle and rider
6. Environment and graphics refinement
7. Advanced physics and tricks
8. Sound and particle effects
9. Gameplay and interface
10. Cinematic replays
11. Performance optimization
12. Final visual and gameplay polish

Modify the sequence when engineering considerations warrant it.

Maintain a playable build throughout development whenever practical.

Create and maintain:

- README.md
- PLAN.md
- PROGRESS.md
- ARCHITECTURE.md
- TESTING.md

Use Git to commit meaningful, working milestones.

Maintain enough documentation and progress information that a
future Codex session can continue development without losing
important context.

Do not commit generated builds or large temporary test outputs.

## 19. SPECIALIZED AGENTS

Where supported and beneficial, you are explicitly authorized to
create and coordinate specialized subagents.

Possible responsibilities include:

- Motorcycle physics and dynamics
- Metal rendering and optimization
- Terrain and environment generation
- Motorcycle modeling and rider animation
- Procedural audio
- Automated testing and quality assurance
- Independent visual review

You are responsible for overall architecture and integration.

Establish clear interfaces and file ownership before assigning
parallel implementation work.

Avoid conflicting edits.

Use independent reviewers to critically evaluate the game and
identify weaknesses that the original implementers may have missed.

Do not assume multiple agents are necessary for every task.

## 20. QUALITY EXPECTATIONS

I want the finished result to be genuinely impressive.

Do not settle for the first working implementation.

Once a feature works, evaluate whether it looks good, feels good,
performs well and integrates naturally with everything else.

Continually ask:

- Does this look like a real motorcycle?
- Does the rider move like a real human?
- Does the motorcycle have convincing weight?
- Does the dirt feel different from rock?
- Are the jumps exciting?
- Is landing satisfying?
- Is the forest visually convincing?
- Does the course have memorable locations?
- Does the camera communicate speed?
- Does the engine sound believable?
- Is the game enjoyable to play repeatedly?
- What is the weakest aspect of the current experience?

Identify the weakest aspects and improve them.

Favor depth, cohesion and polish over feature count.

You may make creative and technical decisions independently.

Do not wait for me to approve routine design choices.

Ask for my input when a decision materially changes the creative
direction or when human playtesting would provide valuable feedback
that automated evaluation cannot supply.

Continue working autonomously through implementation, compilation,
testing, visual inspection, debugging and refinement.

## 21. COMPLETION CRITERIA

The project is complete when:

- A native macOS application builds successfully.
- The player can ride a complete mountain course.
- The motorcycle has convincing physics and suspension.
- The environment is visually rich and coherent.
- The rider and motorcycle are detailed and properly animated.
- The player can accelerate, brake, steer, jump, perform tricks,
  crash and recover.
- Procedural sound responds to gameplay.
- The course can be completed using normal controls.
- Automated physics and gameplay tests pass.
- Representative screenshots have been visually inspected.
- Performance has been measured on the actual M1 Max.
- Major visual and mechanical deficiencies have been addressed.
- The application can be launched and played without development
  tools running.
- The project is documented and ready for continued development.

Report honest performance results, known limitations and remaining
opportunities for improvement.

Begin now.
