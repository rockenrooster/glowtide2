# GLOWTIDE 2 — Progression design

The owner (2026-11-28): "All the mechanics later in the game need to be cohesive and have progression that makes
sense. I want a lot of care to be put in to the progression design." This document is the plan every mechanic and
every level follows; `src/sim/levels.cpp` implements it (the calendar, the flags that open each key, the teach
layouts), and a change to the progression starts here.

## 1. Principles

1. **One world, one headline.** Each world brings one big mechanic, chosen to belong to its land (lava falls in the
   forge, whirlpools pull in the reef, combination locks guard the clockwork city). It arrives at the world's third
   level, after the world's first enemy and first upgrade have had a level each, so it is never one of three new
   things at once.
2. **Teach, practise, twist, test.** A mechanic's first level shows it alone, safe, in a layout that can only be read
   one way. The next few levels use it with the world's basics. Then it meets an older mechanic (the twist). The
   world's Fortresses use it under pressure and its Titan is the exam.
3. **A second, smaller key mid-world.** At local 33 (after the Fortress at 30) each world adds one smaller key: a
   calculator symbol or an existing gate kind, so the middle of a 60-level world has a fresh idea too.
4. **The calculator grows like school maths.** Adding and subtracting, then squares, roots, logarithms, π, cubes,
   factorials, then the riddles nobody can work out (the jackpots). One symbol at a time, each when the player has
   the numbers to use it: a square only pays after something has grown the buffer.
5. **One idea per level.** A level has one main idea (its recipe or the world's headline) and at most one twist. No
   kitchen sinks: older mechanics rotate in, about one level in four, never three at once.
6. **Foreshadowing.** Local 57 of each world shows one gentle sample of the next world's headline, so a new world
   feels like a promise kept.
7. **Tension between mechanics.** Mechanics are paired so they pull against each other: overcharge rewards standing
   still and the mountain's bombs punish it; enemy gates make a gate a risk as well as a reward; locks ask for an
   exact number when every other gate asks for more.
8. **The first ten are the tutorial.** Levels 1-10 are hand-made, each its own idea, every gloom one shot (1 HP).

## 2. The mechanics

| Mechanic | What the player sees | The skill it asks | Pulls against |
|---|---|---|---|
| Multiply, divide, reservoir | ×k, ÷k, +N to pour | Steer through the best line | — |
| The calculator | +N, −N, x², √x, LOG, ×π, x³, x!, equations; each gate counts its shots a second (its buffer) and lets f(x) through | Feed the right gate the right amount | Traps (−N, 1÷x) |
| Hazards, bonus gates, blinkers | Gates that come and go with a countdown | Timing | — |
| Boost orbs | An upgrade for 8 s | Grab it in passing | — |
| **Overcharge** | Hold the lantern still: it banks its fire and glows; move and it looses a comet that bursts at every gate | Stillness against steering | The mountain's bombs |
| **The mountain fights back** | Bombs (lava, then ice, lightning…) lobbed at the lantern, a ring on the lane where each lands | Dodging while aiming | Overcharge |
| **Forked lane** | An island splits the causeway; each branch its own gates; the swarm comes down both | Choosing a route, switching sides | — |
| **Enemy gates** | Gates that also work on the swarm (×2 doubles them); shooting a post breaks the gate | Reading a gate as a risk; breaking it | Every gate's reward |
| **Portals** | Paired rings: in at one, out at the other, past walls or onto unreachable gates | Routing | — |
| **Prism** | A crystal splits the stream into three coloured beams: red burns, blue freezes, gold pierces | Angles; matching colours to enemies | — |
| **Target locks** | A sealed gate shows "=24" and opens only when exactly that many shots reach it in one second; a jackpot behind | Precision: an exact number, not more | Every gate that asks for more |
| Heavy, mystery, flip, charging, countdown (built) | ⬆×k, ?, ×/÷ in turn, a growing ×, a falling × | Power vs count; reading; timing | — |

## 3. World by world

| World | Land | Headline (local 3) | Second key (local 33) | Foreshadow (local 57) | Titan's exam (60) |
|---|---|---|---|---|---|
| 1 DAWNREACH | Causeway over cloud | The calculator: the first ten (×, +, −, x², hazards and boosts, bonus gates, equations, traps, the calculator); √x at 21 | **Overcharge** | One lava volley | Equations with overcharge |
| 2 EMBERDEEP | Bridge over rivers of fire | **The mountain fights back**: lava bombs; heavy gates (built) | LOG; the jackpot equations at 41 | One ice crevasse | Bombs while overcharging |
| 3 FROSTVEIL | Ice-glass under the aurora | **Forked lane**: crevasses split the causeway; mystery and flip gates (built) | ×π | One two-way gate | Forks and flips |
| 4 VERDANT HOLLOW | Roots through a jungle | **Enemy gates**: overgrown gates feed the swarm too; break their posts | x³ | A storm volley | Two-way gates on a fork |
| 5 STORMCROWN | Sky islands in the storm | Charging gates (built); the bombs return as lightning, faster | x! | One whirlpool | Lightning and charging |
| 6 SUNKEN REEF | A drowned causeway | **Portals**: whirlpools; countdown gates (built) | Portals into forks | One prism | Portals past walls |
| 7 PRISM DUNES | Glass dunes, mirages | **Prism** | Prisms into portals | One lock | Prisms against armour and swarms |
| 8 BRASSWORKS | A city of clockwork | **Target locks** | Locks behind portals | One drifting rift | Locks under bombardment |
| 9 VOIDMARCH | A road through the void | Rifts: portals that drift | Two headlines a level | The heart's corruption | Locks, rifts, prisms |
| 10 GLOOMHEART | The heart of the gloom | Everything, corrupted (two-way everywhere) | — | — | The finale |

Why this order: the mechanics that ask the least come first (stillness, dodging, choosing a branch), the ones that ask
for routing and reading later (portals, prisms), and the one that asks for precision last (locks), when the player
has every tool to hit a number. The world-2 bombs arrive straight after the world-1 overcharge so the two pull
against each other while both are fresh.

## 4. Inside a world (local level numbers)

| Local | Beat |
|---|---|
| 1 | The world opens: its first enemy and mountain form; gentle |
| 2 | First upgrade |
| 3 | **The headline, taught alone** (a hand-shaped layout, no new enemy, easy) |
| 4-7 | The headline with the world's basics |
| 8 | Second enemy |
| 9-10 | A hard level, then the first Fortress (the headline under pressure) |
| 11-20 | New form (11), upgrade (12), Holdout (15), enemy (16), Fortress (20); older mechanics rotate back in |
| 21-32 | Form (21), upgrade (22), Gauntlet (25), enemy (26), Fortress (30), form (31), upgrade (32) |
| 33 | **The second key, taught** |
| 34-56 | Both keys, older mechanics, elites (from 30), enemy (38), Fortresses (40, 50), Holdout (45), Gauntlet (55) |
| 57 | Foreshadow: one gentle sample of the next world's headline |
| 58-59 | The run-up |
| 60 | The Titan: the headline's exam |

## 5. How a level picks its ideas

- Its **main idea**: the recipe (GD 12.4), or, in the levels right after a headline's teach level, the headline itself
  (about half the levels from local 4 to 12, then about one in three).
- At most **one twist**: an older mechanic, drawn from the ones the player has met, the newest most often.
- **Rotation of older mechanics**: each appears in about one level in four of later worlds; never two headlines of
  earlier worlds in one level until VOIDMARCH (which pairs them on purpose).
- Sizes and row shapes (thin and fat gates, zig-zag, brick, chevron) vary from level 4 everywhere; they are the look,
  not an idea.

## 6. Difficulty

- The bake sizes each level so greedy wins with the world's margin and the novice wins its share (GD 12.6). A teach
  level is baked with twice the margin: the player must not fail the level that shows them something new.
- Hard spikes every 8-12 levels (as built), never on a teach level or the level after it.
- The first ten keep every gloom at 1 HP.

## 7. Teaching

- Each headline and second key has a first-meeting card ("NEW: OVERCHARGE / HOLD STILL TO BANK YOUR FIRE"), shown at
  the start of its teach level at 30% speed (as the gate cards are).
- Each teach level has its own layout:
  - Overcharge: a ×5 straight ahead and nothing else to aim at, so standing still is natural.
  - Bombs: slow volleys with long warnings and wide room to step aside.
  - Forked lane: the better gates on the branch the swarm favours less.
  - Enemy gates: one ×2 two-way gate in the middle; the swarm through it doubles; its posts break in a few seconds.
  - Portals: a wall across the lane with the best gate behind it; one portal pair round it.
  - Prism: three columns of gates the three beams fall into.
  - Locks: a "=12" lock at the end of a single ×2, ×2 column the stream already makes 12 a second through.
- The bots learn each mechanic as it is built (they dodge bombs, use portals, break enemy gates, aim for a lock's
  number), so the bake can size levels that use them.

## 8. Building order

In the calendar's order, each built, tested and pictured before the next: overcharge, the mountain's bombs, forked
lane, enemy gates, the storm's lightning, portals, prism, target locks, rifts; then the calendar's flags (√x to
world 1 local 21, LOG world 2, π world 3, x³ world 4, x! world 5, jackpots world 2 local 41), the cards, the teach
layouts, the foreshadows, and a bake of the levels the owner plays.
