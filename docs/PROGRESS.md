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
- **Upgrades that did nothing** (found by the worth test): GOLDEN TOUCH and MOMENTUM were never wired into the
  simulation; STATIC counted hits per shot (a wisp hits once, so it never sparked); RICOCHET kicked every wisp sliding
  along an edge back across the lane at 2.5 m/s, pulling the stream off the gates it was aimed through (taking it made
  a run slower). All four work now; a gate that turns gold glows and chimes.
- **Shots in the wrong unit**: MORTAR shells never meet a gate, so a power in `P` was nothing to enemies sized in `U`
  (`U` is a thousand to ten thousand `P` mid-campaign); shells and SCATTERGUN's pellets (they meet only the first
  gates) carry their power in `U` like a tower's. MORTAR lands on the nearest crowd in the aim column (a second shell on
  the deepest).
- **TESLA COIL** zapped 5 m round a socket by the core, where enemies arrive only to bite: it stands in a mid socket
  with 9 m (11 m at rank III). **FLAK TOWER** bursts the nearest ground crowd at a quarter power when the sky is clear.
  **EMBER** sets the mountain's face burning too; **TIME WARP**'s slowed enemies take half again.
- **The rest of the table** was evened out by the worth test (below): TUNGSTEN, KINDLE, RAILGUN, LIGHTHOUSE, WIDEN,
  MOMENTUM, RALLY and FANFIRE's side streams came down; QUICKFIRE, EMBER, MINEFIELD, SPIKE BARRICADE, ACID, GLAIVE,
  METEOR, AIRSTRIKE, GOLEM, KNIGHTS, DRONES, PLASMA, STATIC, PRISM and TIME WARP went up (`docs/CONTENT.md` has the
  numbers). Then every level was baked again.
- The APK was checked on an emulator (`Glowtide2_API35`, Android 15, SwiftShader GLES 3.0, arm64 translation): it
  starts, compiles every shader and plays (no phone was free: the S25 had the owner's Claude app in front). The
  release variant was checked the same way after the upgrade pass: HOME, then level 1 playing, no crash.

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
- Upgrades: the worth test now passes 42 of 50 by at least one of its two yardsticks. Lowest: WARD (a heal) and
  FANFIRE (pays on wide gates); highest: TUNGSTEN, COMET, RAILGUN, LIGHTHOUSE, LIGHT KNIGHTS, RALLY. Name any that
  feels useless or a must-pick.
- Devices: not yet checked on a phone in this session (the S25 was in use, the 12R units are reserved). The release
  build is debug-signed per run until a release key exists (`scripts\release-key.ps1`, the owner's to run: it asks for a
  password).
- No local web server was started (your ban): the browser build was not tried on the PC.

## The bake

- Full run after the upgrade pass (2026-11-28, 4 cores, 70 minutes): all 600 levels accepted on every line the bake
  checks (greedy wins with the world's margin, the novice wins its share of seeds, greedy's time). (The first full
  run, before the upgrade pass, accepted 597 and needed the deeper search for three Titans.)
- Kinds: 480 sieges, 50 fortresses, 10 Titans, 20 holdouts, 20 gauntlets, 20 festivals. Greedy's time over the
  levels it timed: mean 0.88 T; 311 of 538 inside 0.82-1.0 T. The novice wins every seed on 472 levels.
- The Titans were then tuned on their own (`--sim titantune`; greedy must win three seeds): 60 0.75 T, 120 0.55,
  180 0.75, 240 0.80, 300 0.59, 360 0.65, 420 0.91, 540 0.67 with the novice winning; **480 stays a short fight
  (about 25 s, 0.16 T)**: both bots win all 8 seeds of `--sim run`, but at three times the mountain neither wins any
  (its late moves overwhelm them). For the owner to play and judge.
- **The finale (600)**: THE GLOOMHEART's beat turned 5% of the shots at its face into glooms, so a big flood bred an
  army that walked down and ate the stream; the bots won only by breaking it inside about 12 s, and the tuner had
  shrunk it to a ten-second fight. A beat now converts at most 12 shots, and the finale's mountain is 35 times bigger
  (set by hand, `h` 0.007, after `--sim run --level 600 --u 0.01 --h ...` at sizes from 0.0002 to 0.014): greedy
  wins 9 of 10 seeds in 65-127 s (median 0.62 T), the novice 8 of 10. The 24 other world-10 levels whose mountain
  beats were baked again.
- ENDLESS (`--sim endless --bot drafter`, ten seeds, after the upgrade pass and new stage scales): every run passes
  stage 20, four of ten pass 40, runs end at stages 29-51 (GD 13: 20 in 80%, 40 in 30%). Compounding is 60% a stage past stage 15 (GD said 16% past 20: a
  drafted rank-V build outgrew it).
## The worth test (GD 12.6, `glowtide2_headless --sim worth`, about 10 minutes)

- How it runs: the podless bot with geodes and rings shut plays twenty sieges spread from the upgrade's world to level
  600, five seeds each, once bare and once given the upgrade at rank I at 15% of `T` (WARD, a heal, when the core falls
  to 6 pips). A won run counts its time; a lost or stalled one counts as 3 `T` plus the share of the mountain it left
  standing. Gain = the drop in that time, plus 0.03 a pip kept, clipped to ±1 a level (one flipped level weighs one).
- The yardstick: SENTRY TURRET's gain on the same levels (GD), and, since that number rests on the one or two levels
  SENTRY flips (it ranges 0.04-0.27 between sets), also SENTRY's gain over all 144 levels of every set (0.136).
- Result (2026-11-28, after two bug passes and three tuning rounds): 27 of 50 pass by the set rule, 30 by the
  all-levels rule, 42 by at least one. Under 0.7 on both: **WARD** (the test cannot value a heal; it stays the panic
  button) and **FANFIRE** (0.49 / 0.66: its side streams leave the line, so it pays on wide-gate levels only). Over 2.0
  on both, between 2.1 and 2.6: TUNGSTEN, COMET, RAILGUN, LIGHTHOUSE, LIGHT KNIGHTS, RALLY (they were up to 13 before).
  The table is `captures/levels/worth.txt`, a line a level in `worth_detail.txt`.
- The niche half of the test (each upgrade on levels of the enemies CT names for it) is not built.
