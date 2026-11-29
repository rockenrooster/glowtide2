#pragma once
// The content of GLOWTIDE 2 (docs/CONTENT.md): the fifty upgrades, fifty enemies and fifty mountains, the gate kinds and
// the ten worlds, as rows. The simulation's verbs read these numbers; nothing in the code is special-cased by name.

#include "core/types.h"

namespace g2::sim {

constexpr int kWorlds = 10;
constexpr int kLevelsPerWorld = 60;
constexpr int kCampaignLevels = kWorlds * kLevelsPerWorld;

// ---- Upgrades (CT 2) ---------------------------------------------------------------------------------------------

enum Family : u8 { kFamLantern, kFamBarrel, kFamTower, kFamAlly, kFamCharm, kFamGatecraft, kFamPower, kFamBlessing, kFamCount };

// Ids 1..50 in introduction order (CT 2's U01..U50); 0 is the plain wisp (damage bookkeeping).
enum UpgradeId : u8 {
    kUNone = 0,
    kUTwinLantern, kUQuickfire, kUSentry, kUCannon, kUWard,          // world 1
    kURadiant, kUEmber, kUTungsten, kUMinefield, kUComet,            // 2
    kUFrostLance, kUKindle, kUSpikes, kUFanfire, kUScatter,          // 3
    kUAcid, kUPurify, kUShrapnel, kUGlaive, kUMeteor,                // 4
    kUArc, kUTesla, kURocket, kUFlak, kUAirstrike,                   // 5
    kUSaw, kURicochet, kUTidal, kUGolem, kUWiden,                    // 6
    kURailgun, kULighthouse, kULucky, kUGolden, kUPhasing,           // 7
    kUMortar, kUKnights, kUDrones, kUChainlink, kUOverdrive,         // 8
    kUPlasma, kUSingularity, kUTimeWarp, kULaser, kUMomentum,        // 9
    kUPhoenix, kUBlastCore, kUStatic, kUPrism, kURally,              // 10
    kUCount
};

// Shot behaviour flags (a barrel's ammunition; charms add some at fire time).
enum ShotFlag : u32 {
    kSfAir = 1u << 0,         // hits flyers any time
    kSfPierceArmor = 1u << 1, // ignores armour
    kSfSplash = 1u << 2,      // splash on impact (radius in the def)
    kSfLob = 1u << 3,         // flies over everything to its target depth; does not use gates
    kSfHoming = 1u << 4,
    kSfBounce = 1u << 5,      // off the lane's edges and bumpers
    kSfReturn = 1u << 6,      // flies out and back (glaive)
    kSfChill = 1u << 7,
    kSfAcid = 1u << 8,
    kSfChain = 1u << 9,       // arcs to nearby enemies on a hit
    kSfPull = 1u << 10,       // drags enemies in (plasma orb)
    kSfPhaseHit = 1u << 11,   // can hit phased enemies
    kSfResist = 1u << 12,     // resists lures, gravity and wind (tungsten)
    kSfCone = 1u << 13,       // fired as a cone of pellets with a short range
    kSfBeam = 1u << 14,       // instant beam (railgun)
};

struct UpgradeDef {
    const char* name;
    const char* line;  // the card's one line
    u8 family, world;
    float rate[3];     // per rank: shots/s (barrels, towers), seconds between (powers), a factor (lantern, charms, gatecraft)
    float power[3];    // per rank: x P (barrels, lantern), x U (towers, powers, allies), or the charm's share
    float radius;      // splash, reach or range, m
    float speed;       // projectile speed, m/s
    u32 flags;         // ShotFlag for barrels; for towers kSfAir if it hits flyers
    float extra[3];    // per upgrade (documented by the verb that reads it)
};

extern const UpgradeDef kUpgrades[kUCount];
// What an upgrade does, in two or three words, under its name when it is taken (the owner, 2026-11-28: "a one line or a
// two-word description of the power up").
const char* upgradeShort(int u);

// ---- Power-ups (PROGRESSION 3): an orb on the lane; broken, a gift for a few seconds --------------------------------
// The owner (2026-11-28): "temporary powerups (5-10 secs) … lots and lots … 50x different kinds". Many lend an upgrade
// for their seconds (it reads its rank every tick); the rest are their own effect (World::pw).
enum PowerUpId : u8 {
    kPwNone = 0,
    kPwRapid, kPwGiant, kPwTwin, kPwFan, kPwRadiant, kPwKindle, kPwWide, kPwPierce, kPwBouncy, kPwHeal,
    kPwShield, kPwSlow, kPwGolden, kPwHoming, kPwExplosive, kPwFrost, kPwEmber, kPwChain, kPwAcid, kPwStarfall,
    kPwComets, kPwNoTraps, kPwCalc2, kPwPurify, kPwChainlink, kPwShrapnel, kPwMomentum, kPwWave, kPwNova, kPwMagnet,
    kPwCannon, kPwTungsten, kPwFrostLance, kPwScatter, kPwGlaive, kPwArc, kPwRocket, kPwSaw, kPwRailgun, kPwMortar,
    kPwPlasma, kPwMeteor, kPwAirstrike, kPwTidal, kPwBlackHole, kPwSentry, kPwDrones, kPwKnights, kPwOverdrive, kPwFrenzy,
    kPwTurbo, kPwDrift,  // the owner: "some power-ups can make bullets 4x speed or 0.5x speed"
    kPowerUps
};
struct PowerUpDef {
    const char* name;
    const char* line;   // two or three words, under its name
    u8 seconds;         // 0: at once (a heal, a strike)
    u8 upgrade;         // the upgrade it lends for its seconds (kUNone: its own effect)
    u16 unlock;         // the campaign level it first comes at
    u32 color;          // its orb's light
};
extern const PowerUpDef kPowerUpDefs[kPowerUps];

// ---- Enemies (CT 3) ----------------------------------------------------------------------------------------------

enum EnemyId : u8 {
    kENone = 0,
    kEGloom, kESkitter, kEBrute, kEShieldbearer, kECarrier,          // world 1
    kECinderImp, kEShellback, kEMagmaBloater, kEFireWeaver, kEEmberRunner,
    kEFrostWraith, kEIceGolem, kEYetiCharger, kEFrostSpitter, kESnowball,
    kESporeMother, kEVineCreeper, kEThornback, kERootBurrower, kELeechBloom,
    kEStormBat, kEThunderbird, kEGaleShaman, kESkyBarge, kESparkDrone,
    kEShellCrab, kEJelly, kETidecaller, kEPearlGuard, kEAngler,
    kEMirrorKnight, kESandWorm, kEDuneStalker, kEGlassGolem, kEMirageCaster,
    kECogPhalanx, kESteamTank, kEPistonRam, kEClockSpider, kERepairBot,
    kEVoidNull, kERiftWalker, kEGravityWell, kEStarEater, kEEclipsePriest,
    kEGloomKnight, kEHydra, kESoulReaper, kECorruptor, kEDread,
    kECount,
    // Children and summons (not in the fifty; drawn with a parent's look).
    kEMite = kECount, kESporeling, kEShard, kEIllusion, kEReflected, kEKindsTotal
};

enum Verb : u8 {
    kVWalk, kVRun, kVCharge, kVLeap, kVFly, kVBurrow, kVBlink, kVShoot, kVSupport, kVSummon, kVSabotage, kVField, kVHunt,
    kVCarry, kVRepair, kVSideways, kVEdge, kVRoll
};

enum Trait : u32 {
    kTAir = 1u << 0,
    kTPhase = 1u << 1,
    kTStealth = 1u << 2,
    kTAbsorb = 1u << 3,    // shots with power <= absorb heal it
    kTNull = 1u << 4,      // health counted in hits
    kTReflect = 1u << 5,
    kTRegen = 1u << 6,
    kTNoSlow = 1u << 7,
    kTNoKnock = 1u << 8,
    kTNoBurn = 1u << 9,
    kTFrontArmor = 1u << 10,  // armour only from the front
    kTBig = 1u << 11,         // drawn with its health above it
    kTSplit = 1u << 12,
    kTShield = 1u << 13,      // front shield
    kTBubble = 1u << 14,      // carries a bubble over its neighbours
    kTHeads = 1u << 15,       // the hydra's three heads
    kTPhalanx = 1u << 16,
    kTPoolOnDeath = 1u << 17,
    kTTrail = 1u << 18,       // leaves a trail that erases shots
    kTFrostTrail = 1u << 19,  // leaves frost pools that chill shots
};

struct EnemyDef {
    const char* name;
    const char* line;
    u8 world, verb, bite, pack;  // pack: how many come together by default
    float hp;      // x U (Void Null: hits)
    float armor;   // x P
    float speed;   // m/s
    float radius;  // m
    float shield;  // x U (front shield or bubble)
    u32 traits;
    float p[4];    // the verb's numbers (documented in world_enemy.cpp)
};

extern const EnemyDef kEnemies[kEKindsTotal];

// ---- Mountains (CT 4) --------------------------------------------------------------------------------------------

// A mountain is a set of mechanisms ("moves"), each a row with numbers. Titans list theirs per phase.
enum MoveType : u8 {
    kMvNone,
    kMvNests,      // p0 count, p1 period s, p2 erase radius
    kMvHive,       // flow rises to x(1 + p0) as health falls; caves = parts
    kMvTwin,       // two summits
    kMvErupt,      // p0 bombs, p1 period, p2 radius, p3 pool seconds
    kMvForge,      // a ÷p0 gate across the lane p1 m below the face
    kMvAsh,        // p0 period, p1 seconds, p2 enemy speed factor (an eclipse)
    kMvWalk,       // p0 m/s toward the lantern, p1 the losing line z (0: no losing line, stops there), p2 metres at most
    kMvIce,        // the top p0 m: shots at p1 speed; melts as health falls
    kMvRing,       // a shield ring: p0 gaps, p1 gap width m, p2 turn speed m/s
    kMvAvalanche,  // p0 period; a third of the lane
    kMvRegen,      // p0 share of health a second unless hit in the last p1 s
    kMvThorns,     // a wall of p0 share of health across p2 of the lane every p1 s (p1 0: once, at the phase's start)
    kMvSpores,     // spore clouds every p0 s, p1 radius, p2 share of crossing shots converted
    kMvRoots,      // a gate disabled for p1 s every p0 s
    kMvTotems,     // buffs: p0 armour (x P), p1 speed factor, p2 regen share
    kMvDrift,      // p0 amplitude m, p1 period s
    kMvLightning,  // p0 strikes, p1 period, p2 radius
    kMvDocks,      // flyer waves every p0 s, p1 how many
    kMvWind,       // p0 columns, p1 push m/s, p2 period they move
    kMvTide,       // p0 period, p1 shot speed factor, p2 share erased
    kMvWarren,     // all caves gone: core takes x p0
    kMvBubble,     // a bubble of p0 share of health over the face; regrows after p1 s
    kMvWhirl,      // a whirlpool radius p0 before the face; the eye takes x p1
    kMvMirror,     // front reflects p0 of hits; the outer thirds take full damage
    kMvSandglass,  // every p0 s enemies run x p1 or x p2
    kMvPrism,      // p0 facets; the lit one x p1, the others x p2; moves every p3 s
    kMvSandWalls,  // p0 sliding walls of p1 share of health
    kMvChime,      // every p0 s enemies x p1 speed for p2 s
    kMvArmory,     // enemies passing the forges get p0 armour (x P)
    kMvLayers,     // health in layers; a wall regrows if not broken within p0 s
    kMvCannon,     // a shell every p0 s at a tower or the lantern; p1 pips to the lantern
    kMvGravity,    // every p0 s: pull (shots x p1 speed, x p2 damage) or push (x p3 speed)
    kMvRifts,      // waves also come from p0 rifts at mid-lane
    kMvNull,       // the top p0 m erase shots below p1 x P power
    kMvShadow,     // real and shadow swap every p0 s; hits on the shadow heal p1 of their damage
    kMvHeart,      // beats every p0 s converting p1 of shots within p2 m of the face; between beats x p3
    kMvCorrupt,    // every p0 s the top p1 rows' multiply gates turn ÷2 for p2 s
    kMvMaw,        // inhale p0 s (core x p2), exhale p1 s (shots slowed, p3 die)
    kMvThrone,     // every wave elite
    kMvFlameWave,  // a band sweeping across the lane every p0 s (erases shots)
    kMvLavaPaths,  // the top half of the lane erases shots except two paths p0 m wide
    kMvFreezeRows, // every p0 s a gate row passes nothing for p1 s
    kMvShell,      // closed (armour p0 x P on the core); open p1 s of every p2 s, taking x p3 while open
    kMvMirage,     // p0 copies; only the real one takes damage; they shuffle every p1 s
    kMvSunbeam,    // a slow line sweeping the lane every p0 s
    kMvGears,      // every gate row slides in step: p0 amplitude, p1 period
    kMvEatRow,     // the top row's gates eaten one every p0 s; p1 meteors every p2 s
    kMvLightWall,  // every p0 s a wall of lightning sweeps down the lane
    kMvSwarm,      // waves of extra kinds: p0 kind, p1 count, p2 period
    kMvCount
};

struct MoveDef {
    u8 type;
    float p[4];
};

enum PartType : u8 { kPartNone, kPartCave, kPartNest, kPartVent, kPartPylon, kPartTotem, kPartRod, kPartDock, kPartBell,
                     kPartForge, kPartGear, kPartBrazier, kPartBulb, kPartAnchor, kPartEmitter, kPartSpur, kPartPod,
                     kPartRoot, kPartHinge, kPartDisc, kPartBarrel, kPartHorn, kPartSpire, kPartArm, kPartCount };

struct MountainDef {
    const char* name;
    const char* line;
    u8 world;
    bool titan;
    u8 partType;          // the parts this mountain carries
    u8 partCount;
    float partShare;      // each part's health, of the mountain's
    MoveDef moves[3];     // from the start
    float phaseAt[4];     // a Titan's phases begin when its health falls to these shares (0: none)
    MoveDef adds[4][2];   // the moves each phase adds
};

extern const MountainDef kMountains[51];  // 1..50

// ---- Gates (CT 1, GD 5) ------------------------------------------------------------------------------------------

// The calculator's gates (the owner, 2026-11-28: "we have tons and tons of symbols to use"): they work on a shot's power
// in the level's units (r = p / P). +N and -N add or take whole units; X^k raises (k 2 or 3); the root, the log
// (1 + its digits past the first) and the factorial reshape; x pi is a x3 that also lifts each shot by pi/3; a X + b is
// algebra (k = a, Gate::b = b). Integers only (the simulation's rule).
enum GateKind : u8 {
    kGMul, kGDiv, kGHeavy, kGReservoir, kGMystery, kGFlip, kGCharge, kGCountdown,
    kGAdd, kGSub, kGPow, kGRoot, kGLog, kGPi, kGFact, kGEquation, kGateKinds
};
// Whether a kind can only lower a shot's power (the stream should avoid it; its notes are muted).
constexpr bool gateHurts(int kind) { return kind == kGDiv || kind == kGSub || kind == kGRoot || kind == kGLog; }
enum GateMotion : u8 { kMoveStill, kMoveSlide, kMoveHop, kMoveBreath };

// ---- Worlds (CT 6) -----------------------------------------------------------------------------------------------

struct WorldDef {
    const char* name;
    const char* line;
    u8 enemies[5];    // introduced in this order
    u8 upgrades[5];
    u8 mountains[5];  // the fifth is the Titan
    i64 powerUnit;    // P
    float fight;      // the share of greedy's output the enemy cancels
    float margin;     // the bake's margin line (GD 12.6)
    float novice;     // the share of seeds the novice must win
    int maxMul, maxDiv, maxHeavy;
};

extern const WorldDef kWorldDefs[kWorlds];

const char* familyName(int f);
// The world (0-9) and local level (1-60) of a campaign level (1-600; beyond 600 the cycle of GD 12.2).
int worldOfLevel(int level);
int localOfLevel(int level);

}  // namespace g2::sim
