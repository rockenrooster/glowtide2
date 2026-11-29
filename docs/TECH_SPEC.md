# GLOWTIDE 2 — Technical specification

How the game is built. Numbers are starting values (PLAN 0.4). Sibling file names were read on 2026-11-27: check them
again when copying. "SQ" is `..\Squadrant\`, "G1" `..\Glowtide\`, "LW" `..\Lightwell\`, "RF" `..\Raveform\`; "SQ-TS"
is `..\Squadrant\docs\TECH_SPEC.md`.

---

## 1. The fork

The new repository is `D:\Stuff\DevFolder\Android_Games\Glowtide2\`. It starts as a copy of SQUADRANT's engine shell
(the newest of the owner's engines: lit 3D, tiers, content pack, sample audio, updater, full-screen web shell),
with GLOWTIDE's simulation, bots and bake brought in and grown, and LIGHTWELL's band for music. Nothing of SQUADRANT's
game, network or co-op comes along.

### 1.1 Rename map

| From | To |
|---|---|
| `squadrant`, `Squadrant`, `SQUADRANT`; `glowtide`, `Glowtide`, `GLOWTIDE` (G1 files) | `glowtide2`, `Glowtide2`, `GLOWTIDE2` (the title on screen is "GLOWTIDE 2") |
| `SQ_`, `sq::`, `GT_`, `gt::`; log tags `SQUADRANT`, `SQBENCH`, `SQSIM`, `SQLIFE`, `GTSIM` | `G2_`, `g2::`; `GLOWTIDE2`, `G2BENCH`, `G2SIM`, `G2LIFE` |
| `dev.squadrant.game`, `SquadrantActivity` | `dev.glowtide2.game`, `Glowtide2Activity` |
| `.sqm`, `.sqa`, `.sqpack`, `sq_check.py`, `sq_art.py` | `.g2m`, `.g2a`, `.g2pack`, `g2_check.py`, `g2_art.py` |
| Web port 8095 | 8099 (only if the owner lifts the local server ban) |

### 1.2 From SQUADRANT (copy and rename unless the row says otherwise)

| SQUADRANT | Here |
|---|---|
| `scripts\*.ps1` (env, fetch-deps, build-desktop, run-desktop, test, build-android, deploy, bench, capture, lifecycle, flow, save, backkey, coldstart, matrix, picture, release-check, release-key, soak, flash-audit, simhash, find-wireless-adb, build-web) | Copy; drop `coop-pc.ps1`, `serve-web.ps1`, `serve_web.mjs` (no co-op; no local server while banned) |
| `CMakeLists.txt`, `cmake\`, `.gitignore`, `.gitattributes`, `.github\workflows\release.yml` | Copy; remove ENet and the net targets |
| `android\` (Gradle project, `SquadrantActivity.java`, `ApkUpdater.java`, `ApkInstallReceiver.java`) | Copy; **portrait** in the manifest; drop the local-network permission and multicast lock |
| `web\shell.html`, `manifest.webmanifest`, `_headers`, icons | Copy; portrait; keep full screen on the first touch and the iPhone hint (the owner's rule); drop `net.js` and `netlify\` |
| `src\core\` | Copy (`tuning.*` reads the pack's table; `png_decode.*` for textures) |
| `src\platform\` | Copy |
| `src\content\` (`pack.*`, `assets.*`, `mesh.*`) | Copy; add VAT and chunk records (9.3) |
| `src\gfx\` (`gl`, `shader`, `target`, `text`, `vfont`, `lines`, `post`, `debug_draw`, `frame.h`) | Copy |
| `src\gfx\renderer.*` | **Pattern**: keep its shadow pass, instance buffers, binned lights and particle path; grow it per section 5 |
| `shaders\` (`prelude*`, `fullscreen.vert`, `bloom_*`, `blur`, `composite`, `fxaa`, `text.*`, `debug.*`, `glow.*`, `shadow*`, `mesh*`, `lit.glsl`, `fx.*`, `ground.*`, `stamp.*`) | Copy; `ground` becomes the lane (5.5) |
| `src\audio\mixer.*`, `src\game\audio_out.*` | Copy (sample voices, buses, duck, limiter) |
| `src\game\` (`app`, `ui`, `save`, `bench`, `pictures`, `screens`, `anim`, `fx`, `scene`, `content_load`, `refresh.h`, `input.h`, `hud`) | **Copy and adapt**: the screen skeleton, settings, pause, the flow test, the layout lint, pictures, strips, the tier probe |
| `src\game\view.*`, `game.*`, `coop.*`; `src\sim\`; `src\net\` | **Not copied** (G1's simulation instead; no network) |
| `src\tools\headless.cpp`, `tests.cpp`, `test_check.h` | Copy and adapt |
| `tools\content.py`, `tools\art\sq_check.py`, `sq_art.py`, `preview.py`, `tools\*.py` checkers (`contact`, `flash_audit`, `look_stats`, `picture_compare`, `shrink_png`, `wav_metrics`, `greyscale`, `pick_contrast`, `bake_font`, `gen_trig`), `tools\audio_wiring.py`, `tools\web_check.mjs` | Copy and rename; `content.py` reads this game's design files |

### 1.3 From GLOWTIDE

| G1 | Here |
|---|---|
| `src\sim\world.*` | **Model and start point** of the simulation (section 3): the stream, gates (crossing test, carry rule, clones past the cap), clash, barriers, bumpers, snuffers, emitters and plans, geodes and boons, the funnel, the tick order. Grown, not rewritten |
| `src\sim\level.h`, `level_build.h`, `levels.cpp`, `levels_hand.cpp`, `recipes.cpp`, `recipe_book.cpp`, `calendar.cpp`, `fingerprint.*`, `lint.cpp`, `bake.*`, `bots.*` | Copy and grow: the recipes, the calendar, the no-repeat rule, the lints, the bake and the bots |
| `src\tools\tests_sim.*`, the `--sim` modes of `headless.cpp` (`variety`, `layouts`, `forecast`, `recipes`, `decisions`, `determinism`, `flux`) | Copy and adapt |
| `src\gfx\camera.*` | The lane camera fit (5.10) |
| The level selector, the in-app updater's game side, the save's import for the browser (`#import=`) | Model |
| `tools\band_table.py`, `scripts\review.ps1` (picture sets with contact sheets) | Copy and adapt |

### 1.4 From LIGHTWELL and RAVEFORM

| Source | Here |
|---|---|
| LW `src\audio\band.*`, `synth.*`, `songs.inc`, `tools\songs.py` | **Copy**: the band (RAVEFORM's voices and mix, chord data per song) plays the music (7.3) |
| LW `docs\RELEASE_PIPELINE.md`, `scripts\pages-web.ps1` | Model for P9 (GitHub Pages) |
| RF's tier governor and cut order, its upgrade-isolation sweep (`isolate-upgrades.ps1`, `--sim picks`) | Model for 10.4 and the worth test (3.8) |

Record every copied file and its source commit in `PROGRESS.md` ("Copied from").

---

## 2. Build, scripts, arguments

Commands as SQUADRANT's `CLAUDE.md` table, renamed (P0 writes this repository's `CLAUDE.md` with the real ones). Every
script dot-sources `scripts\env.ps1` (4 cores, the tool paths of G1 PLAN 3.1: native CMake, llvm-mingw clang, the NDK
29.0.14206865, JDK 17, Gradle wrapper 8.13, glslangValidator, Git for Windows).

App arguments (desktop argv; Android the `args` intent extra on debuggable builds; browser `?args=`):
`--scenario play|bench_idle|bench_flood|bench_play|bench_endless|sim_hash`, `--level N`, `--world N`, `--stage N`
(ENDLESS), `--daily YYYYMMDD`, `--seed N`, `--bot greedy|novice|podless|drafter`, `--give U04:2,U31:1` (upgrades at the
start, for pictures and tests), `--enemy E07` / `--mountain M12` (a test lane with that kind), `--picture <name>`,
`--tier low|medium|high`, `--screenshot x.png`, `--frames N`, `--strip K`, `--strip-step S`, `--res WxH`, `--dp-scale`,
`--safe l,t,r,b`, `--set name=value` (any number of the pack's tuning table), `--silent`, `--no-audio`, `--offscreen`,
`--fresh`, `--flow-test`, `--lint`, `--reduce-flashing`, `--mute <passes>`, `--no-hud`, `--fixed-step`,
`--render-audio x.wav`. Exit codes as SQUADRANT's (0 ok, 1 start-up, 2 arguments, 3 GL errors, 4 benchmark invalid,
5 capture, 6 flow test, 7 lint).

---

## 3. Simulation (`src/sim`)

### 3.1 Rules

- Deterministic at 60 ticks a second, bit-identical on Windows (clang), Android (NDK clang, arm64) and WebAssembly:
  G1's rules: `float` positions with `-ffp-contract=off`, no libm beyond `sqrt` and `floor` (tables for the rest, as
  G1's eased triangle wave), fixed iteration order, its own random streams, no clock but the tick.
- **Power and health are `int64_t`.** Every multiplication of power saturates at `INT64_MAX / 4` (a ceiling no level
  should reach; the bake reports the largest value seen).
- No allocation after `World::init`. Fixed pools with generation handles: 3,000 shots, 1,200 enemies, 64 big bodies
  (mountain parts, golems, bubbles, Titans' pieces), 256 enemy projectiles, 96 hazards and pools, 64 lane objects
  (gates, barriers, bumpers, rings), 32 geodes, 16 towers, 64 allies (knights, drones).
- Structure of arrays for shots and enemies; one uniform grid (1 m cells) rebuilt each tick for shots and enemies.

### 3.2 The tick

G1 5.13's order, grown:

1. Input: aim.
2. Fire: wisps from each lantern; each barrel's counter.
3. The mountain: its script, parts, verbs; emitters, waves, plans; mountain strikes.
4. Enemies think (staggered: a quarter of them a tick for decisions; all move every tick).
5. Move everything: shots (funnel, homing, lures and fields), enemies, allies, projectiles, geodes; lane walls.
6. Lane objects advance (sliding, hopping, breathing gates; walls; snuffers; pools age).
7. Rebuild the grid.
8. Separation (each team).
9. Bumpers, edges, ricochets.
10. Gates (the crossing test against each shot's position at the start of the tick), rings, reservoirs.
11. Barriers, geodes, shields and bubbles.
12. Hits (GD 7.1) and splash; chains; on-hit effects.
13. Towers, powers, allies (their targeting and damage).
14. Effects over time (burn, acid, chill, regen, repair).
15. Mountain and core damage; thresholds.
16. Remove the dead (splits and on-death effects first); publish events for the view and audio.
17. Win and lose.

### 3.3 Content is rows; behaviour is verbs

An enemy kind, upgrade, mountain form, gate kind, recipe and world are rows of the content pack's design tables (9.1).
The code has one small function per **verb** (GD 8.1's fifteen for enemies, GD 9.4's for mountains, about ten for
upgrades: fire-barrel, tower-target, ally-act, charm-on-hit, gate-modify, power-strike, lantern-modify, blessing),
each reading its row's numbers. A new kind that uses existing verbs is a new row and new art; a new verb is new code.
No kind is a special case in code (`if (kind == SHELLBACK)` is forbidden; a trait or verb parameter is the way).

### 3.4 Shots

Each shot: position, previous position, velocity, power, kind, flags (pierce left, burn, chill, acid, phased-left,
bounces left, star), the gate bits (one bit a gate: 64 gates a level at most), generation. Kinds: wisp, and one per
BARREL (GD 10.2). Beams (railgun) are resolved in the tick they fire as a segment against the grid, split at gates
(GD 5) and do not live in the pool. Past the cap, G1 5.3's rules (clones become power; a shot with no room joins the
latest shot of its kind).

### 3.5 Enemies, mountains, upgrades

- **Enemies**: position, velocity, health, armour, shield health, kind, traits, verb state (timers), elite traits,
  generation. Flyers carry a height used only by the swoop rule and the view.
- **Mountains**: the core health `H`, parts (slot, health, verb state), the script's thresholds, a move state for
  walking or drifting forms. Twin forms are two cores.
- **Upgrades**: an array of held upgrades with rank and per-upgrade state (counters, cooldowns), the lantern count,
  barrel list (at most 4), tower sockets, allies. Every upgrade records the damage it dealt this level (the MVP and
  the worth test read it).

### 3.6 Levels

A level is data (G1's `Level`, grown): lane length, rows of objects, the mountain form and its numbers (`H`, part
shares), the base flow's plan, waves (time or threshold trigger, kind, count, source, formation), upgrade sources
(geodes, rings, carriers, caches with their upgrade, health or charge, time and place), `U`, `P`, `T`, the kind
(Siege, Fortress, Titan, Holdout, Gauntlet, Festival), world, recipe and seed. Levels 1-10 of world 1 are hand-made
(G1's `levels_hand.cpp` pattern); the rest come from the recipes and the bake into `src/sim/levels_baked.h` (G1's
table format, grown).

### 3.7 Bots (part of `src/sim`, playing through the same input a person does)

| Bot | Plays |
|---|---|
| `greedy` | G1's: scores candidate lines a second ahead with a forecast (gates' products, the front, the geodes' worth), takes upgrades when their worth beats the stream's loss; reacts to saboteurs and strikes; steps out of a shell falling on the lantern 0.7 s before it lands; holds CHARGE past a NULL (each comet half again over its floor); a line through a geode it cannot open before the geode slips by counts as blocked (since build 34) |
| `podless` | `greedy` that never takes an upgrade (the worth test's baseline and the bake's floor) |
| `novice` | `greedy`'s line choice 0.6 s late, with 0.4 m of aim noise, taking only upgrades within 1.5 m of its line, reacting to no strike but a shell on the lantern (1.3 s before), charging each comet past a NULL for the full three seconds |
| `drafter` | `greedy` plus ENDLESS's draft and curse choices (by the worth table) |

### 3.8 The bake and the tests

G1's bake (`bake.*`) in three passes (layouts under the no-repeat rule; balance; repair), grown:

- **Balance**: per level, solve `U` (enemy strength) for the `fight` share and the margin line, `H` from what is left
  (G1 VD 12.2's arithmetic), upgrade health and charges as shares of the level's reference power, then check every
  line of GD 12.6 over the level's seeds (`--seeds`, default 6) with `greedy` and `novice`. Rejected levels go to the
  repair pass with new seeds of their recipe.
- **The margin probe**: the enemy scaled ×(1 + m) until `greedy` loses; binary search to 1%.
- **The worth test** (`--sim worth [--upgrade U31] [--set reference|niche]`): GD 12.6. Gain = 0.5 × (time saved / time
  without) + 0.5 × (margin gained / margin without). Runs in parallel, four processes at once (the 4-core rule), each a
  slice of the upgrades. Output: a table of every upgrade's mean, niche and ratio to SENTRY TURRET, `PASS`/`FAIL`.
- **The counter test** (`--sim counters`): GD 12.6.
- **ENDLESS's test** (`--sim endless --seeds 20`): GD 13's balance lines with `drafter` and `novice`.
- **The variety report** (`--sim variety`): G1's, plus counts of enemies, upgrades, mountains and gates per hundred
  levels and the calendar's checks.
- Speed: the bake runs headless at hundreds of ticks a millisecond; P5 measures it and sets the default seeds so a full
  600-level bake fits in under two hours on 4 cores (run in the background; G1's took about that).

### 3.9 ENDLESS

A stage is a level built at run time by the same recipes from the run's seed and the stage number (no bake): `U`, `P`
and `H` come from a fitted curve of the baked campaign levels at the same difficulty (GD 13's scaling). The draft's
offers are drawn from the run's stream. DAILY's seed is the date. The run is saved at each stage boundary (a quit
resumes at that stage).

---

## 4. Input

G1's (GD 4.1): relative drag with gain 1.15 and 40 ms smoothing, applied in the frame it arrives; one finger owns the
gesture; buttons are hit-tested first with 8 dp of slop. The flow test drives the same events.

---

## 5. Renderer (`src/gfx`)

### 5.1 Rules

SQ-TS 5.1: OpenGL ES 3.0 / WebGL 2 only, the same shaders everywhere, forward shading, HDR in linear light, no heap
allocation in a frame, every GPU object rebuildable after a lost context, the HDR format fallback chain of LIGHTWELL.
Shaders `#version 300 es` with the prelude, validated by glslangValidator at build time and embedded. No constant
arrays indexed by a variable (the 12R trap: G1 and LW found it draws nothing). Uniforms used in both stages share a
precision.

### 5.2 The frame

| # | Pass | Target | Draws |
|---|---|---|---|
| 1 | Shadow | 1024² (High 2048²; Low none: blobs) | The mountain, enemies, towers, allies, the lantern, from the world's sun or moon; a box fitted to the lane |
| 2 | Decals | The lane's decal layer (5.5) | New scorch, frost, acid, lava cooling, cracks, as instanced quads stamped once |
| 3 | Reflection (Medium, High) | ½ resolution (Medium ¼) | The emissive things only (shots, gates' edges, effects, the sky's brightest) mirrored in the lane's plane: the causeway's glow reflections |
| 4 | Scene, solid | Full resolution HDR + depth | Sky dome and backdrop layers, the mountain (chunks), the lane, props, gates' frames, towers, allies, the lantern, enemies (instanced, animated), geodes |
| 5 | Scene, glass and light | The same | Gates' glass (refraction from a ½-resolution copy of pass 4 on High; tinted on Low), shields and bubbles, the wisps and shots (additive cores with soft halos), effects (5.8), beams, lightning, numbers in the world |
| 6 | Shafts (Medium, High) | ¼ resolution | Light shafts: a radial blur of the bright mask toward the sun or the mountain's glow |
| 7 | Warp (Medium, High) | Reads ½ resolution | Heat haze, shock rings, black holes' lensing |
| 8 | Bloom | LIGHTWELL's chain (5 scales; Low 4, High 6) | |
| 9 | Composite | 8-bit | Scene + bloom + shafts → exposure → tone map → the world's grade (look table) → vignette → grain (Medium, High) → sRGB |
| 10 | FXAA (Medium, High) | Back buffer | |
| 11 | HUD | Back buffer | Panels, text, icons, the tray, cards; never bloomed |

About 90 draw calls; everything that repeats is instanced.

### 5.3 Meshes and animation

SQ-TS 5.3's rigid-part meshes and bone texture for big, few things (the lantern and its barrels, towers, allies, the
mountain's parts, Titans, Brute-sized enemies and up: at most 512 animated instances). Vertex colour, baked occlusion,
material index; no textures except the world's few (5.5) and the effect atlases. Two LODs a mesh.

### 5.4 Crowds

The thousands (wisps and other shots, swarm enemies) cannot each take a row of the bone texture. They are:

- **Shots**: instanced quads with a shaded sphere-impostor core and a halo (G1's wisp, at a much higher finish: a
  lit core with a rim, a soft additive halo, a short motion trail from the previous position, the tier's size and
  brightness from GD 4.3). BARREL ammunition that reads as an object (cannonballs, saws, glaives, rockets, orbs) is a
  small instanced mesh with a trail.
- **Swarm enemies** (Gloom, Skitter, mites, imps, bats, sporelings, shards, illusions): one small mesh a kind
  (150-400 triangles) animated by a **vertex animation texture** (VAT: per-frame positions in an `RGBA16F` texture,
  9.3) sampled at the instance's own phase, so ten thousand legs move with no CPU work. Beyond 60% of the lane's
  length (and on Low beyond 40%) they draw as **impostors**: a camera-facing card from an 8-direction atlas the art
  lead renders.
- Instance data at most 24 bytes a unit; one draw a kind a LOD.

### 5.5 The lane, the land and the sky

- **The lane**: one long mesh in the world's material (stone, ice-glass, basalt, roots, brass, light) with a 512²
  texture array of up to four materials (albedo; normal with roughness and height), a 256 × 1024 **decal layer**
  (`RGBA8`: scorch, frost, lava cooling, acid, crack glow) stamped once and then free, the reflection from pass 3, and
  emissive inlays (runes, rails) that pulse with the music.
- **The land**: the world's props and backdrop as meshes in three depth layers; drifting islands, ruins, trees, gears,
  as the world needs; far layers as cards.
- **The sky**: a dome shaded from the world's look row (gradient, sun or moon, clouds as a scrolling noise texture,
  aurora ribbons, stars, nebula), plus weather particles in a box that follows the camera.

### 5.6 The mountain

The art lead builds each mountain as a set of **chunks** (pre-broken pieces of one model, 40 to 120 a mountain, 9.3)
grouped into the four states (whole, 75%, 50%, 25%), plus its parts as their own meshes. At a threshold the view
gives the chunks of that state's break velocities and spins, lets them fall and bounce once on the lane and sink;
cracks are emissive lines in the chunks' vertex colour, raised per state. The fall (GD 9.6) releases every chunk in a
sequence the art lead times in data. Dust and debris come from the effect system. The simulation never sees chunks.

### 5.7 Lights

SQ-TS 5.5: a sun or moon with a shadow (and a gobo where the world has one), an ambient colour, at most 48 effect lights
a frame (Low 24) binned in 16 × 9 screen tiles, 8 a tile (Low 4). Shots do not light the lane one by one: a
low-resolution **light map** of the flood (G1's, 64 × 256 over the lane, the crowd's emissive density blurred) lights
the lane and the enemies near it, so a flood glows on what it touches.

### 5.8 Effects

SQ-TS 5.7's particle system: pools of 4,096 (Medium 2,048, Low 1,024), instanced billboards from 2048² flipbook atlases
(the art lead's), kinds: fire, smoke (lit), flash, spark (velocity-stretched), shard, ring, dust, splash, glow, motes,
weather. Beams, lightning and chains are strips rebuilt every second frame from a jittered polyline. A per-event
**effect recipe** (data: which emitters, how many, colours from the world's palette) means the art lead tunes effects
without code. No sorting beyond pool order (SQ's rule).

### 5.9 Tiers

| | Low | Medium | High |
|---|---|---|---|
| Shadow | Blobs | 1024², 4 taps | 2048², 9 taps |
| Reflection | Off (a bloom-based glow under bright things) | ¼ res | ½ res |
| Gates' glass | Tint | Tint + fake refraction | Refraction |
| Shafts, warp, grain | Off | On | On |
| Effect lights | 24, 4 a tile | 48, 8 | 48, 8 |
| Particles | 1,024 | 2,048 | 4,096 |
| Impostors from | 40% of the lane | 60% | 75% |
| Bloom scales | 4 | 5 | 6 |
| FXAA | Off | On | On |
| Weather | Half | Full | Full |

The simulation is the same on every tier. First launch: a two-second probe of `bench_flood`'s scene a tier from High
down behind the loading card; the first tier with a late share under 2% is kept (`tier.txt`); SETTINGS can change it.
A governor (RAVEFORM's) takes the cut order one step at a time if a device keeps missing frames in play. Browser:
Medium on touch screens, High otherwise.

### 5.10 Camera

G1's fit rule (`camera.*`): the whole lane and the mountain's base in frame for every `LEN` (36-50) and aspect (9:22 to
3:4), the lane's near end above the system gesture inset, the HUD bands clear. The mountain's top may leave the frame;
the HUD reads over it. A small set of moves (push, kick, shake, rise for a Titan, glide between ENDLESS stages), each a
curve in data; screen shake has GD 16's budget.

### 5.11 The cut order

If the Motorola misses the contract on Low, cut in this order, measure after each, stop when it passes, record it:
impostors from 30% → particles to 768 → light map to 32 × 128 → bloom to 3 scales → decal layer to 128 × 512 → the
land's far layer to one card → swarm meshes' LOD 2 everywhere → **last, with the owner's OK:** the scene at 0.8 of native
resolution with the HUD at native. The simulation caps (`CAP_S`, `CAP_E`) are not cut without the owner's OK.

---

## 6. The view (`src/game/view_*`)

Turns simulation events into what is seen and heard: instances and animation, chunks and debris, particles from
effect recipes, effect lights, decals, numbers, the camera, haptics, sound events. It owns nothing the rules read. It
interpolates between the last two ticks. Split by concern from the start (`view_actors`, `view_mountain`, `view_fx`,
`view_lights`, `view_hud`, `view_camera`), each under 800 lines.

---

## 7. Audio (`src/audio`)

### 7.1 Mixer

SQUADRANT's: an SDL audio stream, a 48-voice mixer of **sample voices** (16-bit mono WAVs from the pack) with
pitch, gain and pan; buses (music, effects, UI, ambience) with a duck from loud events onto the music; a soft limiter;
no allocation, lock or log in the callback; one lock-free queue from the game.

### 7.2 Voice management

The flood can ask for hundreds of sounds a second. Each sound event has a **cap** (voices at once), a **rate limit**
(starts a second) and a **steal rule** (the quietest or oldest); repeated events become one louder voice with a
spread (a hundred hits in a tick are one "crowd hit" voice scaled by count). The pop ladder is limited to 16 notes a
second, picking the biggest gate events.

### 7.3 Music: the band

LIGHTWELL's band (RAVEFORM's voices and mix: drums, bass, pad, stab, arpeggio from per-chord song data,
synthesized live). Ten world songs, ten Titan variants, a menu theme and ENDLESS's, as song data in the pack (the art
lead writes them with `tools/songs.py`'s format). **Adaptive**: the band's intensity (layers in or out, the
arpeggio's density, a filter) follows the tide, the mountain's health and the waves; a Titan's phases change section;
the fall plays a cadence. The band publishes its bar's chord; the pop ladder (each gate pass a note) picks its pitch
from the chord, so the flood plays in key.

### 7.4 Offline

`glowtide2_headless --render-audio <scene> --out x.wav` renders a scripted mix (a level's first minute with the bot, a
Titan's phase change, the fall, the UI set) for the owner's ears and for `tools\wav_metrics.py` (loudness, peak,
spectrum). Targets: short-term loudness of play −14 LUFS ±2, true peak below −1 dBFS.

---

## 8. Game layer (`src/game`)

Screens, HUD, cards, save, settings, the updater pill, haptics, the level picker, the Armory (models rendered live in
a panel), ENDLESS's draft and curse cards; the flow test drives every screen by its controls' labels (SQ's); the layout
lint checks every screen and HUD state at 1080x2400, 540x1200, 1080x2640, 1080x1920, 600x1024, 1200x1920, 1080x1440,
1264x2780 (exit 7 on an overlap, an off-safe-area control, text under 14 dp or a control under 48 dp).

**Save**: `save.txt` in `SDL_GetPrefPath()` (the browser: localStorage, G1's `#import=` kept for moving a save between
addresses): level reached, stars and crown per level, Armory entries met, ENDLESS's best and run in progress, DAILY's
last 14 days, settings, tier. Written atomically (temp then rename) at level end and on pause.

---

## 9. Content and assets

### 9.1 Design files (`design/`)

`tuning.json` (every number the code reads by name, `--set`-able), `upgrades.json`, `enemies.json`,
`mountains.json`, `gates.json`, `recipes.json`, `worlds.json` (look rows: palette, grade, sky, fog, sun, weather,
props, music), `fx.json` (effect recipes), `audio.json` (sound events: files, caps, rates, buses), `songs/*.json` (the
band's data), `strings.json` (every word on screen). CT is their starting point. `tools/content.py --check` validates
every reference (an upgrade's effect recipe exists, a mesh named by a row exists, numbers in range) and fails the
build on an error.

### 9.2 The pack

`tools/content.py` writes `build\content\glowtide2.g2pack` (design tables as binary rows plus every asset, with an index
and hashes) and `src\content\ids.gen.h` (enums by name). The game reads it at start-up (APK asset; browser
`index.data`).

### 9.3 Asset formats (little-endian; the art lead's exporters write them, `tools\art\g2_check.py` reads them back)

- `.g2m` mesh: SQ's `.sqm` (rigid parts, bones, vertex colour, AO, material index, two LODs) plus an optional chunk table
  (chunk id, break state, centre, mass) for mountains.
- `.g2a` clip: SQ's `.sqa` (model-space bone transforms at 30 fps).
- `.g2v` crowd animation: a VAT (frames × vertices of `RGBA16F` positions, normals packed) with its clip table (walk,
  run, attack, die) and the 8-direction impostor atlas (PNG) for the same kind.
- Textures: PNG (decoded by `core/png_decode`), power-of-two, at most 1024² except effect atlases (2048²).
- Sounds: 16-bit mono WAV at 48 kHz.
- Songs: the band's JSON.

### 9.4 Budgets

APK at most 150 MB; the pack at most 110 MB (shared about 30 MB, a world at most 8 MB); memory at most 600 MB RSS on
the Motorola. The browser build loads the shared part and world 1 first, each other world's part on first need
(SQ-TS 9.4's scheme).

---

## 10. Performance contract

### 10.1 Definition

SQUADRANT's and G1's: over a 60-second run started after a 3-minute warm soak of the same scene, at least 95% of frames
on time and no frame over 50 ms, timed on the panel side from present timestamps (`EGL_ANDROID_get_frame_timestamps`),
counted in refresh periods: a frame is late when shown two or more periods after the one before. Native resolution
always.

| Device | Tier | Refresh | Required |
|---|---|---|---|
| Motorola One 5G Ace | Low | 60 Hz | Late share ≤ 5%, worst ≤ 50 ms: **the gate** |
| Galaxy Tab A11+ | Medium | 60 Hz (90 when it holds) | The same |
| OnePlus 12R, Galaxy S25 Ultra | High | 120 Hz | The same at 120 Hz |

### 10.2 Benchmarks

`bench_idle` (home), `bench_flood` (the heaviest picture: both caps full, the biggest mountain breaking, every effect
class, a Titan's strike, every tower and ally, a ×50 burst a second), `bench_play` (`greedy` on the heaviest baked
level), `bench_endless` (stage 50 with a full build). Results as G1's JSON (`G2BENCH`), pulled by
`bench-android.ps1`.

### 10.3 Budgets on the Motorola at Low (initial; P1 refines)

Main thread CPU ≤ 7 ms P95 (simulation 3.0, view and instance upload 2.0, audio events and UI 1.0, slack 1.0); GPU ≤ 12 ms
P95 (scene 6.5, glass and light 2.0, bloom 1.5, composite and HUD 1.0, slack 1.0); audio callback ≤ 25% of its period
at P99; heap allocations in a frame 0; start-up to an interactive HOME ≤ 3 s cold.

### 10.4 Regression rule

A phase that raises the late share by more than two points, or the main thread's P95 by more than 10%, against the
previous phase's run on the same device, is blocked until fixed or the owner accepts it.

---

## 11. Verification

| Check | What |
|---|---|
| Pictures | `--picture <name>` scripted scenes (every enemy, upgrade, mountain state, gate kind, screen); `--strip` frame strips; `scripts\review.ps1 -Set <set>` contact sheets (G1's) |
| Tests | `scripts\test.ps1`: unit tests (gates' arithmetic incl. the carry and the cap, the damage model per trait, verbs, the pack, save), determinism (G1's hash levels plus one level per world, a Titan, an ENDLESS stage), a 10-minute bot soak, `content.py --check` |
| Determinism on devices | `scripts\simhash-android.ps1` and the browser's hash against the PC's |
| Sanitizers | `build-desktop.ps1 -Sanitize`: tests and headless under ASan and UBSan |
| Layout lint | Section 8 |
| Flash audit | `scripts\flash-audit.ps1`: the fall, a Titan's phase, a ×50 burst, OVERDRIVE, lightning, with and without REDUCE FLASHING: no full-screen luminance swing above three a second (G1, SQ) |
| Audio wiring | `tools\audio_wiring.py`: every sound event posted somewhere, every sample used |
| Bake reports | The variety report, the worth table, the counter table, the band tables (`tools\band_table.py`) |
| Devices | `matrix-android.ps1` per device: install, flow, pictures against the PC's (`picture-android.ps1`), back key, save, cold start, lifecycle, both benches |

---

## 12. Browser build

Emscripten from `D:\Stuff\DevFolder\emsdk` (shared: only read it), WebAssembly + WebGL 2, one thread, the pack as
`index.data` split by world. The shell: portrait, full screen on the first touch, the iPhone "Add to Home Screen" hint,
the manifest's `display: fullscreen` (the owner's rule). **While the local web server ban stands, the browser build is
built and unit-checked but not served on this PC**; the headless web check waits for the owner's word. Publishing
(GitHub Pages, free, as LIGHTWELL's `pages-web.ps1`) waits for the owner's yes.

---

## 13. Release

GLOWTIDE's pipeline (G1 `docs\RELEASE_PIPELINE.md`): once the owner says yes to a public repository
`rockenrooster/glowtide2`, every push to `main` that changes code builds and publishes a signed release APK
`build-<commit count>` with the in-app updater's pill; documentation-only pushes and `[skip ci]` do not. The release key
is the owner's to make (`scripts\release-key.ps1`). Pushes from this PC need the CA workaround
(`-c "http.sslcainfo=C:/Program Files/Git/ucrt64/etc/ssl/certs/ca-bundle.crt"`; the owner's global gitconfig points at
a missing file; do not edit it).

---

## 14. Traps found by the siblings

- The `git` and `cmake` on PATH are MSYS2 builds: call `C:\Program Files\Git\cmd\git.exe` and the native CMake.
- The Agent tool's `isolation: "worktree"` fails here; a parallel worktree is made by hand as a sibling folder.
- Python that edits files: write the script with the Write tool, not a bash heredoc (backslashes mangled); sibling
  files have CRLF line ends. Run Python as `python -I -B`.
- A bash heredoc into `python -` or `cat >` with no input can hang the shell tool.
- A phone that sleeps locks, and `am start -W` then hangs: keep it awake during runs.
- On the 12R's GPU a constant array indexed by a variable drew nothing while every check passed.
- Pillow multiplies colour by alpha when it resizes RGBA.
- Headless Chrome and hidden desktop windows on this PC run at about 32 Hz: frame-rate numbers need a phone.
- The Gradle user home is shared: never `gradlew --stop`; this project's daemon gets its own JVM options.
- Blender 5.2 renders with Cycles on the Radeon through HIP (`C:\Program Files\Blender Foundation\Blender 5.2\`;
  `-b --factory-startup -t 4`).
