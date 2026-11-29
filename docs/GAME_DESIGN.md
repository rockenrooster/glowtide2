# GLOWTIDE 2 — Game Design

What the game is, as rules and numbers. Every number is a starting value and a tweakable (`--set name=value`, TS
2); the bots, the bake and the owner's play override it, logged in `PROGRESS.md`. Section numbers are referenced from
the other docs: keep them stable. "G1" means GLOWTIDE (`..\Glowtide\docs\GAME_DESIGN.md` and `VARIETY_DESIGN.md`),
whose rules this game starts from; "CT" is `CONTENT.md`.

---

## 1. Feel target

GLOWTIDE's eight points still hold (one thumb, a stream not shots, multiplication you can watch, numbers everywhere,
two crowds and a front line, the flood wins, a choice every two seconds, no friction). GLOWTIDE 2 adds:

1. **Scale you can feel.** A ×50 gate turns one spark into a burst of fifty; by the last world the tide reads in
   millions and the mountain's number in billions. The screen fills; it never stops reading.
2. **Every upgrade changes how the stream plays**, not only how much it does: cannonballs carpet a crowd, tungsten
   darts punch through armour, rockets chase flyers, a railgun beam splits at a gate into a fan, a turret guards the
   low lane. Picking up an upgrade is visible on the lantern itself (a barrel bolts on, a tower rises).
3. **Every enemy asks a question.** Armour asks for heavy shots, void creatures for many light ones, shields for
   angles, flyers for things that reach the air, saboteurs for a quick answer at a gate. The upgrades are the answers.
4. **The mountain is the show.** It fights back, cracks, sheds chunks at each quarter and comes down in a slow-motion
   collapse with dawn breaking over the land.
5. **Simple to hold, deep to master.** One verb (aim the stream); everything else is automatic.

---

## 2. One level, second by second (a world-4 Siege)

| Time | What happens |
|---|---|
| before | The lane: lantern at the bottom, gate rows up the causeway, the mountain filling the top of the screen with its health number. `HOLD AND DRAG` pulses. Nothing moves until the touch |
| touch | The level starts; the lantern pours 6 wisps a second where the thumb aims. It starts bare: every upgrade is won inside the level (section 10). Glooms leave the mountain 1.5 s later |
| +1 s | The stream reaches ×4, then a heavy ×3 gate: four times as many wisps, each three times as strong |
| +3 s | A geode drifts down the left edge, health 2.4K. The best gates are on the right. Cracking it costs the flood for two seconds |
| +5 s | The flood pins the front line high. A banner: `WAVE 1 · SHELLBACKS ×12`. Armoured beetles shrug off light wisps (sparks); the heavy gate's line cracks them |
| +8 s | The geode opens: CANNON. A barrel bolts onto the lantern; cannonballs arc up the lane and through the ×4 gate as four |
| +15 s | The mountain's turret nest fires bolts at the stream. Destroying the nest is optional and costs a few seconds |
| +20 s | Mountain at 75%: a chunk breaks off, rolls down the lane as an upgrade cache (Vine Creeper wave right behind it) |
| +35 s | 25%: the mountain cracks open; slow motion; the last push |
| +40 s | Zero: slow-motion collapse, dust, a shock ring, every enemy pops, dawn sweeps the land. CLEARED, stars, MVP upgrade, NEXT |
| or | The front line came down the lane; enemies reach the lantern; its ten pips go out. SNUFFED OUT, a one-line tip, RETRY |

---

## 3. Lane and camera

World units are metres; `+x` right, `+z` up the lane away from the player.

| Thing | Value |
|---|---|
| Lane | `x` from −5 to +5 (`HW` 5.0), `z` from 0 to `LEN`; `LEN` 36 to 50 by level class (12.4) |
| Lantern rail | `z` 0.2, `x` within ±4.4 (shrinks with more lanterns, 10.5); muzzle at `z` 1.0 |
| Core line | `z` 0.8: an enemy that reaches it bites the core (11) |
| Gate rows | From `z` 8 to `LEN` − 10, rows 5 to 8 apart, 3 to 6 rows |
| Mountain face | `z` = `LEN`, the full lane width; parts sit in slots across it (9.2). The mountain itself rises far beyond the lane end, 20 to 40 m tall, filling the top quarter of the screen |
| Tower sockets | Four low (`x` ±4.6, `z` 2.5 and 5.5) from the start; two mid (`x` ±4.7, `z` 0.45 `LEN`) from world 5 |
| Edges | Solid for ground units: they slide along them |

The whole lane is always on screen (G1's rule: aiming needs it). The camera sits above and behind the lantern looking
up the lane: the lane is a trapezoid, about 85% of the screen's width at the lantern and 35% at the mountain. The
camera may push in, shake and slow down for moments (16), and always returns. TS 5.10 fits it to every lane length
and aspect ratio from 9:22 to 3:4.

---

## 4. Controls and the stream

### 4.1 Controls

G1 4 unchanged: hold anywhere to pour; relative drag to aim (gain 1.15, 40 ms smoothing); one finger owns the
gesture; the first touch starts the level and already fires; AUTO-FIRE setting; Android back: play → pause → resume.
Desktop: mouse held = finger, A/D or arrows move, Space fires, P pause, Esc back.

### 4.2 Firing

The lantern fires `FIRE_RATE` = 6 wisps a second (12 until the owner halved it on 2026-11-28: "less intense in early
game") from one shot counter (G1 5.2: a press fires at once, tapping never
beats holding). A wisp leaves at (`aimX` ± 0.07, 1.0) at `WISP_SPEED` = 9 m/s straight up the lane, power 1.
Barrels (10.2) fire their own ammunition from the same muzzle on their own counters while the finger is down.

### 4.3 Shots, power and caps

Every player projectile is a **shot**: position, velocity, **power** (a 64-bit whole number, at least 1), kind, and
flags from the kind and the charms (pierce left, burn, chill, and so on). Power is what a shot can give before it is
spent (section 7).

At most `CAP_S` = 3,000 shots exist (P1 confirms by measurement; one number for every device and tier), 64 of them
reserved for firing. Past the cap the flood grows in power instead of number, exactly as G1 5.3: a gate that cannot
create clones adds their power to the shot that passed; a shot with no room joins the most recent shot of its kind.
Nothing is lost at the cap. Enemies: `CAP_E` = 1,200, the same rule for spawns.

A shot's size and glow show its power by tier: 1-9, 10-99, 100-999, 1K-9.9K, 10K+ (five tiers; the art lead draws
them, LS 4.2). The **tide** is the sum of the power of all shots on the lane: the HUD counter.

### 4.4 Numbers on screen

Below 10,000: exact with a thin space (9 999). Then three significant figures with a suffix: 12.3K, 456K, 7.89M,
1.20B, 3.45T. Health counts down smoothly (the shown number eases to the true one over 150 ms).

---

## 5. Gates

A gate is an opening across part of the lane at one `z`: centre `cx`, half-width `hw`, kind, factor. Only the
player's shots use gates; enemies walk through them (except saboteurs, 8.3). A shot passes a gate once (one bit a
gate, inherited by clones; G1 5.4's crossing test). Beams (railgun) split at gates (CT 2, U31).

### 5.1 Kinds

| Kind | Label | Rule | Factors | From |
|---|---|---|---|---|
| Multiply | ×k | The shot becomes `k` shots of the same power (clones beyond the cap become power: 4.3). Total power × `k` | 2 3 4 5 6 8 10 12 15 20 25 30 40 50 | Level 1 (×2-×5), ×10 in world 2, ×20 world 4, ×30 world 6, ×50 world 8 |
| Divide | ÷k | G1's carry rule: exactly one `k`-th of the power passes, the rest is snuffed | 2 3 4 5 8 10 15 20 | ÷2-÷3 level 3, ÷5 world 2, ÷10 world 4, ÷20 world 7 |
| Heavy | ⬆×k (gold) | Power × `k`, count unchanged: heavier shots, not more. The answer to armour, shields and absorbers | 2 3 5 10 | World 2 |
| Reservoir | +N (green) | A bank of `N` wisps that pours out (60 a second, aimed up the lane at the gate's `x`) while the stream touches it, until empty; then the gate is gone | 50 to 5,000 × the level's power unit | World 1 (level 12) |
| Mystery | ? (violet) | Shows its true kind and factor the first time a shot passes (any of the above, weighted by the level's recipe) | — | World 3 |
| Flip | ×k / ÷k | Alternates between ×k and ÷k every 3 s, with a 0.5 s warning flicker | k 2-10 | World 3 |
| Charging | ×2 → ×k | Starts ×2; every 40 × (level power unit) of power through it raises it by 1, up to `k`; drops back 1 a second when unfed | k 10-50 | World 5 |
| Countdown | ×k ↓ | Starts ×k; every 100 shots through it lowers it by 1, down to ×2 | k 20-50 | World 6 |

**The calculator's keys** (the owner, 2026-11-28: "addition subtraction, powers, logs, square roots, pi … even algebra
gates"). A calculator gate keeps a **buffer**: the shots it has taken this second are its x (the owner: "x²/2 never
passes any amount of bullets … change x to the buffer amount"). The k-th shot of the second brings f(k) - f(k-1)
shots, fanned out as a multiplier's clones are (the owner: "they should spread the bullets just like the multiply
gates do"), or none (it is absorbed); so a second's total is f(x): six a second through -2 is four, through x²÷2
eighteen, through x² thirty-six, and through +3 nine. A shot brings at most 50 (the biggest multiplier; past it the sum
is only shown: squares of a dense stream had sized level 10's mountain at eleven billion). Every shot keeps its power.
The gate shows its buffer: its glass fills like a tank over the second (a rippling bright surface, rising bubbles,
whitening near the top, empty when the next second starts), "x=5" sits in the glass, the running f(x) floats up a few
times a second, and a shot it absorbs sparks into the tank. Labels use a lowercase x; equations are drawn smaller;
every label shrinks to fit its gate.

**Sizes and row shapes** (the owner: "make gates lots of different sizes and even stagger alternate them"): from level
4 each level draws its gates' sizes (as built; mixed from tiny to huge, ×0.55-×1.8; thin and fat in turn along each
row) and its rows' shape (flat; zig-zag; bricks, every other row shifted; chevrons). A gate with a wall just below keeps
its size; neighbours that come to touch share the room.

| Kind | Label | Rule | Colour | From (campaign level) |
|---|---|---|---|---|
| Plus | +k | r + k | lime | 2 |
| Minus | −k | r − k; a shot at 0 is snuffed | orange | 4 |
| Power | x² x³ | r² or r³ | blue | 5 (x³ from 40) |
| Equation | x²+1, (x+1)², √(x+8), πx², x!-x, (x+3)! … | One of 25 sums built from the keys above (`kFormula` in `world.cpp`): good ones, ones that turn on the shot's size, traps that snuff a fresh or a strong shot (x²-x, 1÷x, x÷π), and jackpots ((x²)², (x³)², (x+2)!, (x+3)!, (2x)!, (x!)²). Only sums whose symbols are open appear. Sprinkled in place of 10% of multiply gates from level 8, as traps, and whole rows in the Algebra recipe. The owner (2026-11-28): "×2 is the same as 2x", so no plain kx+b; "some are allowed to be crazy OP because most people won't even know what the equations equal": the bots and the sizing treat a jackpot as unknown (×1), so it stays a bonus | periwinkle | 8 |
| Root | √x | ⌊√r⌋ | red | 9 |
| Log | LOG | r's digit count (12,345 → 5) | coral | 9 |
| Pi | ×π | three shots, each ×355/339 (×π in all) | aqua | 12 |
| Factorial | x! | r! (r capped at 20) | white | 45 |

GOLDEN TOUCH on a calculator gate: no harm, twice the good. The bots and the level sizing read a line in lane order
with one model (`gateModel`: count × per-shot power). A raising gate (x², x!, an equation) makes a shot at most
1,000,000 units (`kMaxShotUnits`): chained squares otherwise reach the integers' end in a few rows, and no mountain the
bake can size survives one such shot.

**Temporary gates** (the owner: "some of those gates can be temporary too"; `Gate::t0/t1/cycle`): a gate there from
`t0` for `t1 - t0` seconds, and with a `cycle` back every `cycle` seconds. **Hazards**: a bad gate (÷, minus or a
trap equation) that sweeps across the lane for 7 s, a third of them coming back (a zap when one comes), from level 6.
**Bonus gates**: an equation (now and then a jackpot), a big +N or a big multiplier between two rows for 6-9 s, still
or sliding, some coming back (a bright bell), in about half the levels from 7 (the hand-made 7 and 10 show one).
**Blinkers**: one of the rows' gates that blinks in and out all level (4-7 s there, 3-5 s gone), in about a third of
the levels past ten. Every temporary gate counts down the seconds of its visit under its label (red on a bad one,
aqua on a good one, white on an equation, which never tells); the sizing leaves them out. The calculator's gates
show their answer: a shot's new power floats up from the gate a few times a second ("4" after +3, "16" after x², a
red "0" when a trap snuffs it), and a wisp swells with every doubling of its power. **Power-ups** (the owner: "temporary powerups (5-10 secs) … 50x different kinds"): an orb on the lane in its own
colour with its name; broken, the lantern has its gift for 5-10 s (or at once: a heal, a strike), a banner with its
line, its name over the lantern counting down. Fifty kinds (`kPowerUpDefs` in `content.cpp`; PROGRESSION 3 lists
them): about half lend an upgrade for their seconds (a barrel joins the rack, a strike or a charge comes at once, a
sentry pair stands ten seconds), the rest are their own (RAPID FIRE, GIANT WISPS, SHIELD, SLOW-MO, GOLDEN GATES,
HOMING, EXPLOSIVE, FROST, CHAIN SPARK, ACID, STARFALL, COMET TRAIN, NO TRAPS, CALC OVERDRIVE, WAVE STREAM, NOVA,
MAGNET, HEAL, FRENZY). One new about every second level from level 6, each with a card the first time; a level offers
one to three, the newest most often. The bots do not chase them: a bonus the bake does not size for.

Movement (G1's, any kind): sliding (eased triangle wave), hopper (jumps between two places), breathing (half-width
swings). A gate never has two movements.

### 5.2 Width and fan

- Half-width falls with the factor: ×2-×5 1.4-1.8 m; ×6-×15 1.2-1.5; ×20-×50 0.9-1.2. Divide gates are wide (1.6-2.4):
  danger is easy to touch. Heavy gates 1.1-1.4. Reservoirs 1.6.
- Clones get a sideways push `FAN(k)` = min(0.9 + 0.5 `k`, 5.0) m/s that dies away in 0.5 s, spread evenly over the
  group with a little noise (G1 5.4, capped so ×50 bursts into a ring rather than off the lane). For `k` ≥ 10 the
  clones are placed on a ring 0.3 m round the parent first: the burst the owner will see.

### 5.3 Rules for layouts

At least one × gate a straight stream can reach from some lantern position (G1's rule); no object overlaps another;
gaps between solids at least 1.2 m; a ÷10 or worse never sits on the only line to a ×20 or better (a trap must be
avoidable); labels never overlap on screen at the level's camera (the layout lint, TS 11).

---

## 6. Other lane objects

G1's, kept: **barriers** (a wall with health across part of the lane; shots give it power, it breaks at zero;
enemies pass), **bumpers** (solid pillars), **snuffers** (patrolling orbs that erase shots), **sliding walls**,
**side doors** (emitters on the lane edges), **currents** (stretches that push shots sideways), **portal pairs**.
New: **geodes** (10.1), **armory rings** (10.1), **hazard pools** left by enemies and mountains (lava, acid, frost:
each a circle with a rule and a life, 7.3).

---

## 7. Damage

One model for everything. It extends G1's: a shot gives up to its power to what it touches.

### 7.1 A hit

When a shot touches an enemy, a mountain part, a barrier or a geode (each has **health**):

1. **Effects first**: if the target has a shield or bubble (7.2) facing the shot, the shield takes the hit instead.
2. **Armour** `A` (enemies only): a shot with power ≤ `A` bounces (sparks, a ping) and is spent; otherwise the hit's
   power is reduced by `A`. Armour-piercing shots (tungsten, railgun, a few others: CT) ignore `A`.
3. **Damage** `d` = min(the shot's power after armour, the target's health). The target loses `d`; the shot loses
   `d` + `A` (pierce lowers that: CT per kind). A shot at zero is spent; a shot with power left carries on (so a heavy
   shot is a piercing shot, as in G1).
4. **On-hit flags** apply: burn, chill, acid, chain, and so on (CT 2's charms and barrels).
5. **Splash** (cannon, mortar, meteors, blast core): every enemy within the radius takes the splash's power, armour
   applied to each, shields facing the blast ignored (it comes from above). Splash spends nothing extra.

Enemies clash with shots once per tick each (G1). A shot can damage at most one target a tick except splash and
chains.

### 7.2 Traits that change a hit

| Trait | Rule |
|---|---|
| Armour `A` | 7.1 step 2 |
| Front shield | A plate with its own health in front (the lantern's side, 120° arc). Hits from that arc go to the plate; side hits (ricochets, saws, chains), lobs from above (mortar) and splash go past it |
| Bubble | A sphere (radius 2-4 m) with its own health round one or more enemies; shots stop at its surface until it breaks; splash centred inside counts |
| Air | A flyer is above the stream: ground shots (wisps, cannon, saws, glaives, mines, spikes) pass under it except while it **swoops** (low, 40% of the time, telegraphed by its shadow growing) or crosses the bottom 6 m of the lane. Air-capable kinds hit it any time (CT marks them `AIR`) |
| Leap | Mid-leap (0.6 s arcs) the enemy counts as air |
| Burrow | Under the lane: nothing touches it but mines and splash on the tile where it surfaces; shows as a moving ripple |
| Phase | Intangible for half of a 3 s cycle (translucent); only splash, chains, auras and towers' beams hit it then |
| Stealth | Not drawn and not targeted by towers or homing shots until within 10 m of the lantern or lit (LIGHTHOUSE); the stream still hits it |
| Absorb `T` | Shots with power ≤ `T` heal it by their power instead of damaging it; heavier shots hurt it normally |
| Null | Every shot that touches it is spent whatever its power and deals 1 hit: health is counted in hits. Many light shots beat it; heavy shots are wasted (the mirror of armour) |
| Reflect | Hits on its front face send `r`% of the shots back down the lane as enemy glooms of power 1 (×U); side and top hits are not reflected |
| Regen | Heals `g`% of its health a second unless burned, corroded or hit in the last 1.5 s |
| Immune | To slow, knockback, burn or chain, as listed per kind |

### 7.3 Effects over time

| Effect | Rule |
|---|---|
| Burn | Loses 20% of the burning hit's power a second for 3 s (refreshes, does not stack); a burning enemy that dies lights its neighbours within 1 m |
| Chill | −35% speed for 2 s; three chills within 2 s freeze it for 1.5 s (stops; takes ×2 damage) |
| Acid | Armour −1 a hit (down to 0) for the rest of its life; 1 × the hit's power a second for 4 s |
| Knockback | Pushed up the lane by the stated distance over 0.3 s (not past the mountain's foot) |
| Pools | A circle with a life: lava (erases shots that cross it), acid (corrodes enemies), frost (chills shots: −40% speed), tar (slows enemies). Drawn on the lane's decal layer |

### 7.4 The level's units

Three numbers per level, set by the bake (12.6), make towers, powers and enemies scale with the level without
special cases:

- `U`, the **health unit**: an enemy's health is its kind's factor × `U`. A gloom is one shot (`U` = `P`; in world 1
  1 HP, as in G1: the owner, 2026-11-28) and the base flow's count carries the bake's strength, up to 24 glooms a
  second (48 in the first ten levels, so every gloom there is 1 HP; G1's level 9 sent 43); past that they grow heavier
  instead of crowding the lane (G1 merged them at its cap). A strength under one shot a gloom shrinks the waves
  instead (down to a fifth).
- `P`, the **power unit**: the power of fired shots and the damage of towers, powers and allies are their kind's
  factors × `P`. In world 1 `P` = 1 (a wisp has power 1, as in G1); it grows as gate chains grow, so the stream's
  arithmetic stays readable.
- `H`, the mountain's health.

---

## 8. Enemies

### 8.1 Kinds and verbs

An enemy kind is a row (CT 3): health factor, armour, speed, size, bite (core pips taken when it reaches the core
line), traits (7.2), immunities, and up to two **verbs** with numbers. About fifteen verbs cover the fifty kinds:

| Verb | What it does |
|---|---|
| walk | Down the lane at its speed, drifting toward the lantern's `x` at up to 0.8 m/s (G1's homing) |
| run | Walk, faster, in packs |
| charge | Walk slowly; every few seconds dash a set distance |
| leap | Jump forward in arcs (air while in the air) |
| fly | Over everything, swooping; some dive at the lantern or towers |
| burrow | Travel under the lane; surface near the lantern |
| blink | Teleport forward a set distance every few seconds |
| shoot | Stop at a set depth and fire projectiles at the lantern, towers or the stream (each projectile erases shots it touches or damages what it hits) |
| support | Heal, shield (bubble) or buff (armour, speed) enemies in a radius |
| summon | Spawn other enemies on a timer |
| split | On death become `n` smaller ones (with a generation limit) |
| sabotage | Go to a gate and corrupt it (× becomes ÷2), jam it (closed) or eat it (gone), while alive |
| field | Carry an aura that does something to shots: pull them (lure), push them (wind), weaken them (darkness), slow them (frost), turn them into glooms (corruption) |
| hunt | Go for towers, allies or the lantern rather than down the lane's middle |
| carry | Carry a geode; drop its upgrade when killed |

### 8.2 Waves and the base flow

The mountain sends a **base flow** of its world's basic enemies shaped by a **plan** (G1 VD 5: steady, pulse,
pincer, late surge, early rush, flank, brute line, runner packs; a constant average the bake sizes), and **waves**:
named groups of one or two kinds at set times or at the mountain's thresholds. A wave shows a banner a second before it
leaves (`WAVE 2 · SHELLBACKS ×12`) with a horn. A level has 1 to 4 waves; Fortresses and Titans more. Waves come
from the mountain's caves, side doors, rifts (world 9), drop barges (world 5) or burrow holes.

### 8.3 Saboteurs and gates

Saboteur verbs (8.1) make the lane itself the fight. A corrupted gate shows a creeping dark frame and its new label;
it heals the moment the saboteur dies. At most two gates are sabotaged at once; the gate the stream uses most is
their target, so the answer is to kill them where they stand (the stream already passes there) or to change lines.

### 8.4 Elites

From a world's level 30 on, any kind can come as an **elite**: a gold rim, health ×3, one extra trait from a short
list (armour +2, regen 3%, swift ×1.4, shielded, splitting). Elites multiply variety without new art; the Armory
lists elite traits once met.

### 8.5 Bites and the core

The core has 10 pips. An enemy at the core line takes its bite (1 to 5; a Titan's minions 3; THE DREAD 10) and is
gone. Ranged enemies hit towers (each has 3 to 8 pips; a destroyed tower rebuilds in 12 s with half its pips) or the
lantern (its pips are the core's).

---

## 9. Mountains

### 9.1 The core and the goal

A mountain has the level's health `H` (the big number at the top of the HUD). A shot that reaches `z` ≥ `LEN` − 0.3
hits the part in its slot (9.2) or, with no living part there, the core: it gives its power and is gone. In the last
7 m wisps steer toward living targets at up to 3 m/s sideways (G1's funnel, generalized). At zero the mountain
falls: the level is won.

### 9.2 Parts

A mountain is a kit of parts in up to five slots across its face (left, centre-left, centre, centre-right, right)
and on its slopes: **caves** (emitters), **nests** (turrets that fire at the stream or towers), **pylons** (shield or
bubble generators), **vents** (lava, steam, spores), **totems** (buffs), **barrels** (a cannon aimed at the lantern),
**gears**, **mirrors**, **docks**. Each part has its own health (a share of `H`, 3-12%), shows its number when hit,
and stops its job when destroyed. Destroying parts is a choice: it costs damage on the core now and saves the stream
later. A part's health does not count toward `H` (the core's number is the goal).

### 9.3 Thresholds

At 75%, 50% and 25% of `H` a mountain **cracks**: a chunk falls away (view), the camera kicks, and the mountain's
script may fire a **move** (its verb, CT 4: an eruption, a wave, a shield, a walk forward, a rebuild) and may drop an
upgrade cache that rolls down the lane (10.1). Each crack makes it look more broken (cracks glow brighter, parts hang
loose): the picture is the progress bar.

### 9.4 Mountain verbs

About fifteen verbs, in CT 4's rows with their numbers: emit; turret fire; strike (telegraphed circles on the lane
where something lands: lava bombs, lightning, steam shells, avalanches); field (a band of the lane that slows,
pushes, darkens, nulls or converts shots); shield (rotating ring with gaps, bubble, facets, mirrored faces); barrier
(grows walls across the lane); gate magic (projects ÷ gates, disables or corrupts gates); move (walks toward the
lantern, drifts sideways, swaps with a twin); regen and repair; haste (speeds enemies); summon elites; inhale and
exhale (pulls the stream in for double damage, then blows it back). Each mountain uses one to three.

### 9.5 Titans

A world's last level (and every fifth ENDLESS stage) is its Titan: a mountain with a name, three phases split at 66%
and 33%, each phase adding a verb, a longer target time (2-3 minutes), its own music variant, and an entrance (the
camera rises to show it whole, then settles). CT 4 lists the ten.

### 9.6 The fall

At zero: 0.6 s at 25% speed; the camera pushes in; the mountain breaks along its chunk seams and falls (TS 5.7);
every enemy on the lane pops into light in a wave down from the top; dust and a shock ring; dawn light sweeps
across the sky and the land; the flood pours into the ruins; then CLEARED. Titans add a second, longer beat.

---

## 10. Upgrades

The fifty are CT 2. Upgrades last for the level they are won in (G1's rule): every level starts bare, so every level
is its own small build. In ENDLESS they last the whole run (13).

### 10.1 How they are won

| Source | Rule | From |
|---|---|---|
| **Geode** | G1 VD 2's crystal: drifts down the lane with a health number and one upgrade's icon; shots give it power; at zero it opens and its upgrade applies at once. Variants kept: plain, shielded, choice pair (open one, the other dissolves), vault (anchored behind a wall), runners (three small fast ones) | Level 2 |
| **Armory ring** | A ring standing on the lane with an upgrade's icon and a charge number. Shots that pass through it charge it by their power without being spent; full, it gives its upgrade and vanishes. It costs position, not power: it stands off the best line | World 1, level 14 |
| **Carrier** | An enemy carrying a geode on its back (CT 3, E05); killing it gives the upgrade at once. Killing it high up the lane is cheap; it gets dearer as it walks down | World 1, level 38 (E05's first level) |
| **Cache** | A mountain's crack (9.3) drops a geode that rolls down the lane | Fortresses and Titans; some Sieges |

G1 VD 2.3's rules stay true and are checked by the bake: power spent on an upgrade is power not delivered; an
upgrade gets dearer as it comes down the lane; the front line is in the way; at least half of a level's upgrades are
off the best line; early is worth more.

### 10.2 Families, slots and ranks

| Family | What it is | Where it goes | Limit |
|---|---|---|---|
| LANTERN | Changes the lantern's fire | The lantern | Ranks |
| BARREL | A second kind of ammunition fired with the stream; **its shots use gates** (a cannonball through ×20 is twenty cannonballs) | Bolts onto the lantern | 4 kinds at once |
| TOWER | A turret or emplacement that fights on its own; its shots do **not** use gates; damage in `P` (7.4) | The next free tower socket (3), or the lane for walls and mines | Sockets |
| ALLY | A unit that fights beside the stream | Spawns at the lantern | 2 kinds |
| CHARM | Changes every shot you fire (wisps and barrels) | — | Ranks |
| GATECRAFT | Changes the lane's gates | — | Ranks |
| POWER | A strike that comes on its own timer | — | Ranks |
| BLESSING | Instant, once | — | — |

Winning an upgrade you already hold raises its **rank** (I → II → III in the campaign, up to V in ENDLESS); CT 2
gives each rank's numbers. Nothing asks the player to choose a socket or a target: placement and targeting are
automatic, so the thumb only aims.

### 10.3 A level's pool

The level's recipe (12.4) offers 1 to 6 upgrades (more in later worlds), from those unlocked, with the world's five
newest weighted up. A pool never offers a BARREL kind that would be the fifth. The **worth budget** (G1 VD 9.3,
extended): the product of the expected worth of a level's lasting upgrades stays under 2.0 in world 1, rising to 4.0
in world 10. Each world introduces its five upgrades on its calendar (12.3) with a card (14.4).

### 10.4 Every upgrade must matter (the owner's rule)

"None are to be useless, they must effectively be able to help clear levels and waves just like adding a turret."
This is a contract measured by the bake (12.6, the worth test): SENTRY TURRET (U03) is the yardstick; every upgrade
must reach at least 0.7 of its average gain, and win its own niche. CT 2 names each upgrade's niche.

### 10.5 Lanterns and the rail

With `n` lanterns they stand 0.9 m apart centred on the aim point; the aim range shrinks so none leaves the rail:
`|x|` ≤ 4.4 − 0.45 (`n` − 1). Only the first carries the pips. Barrels mount on the first lantern and fire from its
muzzle.

---

## 11. Core, winning, losing, stars

- Checked every tick after damage: mountain at zero → **win** (even if the core fell in the same tick); else core at
  zero, or a walking mountain at its line (CT 4) → **lose**. Holdout: the clock reaches its end with the core above
  zero → win.
- **Stars** for speed (G1): ★ win, ★★ within 1.3 `T`, ★★★ within `T`, `T` the level's target time. A **crown** for a
  win with all ten pips. Best kept per level; stars and crowns unlock nothing but their own shine on the map.
- After 1.5 `T` the enemy's flow ramps (G1 5.9's pressure ramp) so a stalled level is decided by about 3 `T`.
- The result screen: stars, crown, time, the highest tide, damage dealt, the **MVP upgrade** (the one that dealt the
  most damage this level, with its number).
- The lose screen names the enemy that took the most pips and its counters, in one line.

---

## 12. Levels

### 12.1 Kinds

| Kind | Goal | Where |
|---|---|---|
| Siege | Bring the mountain down | Most levels |
| Fortress | A bigger mountain with a three-move script at its thresholds and more waves | Each world's levels 10, 20, 30, 40, 50 |
| Titan | The world's named boss mountain (9.5) | Each world's level 60 |
| Holdout | Survive until dawn (40-60 s); the mountain cannot be hurt; waves grow | Local levels 15 and 45 |
| Gauntlet | No mountain: clear 4 to 6 waves | Local levels 25 and 55 |
| ~~Festival~~ | Removed 2026-11-28 (the owner: "the geode levels that are meaningless"): it had no enemy, could not be lost, and its upgrade rain ended with the level. Locals 5 and 35 are Sieges | (none) |

No kind other than Siege twice in a row (G1).

### 12.2 Worlds

Ten worlds of sixty levels (CT 6): each has its land, sky, weather, palette, music, five enemies, five upgrades and
five mountains (four forms and its Titan). From level 601 the game replays 61-600 mirrored left to right with the
next world's dressing (G1 VD 16's rule), so play never stops.

### 12.3 A world's calendar (local level numbers 1-60)

| What | When |
|---|---|
| New enemies | Local 1, 8, 16, 26, 38 (each then featured for three levels) |
| New upgrades | Local 2, 6, 12, 22, 32 (offered in at least the next three levels) |
| New mountain forms | Local 1, 11, 21, 31; the Titan at 60 |
| Fortresses | 10, 20, 30, 40, 50 |
| Specials | Holdout 15, 45; Gauntlet 25, 55 (Festival 5, 35 removed 2026-11-28: Sieges now) |
| Elites | From 30 |
| Hard spikes | One in every 8 to 12 levels (12.6) |
| New gate kinds | World 1: × ÷ +N, and the calculator's (5.1: + 2, − 4, x² 5, hazards and boosts 6, equations 8, √ and LOG 9, π 12, x³ 40, x! 45); 2: heavy; 3: mystery, flip; 5: charging; 6: countdown. A gate kind's first level is gentle |

### 12.4 Recipes

A recipe is a way of laying out a lane with one idea a player could say in a sentence (G1 VD 9.2: Terraces, Funnel,
Twin rivers, Checker, The vault, Toll road, Pendulum, Stagger, Islands, Crossfire, The breach, Caravan, Crossroads,
Treasure walls, Hopscotch, The narrows, Dawn line, The long walk, Two towers, Festival field). New for GLOWTIDE 2:

| Recipe | The idea |
|---|---|
| Heavy or wide | A heavy gate line and a multiply line; the waves ask for one (armour) then the other (swarm) |
| The big one | A ×30-×50 behind a ÷ maze: thread it or take the safe ×5s |
| Reservoir run | Two reservoirs early on opposite sides: drain both or keep the line |
| Gate war | Saboteurs come for the best gate: hold it or move to the second line |
| Air raid | Few gates, wide; flyers in waves: anti-air upgrades on offer |
| Moving fortress | Gates follow the walking or drifting mountain's side |
| Chain lightning | Narrow gates in a zig-zag a fan or a ricochet threads |
| Charge it | One charging gate in the middle and decoys around it |
| Plus or times | +1, +2, +3 up one side, ×2s up the other |
| Mind the minus | Each row a multiplier, a +N and a −N in a new order: weave |
| Square it | +N gates, then an x² on that line, then multipliers; a minus trap between the lines |
| Sweepers | Terraces, and bad gates that sweep in for a few seconds |
| Algebra | Multipliers build x, then equation rows (one in the hand-made eighth, two later), one good in each: which is best depends on the x the line has gathered |
| Trap field | Narrow minus, ÷ and trap-equation gates across each row; one safe multiplier that moves row to row |
| Pi road | ×π up one side, ×3 with a divider up the other |
| The factorial | +N gates feed an x! behind a wall |
| Rush hour | Sparse rows and boost orbs one after another |
| The calculator | Every row three different keys |

The first ten levels are each their own recipe (the owner, 2026-11-28: they "feel very samey"): Funnel, Plus or times,
Stagger, Mind the minus, Square it, Sweepers (with the first boost orb), The vault, Algebra, Trap field, The calculator.
After them a hash picks from the open recipes and never repeats the level before's.

Lane classes: Sprint (`LEN` 36, 3 rows), Standard (40-44, 4-5 rows), Long (48-50, 5-6 rows). The recipe catalogue is
data; P5 builds G1's twenty (ported) and these eight, and the executor may add more under the same acceptance as G1
(a sentence, twenty seeds that pass the lints, bot runs whose best line moves between seeds).

### 12.5 No repeats

G1's fingerprint and likeness rule (VD 11) carries over: no level is too like its neighbours; the variety report is
part of the bake's output and its contract.

### 12.6 The bake and its contracts

The bake (TS 3.8) lays each level, plays it with bots and sizes `U`, `P`, `H` and the upgrade health so the level
meets its contract. **Since 2026-11-28 the contract past the tutorial is the difficulty curve (PROGRESSION 6):** greedy
wins two runs in three while missing the level's slack of its shots (0.10-0.40), with the strongest enemy that allows;
lines 2 and 3 below hold for the tutorial (1-10) only (the owner wants harder levels past it), and every level of the
600 is checked winnable by greedy (`--sim verify`). The original contract, each line held:

1. **Winnable:** `greedy` (best line, upgrades by worth) wins on every one of its seeds.
2. **Margin:** the factor by which the enemy (waves and flow) can be made stronger and `greedy` still wins: world 1 ≥
   40%, 2 ≥ 32%, 3 ≥ 26%, 4 ≥ 22%, 5 ≥ 18%, 6 ≥ 15%, 7 ≥ 12%, 8 ≥ 10%, 9 ≥ 8%, 10 ≥ 6%. Hard spikes (12.3) at half the
   world's margin, never below 5%. Titans at the world's margin.
3. **People can win:** `novice` (late reactions, aim error, takes upgrades only when they are near its line) wins
   world 1-2 levels in ≥ 90% of seeds; 3-5 ≥ 70%; 6-8 ≥ 50%; 9-10 ≥ 30%. (On GLOWTIDE and PAPERMARCH the owner found
   levels harder than the bots did; this line is the guard.)
4. **Threat:** the enemy cancels the designed share of `greedy`'s output (G1 5.9's `fight`, 15% in world 1 to 35% in
   world 10), and `greedy` loses at least one pip on 15-40% of a band's levels (G1 found this too low; it stays a
   measured line here).
5. **Time:** `greedy` finishes within 0.85-1.0 `T`.
6. **No repeats** (12.5).

**The worth test** (the owner's rule, 10.4), run in every bake over each upgrade: a reference set of 30 levels where it
is unlocked (spread over worlds and kinds) plus its niche set (levels featuring the enemies CT names for it). On each,
`greedy` plays with the upgrade granted at rank I at 15% of `T`, and with nothing. Gain = the drop in time to win plus
the rise in margin, as one number (TS 3.8). The upgrade passes if its mean gain ≥ 0.7 × SENTRY TURRET's on the
reference set, its niche gain ≥ 1.3 × SENTRY's on its niche set, and its mean gain ≤ 2.0 × SENTRY's (nothing is a
must-pick). A failing upgrade is retuned in its CT row and the bake runs again. The table is in every bake report and
in `PROGRESS.md`.

**The counter test**: every enemy kind has a counter (an upgrade from CT 3's list) whose gain on that kind's levels is
at least 1.5 × its gain elsewhere, and every level featuring the kind is won by `greedy` without any of its counters.

---

## 13. ENDLESS TIDE and DAILY TIDE

- **Opens** after level 10 (a card on HOME the first time).
- **A run** is a sequence of **stages**. A stage is one mountain (a form from the worlds the player has reached, its
  world's dressing), a lane laid by the recipes, waves sized for the stage. When it falls the camera glides up the
  causeway to the next mountain while the lane re-forms (2 s, no screen in between).
- **Upgrades last the whole run**; ranks go to V. Geodes and rings appear as in the campaign.
- **The draft:** after each stage, three upgrade cards (one tap to take one). The cards lean toward answering the next
  stage's enemies, which a strip above them shows (`NEXT: SHELLBACKS · STORM BATS`).
- **Titans** every fifth stage, each with a world's Titan script.
- **Curses** every tenth stage: two cards, each a curse with a reward ("÷ gates are doubled — every BARREL ranks up";
  "enemies +1 armour — choose two upgrades"). Taking one is required; the pair is the choice.
- **The core** carries over; each stage cleared gives back one pip; WARD heals.
- **Scaling:** stage `s` sizes `U`, `P`, `H` as a campaign level of the same difficulty would, plus 16% a stage
  compounding past stage 20; gate factors reach ×50 by stage 25; every unlocked enemy can appear from stage 30.
- **Score:** stages cleared (and damage dealt, to break ties). The best run is kept with its build; the run's end shows
  the stage, the build, the biggest tide, the MVP upgrade.
- **DAILY TIDE:** the same mode with today's date as the seed (the same mountains, lanes and draft offers for everyone
  on that date, no network). The day's best is kept; a strip of the last 14 days on its card.
- **Balance:** `greedy` with a draft policy (TS 3.9) must reach stage 20 in 80% of seeds, 40 in 30%; `novice` stage 10
  in 70%. A run of 15-30 minutes is the target for a strong player.

---

## 14. Screens and flow

### 14.1 Principles

Playing within two seconds of launch. One tap to the next level. No screen between levels but the result (it accepts
a tap after 0.6 s). No text walls: everything new is explained by doing and by a card. Text ≥ 14 dp, controls ≥ 48 dp,
clear pressed states (the owner's rule). Every screen holds from 9:22 to 3:4 inside the safe area (the layout lint).

### 14.2 The screens

| Screen | What is on it |
|---|---|
| HOME | The current world's mountain and lane behind, alive (the stream idling, the sky moving). A big **PLAY · LEVEL N**. Under it **ENDLESS**, **ARMORY**, **LEVELS**. A gear for settings; the update pill when there is one. A first touch anywhere off the buttons starts the level (G1's rule) |
| WORLD MAP | The ten lands on one strip; each restores its colour as its Titan falls; stars and crowns per world; tap a land for its levels |
| LEVELS | A world's sixty levels in a grid (Fortresses and the Titan marked); any reached level can be played |
| PLAY HUD | Top: pause (right), level name (left, small), the mountain's health bar with its big number and threshold notches (centre), the wave chip. Bottom: the tide counter (left), the upgrade tray (right: up to six icons with family colours and rank pips; ENDLESS two rows). Banners in the centre. Cards (14.4) |
| PAUSE | RESUME, RESTART, HOME, SETTINGS |
| RESULT | CLEARED, stars, crown, time, highest tide, damage, MVP upgrade; **NEXT** (big), RETRY, HOME |
| LOSE | SNUFFED OUT, the one-line tip (11); **RETRY** (big), HOME |
| ARMORY | Three tabs: UPGRADES, ENEMIES, MOUNTAINS, fifty tiles each. A met entry: its 3D model turning, name, one line, its numbers, what it counters or is countered by, where it was first met. An unmet one: a silhouette and the world it belongs to |
| ENDLESS | DAILY TIDE and ENDLESS TIDE cards with their bests; START |
| DRAFT, CURSE | Three or two cards over the paused lane; one tap |
| SETTINGS | Sound, music, haptics, AUTO-FIRE, QUALITY (AUTO, LOW, MEDIUM, HIGH), REDUCE FLASHING, DAMAGE NUMBERS, credits, version |

### 14.3 Transitions

HOME → play: the camera drops from the home shot to the play shot in 0.6 s. Result → next: the camera rises over the
fallen mountain, glides to the next lane. World change: a flight across the map to the next land with its name card
(3 s; tap skips). Nothing ever cuts to black.

### 14.4 Cards

The first time an enemy, upgrade, mountain form or gate kind appears, a card slides in from the side: its picture
(the 3D model), name, one line ("Armoured: weak shots bounce off"). The game keeps its full speed (it once ran at 30%
for 1.2 s; the owner, 2026-11-28: it read as the frame rate dropping, "not on purpose"), then the card shrinks into the
corner and goes. Never twice. The Armory keeps them.

---

## 15. Readability

1. Gate labels, health numbers and the mountain's number are always drawn on top of everything, with an outline,
   and never scaled below 18 dp.
2. Crowds and effects dim (−40%) inside a soft circle round every label.
3. Families read by silhouette before colour: the player's shots are round and warm; enemies are dark-bodied with
   their world's accent; flyers cast shadows; armoured enemies are angular; elites have gold rims.
4. Gates: × gates aqua with chevron frames; ÷ rose with jagged frames; heavy gold with a hammer mark; reservoirs green;
   mystery violet. Shape and colour both, so colour-blind players read them.
5. Damage numbers only for big hits (≥ 5% of a big enemy's or a part's health) and mountain cracks; at most six on
   screen; setting to turn them off.
6. At most four upgrade pickups and two wave banners on screen at once (G1 VD 9.3's rule, kept).
7. The layout lint checks every screen and HUD state at every aspect ratio (TS 11).

---

## 16. Juice

Numbers are starting values; the art lead owns how each looks and sounds (LS).

| Moment | Treatment |
|---|---|
| A shot passes × | The label punches to 1.25× over 80 ms and settles; a ring of light; a note of the pop ladder (LS 7.3) |
| ×20 and above | Clones burst on a ring; a shock ring on the lane; a chord instead of a note |
| ÷ | The gate's glass cracks where shots pass; snuffed shots fade into ash |
| Heavy | Shots that pass flash gold and grow a size |
| Enemy hit / death | Flash on hit; armour pings with sparks; death dissolves into its world's motes (no gore) |
| Mountain hit | Dust puffs and chips where shots land, the impact glow builds where the flood is heaviest |
| Crack (75/50/25%) | Hit-stop 60 ms, camera kick, a chunk falls with dust, the next crack glows |
| The fall | 9.6 |
| Upgrade opens | The crystal shatters, the icon flies to the tray, the lantern visibly gains it (a barrel bolts on with a mechanical snap; a tower rises out of the lane) |
| Core hit | The screen's edge pulses red, one pip shatters, a haptic thud |
| Titan entrance and phases | The camera rises, the music changes, a roar |

Screen shake moves the camera, never the HUD, and has a budget (no more than 0.3 of the screen's height in a second).

---

## 17. Haptics

Gate passes tick (at most 12 a second); upgrade opens (double); crack (medium); fall (a long pattern); core hit
(sharp). A setting turns them off. One JNI call at most twelve times a second (G1).

---

## 18. Accessibility and safety

REDUCE FLASHING (halves every flash and bloom spike, removes screen-wide flashes); no full-screen flash above three a
second in any case (the flash audit, TS 11); AUTO-FIRE; damage numbers off; text size from the layout's scale;
colour-blind-safe gate shapes (15.4); haptics off.

---

## 19. Numbers (starting values)

| Name | Value | Notes |
|---|---|---|
| `TICK_HZ` | 60 | |
| `HW`, `LEN` | 5.0; 36-50 | |
| `FIRE_RATE`, `WISP_SPEED` | 12 /s, 9.0 m/s | |
| `CAP_S`, `CAP_E`, reserve | 3,000, 1,200, 64 | Set in P1 by measurement; one value everywhere |
| `FAN(k)` | min(0.9 + 0.5 k, 5.0) m/s, 0.5 s decay | Ring placement from ×10 |
| Core | 10 pips | |
| Homing (walkers) | 0.8 m/s | |
| Funnel | last 7 m, 3 m/s | |
| Emitter delay | 1.5 s | |
| Pressure ramp | × (1 + (t − 1.5 T) / 20) past 1.5 T | G1 |
| Target time `T` | Sprint 26 s, Standard 36 s, Long 48 s (× 0.8-1.0 over a world's first 30 levels); Fortress 1.5×, Titan 120-180 s, Holdout 40-60 s, Gauntlet 1.2×, Festival 20 s | |
| `fight` | 0.15 in world 1 to 0.35 in world 10 | The share of greedy's output the enemy cancels |
| Thresholds | 75, 50, 25% | |
| Tower rebuild | 12 s at half pips | |
| Card slow-motion | none (was 30% speed for 1.2 s) | |

---

## 20. Names

| Name | Meaning |
|---|---|
| Wisp | The lantern's basic shot (G1) |
| Shot | Any player projectile |
| Tide | The total power of the player's shots on the lane |
| Gloom | The basic enemy, and the name of the enemy side |
| Mountain | The base a level is about; Fortress and Titan are its big forms |
| Part | A piece of a mountain with its own health and job |
| Geode, armory ring, carrier, cache | The four ways an upgrade comes (10.1) |
| Rank | An upgrade's level within a level or run |
| `U`, `P`, `H` | The level's health unit, power unit and mountain health (7.4) |
| Stage, draft, curse | ENDLESS TIDE's (13) |

Nothing named after another game. "Champion" is not used (G1's rule).
