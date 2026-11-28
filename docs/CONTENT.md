# GLOWTIDE 2 — Content

The fifty upgrades, fifty enemies, fifty mountains, the gates and the ten worlds, as design rows. The executor turns
each table into a design file of the content pack (TS 9.1: `design/upgrades.json`, `enemies.json`, `mountains.json`,
`gates.json`, `worlds.json`); after that **the design files are the source of truth** and this document is the
starting point. Numbers are starting values: the worth and counter tests (GD 12.6) and the owner's play retune them.

Units (GD 7.4): `P` is the level's power unit (a fired wisp's power), `U` its health unit (enemy health and tower
damage are multiples of it), `H` the mountain's health. **AIR** marks what can hit flyers at any time. "Uses gates"
means its shots are multiplied by gates like wisps.

---

## 1. Gates

GD 5 holds the rules. The catalogue in one table:

| Gate | Label | Colour and frame | Factors | First world |
|---|---|---|---|---|
| Multiply | ×k | Aqua glass, chevron frame | 2-5; 6, 8, 10; 12, 15, 20; 25, 30; 40, 50 | 1; 2; 4; 6; 8 |
| Divide | ÷k | Rose glass, jagged frame | 2, 3; 4, 5; 8, 10; 15, 20 | 1; 2; 4; 7 |
| Heavy | ⬆×k | Gold glass, hammer mark | 2, 3; 5; 10 | 2; 4; 7 |
| Reservoir | +N | Green, a tank of light that drains | 50 to 5,000 × `P` | 1 |
| Mystery | ? | Violet shimmer | Any of the above, by the recipe's weights | 3 |
| Flip | ×k ⇄ ÷k | Half aqua, half rose, flickers before it turns | k 2-10 | 3 |
| Charging | ×2 → ×k | Aqua with a fill bar | k 10-50 | 5 |
| Countdown | ×k ↓ | Aqua with a dropping counter | k 20-50 | 6 |

---

## 2. Upgrades (50)

Eight families (GD 10.2). Five upgrades a world, introduced on the world's calendar (GD 12.3). "Ranks" lists rank I;
II; III. **Best against** is its niche for the worth test and the counter test (GD 12.6).

| # | Upgrade | Family | Ranks (I; II; III) | Best against | World |
|---|---|---|---|---|---|
| U01 | **TWIN LANTERN** | LANTERN | A second lantern beside yours, firing the full wisp stream; 3 lanterns; 4 lanterns | Wide rows, many gates, Gauntlets | 1 |
| U02 | **QUICKFIRE** | LANTERN | Fire rate ×1.8 (wisps and barrels); ×2.4; ×3 | Swarms, Void Nulls (many hits) | 1 |
| U03 | **SENTRY TURRET** | TOWER | An auto-aim gun in a low socket: 10 rounds/s, 0.5 `U` each, range 16 m, nearest enemy first, AIR; a second turret; both at 15 rounds/s. **The yardstick of the worth test** | Leakers, Skitters, divers, burrowers as they surface | 1 |
| U04 | **CANNON** | BARREL | Cannonballs 1.2/s, power 10 `P`, 6 m/s, splash r 1.4 m at full power (ignores front shields), uses gates; 1.6/s; 2.0/s | Swarms, packs, Shieldbearers, Snowball Mites, Jelly Splitters | 1 |
| U05 | **WARD** | BLESSING | Instant: the core back to 10 pips; a ring of light from the lantern pops every enemy below `z` 14 with health under 20 `U` and pushes the rest back 4 m | Leaks, rushes, a front line too low | 1 |
| U06 | **RADIANT** | LANTERN | Fired shots ×2 power (wisps and barrels); ×3; ×4 | Armour, Leech Blooms (absorb), shields | 2 |
| U07 | **EMBER** | CHARM | Hits ignite (GD 7.3 burn, 40%/s for 3 s), and the mountain's face burns for 40% of what the stream gives it, over about 3 s; 50%; 60%, burn spreads to neighbours on every hit, not only on death | Thornbacks (regen), swarms, Spore Mothers | 2 |
| U08 | **TUNGSTEN** | BARREL | Darts 3/s, power 3 `P`, 16 m/s, armour-piercing, pierce (a dart loses only half the damage it deals), uses gates, resists lures and gravity; 4/s; 5/s | Shellbacks, Brutes, Ice Golems, Steam Tanks, Anglers | 2 |
| U09 | **MINEFIELD** | TOWER (lane) | 8 mines over the lane's middle third; a ground enemy sets one off: 10 `U` splash r 3 m; re-arms in 3 s; 12 mines and 12 `U`; 16 mines and 14 `U` | Root Burrowers and Sand Worms (as they surface), walkers, chargers | 2 |
| U10 | **COMET** | BLESSING | Instant: each lantern fires one comet with the power of 5 s of its stream; it uses gates (a comet through ×50 is fifty comets) | The mountain, Titans, bubbles | 2 |
| U11 | **FROST LANCE** | BARREL | Ice shards 3/s, power 2 `P`, chill on hit (GD 7.3), AIR, uses gates; 3.5/s; 4/s and frozen lasts 2.5 s | Skitters, Yeti Chargers, Ember Runners, Piston Rams, colossi | 3 |
| U12 | **KINDLE** | GATECRAFT | Every × gate counts 15% more, rounded up (×2→×3, ×10→×12, ×50→×58); +30%; +50% and heavy gates +1 | Long × chains, the mountain, Festivals | 3 |
| U13 | **SPIKE BARRICADE** | TOWER (lane) | A thorn wall across the lane at `z` 7, 40 bites of health; ground enemies stop to chew it (0.3 bites/s each) and take 6 `U`/s; shots pass through; 60 bites and 8 `U`/s; 10 `U`/s and regrows 1 bite/s | Skitters, Yeti Chargers, Ember Runners, rushes | 3 |
| U14 | **FANFIRE** | LANTERN | The lantern fires 3 streams 10° apart (each at the full wisp rate; the side streams at two thirds of the wisp's power); 5 streams; 7 streams | Side doors, flankers, Clockwork Spiders, Shell Crabs (angles), Void Nulls | 3 |
| U15 | **SCATTERGUN** | BARREL | Bursts of 8 pellets in a 14° cone 1.5/s, 0.25 `U` each (a pellet meets only the first gates, so its power is in `U`), range 22 m, AIR, uses gates; 10 pellets; 2 bursts/s | Close swarms, Cinder Imps, Storm Bats diving, Snowball Mites, Glass Golem shards | 3 |
| U16 | **ACID SPITTER** | BARREL | Globs 2/s, power 3 `P`, acid on hit (GD 7.3), a 1 m acid pool for 2 s, uses gates; pools 4 s; armour −2 a hit | Armour, Thornbacks, Steam Tanks, Vine Creepers | 4 |
| U17 | **PURIFY** | GATECRAFT | ÷ gates halve their divisor (÷20→÷10, ÷2 → no change); ÷ gates become ×2; and gates cannot be corrupted or jammed | ÷ mazes, Forge Gates, Vine Creepers, the Corrupted Citadel | 4 |
| U18 | **SHRAPNEL** | CHARM | A spent shot bursts into 3 fragments of 35% of its starting power flying on up the lane in a 30° cone; 4; 5 | Swarms, crowds behind a front, Void Nulls (more hits), Jelly Splitters | 4 |
| U19 | **GLAIVE** | BARREL | Discs 1/s, power 8 `P`, fly 22 m and return, hit on both legs, pierce (lose 25% per enemy), uses gates; 1.4/s; 28 m reach and two discs | Leakers behind the front, Shieldbearers from behind, Root Burrowers | 4 |
| U20 | **METEOR CALL** | POWER | Every 7 s a meteor lands on the densest enemy cluster: 60 `U` splash r 2.5 m, a burning crater for 3 s; every 5 s; every 4 s | Clusters, healers, Spore Mothers, totems, Hydras | 4 |
| U21 | **ARC CASTER** | BARREL | Bolts 2/s, power 3 `P`, AIR, chain to 4 enemies (75% a jump, 3 m), hits phased enemies, uses gates; chain 6; 3 bolts/s | Storm Bats, spread swarms, Frost Wraiths, Mirage illusions | 5 |
| U22 | **TESLA COIL** | TOWER | In a mid socket (it meets the crowd halfway down the lane): every 0.5 s zaps up to 4 enemies within 9 m, 3 `U` each, AIR, hits phased and surfacing enemies; 6 targets; range 11 m | Leakers, Spark Drones, divers, Root Burrowers, Rift Walkers | 5 |
| U23 | **ROCKET POD** | BARREL | Rockets 1.5/s, power 6 `P`, AIR, home on the nearest enemy within 6 m of their path, splash r 0.8 m, uses gates; 2/s; two rockets a shot | Flyers, healers, shamans, saboteurs, Anglers, Corruptors | 5 |
| U24 | **FLAK TOWER** | TOWER | Bursts at flyers within 22 m, 3 `U` splash r 1.5 m every 0.4 s, and shoots down enemy projectiles in range (spit, bombs, shells, lava bombs); with the sky clear it bursts the nearest ground crowd at a quarter of the power; range 28 m; every 0.25 s | Thunderbirds, Sky Barges, Spark Drones, Frost Spitters' shots, mountain strikes | 5 |
| U25 | **AIRSTRIKE** | POWER | Every 8 s three jets strafe the lane top to bottom along the column with the most enemies: 30 `U` a hit in a 1.5 m line, AIR; every 6 s; every 5 s | Lines of enemies, Sky Barges, Hydras, Gravity Wells | 5 |
| U26 | **SAWBLADE** | BARREL | Blades 1/s, power 8 `P`, bounce off lane edges and bumpers (zig-zag up the lane), pierce (lose 25% per enemy), hit front shields from the side, uses gates; 1.4/s; two extra bounces | Shell Crabs, Cog Phalanxes, Mirror Knights, Clockwork Spiders | 6 |
| U27 | **RICOCHET** | CHARM | Shots bounce off lane edges and bumpers instead of sliding (a shot sliding along an edge stays on its line), and once off the mountain for a second hit at a quarter of their power; half; and once off an enemy they kill | Edge-walkers, Mirror Knights (side hits), the mountain | 6 |
| U28 | **TIDAL SURGE** | POWER | Every 12 s a wave of light rolls up the lane from the lantern: ground enemies knocked back 6 m and take 5 `U`, pools put out, sabotage broken; every 10 s and 8 m; every 8 s and 10 m | Rushes, chargers, Tidecallers' waves, saboteurs, lava pools | 6 |
| U29 | **GUARDIAN GOLEM** | ALLY | A golem walks to the front line and holds it: a smash every 1 s, 20 `U` splash r 2 m, 40 bites of health; enemies that touch it stop to fight it; back 10 s after it falls; 60 bites and 30 `U`; two golems | Brutes, chargers, Piston Rams, Soul Reapers (draws hunters), THE DREAD | 6 |
| U30 | **WIDEN** | GATECRAFT | Every gate 25% wider, and wisps within 0.2 m of a gate's edge are pulled in; 45%; 65% | Sliding, hopping and breathing gates, narrow ×30-×50 | 6 |
| U31 | **RAILGUN** | BARREL | A beam every 3 s up the aim line, instant, 0.6 m wide: 4 `P` to every enemy and part on it, AIR, armour-piercing, never reflected, bent or weakened by fields. At a × gate it splits into a fan of `k` beams (at most 7 drawn; above that the power multiplies); a heavy gate multiplies it; every 2.2 s; every 1.5 s | Lines, Steam Tanks, Mirror Knights, Gravity Wells, parts, Titans | 7 |
| U32 | **LIGHTHOUSE** | TOWER | A beacon in a low socket sweeps a beam across the lane every 4 s: 1.5 `U` to every enemy it crosses, AIR; reveals stealth, makes phased enemies solid for 3 s, dispels illusions, darkness and fog for 3 s; every 3 s; every 2 s | Dune Stalkers, Frost Wraiths, Mirage Casters, Eclipse Priests | 7 |
| U33 | **LUCKY STAR** | CHARM | 8% of shots are star shots: ×10 power and armour-piercing; 12%; 16% | Armour, Leech Blooms, the mountain, Titans | 7 |
| U34 | **GOLDEN TOUCH** | GATECRAFT | Every 10 s the next gate your stream passes turns gold for 6 s: × and heavy gates count double, ÷ gates pass everything; every 7 s; every 5 s | Big × gates, ÷ mazes, the final push | 7 |
| U35 | **PHASING** | CHARM | Shots pass through the first enemy they touch without losing power (they still deal damage), and through shields and bubbles as if they were enemies; two; three | Shield walls, Pearl Guards, Cog Phalanxes, crowds in front of a target | 7 |
| U36 | **MORTAR** | BARREL | Shells 0.8/s, 8 `U` each (they do **not** use gates, so their power is in `U` like a tower's), lobbed over everything, land at the nearest enemy cluster in the aim column (a second shell: the deepest) or on the mountain, splash r 1.8 m inside walls, shields and bubbles; 1.1/s and 10 `U`; two shells a shot and 12 `U` | Pearl Guards, Cog Phalanxes, Repair Bots, Magma Bloaters, parts | 8 |
| U37 | **LIGHT KNIGHTS** | ALLY | Every 8 s six knights charge up the lane from the lantern: 4 bites each, 3.5 `U` a strike, shields they hit take ×3, saboteurs at gates are their first target; every 6 s; every 4 s | Vine Creepers, Star Eaters, Cog Phalanxes, Shieldbearers | 8 |
| U38 | **DRONE WING** | ALLY | 3 drones orbit the lantern and dart at enemies within 10 m: 4 shots/s of 2 `U` each, AIR; each intercepts one enemy projectile every 2 s; 5 drones; 7 drones | Divers, Spark Drones, spitters' shots, Dune Stalkers, Soul Reapers | 8 |
| U39 | **CHAINLINK** | GATECRAFT | Each × gate a shot passes in a row adds 25% to its power (2nd gate +25%, 3rd +50%, ...); 40%; 60% | Long × chains (Stagger, Funnel), the mountain | 8 |
| U40 | **OVERDRIVE** | LANTERN | Every 12 s the lantern fires at triple rate for 4 s, shots white-gold (wisps and barrels); every 9 s; every 6 s | Timed waves, pulse plans, Void Nulls | 8 |
| U41 | **PLASMA ORB** | BARREL | An orb every 2 s, 3 m/s, 8 s life: pulls enemies within 2.5 m (2 m/s), bursts at the end for 30 `P` r 2 m; uses gates; every 1.6 s; every 1.2 s | Runners, packs, Rift Walkers, splitters' children | 9 |
| U42 | **SINGULARITY** | POWER | Every 14 s a black hole opens on the biggest crowd for 3 s: pulls everything within 4 m (5 m/s, AIR too) and crushes 10 `U`/s; every 11 s; every 8 s | Swarms, Jelly Splitters, Hydras (heads together), Snowball Mites | 9 |
| U43 | **TIME WARP** | POWER | Every 14 s enemies, their projectiles and mountain strikes run at 30% speed for 6 s (your shots do not) and take half again the damage; every 12 s and 7 s; every 10 s and 8 s | Runners, chargers, Rift Walkers, Piston Rams, Titans' strikes | 9 |
| U44 | **LASER SENTINEL** | TOWER | A beam on the toughest enemy or part within 22 m: 2 `U`/s rising to 8 `U`/s over 3 s on one target, armour-piercing, AIR, never reflected; two beams; ramps to 12 `U`/s | Brutes, Steam Tanks, Gloom Knights, elites, parts, THE DREAD | 9 |
| U45 | **MOMENTUM** | CHARM | Shots gain 1.5% power for every metre past the first 10 m; 2.5%; 3.5% (×1.45 to ×2 at the top of a long lane) | The mountain, deep enemies, Long lanes, Repair Bots | 9 |
| U46 | **PHOENIX** | ALLY | Every 10 s a firebird loops the lane's edges top to bottom and back, burning all it passes (8 `U` and burn, AIR), then dives into the mountain (60 `U`); every 8 s; every 6 s | Edge-walkers, side doors, flyers, the mountain | 10 |
| U47 | **BLAST CORE** | CHARM | Enemies you kill explode for 40% of their full health as splash r 1.5 m; 60%; 80% | Dense crowds, mites, packs, splitters, Hydras | 10 |
| U48 | **STATIC** | CHARM | Every 2nd hit of the stream releases a spark that chains to 3 enemies within 3 m for 60% of the hit, AIR, hits phased enemies, never reflected; every hit; every hit for 90% | Flyers, Frost Wraiths, swarms, Mirror Knights | 10 |
| U49 | **PRISM SPIRE** | TOWER (mid socket) | A crystal at the lane's edge halfway up: your shots passing within 2.5 m split off 3 homing prisms of 60% of their power that seek enemies within 8 m; 3 m reach; 5 prisms and 3.5 m | Flankers, side doors, edge-walkers, crowds on the far side | 10 |
| U50 | **RALLY** | BLESSING | Instant: 100 wisps (× `P`) burst from every lantern in a wide fan, each counting +1 at the next gate it passes; every tower and ally healed and firing at double rate for 6 s | Turning a losing front; anything, for a moment | 10 |

Family counts: BARREL 12 (U04 U08 U11 U15 U16 U19 U21 U23 U26 U31 U36 U41), TOWER 8 (U03 U09 U13 U22 U24 U32 U44
U49), ALLY 4 (U29 U37 U38 U46), CHARM 8 (U07 U18 U27 U33 U35 U45 U47 U48), GATECRAFT 5 (U12 U17 U30 U34 U39), POWER 5
(U20 U25 U28 U42 U43), LANTERN 5 (U01 U02 U06 U14 U40), BLESSING 3 (U05 U10 U50): fifty.

Rules that hold for all fifty:

- A BARREL's shots take the lantern's charms (EMBER on a cannonball burns what it splashes).
- TOWER, POWER and ALLY damage is in `U`, so it keeps pace with the enemy in every world; BARREL and LANTERN power is
  in `P` and grows through gates.
- An upgrade's look is the art lead's (LS 4.4): each must be recognizable on the lantern or the lane from its first
  frame, with its own sound.

---

## 3. Enemies (50)

Five a world, met on the world's calendar (GD 12.3). Health is a factor of `U` (GD 7.4); armour and absorb thresholds
are in `P`; speed in m/s; bite in core pips (GD 8.5). Verbs and traits: GD 8.1 and 7.2. Every kind can come as an
elite from a world's level 30 (GD 8.4).

| # | Enemy | Verbs and traits | Health, speed, bite | Counters | World |
|---|---|---|---|---|---|
| E01 | **GLOOM** | walk; the base flow | 1, 3.2, 1 | QUICKFIRE, CANNON, FANFIRE, anything | 1 |
| E02 | **SKITTER** | run in packs of 8-14; small | 1, 5.5, 1 | SENTRY TURRET, SPIKE BARRICADE, FROST LANCE, QUICKFIRE | 1 |
| E03 | **BRUTE** | walk; big; its health shown above it | 25, 2.0, 3 | TUNGSTEN, RADIANT, LASER SENTINEL, heavy gates | 1 |
| E04 | **SHIELDBEARER** | walk; front shield of 12 `U` | 4, 2.6, 1 | CANNON, SAWBLADE, PHASING, MORTAR, LIGHT KNIGHTS | 1 |
| E05 | **CARRIER** | carry: a geode on its back with its upgrade's icon; killing it gives the upgrade | 12, 2.4, 2 | Anything that reaches it early: TUNGSTEN, ROCKET POD | 1 |
| E06 | **CINDER IMP** | leap (2.5 m arcs every 1.2 s; air mid-leap) in packs of 6 | 2, 4.0, 1 | SENTRY TURRET, SCATTERGUN, TESLA COIL, FROST LANCE | 2 |
| E07 | **SHELLBACK** | walk; armour 3 `P`; angular shell | 10, 2.4, 2 | TUNGSTEN, RADIANT, LUCKY STAR, ACID SPITTER, heavy gates | 2 |
| E08 | **MAGMA BLOATER** | walk; at death a lava pool r 2.5 m for 4 s that erases shots crossing it | 8, 1.8, 2 | MORTAR, RAILGUN, LASER SENTINEL (kill it high), TIDAL SURGE (puts pools out) | 2 |
| E09 | **FIRE WEAVER** | support: heals enemies within 3 m by 8% of their health a second; stays at mid-lane; immune to burn | 6, 2.2, 1 | ROCKET POD, TUNGSTEN, METEOR CALL, LASER SENTINEL | 2 |
| E10 | **EMBER RUNNER** | run; leaves a burning trail (1 m, 2 s) that erases shots crossing it; immune to burn | 3, 5.0, 1 | FROST LANCE, SENTRY TURRET, SPIKE BARRICADE, TIME WARP | 2 |
| E11 | **FROST WRAITH** | walk; phase (1.5 s of every 3 s) | 4, 2.8, 1 | CANNON, MINEFIELD, TESLA COIL, ARC CASTER, STATIC, LIGHTHOUSE | 3 |
| E12 | **ICE GOLEM** | walk; armour 2 `P`; immune to slow and knockback; leaves frost pools that chill shots | 60, 1.4, 5 | TUNGSTEN, RAILGUN, LASER SENTINEL, ACID SPITTER, RADIANT | 3 |
| E13 | **YETI CHARGER** | charge (walks 1.5; every 4 s a 10 m dash at 9 m/s) | 15, 1.5, 3 | SPIKE BARRICADE, FROST LANCE, TIME WARP, GUARDIAN GOLEM | 3 |
| E14 | **FROST SPITTER** | shoot: stops at 0.55 `LEN`, an ice glob every 1.5 s at the nearest tower (1 pip) or the lantern (its fire rate −50% for 2 s) | 6, 2.4, 1 | FLAK TOWER, ROCKET POD, TUNGSTEN, DRONE WING | 3 |
| E15 | **SNOWBALL MITES** | a rolling snowball (6) that bursts at mid-lane into 20 mites (0.2 each, run 4.5) | 6 then 20 × 0.2, 2.6, 1 each | CANNON, SCATTERGUN, FANFIRE, BLAST CORE, SINGULARITY | 3 |
| E16 | **SPORE MOTHER** | summon: three sporelings (0.5, run 4.0) every 3 s | 20, 1.6, 2 | METEOR CALL, TUNGSTEN, RAILGUN, MORTAR | 4 |
| E17 | **VINE CREEPER** | sabotage (corrupt): wraps the × gate the stream uses most; it is ÷2 while the creeper lives | 12, 2.0, 1 | PURIFY, LIGHT KNIGHTS, TIDAL SURGE, ACID SPITTER, the stream itself | 4 |
| E18 | **THORNBACK** | walk; regen 15%/s (stopped by burn, acid, or a hit in the last 1.5 s) | 18, 2.2, 2 | EMBER, ACID SPITTER, CANNON, LUCKY STAR | 4 |
| E19 | **ROOT BURROWER** | burrow; surfaces 8 m from the lantern | 10, 2.6, 2 | MINEFIELD, SENTRY TURRET, TESLA COIL, GLAIVE, SPIKE BARRICADE | 4 |
| E20 | **LEECH BLOOM** | walk (slow); absorb 4 `P` (lighter shots heal it); swells as it feeds | 20, 1.0, 3 | RADIANT, TUNGSTEN, CANNON, LUCKY STAR, heavy gates | 4 |
| E21 | **STORM BAT** | fly in packs of 6; swoops; dives at the lantern from the bottom 6 m | 2, 4.5, 1 | ARC CASTER, TESLA COIL, FLAK TOWER, SCATTERGUN, DRONE WING | 5 |
| E22 | **THUNDERBIRD** | fly; armour 1 `P`; every 3 s drops a bolt that erases shots within 1.5 m below it | 20, 2.0, 3 | FLAK TOWER, ROCKET POD, AIRSTRIKE, RAILGUN | 5 |
| E23 | **GALE SHAMAN** | field (wind): a 3 s gust every 6 s pushes shots sideways (4 m/s) in a 6 m band; stays at mid-lane | 8, 2.2, 1 | ROCKET POD, TUNGSTEN, METEOR CALL, LASER SENTINEL | 5 |
| E24 | **SKY BARGE** | fly (slow); drops 8 glooms below it every 5 s | 40, 1.2, 4 | FLAK TOWER, AIRSTRIKE, RAILGUN, ARC CASTER | 5 |
| E25 | **SPARK DRONE** | hunt (towers, then the lantern); fly; explodes on contact (a tower −3 pips, the lantern −1) | 3, 4.5, 1 | FLAK TOWER, DRONE WING, TESLA COIL, SCATTERGUN | 5 |
| E26 | **SHELL CRAB** | walk sideways in zig-zags; armour 4 `P` on its front only | 12, 2.4, 2 | SAWBLADE, RICOCHET, MORTAR, FANFIRE | 6 |
| E27 | **JELLY SPLITTER** | split into 3 at death, twice (9 → 3 × 3 → 9 × 1) | 9 / 3 / 1, 2.0, 1 each | CANNON, SHRAPNEL, BLAST CORE, SINGULARITY, PLASMA ORB | 6 |
| E28 | **TIDECALLER** | field (push): every 6 s a wave down the lane slows shots it meets to 50% for 2 s and erases 10% of them; stays at 0.7 `LEN` | 15, 2.0, 1 | TIDAL SURGE (cancels the wave), ROCKET POD, METEOR CALL, LASER SENTINEL | 6 |
| E29 | **PEARL GUARD** | support (bubble): a 3 m bubble of 40 `U` over itself and its neighbours, regrown 8 s after it breaks | 10, 2.0, 1 | PHASING, MORTAR, CANNON, LIGHT KNIGHTS, LUCKY STAR | 6 |
| E30 | **ANGLER** | field (lure): pulls shots within 4 m toward it at 3 m/s, bending the stream off its gates | 14, 1.8, 2 | TUNGSTEN (darts resist), RAILGUN (beams do not bend), ROCKET POD, SENTRY TURRET | 6 |
| E31 | **MIRROR KNIGHT** | walk; reflect 50% of front hits back down the lane as glooms | 16, 2.0, 2 | RAILGUN, SAWBLADE, RICOCHET, MORTAR, STATIC, LASER SENTINEL | 7 |
| E32 | **SAND WORM** | burrow (long); surfaces along a 6 m line swallowing shots on it for 1 s, then walks surfaced for 3 s | 80, 2.0, 4 | MINEFIELD, LASER SENTINEL, RAILGUN, FROST LANCE | 7 |
| E33 | **DUNE STALKER** | run; stealth (GD 7.2) | 8, 5.0, 2 | LIGHTHOUSE, TESLA COIL, SENTRY TURRET, DRONE WING, PRISM SPIRE | 7 |
| E34 | **GLASS GOLEM** | walk; armour 2 `P`; at death shatters into 6 shards (1 each, run 6.0) | 40, 1.6, 4 (shards 1) | TUNGSTEN, then CANNON, BLAST CORE, SCATTERGUN | 7 |
| E35 | **MIRAGE CASTER** | summon: three illusions of the nearest enemy kind every 5 s (one hit pops one; they bite nothing but soak shots) | 6, 2.0, 1 | LIGHTHOUSE, ARC CASTER, CANNON, STATIC | 7 |
| E36 | **COG PHALANX** | walk in locked rows of 6-8; each has a front shield of 15 `U`; while a row is whole its shields act as one plate | 6 each, 1.8, 1 | MORTAR, PHASING, LIGHT KNIGHTS, CANNON, SAWBLADE | 8 |
| E37 | **STEAM TANK** | walk; armour 6 `P`; immune to knockback; a shell every 4 s at the nearest tower (−2 pips) or the stream (erases r 1.5 m) | 120, 1.2, 5 | TUNGSTEN, RAILGUN, LASER SENTINEL, ACID SPITTER, LUCKY STAR | 8 |
| E38 | **PISTON RAM** | hunt (towers and barricades): 8 m/s dashes at them; armour 3 `P`; immune to knockback; a tower it reaches loses every pip | 25, 2.0, 3 | FROST LANCE, TIME WARP, GUARDIAN GOLEM, TUNGSTEN | 8 |
| E39 | **CLOCKWORK SPIDER** | walks along the lane edges; drops a time mine every 3 s (a 2 m field slowing shots by 60% for 5 s) | 8, 2.6, 1 | SAWBLADE, RICOCHET, FANFIRE, PHOENIX, TESLA COIL | 8 |
| E40 | **REPAIR BOT** | appears at the mountain and crawls over its face, repairing 0.5% of `H` a second while alive | 10, 1.5 (on the face), 0 | MORTAR, RAILGUN, MOMENTUM, LASER SENTINEL, PHOENIX | 8 |
| E41 | **VOID NULL** | walk; null (GD 7.2): every shot that touches it is spent and counts one hit, whatever its power | 30 hits, 2.4, 2 | QUICKFIRE, FANFIRE, TWIN LANTERN, SCATTERGUN, OVERDRIVE, SHRAPNEL | 9 |
| E42 | **RIFT WALKER** | blink 6 m forward every 3 s | 12, 2.2, 2 | TIME WARP, SENTRY TURRET, TESLA COIL, PLASMA ORB | 9 |
| E43 | **GRAVITY WELL** | field (orbit): shots within 3 m are caught and circle it, losing 20% power a second, until it dies | 25, 1.6, 2 | RAILGUN, LASER SENTINEL, TUNGSTEN, METEOR CALL, AIRSTRIKE | 9 |
| E44 | **STAR EATER** | sabotage (eat): walks to the stream's best gate and eats it in 6 s (gone for the level) unless killed; armour 2 `P` | 60, 1.8, 5 | LIGHT KNIGHTS, LASER SENTINEL, TUNGSTEN, RAILGUN | 9 |
| E45 | **ECLIPSE PRIEST** | field (darkness): shots within 4 m lose half their power once; gate labels within 4 m go dark | 10, 2.0, 1 | LIGHTHOUSE, ROCKET POD, METEOR CALL, PHOENIX | 9 |
| E46 | **GLOOM KNIGHT** | walk; armour 5 `P`; front shield 30 `U`; immune to slow and knockback | 150, 2.5, 5 | TUNGSTEN, RAILGUN, LASER SENTINEL, LUCKY STAR, PHASING, MORTAR | 10 |
| E47 | **HYDRA** | walk; three heads of 30 each; a dead head regrows in 3 s unless all three die within 3 s of each other | 3 × 30, 1.8, 5 | CANNON, METEOR CALL, BLAST CORE, SINGULARITY, ARC CASTER, AIRSTRIKE | 10 |
| E48 | **SOUL REAPER** | hunt (allies, towers, then the lantern); armour 2 `P`; heals 25% for every pip it takes | 30, 4.0, 3 | LASER SENTINEL, SENTRY TURRET, FROST LANCE, TIME WARP, DRONE WING | 10 |
| E49 | **CORRUPTOR** | field (convert): 10% of the shots within 3 m become glooms each second | 20, 1.6, 2 | RAILGUN, ROCKET POD, METEOR CALL, LIGHTHOUSE, AIRSTRIKE | 10 |
| E50 | **THE DREAD** | walk; armour 4 `P`; immune to slow and knockback; six glooms from its back every 4 s; one at a time, in Fortresses and world 10 | 500, 1.0, 10 | RAILGUN, LASER SENTINEL, TUNGSTEN, COMET, LUCKY STAR, GUARDIAN GOLEM | 10 |

Rules for all fifty: a kind is never unbeatable without its counters (GD 12.6's counter test); flyers do not appear
before world 5 (when the anti-air upgrades arrive); a world's last kind may first appear in a Fortress.

---

## 4. Mountains (50)

Four forms and a Titan a world (D3 in `PLAN.md`: the owner confirms the count). Each is a row: its kit (the art
lead's model in the world's style), its parts (GD 9.2; health as a share of `H`), its verbs (GD 9.4) with numbers, and
what happens at its thresholds. Every form also keeps its world's base flow and waves (GD 8.2).

| # | Mountain | What it does | Parts | World |
|---|---|---|---|---|
| M01 | **THE OLD SPIRE** | Emits; nothing else. The first mountain: GLOWTIDE's spire grown into a peak | Cave | 1 |
| M02 | **TWIN PEAKS** | Two summits with half of `H` each and their own caves; a shot damages the summit on its side; a fallen summit's side wastes shots | 2 caves | 1 |
| M03 | **THE HIVE** | Three caves; the flow rises to ×2 as `H` falls; all caves gone, the flow stops | 3 caves (6% each) | 1 |
| M04 | **THE BASTION** | Two nests fire bolts at the stream every 1.2 s (each erases shots within 1 m on its line) | 2 nests (8% each) | 1 |
| M05 | **TITAN · DUSKMAW** | P1: caves and two nests. P2 (66%): a ward wall rises 6 m below the face (6% `H`) with two Brutes. P3 (33%): it stands on stone legs and walks 8 m toward the lantern; its maw spews Skitter packs | 2 nests, maw | 1 |
| M06 | **THE CALDERA** | Every 10 s an eruption: five lava bombs land on circles shown 2 s before (pools r 2 m for 4 s) | Vent (10%) ends eruptions | 2 |
| M07 | **FORGE GATE** | Its forge projects a ÷3 gate across the whole lane 4 m below the face: every shot must pass it | Forge (10%) removes it | 2 |
| M08 | **ASH CRAG** | Every 15 s an ash cloud for 5 s: the lane darkens 35%, enemies +30% speed | 2 vents (5% each) each halve the cloud | 2 |
| M09 | **EMBER COLOSSUS** | Walks toward the lantern at 0.25 m/s; the level is lost if it reaches `z` 6; two arm cannons fire at the stream | 2 arm cannons (6% each) | 2 |
| M10 | **TITAN · CINDERKING** | P1: eruptions. P2: flame waves sweep across the lane (a moving band that erases shots: move the stream). P3: the lane's top half turns to lava except two stone paths | Vent, 2 braziers | 2 |
| M11 | **THE GLACIER** | The top 8 m of the lane is ice: shots there move at 60% speed; it melts back 1 m for every 10% of `H` lost | — | 3 |
| M12 | **THE CITADEL** | A shield ring turns in front of the face with two 1.5 m gaps; only shots through a gap hit | 3 pylons (5% each), each widens the gaps 1 m | 3 |
| M13 | **AVALANCHE PEAK** | Every 20 s and at each threshold an avalanche rolls down one third of the lane (shown 1.5 s before): erases shots in it and carries enemies faster | — | 3 |
| M14 | **REGROWTH CRYSTAL** | Regrows 2% of `H` a second unless hit in the last 2 s | 3 spurs (4% each), each +1% regrowth | 3 |
| M15 | **TITAN · HOARFATHER** | P1: glacier ice. P2: every 15 s a gate row freezes solid for 6 s (passes nothing). P3: avalanches from both sides and Ice Golems | 2 frost horns | 3 |
| M16 | **BRAMBLE KEEP** | Every 12 s a thorn wall (3% `H`) grows across half the lane at a gate row; walls regrow if broken | — | 4 |
| M17 | **SPORE HIVE** | Spore clouds (r 2 m, 6 s) float down the lane; 10% of the shots that cross one become glooms; splash breaks a cloud | 2 pods (5% each) | 4 |
| M18 | **ROOTHOLD** | Every 8 s roots burst under a gate (shown before): it passes nothing for 5 s | 2 root nodes (6% each) | 4 |
| M19 | **TOTEM GROVE** | Three totems: each alive gives every enemy +1 armour (`P`), +20% speed, or 2% regen | 3 totems (6% each) | 4 |
| M20 | **TITAN · THE ELDERWOOD** | P1: totems. P2: Vine Creeper waves and roots under gates. P3: the tree uproots, walks 10 m toward you, shedding spore clouds | 3 totems, 2 roots | 4 |
| M21 | **FLOATING ISLE** | Drifts left and right across the top (3 m, every 8 s): shots hit where it is | — | 5 |
| M22 | **STORM SPIRE** | Every 4 s lightning strikes two circles shown before (r 1.5 m): erases shots, a tower in one loses 2 pips | 2 rods (5% each), each adds a strike | 5 |
| M23 | **SKY HARBOR** | Two docks launch flyer waves (Storm Bats, Sky Barges) every 10 s | 2 docks (7% each) | 5 |
| M24 | **WIND TEMPLE** | Two wind columns (4 m bands across the lane) push shots sideways at 3 m/s; they move to other rows every 8 s | 2 bells (5% each) | 5 |
| M25 | **TITAN · THE THUNDERHEAD** | P1: drifts. P2: storm strikes and docks. P3: every 12 s a lightning wall sweeps down the lane (shots behind it survive: a timing break) | 2 rods, 2 docks | 5 |
| M26 | **TIDE MOUNTAIN** | Every 8 s a tide rolls down from the face: shots it meets slow to 50% for 2 s and 10% die; enemies ride it at +50% | — | 6 |
| M27 | **CORAL WARREN** | Six caves across the face; with all six gone the core takes double damage | 6 caves (4% each) | 6 |
| M28 | **PEARL FORTRESS** | A bubble over the face (12% `H`): while it stands the core takes nothing; it regrows full 10 s after it breaks | Bubble | 6 |
| M29 | **WHIRLPOOL ATOLL** | A whirlpool before the face (r 3 m) spins shots for 1 s and flings them anywhere; its eye takes ×3 damage | — | 6 |
| M30 | **TITAN · THE LEVIATHAN SHELL** | P1: tides. P2: the shell closes (armour 8 `P` on the core) and opens for 3 s every 9 s. P3: it rises and swims across the top with bubbles over its minions | Shell hinges | 6 |
| M31 | **MIRROR SPIRE** | Front facets reflect 40% of hits back as glooms; side facets (the outer thirds of the face) take full damage | — | 7 |
| M32 | **SANDGLASS** | Every 10 s the glass flips: enemies run ×1.5 or ×0.6 | 2 bulbs (5% each) | 7 |
| M33 | **PRISM ARRAY** | Five facets; one at a time is lit (it moves every 3 s): the lit facet takes ×2, the others ×0.5 | — | 7 |
| M34 | **DUNE FORTRESS** | Two sand walls (4% `H`, regrow) slide across the lane before the face | — | 7 |
| M35 | **TITAN · THE SUNGLASS SPHINX** | P1: facets. P2: mirage copies of itself (only the real one takes damage; LIGHTHOUSE shows it, and so do 3 s of hits). P3: a sun beam sweeps the lane slowly, erasing shots | 2 sun discs | 7 |
| M36 | **CLOCK TOWER** | Every 12 s it chimes: enemies ×1.5 speed for 3 s | 3 gears (4% each), each +4 s between chimes | 8 |
| M37 | **THE ARMORY** | Two forges give every enemy passing before them +2 armour (`P`) | 2 forges (6% each) | 8 |
| M38 | **LAYERED KEEP** | Its `H` comes in three layers: the outer wall (the first 25%), the inner wall (the next 25%), the core (the last 50%); a wall regrows to full if not broken within 20 s of its first hit | — | 8 |
| M39 | **STEAM CANNON** | A giant cannon fires every 6 s at a tower or the lantern (circle shown 2 s before): the tower is destroyed, the lantern loses 2 pips | Barrel (10%) ends it | 8 |
| M40 | **TITAN · THE GRAND ENGINE** | P1: the cannon. P2: its gears drive every gate row to slide in step. P3: it builds Piston Rams and Steam Tanks; its core opens for 4 s every 10 s (×3 damage) | Barrel, 3 gears | 8 |
| M41 | **GRAVITY PEAK** | Every 6 s it switches between pull (shots speed toward the face, +30% damage) and push (shots slow to 50%, enemies faster) | — | 9 |
| M42 | **RIFT GATE** | Rifts open at mid-lane and release waves there, not only from the face | 2 anchors (6% each) | 9 |
| M43 | **NULL MONOLITH** | A null field over the top 6 m erases shots of power below 10 `P` | 2 emitters (5% each) each shrink it 2 m | 9 |
| M44 | **SHADOW TWIN** | A real and a shadow mountain swap every 5 s; hits on the shadow heal the real one by 10% of their damage | — | 9 |
| M45 | **TITAN · THE STARLESS CROWN** | P1: gravity. P2: rifts and the null field. P3: it eats the top gate row one gate every 10 s, and the stars fall as meteors on the lane | 2 anchors | 9 |
| M46 | **HEART OF GLOOM** | Beats every 2 s: each beat turns 5% of the shots within 6 m of the face into glooms, at most 12 a beat (a bigger flood is not a bigger army); between beats the heart takes ×1.5 | — | 10 |
| M47 | **CORRUPTED CITADEL** | Every 12 s corruption flips the top two rows' × gates to ÷ for 5 s | 2 spires (5% each) | 10 |
| M48 | **THE MAW** | Inhales for 4 s (pulls the stream in: shots +50% speed, the core takes ×2) then exhales for 3 s (blows shots back: they slow and 20% die; spits a wave) | — | 10 |
| M49 | **THRONE OF ASH** | Every wave it sends is elite (GD 8.4); its braziers each add a trait | 3 braziers (5% each) | 10 |
| M50 | **TITAN · THE GLOOMHEART** | The last level (600). Five phases (at 80, 60, 40, 20%): a move from every world's Titan in turn, ending with the heart beating across the whole lane | Every kind | 10 |

Fortresses (GD 12.1) are a world's forms at a bigger size with a three-move script at their thresholds and more
waves. In ENDLESS any reached form can appear, dressed in its own world.

---

## 5. Elite traits

GD 8.4's list: **armoured** (+2 `P` armour), **regrowing** (3% a second), **swift** (×1.4 speed), **shielded** (a
front shield of 30% of its health), **splitting** (splits into two halves once). A gold rim and a trait mark show which.

---

## 6. Worlds

| # | World | Levels | The land | Sky and weather | Accent | Music |
|---|---|---|---|---|---|---|
| 1 | **DAWNREACH** | 1-60 | A floating causeway of pale stone over a sea of cloud; ruined lantern towers | Sunset gold into violet; falling motes | Gold and violet | Warm, hopeful |
| 2 | **EMBERDEEP** | 61-120 | A basalt bridge over rivers of lava | Red haze, ash falling like snow, heat shimmer | Orange and deep red | Drums, low brass |
| 3 | **FROSTVEIL** | 121-180 | An ice-glass causeway through a frozen fjord | Aurora ribbons, snow | Ice cyan and white | Bells, choir pads |
| 4 | **VERDANT HOLLOW** | 181-240 | A root bridge through a glowing jungle of giant mushrooms | Fireflies, spores, mist | Green and magenta | Marimba, hand drums |
| 5 | **STORMCROWN** | 241-300 | Sky islands chained together above the clouds | Storm clouds, lightning, wind streaks | Indigo and electric yellow | Driving synths |
| 6 | **SUNKEN REEF** | 301-360 | A drowned causeway under shallow clear water | Light caustics, bubbles, fish shadows | Teal and coral | Dreamy, slow arpeggios |
| 7 | **PRISM DUNES** | 361-420 | Glass dunes and crystal ruins in a desert | Heat haze, rainbows split through prisms | Amber and spectral colours | Plucked strings, hand percussion |
| 8 | **BRASSWORKS** | 421-480 | A brass bridge through a city of clockwork | Steam, sparks, turning gears in the sky | Copper and teal | Mechanical percussion, swing |
| 9 | **VOIDMARCH** | 481-540 | A causeway of light across open space | Nebulae, distant black holes, drifting stars | Violet and cyan | Vast pads, deep pulses |
| 10 | **GLOOMHEART** | 541-600 | The gloom's own land: black glass veined with red, every earlier world twisted | Ash storms, a red eclipse | Crimson, black, gold | Epic: everything at once |

Each world: its five enemies (3), five upgrades (2), four mountain forms and Titan (4), its gate kinds (GD 12.3), its
recipes' weights (a signature, as G1 VD 15), its palette and grade, its music and ambience (LS 5).
