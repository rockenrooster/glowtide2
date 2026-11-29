# GLOWTIDE 2 — Progression design

The owner (2026-11-28): "All the mechanics later in the game need to be cohesive and have progression that makes
sense. I want a lot of care to be put in to the progression design." Then: "More of them should land in the first 100
levels", and "temporary powerups (5-10 secs) … lots and lots … 50x different kinds". This document is the plan every
mechanic, power-up and level follows; `src/sim/levels.cpp` implements it (the calendar, the flags that open each key,
the teach layouts). A change to the progression starts here.

## 1. Principles

1. **Something new every few levels, a big thing every ten.** The first 100 levels bring every core mechanic: a
   headline about every ten levels, a calculator symbol between them, and a new power-up about every second level.
   Levels 101-600 bring each world's **variants**: the same mechanics grown into the world's land (lava bombs, ice
   forks, whirlpool portals, clockwork locks), so later worlds stay fresh without new rules to learn every level.
2. **Teach, practise, twist, test.** A headline's first level shows it alone, safe, in a layout that reads one way.
   The next levels use it with what the player knows; then it meets an older mechanic (the twist); the next Fortress
   uses it under pressure; the world's Titan is the exam.
3. **Never two new things at once.** A headline's teach level brings no new enemy, upgrade or power-up; a new
   power-up never lands on a teach level.
4. **The calculator grows like school maths.** +, −, ×, ÷, then x², √x, LOG, ×π, the riddles (jackpots), x³, x!: one
   symbol at a time, each when the player has the numbers to use it.
5. **One idea per level.** A level has one main idea (its recipe or a headline) and at most one twist. Older
   mechanics rotate back in, about one level in four, never three at once.
6. **Mechanics pull against each other.** Overcharge trades your stream for one comet and the mountain's bombs punish a lantern that stands still; enemy
   gates make a gate a risk; locks ask for an exact number when every other gate asks for more; power-ups pull the
   lantern off its line for a few seconds of something special.
7. **The first ten are the tutorial.** Hand-made, each its own idea, every gloom one shot (1 HP).

## 2. Levels 1-100

| Level | New | Kind |
|---|---|---|
| 1 | × gates (Funnel); the **combo** counts from the first gate (a quiet start: it shows when it grows) | |
| 2 | +N | |
| 3 | rows that stagger | |
| 4 | −N; gates in many sizes, rows in many shapes | |
| 5 | x² | |
| 6 | hazards (bad gates that sweep in); the first power-up | |
| 7 | bonus gates that come and go; walls | |
| 8 | equations | |
| 9 | traps | |
| 10 | the calculator | Fortress |
| **11** | **PULSE**, the active ability: tap with a second finger, a wave of light clears the low lane; it recharges | teach |
| 12 | reservoirs | |
| **14** | **OVERCHARGE**: hold the CHARGE button and your fire stops and charges (three seconds at most); let go and it flies as one comet, a quarter stronger, that pierces armour (the owner, 2026-11-28: "you should have to manually charge a shot, which pauses bullets until you let go") | teach |
| **17** | **FORMULA ROWS**: gates that spell an equation in a row ((x+3), then ², then ÷2); pass them in order for a bonus | teach |
| 18 | √x | |
| **23** | **THE MOUNTAIN FIGHTS BACK**: bombs lobbed at the lantern, a ring where each lands | teach |
| **27** | **LANE SHAPES**: the causeway narrows to a bottleneck and swells to a bulge | teach |
| 28 | LOG | |
| **33** | **FORKED LANE**: an island splits the causeway; the swarm comes down both branches | teach |
| **36** | **MIRROR TILES**: angled panels bounce the stream sideways onto gates a straight line cannot reach | teach |
| 39 | ×π | |
| **43** | **ENEMY GATES**: gates that work on the swarm too; shoot a post to break one | teach |
| **47** | **GATEKEEPERS**: a mini-boss carries a big gate on its back; kill it and the gate drops onto the lane | teach |
| 49 | the riddles: equations nobody can work out (jackpots) | |
| **53** | **PORTALS**: in at one ring, out at the other | teach |
| 57 | foreshadow: one prism | |
| 60 | DUSKMAW, the exam: bombs, overcharge, forks, gatekeepers | Titan |
| 61 | EMBERDEEP: heavy gates | |
| **63** | **PRISM**: the stream split into red (burns), gold (pierces), blue (freezes) | teach |
| **73** | **JUNCTIONS** (intersections; the owner: "portals and intersections may be interesting to add too"): a disc on the lane turns the stream left, straight or right, its arrow turning every few seconds; two can cross their streams in an X with a gate where they meet | teach |
| 77 | x³ | |
| **83** | **TARGET LOCKS**: "=24" opens only for exactly that many shots in a second | teach |
| 93 | x! | |
| 100 | locks and prisms under pressure | Fortress |

The owner's second list (2026-11-28: "All but 4, 5, 6 and 10 plan and implement"): the **combo meter** (each good gate in
a row builds it: the stream glows, damage climbs to ×2; a trap or a bite breaks it), **formula rows**, the **active
ability**, **gatekeepers**, **lane shapes** and **mirror tiles**. Left out: a codex, challenge stars, lantern
cosmetics, daily missions.

The fixed beats (GD 12.3) stay: Fortresses at 10, 20 … 50 of each world, Holdouts 15 and 45, Gauntlets 25 and 55,
the Titan at 60, a new enemy at 1, 8, 16, 26, 38 and an upgrade at 2, 6, 12, 22, 32 of each world. A headline's teach
level moves off any of those it would share (it is never a Fortress or a new enemy's level).

## 3. Power-ups (temporary, 5-10 s)

A power-up is a glowing orb on the lane; the stream breaks it and the lantern has its gift for a few seconds, a
banner and the short line saying what, a ring on the lantern counting down. **Fifty-two kinds**, one new about every second
level from 6, each with a first-meeting card; a level offers one to three, the newest most often.

| # | Power-up | Seconds | What |
|---|---|---|---|
| 1 | RAPID FIRE | 8 | Fire twice as fast |
| 2 | GIANT WISPS | 8 | Shots twice as strong and bigger |
| 3 | TWIN LANTERN | 8 | A second lantern beside yours |
| 4 | FANFIRE | 8 | A fan of five streams |
| 5 | RADIANT | 8 | Every shot heavier |
| 6 | KINDLE | 8 | Multiply gates count one more |
| 7 | WIDE GATES | 8 | Every gate wider |
| 8 | PIERCING | 8 | Shots pass through enemies |
| 9 | BOUNCY | 8 | Shots bounce off the edges |
| 10 | HEAL | — | Three pips back at once |
| 11 | SHIELD | 6 | The core takes no bites |
| 12 | SLOW-MO | 6 | The swarm at a crawl |
| 13 | GOLDEN GATES | 6 | Every gate golden: no harm, twice the good |
| 14 | HOMING | 8 | Shots seek enemies |
| 15 | EXPLOSIVE | 8 | Shots burst on a hit |
| 16 | FROST WISPS | 8 | Hits freeze |
| 17 | EMBER | 8 | Hits burn |
| 18 | CHAIN SPARK | 8 | Hits arc to the next enemy |
| 19 | ACID | 8 | Hits eat armour |
| 20 | STARFALL | 6 | Every shot a star (pierces armour, hits hard) |
| 21 | COMET TRAIN | 8 | Every sixth shot a comet |
| 22 | NO TRAPS | 8 | −, ÷ and traps do no harm |
| 23 | CALC OVERDRIVE | 8 | Calculator gates count every shot twice |
| 24 | PURIFY | 8 | Dividers halve |
| 25 | CHAINLINK | 8 | Gates in a row add power |
| 26 | SHRAPNEL | 8 | Spent shots burst into fragments |
| 27 | MOMENTUM | 8 | Shots grow as they fly |
| 28 | WAVE STREAM | 8 | The stream snakes across the lane |
| 29 | NOVA | 8 | A ring of light round the lantern each second |
| 30 | MAGNET | 6 | The swarm drifts into your line |
| 31 | CANNON | 8 | A cannon on the lantern |
| 32 | TUNGSTEN | 8 | Armour-piercing darts |
| 33 | FROST LANCE | 8 | Ice shards |
| 34 | SCATTERGUN | 8 | Close bursts |
| 35 | GLAIVE | 8 | Discs out and back |
| 36 | ARC CASTER | 8 | Chaining lightning |
| 37 | ROCKET POD | 8 | Seeking rockets |
| 38 | SAWBLADE | 8 | Bouncing blades |
| 39 | RAILGUN | 8 | A beam that splits at gates |
| 40 | MORTAR | 8 | Shells over everything |
| 41 | PLASMA ORB | 8 | Orbs that pull enemies in |
| 42 | METEOR STORM | — | Meteors on the crowds, now |
| 43 | AIRSTRIKE | — | Jets strafe the lane, now |
| 44 | TIDAL SURGE | — | A wave pushes the swarm back, now |
| 45 | BLACK HOLE | — | A singularity on the crowd, now |
| 46 | SENTRY PAIR | 10 | Two turrets on the low lane |
| 47 | DRONE WING | 10 | Drones guard the lantern |
| 48 | LIGHT KNIGHTS | — | Knights charge up the lane, now |
| 49 | OVERDRIVE | 8 | Bursts of triple fire |
| 50 | FRENZY | 5 | Everything at once: fire, power, wide gates |
| 51 | TURBO | 8 | Wisps fly four times as fast (the owner: "some power-ups can make bullets 4x speed or 0.5x speed") |
| 52 | DRIFT | 8 | Wisps float at half speed and hit twice as hard: a wall of light that holds a swarm |

## 4. Levels 101-600: each world's variants

| World | Levels | The world's own | Variants of earlier mechanics |
|---|---|---|---|
| 2 EMBERDEEP | 61-120 | heavy gates | lava bombs leave pools (101); forge comets set the swarm alight (111) |
| 3 FROSTVEIL | 121-180 | mystery and flip gates | ice bombs freeze the lantern a moment (133); crevasse forks, narrow and icy (143); aurora prism, five beams (153) |
| 4 VERDANT HOLLOW | 181-240 | — | overgrown enemy gates whose posts regrow (183); vine portals that close (203); thorn locks (213) |
| 5 STORMCROWN | 241-300 | charging gates | lightning bombs that chain (243); drifting island forks (253); storm prisms (263) |
| 6 SUNKEN REEF | 301-360 | countdown gates | whirlpool portals that pull the stream in (303); tide locks whose number rises and falls (313) |
| 7 PRISM DUNES | 361-420 | — | mirage prisms, decoys among them (363); double prisms (373); sand-glass locks (383) |
| 8 BRASSWORKS | 421-480 | — | clockwork locks with turning numbers (423); gear portals that rotate (433); steam bomb clusters (443) |
| 9 VOIDMARCH | 481-540 | rifts: portals that drift | gravity forks (493); dark locks with hidden numbers (503); two headlines a level |
| 10 GLOOMHEART | 541-600 | everything, corrupted | two-way everywhere; locks that lie |

## 5. How a level picks its ideas

- Its **main idea**: the recipe (GD 12.4) or, in the levels after a headline's teach level, the headline itself (about
  half the levels until the next headline, then one in four).
- At most **one twist**: an older mechanic, the newest most often.
- **Power-ups**: one to three orbs a level from those met, the newest most often; a new one about every second level.
- Sizes and row shapes vary from level 4 everywhere; they are the look, not an idea.

## 6. Difficulty

The owner (2026-11-28): "It's okay to have easy levels. But once we get past the tutorial levels they should become
harder like minimum only beatable while missing 20% or lower of most optimal shots. We may need to design difficulty
progression and easy spots and difficult spots so it flows well and it is always interesting and a challenge at some
points." Before it: "make sure all of the levels are beatable by a perfect bot".

- **Slack** is a level's difficulty: the share of the best play's shots a player can miss and still win. The best play
  is greedy's (the strongest bot: it reads the gates along every line and takes the best); a missed shot is a wisp lost
  as it leaves the lantern, spread evenly (`World::missRate`; `--miss` on the headless tool's run and trace).
  `levelSlack()` in `src/sim/levels.cpp` is the curve.
- **The tutorial (1-10)** stays easy: sized as before (greedy wins with the world's margin, the novice its share).
- **Past it** the bake sizes a level so greedy wins two runs in three while missing the level's slack, with the
  strongest enemy that allows, and within 1.6 T (the strongest enemy otherwise came as a grind); under 0.3 it pushes
  the level to its edge (while greedy still wins missing 15 points more, the enemy grows a step). The mountain: greedy,
  missing nothing, finishes near 0.8 T (missing its slack, about T). The novice no longer has to win past the tutorial.
- **The curve** (softened at the owner's word, 2026-11-28: "soften curve"). Each world tightens from its first level to
  its Titan (DAWNREACH 0.26 to 0.22, EMBERDEEP 0.23 to 0.21, a little lower each world after). Inside it every ten
  levels breathe:

  | Local level, mod 10 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 0 (Fortress) |
  |---|---|---|---|---|---|---|---|---|---|---|
  | Slack | +0.12, a breather | +0.06 | +0.03 | +0.01 | 0 | −0.01 | +0.04, a rest | −0.02 | −0.04 | −0.05 |

  Hard spikes (locals 9, 19, 29, 39, 49, 58) −0.03 more; a headline's teach level at least 0.40 and the level after it
  at least 0.30 (the player must not fail the level that shows something new); a Titan 0.15; never under 0.15. Levels
  11-100: teach levels 0.40, breathers 0.34-0.37, most levels 0.20-0.30, the Fortresses 0.17-0.20, the hard spikes and
  the Titan 0.15-0.18.
- **Every level winnable.** `--sim verify` plays greedy three times on every level at full aim; a level passes when it
  wins two. `--sim verifyfix` eases one that does not: its enemy and its mountain together, ten times a step until
  greedy wins, back up by halves to the strongest that passes, then the mountain alone back up as far as greedy still
  wins (so the fight keeps its length); past the tutorial "wins" means at full aim and with the level's slack missed,
  two in three each (eased at full aim alone, a level sat where only perfect play wins); it writes the table (flag 2).
  All 600 levels were baked to the curve on 2026-11-29 (586 accepted, the rest eased this way); build 34 baked again
  the 60 the bots then played differently (they had learned the late Titans' answers: below) and tuned the Titans
  480, 540 and 600 with `titantune`. The formula's estimate of the stream is far off on many of them (163 had 1,500
  times the enemy greedy could hold), which the balancing pass will meet.
- Power-ups and jackpots are bonuses: the bots do not count on them, so the bake does not size the enemy for them.
- The first ten keep every gloom at 1 HP.

## 7. Teaching

- Each headline, symbol and power-up has a first-meeting card (as gates and enemies do); the game keeps its speed.
- Each headline's teach level has its own layout:
  - Overcharge: a ×3 then a ×5 straight ahead and nothing else to aim at, the CHARGE button glowing: one comet through both.
  - Pulse: a swarm that reaches the low lane on purpose, the button glowing ready.
  - Formula rows: one column of (x+3), ², ÷2 straight ahead; the bonus banner the first time through.
  - Lane shapes: a bottleneck where every gate is in reach, then a bulge with gates at its edges.
  - Mirror tiles: one tile below a gate column no straight line reaches.
  - Gatekeepers: one keeper walking down the middle with a ×10 on its back and room to shoot it.
  - Bombs: slow volleys, long warnings, wide room to step aside.
  - Forked lane: the better gates on the branch the swarm favours less.
  - Enemy gates: one ×2 two-way gate in the middle; the swarm through it doubles; its posts break in seconds.
  - Portals: a wall across the lane with the best gate behind it, a portal pair round it.
  - Prism: three columns of gates the three beams fall into.
  - Junctions: one disc straight ahead, a column of gates on each side it turns the stream into, the best in the
    middle where a second disc's stream crosses.
  - Locks: "=12" at the end of a ×2, ×2 column the stream already makes 12 a second through.
- The bots learn each mechanic as it is built (they dodge bombs, use portals, break enemy gates, read locks), so the
  bake can size levels that use them. Already learned (build 34): stepping out of a shell falling on the lantern,
  charging comets past a NULL that lets no wisp by, keeping a line off a geode they cannot open before it slips by.

## 8. Numbers after 100 (for later)

The owner (2026-11-28): "Make sure gate numbers and multipliers and such scale up as the levels go up after 100.
Pushing limits of number of wisps." Not built yet; the plan:

- **Multipliers climb by world.** Today a world's largest × is 5 (DAWNREACH), 10, 10, 20, 20, 30, 30, 50, 50, 50
  (`WorldDef::maxMul`, from `kMuls` up to ×50; ÷ up to ÷20; heavy up to ×10). After 100 the ceiling keeps rising:
  ×75 and ×100 in worlds 5-6, ×200 in 7-8, ×500 and ×1000 in 9-10, with ÷ and heavy following (÷50, ÷100; heavy ×25,
  ×50); `kMuls` and `kDivs` grow to match, and a level's typical × climbs too, not only its largest.
- **The calculator's numbers grow.** +N and −N scale with the world (+5 at the start, +50 by world 4, +500 by world 9),
  equations' constants likewise (x²+50, (x+20)², 3√x+100), and the buffer's cap of 50 shots a shot (one ×50) rises
  with the largest × so a calculator gate is never weaker than the world's best multiplier.
- **More wisps on screen.** The shot cap is 3,000 (`tune.capS`; the arrays hold `kMaxShots` 3,072, the renderer
  3,200). Raise it by world and by quality tier: 4,000 in worlds 2-3, 6,000 in 4-6, 10,000 in 7-10 on the high tier
  (the low tier keeps 3,000 and turns the excess into power, as now). Before raising it: measure the sim (the
  shot-enemy grid, gates, the face) and the renderer (instancing, the flood's light map) with `--scenario
  bench_flood` on the PC and the emulator and on the 12R when the owner says it is free; shots past what a tier can
  draw are drawn as bigger, brighter wisps (each standing for several).
- **The numbers on screen keep up.** The tide and the pop-ups already read K, M, B, T, Q; past Q the next names
  (and a glow that grows with each new name) so a world-10 stream reads as an event.
- **The bake and ENDLESS follow.** The power unit `P` already grows by world (1 to 1,000); the bake sizes each level
  on the bigger streams, and ENDLESS's stage scales are regenerated after.

## 9. Building order

In batches, each built, tested, pictured and baked (levels 1-100) before it ships:

1. The fifty power-ups.
2. The early layer: the combo meter, PULSE, overcharge, formula rows, and the calculator's pacing (√x 18, LOG 28,
   ×π 39, riddles 49, x³ 77, x! 93), with their cards and teach layouts.
3. The middle layer: the mountain's bombs, lane shapes, the forked lane, mirror tiles.
4. Enemy gates, gatekeepers, portals.
5. Prism, junctions, target locks.
6. Then the variants world by world (BRASSWORKS' junctions become gear switches you shoot to turn; VOIDMARCH's cross
   through rifts) and the numbers after 100 (8).
