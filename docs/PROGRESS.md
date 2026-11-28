# GLOWTIDE 2 — Progress

The owner's goal (2026-11-27): "finish the project. no subagents. pubic github repo. Android APK and github pages
webapp". Opus 5.5 does everything (D2): code, models, effects, sound, music. No subagents, no Fable.

## Status (2026-11-28)

| Part | State |
|---|---|
| Simulation (`src/sim`) | Done: 50 upgrades, 50 enemies (plus 5 children), 50 mountains with parts, phases and Titan scripts, 8 gate kinds to ×50 and ÷20, the damage model, waves, bots (greedy, novice, podless, drafter), the level machine (calendar, 23 recipes), ENDLESS stages. Unit tests: 1,973 checks |
| The bake | All 600 levels baked into `src/sim/levels_baked.inc` (see "The bake" below) |
| Renderer (`src/gfx`) | Done: HDR forward renderer (R11G11B10F), bloom pyramid, ACES composite with each world's grade, FXAA; signed-distance models meshed at start-up (creatures with per-part animation, mountains pre-broken into 40 chunks, towers, barrels, allies, gates, crystals, props); instanced meshes; shots and the flood's light map; particles; decals; beams; glass gates; a screen-space sky. Three tiers picked by a GPU probe |
| View (`src/game/view.cpp`) | Done: every sim event becomes particles, beams, rings, numbers, camera kicks, hit-stops; the mountain cracks at 75/50/25% and falls chunk by chunk with dawn |
| Screens and flow | Done: HOME (raised shot, PLAY, ENDLESS, ARMORY, LEVELS, update pill), LEVELS with the world strip, ARMORY (three tabs, fifty tiles each, the met thing's model turning), ENDLESS and DAILY TIDE, the draft and curses, results (stars, crown, time, tide, MVP), lose with a counter tip, PAUSE, SETTINGS (sound, music, haptics, auto-fire, reduce flashing, damage numbers, QUALITY, reset), first-meeting cards at 30% speed |
| Sound | Done: the G1 synth bank plus 17 new sounds (boom, zap, laser, whoosh, clang, rumble, roar, splash, chime, alarm, freeze, horn, kick, snare, hat, tom, bass); per-world music whose band builds with the flood (bass, kick, hats, snare, four on the floor and tom fills); Titans drive every beat |
| Save | Done: v2, 600 levels of stars and crowns, met things, the run in progress, ENDLESS best and build, the last 14 DAILY bests |
| Android APK | Builds (dev 3.5 MB); the release workflow builds `glowtide2.apk` on GitHub for every push |
| Browser build | Builds with Emscripten; published to GitHub Pages |
| Repository | Public: https://github.com/rockenrooster/glowtide2 |

## Checks run

- Flow test on the PC (`--flow-test`): 73 checks, 0 failed: HOME starts the level, greedy wins level 1, NEXT goes
  straight into level 2, PAUSE / RESTART / RETRY / HOME, a lantern that never fires loses, every SETTINGS switch, QUALITY
  rebuilds the renderer, LEVELS turns worlds and opens a level, ARMORY's tabs and tiles, ENDLESS opens after level 10,
  stage 1 cleared offers a draft of three, the drafted upgrade is on the lantern at stage 2, the save keeps the run,
  the stars and the level.
- Pictures of every screen and of worlds 1, 2, 4, 5, 8 in play (`captures\g2\`), and a strip of the fall.
- Shaders: every one validated by glslangValidator as GLSL ES 3.00 at build time.

## Fixed on 2026-11-28

- **The shots** (the owner: "Those projectiles do not look like updated or upgraded glowtide 1 projectiles at all"):
  rebuilt as GLOWTIDE's teardrop wisps grown up: a three-tone body with a white-hot core, the tip leaning and
  wobbling, the hop as they fly, the pop at every gate, plus a halo of their own light, a streak behind them and heat
  (gold to white-hot to electric blue-white as their power climbs). Bodies are written to depth so a flood sorts
  itself; at dawn they turn round with happy eyes. Glooms lifted toward GLOWTIDE's purple; lamp posts along the
  causeway; gate labels big and white again.
- **Armour** glanced for nothing (power at or under the armour did no damage): armoured kinds were immune to a plain
  flood, and eight levels could not be accepted by the bake. A weak shot now glances for a quarter of its power and is
  spent; heavy and piercing shots stay the counters (GD 12.6's counter test).
- **ROOT BURROWER** surfaces at 13 m (8 m: a few at once always bit the core).
- **ENDLESS crashed** past rank III: the upgrade rows hold three ranks and ranks IV and V read past them (a divide by
  zero in STATIC). Lookups are clamped; ranks IV and V add 40% each to barrels, towers, allies, mines and charms, and
  powers come round faster. Campaign results are bit-identical (same determinism hashes).
- **ENDLESS stages** are sized like the baked campaign (each mountain form's median health scale, each world's median
  enemy scale: `src/sim/stage_scales.inc` from `glowtide2_headless --sim stagescales`).
- **The bake** searches deeper (the mountain halves until greedy wins at all; five passes for the novice line);
  `--list` re-bakes chosen levels.
- **NDK r29's clang crashed** compiling `Game::makeDraft`; the next stage's lookup is now its own function.
- The APK was checked on an emulator (`Glowtide2_API35`, Android 15, SwiftShader GLES 3.0, arm64 translation): it
  starts, compiles every shader and plays (no phone was free: the S25 had the owner's Claude app in front).

## Choices made for the owner (deviations from the plan)

- **Fork base**: GLOWTIDE's tree (not SQUADRANT's shell): its platform, app loop, updater, save and scripts carried
  over; SQUADRANT's HDR post was copied in.
- **Content pack**: the design tables are C++ rows (`src/sim/content.cpp`), not JSON packed by a tool: one less step,
  the same data-driven verbs.
- **Lighting**: every world is lit by a low sun from the side and in front, so the mountains' faces take a warm key
  light; a glow burns behind each mountain in the sky. The causeway is dark stone lit by the flood and its runes.
- **Camera**: the mountain's foot sits just under the HUD; its body rises behind the HUD, colossal.
- **WORLD MAP** is the strip of ten lands on the LEVELS screen (each lights up when its Titan falls), not a screen of
  its own.
- **Heavy gates** read "×N HEAVY" in gold (the font has no hammer or triangle glyph).
- **ENDLESS curses**: four (÷ gates doubled / every barrel ranks up; enemies +1 armour / two drafts; faster enemies / the
  core heals 3; mountains +25% health / two upgrades rank up). Blessings are not offered in drafts (they are one-shots;
  crystals still bring them in stages).
- **DAILY TIDE** draws from all ten worlds (the same run for everyone), ENDLESS from the worlds the campaign reached.

## For the owner

- Play it: the release APK from GitHub, or the browser build at https://rockenrooster.github.io/glowtide2/.
- The look: is it at the bar you set? Which worlds or mountains read poorly? (Some mountains are abstract shapes:
  THE THUNDERHEAD is a storm cloud floating over the lane's end.)
- The music: the band builds with your flood (bass, then drums). Too busy, too quiet?
- Difficulty: the bake sized every level with bots; name any level that felt unfair or dull.
- Devices: not yet checked on a phone in this session (the S25 was in use, the 12R units are reserved). The release
  build is debug-signed per run until a release key exists (`scripts\release-key.ps1`, the owner's to run: it asks for a
  password).
- No local web server was started (your ban): the browser build was not tried on the PC.

## The bake

- Full run (2026-11-28, 4 cores, 66 minutes): 597 of 600 levels accepted on every line the bake checks (greedy wins
  with the world's margin, the novice wins its share of seeds, greedy's time); the three Titans it could not accept
  (60, 480, 540) were re-baked with the deeper search (`--list`).
- Kinds: 480 sieges, 50 fortresses, 10 Titans, 20 holdouts, 20 gauntlets, 20 festivals. Greedy's time over the
  levels it timed: mean 0.88 T; 300 of 538 inside 0.82-1.0 T.
- The Titans were then tuned on their own (`--sim titantune`; greedy must win three seeds): 60 0.76 T, 120 0.55,
  180 0.68, 240 0.80, 300 0.59, 360 0.65, 420 0.91, 540 0.74 with the novice winning; **480 (0.16 T) and 600, the
  finale (0.06 T), stay short fights the novice bot does not win**: the bots cannot read those Titans' late moves
  (shield rings, maws). For the owner to play and judge.
- ENDLESS (`--sim endless --bot drafter`, ten seeds): every run passes stage 20, three of ten pass 40, runs end at
  stages 29-42 (GD 13: 20 in 80%, 40 in 30%). Compounding is 60% a stage past stage 15 (GD said 16% past 20: a
  drafted rank-V build outgrew it).
- The worth test (each upgrade against SENTRY TURRET) was not run in this session.
