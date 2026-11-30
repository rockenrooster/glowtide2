# GLOWTIDE 2 — Progress

The owner's goal (2026-11-27): "finish the project. no subagents. pubic github repo. Android APK and github pages
webapp". Opus 5.5 does everything (D2): code, models, effects, sound, music. No subagents, no Fable.

## Status (2026-11-28)

| Part | State |
|---|---|
| Simulation (`src/sim`) | Done: 50 upgrades, 50 enemies (plus 5 children), 50 mountains with parts, phases and Titan scripts, 16 gate kinds (×50 and ÷20, the calculator's eight, hazards), boost orbs, the damage model, waves, bots (greedy, novice, podless, drafter), the level machine (calendar, 33 recipes), ENDLESS stages. Unit tests: 2,169 checks (with the sound's) |
| The bake | All 600 levels baked to the difficulty curve (2026-11-29, build 33): 586 accepted, the rest eased by `verifyfix`; build 34 baked again the 60 the bots now play differently and made the Titans 480, 540 and 600 full fights (see "The three short Titans"); greedy wins all 600 |
| Renderer (`src/gfx`) | Done: HDR forward renderer (R11G11B10F), bloom pyramid, ACES composite with each world's grade, FXAA; signed-distance models meshed at start-up (creatures with per-part animation, mountains pre-broken into 40 chunks, towers, barrels, allies, gates, crystals, props); instanced meshes; shots and the flood's light map; particles; decals; beams; glass gates; a screen-space sky. Three tiers picked by a GPU probe |
| View (`src/game/view.cpp`) | Done: every sim event becomes particles, beams, rings, numbers, camera kicks, hit-stops; the mountain cracks at 75/50/25% and falls chunk by chunk with dawn |
| Screens and flow | Done: HOME (raised shot, PLAY, ENDLESS, ARMORY, LEVELS, update pill), LEVELS with the world strip, ARMORY (three tabs, fifty tiles each, the met thing's model turning), ENDLESS and DAILY TIDE, the draft and curses, results (stars, crown, time, tide, MVP), lose with a counter tip, PAUSE, SETTINGS (sound, music, haptics, auto-fire, reduce flashing, damage numbers, QUALITY, reset), first-meeting cards (the game at full speed under them) |
| Sound | Rebuilt 2026-11-28 (the owner: it all sounded like GLOWTIDE 1): a live band (`src/audio/band.cpp`) with ten songs, each in its own key, mode and tempo (88-124 bpm), eight-bar progressions and a Titan variant, layers that come in with the tide (pad, prism arpeggio, bass, kick, hats, snare, fills, the beacon motif), and the gates playing prism notes from the band's chord on the next thirty-second; the flood bed (the stream's rush and glitter); 32 one-shots resynthesized in layers (none of GLOWTIDE 1's recipes left), tonal ones moved into the song's key; a hall reverb every source sends to, a ping-pong delay, and a master with glue compression, a bass enhancer for phone speakers and the limiter |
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
- The Android emulator (2026-11-28, the owner's call instead of the 12R; AVD Glowtide2_API35, software rendering, its
  CPU many times slower than a phone; `scripts\emulator-suite-android.ps1`): flow test 73 of 73, determinism against
  the PC 15 of 15 levels equal, back key, save through a force-stop, 10 background/foreground cycles, the release APK
  (starts, ignores arguments, not debuggable) all pass. Cold start 4.1 s and bench_flood's frame times fail there as a
  software-rendered emulator must (a phone's numbers, not these, are the contract). The audio thread in bench_flood
  (2,958 shots): 3.0 ms a 20 ms buffer at the median; the sound bank builds in 0.97 s there (45 ms on the PC).
  `simhash-android.ps1`, `save-android.ps1` and `coldstart-android.ps1` still expected GLOWTIDE 1's log lines: fixed.
- Sound renders (`--render-audio`, PC silent): the flood (level 40) −11.4 LUFS, true peak −1.4 dBTP, 58% of its
  energy above 300 Hz; the music alone −15 to −16 LUFS; a Titan −13.7; no clipping, no DC, no clicks; 60 s of music
  mixes in 0.77 s on one PC core. Unit tests now 2,095 checks with the sound's own (every song and Titan finite, under
  the ceiling, allocation-free; a gate's note heard with MUSIC off).
- Pictures of every screen and of worlds 1, 2, 4, 5, 8 in play (`captures\g2\`), and a strip of the fall.
- Shaders: every one validated by glslangValidator as GLSL ES 3.00 at build time.

## Fixed on 2026-11-28

- **The calculator** (the owner: "we have just multiply and divide when we have tons and tons of symbols to use …
  even algebra gates"): eight new gate kinds that work on each shot's power, in lane order: +k, −k, x² and x³, √x, LOG,
  ×π, x!, and **equations**: 25 sums built from those symbols (x²+1, (x+1)², √(x+8), πx², x³-5, x!-x …), good ones,
  traps (x²-x, 1÷x, x÷π) and secret jackpots ((x²)², (x+3)!, (2x)!, (x!)²; the owner: "some are allowed to be crazy
  OP because most people won't even know what the equations equal": the bots and the sizing count a jackpot as ×1, so
  it stays a bonus). No plain kx+b (the owner: "×2 is the same as 2x"). Equations stand in for 10% of multiply gates
  from level 8, appear as traps, and fill the Algebra recipe; they are drawn in a smaller hand (GD 5.1 has the rules
  and the level each symbol opens at). A raising gate makes a shot at most 1,000,000 units (chained squares had run to
  the integers' end and cleared levels 8 and 22 in 5 s). Every gate label shrinks to fit its gate; the font gained
  ² ³ √ π and a lowercase x (the baker's corner rounding had erased the thin strokes of the small ² and ³: they are
  drawn from the digits without it). **Temporary gates** (the owner: "some of those gates can be temporary too"):
  hazards that sweep in for 7 s, bonus gates (equations, jackpots, big +N or ×k) between two rows for 6-9 s, and
  blinkers, row gates that come and go all level; some of each keep coming back; each counts down its visit's
  seconds (GD 5.1). 71 of levels 7-100 have at least one. **Boost orbs**: one of seven upgrades for 8 s
  ("+KINDLE 8S"), not kept. The bots and the sizing read lines with one count × power model.
- **"The new types of gates do not work"** (the owner's feeling): they did, but nothing showed it. A wisp only grew at
  power 10, 100, 1000, so a +3 left it looking the same, and x², x³, x!, √ and LOG leave a fresh shot of 1 at 1 (1² is
  1). Now each calculator gate floats its answer up a few times a second ("4" after +3, "16" after x², a red "0" when
  a trap snuffs a shot) and a wisp swells with every doubling of its power; the Calculator recipe's lone x² (nothing
  below it powered its column) became an equation that works on any shot.
- **The calculator spreads the stream** (the owner: "they should spread the bullets just like the multiply gates
  do"): every shot carries an x, the units its fired wisp has grown to (multipliers grow it too), and a calculator
  gate turns x into f(x) by fanning the shot out into f(x)/x shots through the multiplier's own cloning (at most a
  ×50 burst, the rest as power); a loss weakens it instead. +3 on a fresh wisp is four wisps, x² after ×2 ×2 ×2 is
  64. The bots' and the sizing's model reads x as count × power. A unit test fires through +3 then x² and finds every
  shot at power 1 with x 1, 4 and 16, four then sixteen times as many a metre (2,576 checks in all). The Algebra
  recipe now builds x with multipliers first and keeps its equations to the top row or two (chained squares had grown
  level 8's glooms to 1,093 HP), and the first ten levels keep every gloom at 1 HP whatever the stream. Levels 1-100
  baked again (100 of 100, about 9 minutes now that the streams are bigger); Titan 60 is the bake's own row again
  (the novice wins 6 of 6, greedy in about 111 s of its 120); ENDLESS 8 of 8 past stage 20.
- **The buffer** (the owner: "x²/2 never passes any amount of bullets … maybe those gates should have a buffer? Like
  change x to the buffer amount?", "same with the minus gates"): each shot was its own x of 1, so -2 and x²÷2 snuffed
  every one. Now a calculator gate's x is the shots it took this second and the second's total is f(x) (GD 5.1): six a
  second through -2 is four, through x²÷2 eighteen, through x² thirty-six; a unit test measures exactly that. The
  per-shot x of the build before is gone. A shot brings at most 50 (level 10's mountain had been sized at eleven
  billion). The buffer shows (the owner: "make sure there's a nice gate visual for the buffer"): the glass fills like
  a tank over the second, "x=5" in it, the running answer above, sparks for shots it swallows; the font gained "=".
- **Gate sizes and row shapes** (the owner: "make gates lots of different sizes and even stagger alternate them"):
  from level 4, mixed sizes or thin-and-fat rows, and flat, zig-zag, brick or chevron rows (GD 5.1).
- **Fifty power-ups** (the owner: "temporary powerups (5-10 secs) … lots and lots … 50x different kinds"): orbs in
  their own colours, 5-10 s gifts, a countdown over the lantern, a card the first time (GD 5.1; the roster and when
  each comes: PROGRESSION 3). A unit test grants all fifty in a running level and on a lane that cannot end, and
  checks RAPID FIRE doubles the fire and ends, SHIELD keeps the core, HEAL gives pips, a barrel's joins the rack and
  every one is over after its seconds. The save keeps the power-ups met (`met_power`).
- **The early layer** (PROGRESSION 2; the owner's second list): the **combo** (every shot counts the good gates it
  passed in a row; it hits a tenth harder for each, to twice at ten; a bite breaks every shot's; the HUD shows
  "COMBO 4 ×1.4", steps at 3, 5, 8 and 10, the stream brighter with it), **PULSE** from level 11 (a second finger or the
  button over the tide: a wave of light strikes and pushes back the low lane, recharging in twelve seconds; the bots
  use it when five enemies are low), **OVERCHARGE** from 14 (now held by hand, see below), **formula rows** from 17 (two or
  three gates in a column that spell an equation, "(x+3)²÷2", a gold rail between them; a shot through all of them
  in order hits three times as hard). The calculator's symbols are spaced (√x 18, LOG 28, ×π 39, the riddles 49, x³
  77, x! 93). Teach levels: 11 opens with an early rush, 14 is a ×3 and a ×5 straight ahead ("Stand still"), 17 a
  formula row straight ahead ("The formula"); the bake gives them twice the margin. Cards for each. Unit tests check
  all four (2,694 checks). Bake 1-100: 99 accepted; level 100 (EMBERDEEP's Fortress) keeps the row the search ended
  on: its reservoir flood melts the mountain in seconds, so no health gives greedy 0.82-1.0 T (it plays: novice 6 of 6,
  greedy at the margin 4 of 4). Novice 6 of 6 on 11, 14, 17 and the Titan 60; flow 72 of 72; ENDLESS stage 20+ 6 of 6.
- **The three short Titans** (the owner: "Fix"; build 34). The bots learned what a player does against them: greedy
  steps out of a shell falling on the lantern 0.7 s before it lands (the novice 1.3 s, with room for its wobble); once
  its wisps have kept coming up to a NULL for 3 s and none got past, it charges comets for 20 s, each held until it
  clears the floor by half again (the novice holds each the full three seconds), then fires plain to look again (where
  a big stream's heavy shots get through, as on most NULL MONOLITH levels, it keeps firing: charging there had lost
  528); a line through a geode it could not open in twenty times the seconds before the geode slips by counts as
  blocked (the finale's geodes, sized for the stream past its x² gate, sank below it, and their plates took every wisp
  for seconds while greedy kept its line on them). THE GLOOMHEART's phases come in turn (CONTENT M50: "a move from
  every world's Titan in turn"): each replaces the last one's pair and the heart stays, three moves at a time instead
  of nine. `titantune`: 480 greedy 102-107 s of its 162 (novice 5 of 6), 540 99-147 s of 168 (novice 6 of 6), 600
  131-138 s of 174 (novice 6 of 6); they had been 25, 4 and 12 s. `--sim verify` against build 33's found 50 levels the
  new bots play differently (mostly faster: they had fed geodes they could not open); those and every cannon and NULL
  level were baked again (60 levels in 20 minutes, 57 accepted), `verifyfix` over all 600 eased seven (115, 240, 314,
  451, 458, 501, 587), and Titan 60 came out at greedy's edge (it lost two of three nearby; the novice won 1 of 6), so it
  has a hand row (u 0.09, h 5.0: greedy 85-99 s of 120, missing its slack 3 of 3, novice 6 of 6). The changed levels'
  median best time stays 0.75 T; six levels past the tutorial finish under 0.3 T (nine before). `--sim verify` 600 of
  600; novice 6 of 6 on 11, 14, 17, 21 and 60, 4 of 6 on the Titans 120 and 240; ENDLESS stage 20+ 6 of 6, one world
  reached 6 of 6, two 5 of 6; unit tests 4,716 checks (twelve new: the dodge, the charge, the blocked geode, the
  finale's turns); flow 73 of 73; determinism ok. `--sim trace` also counts the wisps fired and snuffed each second.
- **All 600 levels on the difficulty curve** (the owner: "you can do the full 600 level pass and release"; build 33).
  The bake sized every level past the tutorial to its slack (two hours on four cores): 586 of 600 accepted. Of the
  other fourteen, ten were eased by `verifyfix`, 336 and 581 already won, and the Titans 480 and 600 (with 540, which
  came out a 4 s fight) went to `titantune` (below); `verifyfix` now eases a level until greedy wins two
  in three both at full aim and with the level's slack missed (eased at full aim alone, a level sat where only perfect
  play wins: 369 came out at ×0.75). `--sim verify`: 600 of 600. ENDLESS's stage scales regenerated from the new table
  (greedy reaches stage 20 in 6 of 6 runs, 6 of 6 with one world reached, 5 of 6 with two). Novice 6 of 6 on 11, 14,
  17, 21; 5 of 6 on the Titans 60 and 120. **Three late Titans are short fights now** (for the owner): no row gives
  the bots a long fight they can win, so the tuner made them bursts won before their later moves (480 THE GRAND
  ENGINE about 25 s, 540 THE STARLESS CROWN 4 s, 600 THE GLOOMHEART 12 s). 480: its cannon shells the lantern every
  6 s (2 pips; a 2 s warning a player can step out of, the bots do not), and its gears do not silence it. 540: the
  second phase's NULL erases every shot under ten times the lantern's power near the face; since the calculator pass
  the stream is all small shots, so only charged comets get through, and the bots never charge. 600: its phases stack
  (each adds a verb, as designed) and by the last one nine moves run at once (lava pools across the lane every 9 s,
  corrupted gates, the tide, the light wall, the maw); between them the stream never comes back, at any enemy strength
  (greedy lost with enemies 100,000 times weaker). The fix is the owner's call: greedy dodging shells and charging into
  a NULL would let the tuner size 480 and 540 again; the finale's moves could come in turn ("a move from every world's
  Titan in turn", CONTENT M50) instead of all at once. (Done in build 34: "The three short Titans", above.)
- **ENDLESS froze after stage 11** (the owner, on the web app): it was the draft. A run that has reached one world
  drafts from that world's four upgrades, each to V: twenty ranks, gone by about stage 11 between the drafts, the
  curse's two extra picks and the crystals' ranks; the next draft had no card and no way on. The pool now takes in the
  next worlds' upgrades when the reached ones are at V, a draft with nothing left at all shows CONTINUE, and the flow
  test checks a run with its upgrades at V still gets three cards (73 checks). The bots never met it (the headless
  draft draws from every upgrade; a bot in the game drafts by itself). On the way: the sine table was read one past its
  end when a phase rounded up to 1 (ASan), and kept off NaN; the sanitizer build now builds the game too (the allocation
  counter stays at 0 there); `--sim stagegen --seeds N` builds ENDLESS stages for many runs (180,000 in a second, no
  stall); `--stage N --world W` starts a run with W worlds reached, and a bot's ENDLESS run drafts by itself.
- **Build 32: bullets' glow down again** (the owner: "the overcharge bullets were too glowy, they might need another
  glow reduction pass", on just bullets): the shots' own light (halos, streaks) a further 30% (`tune.shotGlow` 0.7 on
  top of `tune.glowStrength`), and a comet (OVERCHARGE's, COMET TRAIN's) is a heavy gold teardrop, 0.6 m, with a dim
  core (shot kind 7) instead of a 0.9 m white glare. `--picture comets` shows COMET TRAIN's.
- **Build 31, the owner's notes on build 30.** The glow 30% down everywhere (`tune.glowStrength` 0.7: bloom, the
  shots' light, effects, ribbons, the flood's light on the lane; "I think we need to blanket lower the glow by 30%").
  TUNGSTEN's darts are steel flechettes (a pointed nose, fins, a cold highlight, a white-hot tip, only a thin tracer
  for light; "too much glow ... not very visible ... needs to show that they are hard armor piercing bullets"). Every
  pass through a gate shows ("need more visual feedback on bullets pass through gates"): the glass flashes, a ripple of
  the gate's colour spreads from where the stream crosses (a new camera-facing ring), its sparks fly up the lane. The
  hints and first-meeting cards sit in a slim strip under the HUD's top rows ("too intrusive ... put them at the very
  top of the screen"): the card a full-width banner. ENDLESS's armour and speed curses, and the TOTEM GROVE's totems,
  never touched an enemy (their bonuses were set and nothing read them; the mountain zeroed the curses every tick):
  now armour is added on every hit and speed to every enemy. `--sim endless --worlds N` plays a run that has reached N
  worlds (the owner's runs: one or two; greedy reaches stages 25-41).
- **Version 0.9.0** (the owner: "we aren't ready for release yet … I just meant for a 1.0 release"): the builds go
  out as ever, labelled 0.9.0 until the owner calls a 1.0.
- **The difficulty curve** (PROGRESSION 6; the owner: past the tutorial a level should be "only beatable while missing
  20% or lower of most optimal shots", with easy spots and difficult spots): each level has a slack, the share of the
  best play's shots a player can miss and still win (`levelSlack`); the bake sizes levels 11-100 so greedy wins two
  runs in three with that share of its wisps lost (`--miss`), the strongest enemy that allows, and pushes the levels
  under 0.3 to their edge, won within 1.6 T. Softened at the owner's word ("soften curve"): teach levels 0.40,
  breathers after each Fortress 0.34-0.37, most levels 0.20-0.30, Fortresses 0.17-0.20, hard spikes and the Titan
  0.15-0.18. **Every level winnable** (the owner: "beatable by a perfect bot"): `--sim verify`
  plays greedy three times on each level; `verifyfix` eases the ones it cannot win two in three (enemy and mountain
  together by tens, back up by halves, then the mountain alone back up). Build 30: levels 1-100 baked to the curve (99
  accepted; 81, a breather, kept its last row and is winnable), all 100 won by greedy at full aim after `verifyfix`
  eased 40, 55, 65 and 90 a little (they passed at their slack and lost at full aim: a Fortress's waves come at its
  health's thresholds and the stronger stream brings them together), and the bake now asks for both. Levels 101-600 were
  not touched (the owner: "just bake the 100 levels"). Found on the way: greedy tried 23
  aim points and stepped over the narrow lines between gates (now 45, 16 cm apart: it won 136, 394, 453 and 586 at
  once); "Mind the minus" could leave every column with a −N that kills a 6-a-second stream (now one column never has
  one); the table kept four decimals, so a level at its edge played differently from what the bake measured (now nine
  digits). Open for the balancing of 101-600: the formula's estimate of the stream is far off on many of them (163 had
  1,500 times the enemy greedy can hold), and the finale eased to winnable is a short fight.
- **OVERCHARGE by hand** (the owner: "I'm not sure how overcharge works. My bullets keep pausing for no known reason",
  then "you should have to manually charge a shot, which pauses bullets until you let go"): it banked by itself whenever
  the lantern stood still. Now the CHARGE button over PULSE's (or Shift) is held: the fire stops and charges, three
  seconds at most, its ring filling and "CHARGING 40%" over the lantern, then "FULL: LET GO"; let go, one comet a
  lantern, a quarter stronger, armour-piercing. The bots never charge (the bake does not count on it). Level 14's
  teach layout is "Charge it up".
- **Twin lanterns strapped on** (the owner: "additional lanterns also need a better visual attachment to the main
  one"): each pod's barrel is tied to the barrel inside it (the lantern's, or the pod's nearer the middle) by two brass
  straps a third and two thirds up, an enamel band round the pod's barrel at each, and a glowing conduit carries the
  light from the inner lamp to the pod's (`buildLanternArm`). The showcase picture now has TWIN LANTERN III.
- **Hints at full speed** (the owner: the tool-tip hints slowed the frame rate "not on purpose"): a first-meeting card
  no longer runs the game at 30% for 1.2 s. That slow motion skipped ticks while the picture interpolated on the real
  clock, so the world stood still for frames and jumped (it read as 18 fps). The two slow motions left (a mountain
  stage's hit-stop, the win) now interpolate on their own clock, and a held world (pause) shows its last tick still.
- **TURBO and DRIFT**, power-ups 51 and 52 (the owner: "some power-ups can make bullets 4x speed or 0.5x speed"):
  TURBO's wisps fly four times as fast (electric yellow, long streaks), DRIFT's at half the speed and twice as strong
  (big, soft blue); TURBO opens at 18, DRIFT at 45. Power-ups off the teach levels: FANFIRE 10, PIERCING 16,
  EXPLOSIVE 25, COMET TRAIN 35, NOVA 48. A level picks its orbs by the level each opens at, not the table's order.
- **Gate sounds of their own** (the owner: the music-tied pitch-changing bullet audio was "kind of annoying"): gates
  no longer play the band's notes (a tick, a key click, a thump, a low chime), and no sound moves into the song's key.
- **Bullet-death puffs** (the owner: "missing VFX for bullet destruction for hitting some objects please check
  all"): every shot that dies on anything but an enemy or the mountain (walls, snuffers, lava, strikes, trap gates,
  geodes, mountain moves) leaves sparks, a flash and a ring where it died; one place records them all
  (`removeDeadShots`), and shots spent on enemies, the face or their own splash are marked so they do not.
- **Different levels one after another** (the owner: the first ten "feel very samey"): ten new recipes (GD 12.4); the
  first ten levels are each their own (Funnel, Plus or times, Stagger, Mind the minus, Square it, Sweepers, The vault,
  Algebra, Trap field, The calculator); after them a hash picks a recipe and never the level before's. Hazards come in
  about a third of the levels past ten, boost orbs in about half. Pictures: `captures\gates\sheet_a.png`, `sheet_b.png`.
- **Softer early game**: the lantern fires 6 wisps a second, not 12 (the owner's 0.5×). **A gloom is one shot** (the
  owner: "copy the default enemies hp for glowtide 1 … just one HP"): `U` = `P` (1 in world 1) and the base flow's
  count carries the strength, up to 24 a second (48 in the first ten, where every gloom is now 1 HP), heavier glooms
  only past that; a strength under one shot a gloom shrinks the waves instead. The bake's margin for worlds 1 and 2
  went from 0.40 / 0.32 to 0.90 / 0.60 (greedy must beat enemies that much stronger: the enemy it leaves is weaker).
- **The bake of levels 1-100** (the owner: "just do balancing for the first 100 levels until we have it finalized"):
  100 of 100 accepted in 155 s (the first try rejected 44, a trap field the novice could not thread, and 55, a
  gauntlet whose fixed waves greedy could not beat at any strength: trap fields got narrower traps, and weak enemies
  now come as smaller waves); the first ten again with the 48-a-second flow; baked again after the temporary gates (100
  of 100, 136 s). Build 24 set Titan 60 by hand (u 0.02, h 0.08: `titantune` only asks greedy to win, and its pick
  left the novice winning 1 of 3; its last phase walks DUSKMAW down the lane with twelve skitters); with the spreading
  calculator the bake's own row does better (below). After any bake, check the novice on 60. ENDLESS stage scales
  regenerated. ENDLESS lost a run on stage 1 (a swarm walked a stream down the lane
  before its equations): a stage now sizes its enemy on the stream 40% up the lane, not 60%; eight drafter runs all
  pass stage 20 (they end at 23-37). Levels 101-600 keep their old rows and are not balanced for the new gates.
- **No more festivals** (the owner: "get rid of the geode levels that are meaningless"): each world's locals 5 and 35
  were festivals (no enemy, no mountain, could not be lost; a rain of geodes whose upgrades ended with the level). They
  are sieges now, baked like the rest (`--sim bake --list 5,35,65,...,575`; report `captures\levels\bake_festivals.md`).
  ENDLESS never had them.
- **The wisps' glow looked low-res** (the owner): each wisp's halo was drawn on a card and still bright at its edge, so
  every wisp's light was a box and a stream of them looked pixelated; the halo now fades out before the card's edges
  (`shot.frag`). The flood's light map on the lane went from 64x256 to 128x512 texels (near the camera one texel was
  30-40 px). The wisps are 0.75 times their size (the owner's ask).
- **Power-ups hard to notice** (the owner, on QUICKFIRE): the banner of a power-up taken now has a second line saying
  what it does, two or three words ("+QUICKFIRE II" / "FASTER FIRE RATE"; `upgradeShort` in `content.cpp` holds all
  fifty) and stays 1.8 s; QUICKFIRE turns the stream mint-green (no other effect is that colour), more each rank, with
  longer streaks. `--picture quickfire` shows both.
- **The lantern** (the owner: the main turret should "look a lot better but kind of similar to glowtide 1"; it was "just
  a tad too small"): rebuilt on GLOWTIDE's launcher, about 1.6 times the size: a broad dark disc with a brass rim and,
  on its back half, the core's pips as gold gems that go dark as the core is bitten (GLOWTIDE's ring); a low faceted
  enamel body with lit windows; GLOWTIDE's long thick barrel up the lane, polished brass with two dark bands, its lens
  still at the muzzle (`kMuzzleZ`, the simulation untouched); a small glass lantern behind with GLOWTIDE's glowing
  diamond on top; swept brass wings. Twin lanterns are brass pods beside it, each with its lens at the muzzle; the
  barrels' mounts moved to the new body (`buildLantern`, `buildLanternPod`, `buildPip`; `View::build`).
- **The breaking mountain** (the owner: the pieces that break off look "really glitchy and exploding geometry"): each
  mountain was one skin whose vertices carried the chunk of their nearest Voronoi seed, so a triangle across two chunks
  stretched when one flew off, and the hole showed the hollow inside. Each chunk is now meshed on its own as the
  mountain cut by its cell (`sdfMesh`, `src/gfx/sdf.cpp`): a closed solid, reaching a grid cell past its own cell so
  neighbours overlap along the seams (no gaps where three meet; the crease points are computed the same way from both
  sides). The broken faces are the rock within, darker, veined with the world's crystal light. The whole mountain
  looks as before (compared side by side at 1080x2400 on mountains 1, 11, 41); meshes went from about 4,400 to 14,000
  vertices (28,000 triangles), built in about 40 ms on the PC.
- **The sound** (the owner, after playing the first test build: "all of the audio sounds the same as glowtide 1... we
  need more effort in the audio quality and audio effects"): it was GLOWTIDE 1's synth, pentatonic ladder and world pads
  with the namespace changed. Rebuilt: see "Sound" in the status table and LOOK_AND_SOUND 5 (as built). Renders:
  `glowtide2_headless --render-audio flood|music|titan|worlds|gates|sfx|ui|win|lose --out x.wav`, read with
  `tools\wav_metrics.py` and `tools\spectrogram.py` (the PC stays silent).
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
- The sound, rebuilt after your note (nothing of GLOWTIDE 1's is left): each world has its own song in its own key and
  mode, the band grows with your flood, and every gate your stream passes rings a note of the band's chord in time with
  it. Listen for: too busy at a full flood? the gates' notes too loud or too soft against the music? the bass on your
  phone's speaker? Each part has its own level (`kMusicGain`, `kEffectsGain`, `kGateGain` in `src/audio/mixer.cpp`).
- The mountain's fall: the chunks now break off as solid rock with crystal-veined insides. Still glitchy anywhere?
- Difficulty: the bake sized every level with bots; name any level that felt unfair or dull.
- Upgrades: the worth test now passes 42 of 50 by at least one of its two yardsticks. Lowest: WARD (a heal) and
  FANFIRE (pays on wide gates); highest: TUNGSTEN, COMET, RAILGUN, LIGHTHOUSE, LIGHT KNIGHTS, RALLY. Name any that
  feels useless or a must-pick.
- Devices: checked on the PC's Android emulator (your call, 2026-11-28: an emulator instead of the 12R); see "Checks
  run".
- **The release key** (2026-11-28, your call: "do the signing key automatically for me", the way LIGHTWELL and SQUADRANT
  do): made by `scripts\release-key.ps1 -Generate` (a random password, never printed). It lives in `keys\` on this PC,
  gitignored: `glowtide2-release.keystore` and `glowtide2-release.password.txt`. **Back both up somewhere safe**: a
  build signed with any other key can never update an installed copy. Its certificate's SHA-256:
  `500a413e49bf31a4d95907e9fd6050a6f5201018a41c9109e6440e111e9604eb`. GitHub's release builds sign with it from build 20
  on (the repository's four `G2_*` secrets), so the in-app updater installs each new build over the last, progress
  kept. Builds 1-19 were signed with a key made for each run: a phone holding one must uninstall it once (its progress
  goes with it) and install a signed build.
- **The updater reopens the game** (2026-11-30, your note: "the android updater doesn't seem to successfully re-launch
  the app after an update"; KITTEN SNACKS' fix ported): the checked APK now opens in Android's own installer
  (ACTION_VIEW through `ApkFileProvider`, a tiny read-only provider of `cache/updates`) instead of a PackageInstaller
  session. Android closes the game to replace it and lets no app open itself afterwards; the installer's screen stays
  and ends on "App installed" with **Open**, which brings the game straight back. `ApkInstallReceiver` is gone. Tried
  on the emulator: a release build numbered 33 with the release key, UPDATE, Update, Open: build 34 came up on HOME.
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
