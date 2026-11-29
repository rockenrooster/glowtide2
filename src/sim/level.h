#pragma once
// A level as data (TECH_SPEC 3.6): the lane, its objects, the mountain and its numbers, the enemy's plan and waves, where
// upgrades come from. Built by the generator (levels.cpp) from a level number and a seed and sized by the bake.

#include <cmath>

#include "core/types.h"
#include "sim/content.h"

namespace g2::sim {

constexpr float kHW = 5.0f;           // lane half-width
constexpr float kLauncherRange = 4.4f;
constexpr float kMuzzleZ = 1.0f;
constexpr float kCoreZ = 0.8f;

constexpr int kMaxGates = 48;  // one bit a gate in a shot
constexpr int kMaxBarriers = 12;
constexpr int kMaxBumpers = 12;
constexpr int kMaxSnuffers = 4;
constexpr int kMaxGeodes = 16;
constexpr int kMaxRings = 4;
constexpr int kMaxWaves = 20;
constexpr int kMaxDoors = 4;
constexpr int kMaxCurrents = 4;
constexpr int kMaxPool = 8;

enum LevelKind : u8 { kSiege, kFortress, kTitan, kHoldout, kGauntlet, kFestival, kKindCount };
enum Plan : u8 { kPlanSteady, kPlanPulse, kPlanPincer, kPlanLateSurge, kPlanEarlyRush, kPlanFlank, kPlanBruteLine, kPlanRunnerPacks, kPlanCount };
enum LaneClass : u8 { kSprint, kStandard, kLong };

struct Gate {
    float z = 20, cx = 0, hw = 1.5f;
    u8 kind = kGMul;      // GateKind
    u8 motion = kMoveStill;
    u8 hiddenKind = 0;    // a mystery gate's true kind
    u8 pad = 0;
    i32 k = 2;            // factor (divide: divisor; reservoir: wisps; charge and countdown: the top; +N and -N: N;
                          // x^k: k; an equation: its row of kFormula)
    float amp = 0, period = 4, phase = 0, breath = 0;
    // A temporary gate (a hazard, a bonus, a blinker; the owner: "some of those gates can be temporary too"): there from
    // t0 for t1 - t0 seconds (t1 0: always); with a cycle it comes back every `cycle` seconds.
    float t0 = 0, t1 = 0, cycle = 0;
};

// Seconds into the temporary gate's current visit (negative before its first).
inline float gateVisitTime(const Gate& G, float t) {
    const float s = t - G.t0;
    return G.cycle > 0 && s >= 0 ? s - std::floor(s / G.cycle) * G.cycle : s;
}
inline bool gatePresent(const Gate& G, float t) {
    if (G.t1 <= 0) return true;
    const float s = gateVisitTime(G, t);
    return s >= 0 && s < G.t1 - G.t0;
}

// The equation gates' sums (kGEquation; the owner, 2026-11-28: "algebra with all the complicated symbols … some are
// allowed to be crazy OP because most people won't even know what the equations equal"). r is a shot's power in units
// of P. A jackpot (kFxOP) is left out of what the bots and the sizing read, so it stays a bonus for who finds it.
enum FormulaNeeds : u8 { kFxSq = 1, kFxCube = 2, kFxRoot = 4, kFxPi = 8, kFxFact = 16 };
enum FormulaFlavor : u8 { kFxGood, kFxMixed, kFxTrap, kFxOP };
struct Formula {
    const char* label;  // as drawn (UTF-8)
    u8 needs, flavor;
};
constexpr int kFormulas = 25;
extern const Formula kFormula[kFormulas];
i64 formulaEval(int row, i64 r);  // saturating; never below 0
// A raising gate (x², x!, an equation) makes a shot at most this many units: chained squares otherwise reach the
// integers' end in a few rows and no mountain the bake can size survives one shot (levels 8 and 22 cleared in 5 s).
constexpr i64 kMaxShotUnits = 1000000;

// The calculator's f on a value x (World::applyMath's twin in doubles); a jackpot stays x (nobody knows what it equals).
inline double calcModel(int kind, i32 k, double x) {
    const double cap = x > double(kMaxShotUnits) ? x : double(kMaxShotUnits);
    double fx = x;
    switch (kind) {
        case kGAdd: fx = x + double(k > 1 ? k : 1); break;
        case kGSub: fx = x - double(k > 1 ? k : 1); break;
        case kGPow: fx = k >= 3 ? x * x * x : x * x; break;
        case kGRoot: fx = std::floor(std::sqrt(x)); break;
        case kGLog: { double r = x; fx = 1.0; while (r >= 10.0) r /= 10.0, fx += 1.0; break; }
        case kGFact: fx = 1.0; for (int i = 2; i <= int(x < 20.0 ? x : 20.0); ++i) fx *= double(i); break;
        case kGEquation: {
            const int row = k < 0 ? 0 : k >= kFormulas ? kFormulas - 1 : k;
            if (kFormula[row].flavor != kFxOP) fx = double(formulaEval(row, i64(x < 1e15 ? x : 1e15)));
            break;
        }
        default: break;
    }
    return fx < cap ? fx : cap;
}

// What a gate does to a stream along a straight line, for the bots and the sizing: C the shots for each fired wisp (a
// multiplier clones), R each shot's power in units of P, `rate` the wisps fired a second. The real gates act shot by
// shot (World::gates); this is their average.
inline void gateModel(int kind, i32 k, double& C, double& R, double rate) {
    if (kind >= kGAdd && kind <= kGEquation && kind != kGPi) {  // the calculator: a second's shots x become f(x)
        const double x = (rate > 0.1 ? rate : 0.1) * C, f = calcModel(kind, k, x);
        const double fx = f < x * 50.0 ? f : x * 50.0;  // a shot brings at most 50 (World::gates)
        C = fx > 0.0 ? fx / (rate > 0.1 ? rate : 0.1) : C * 0.02;
        return;
    }
    switch (kind) {
        case kGMul: case kGCharge: case kGCountdown: C *= double(k > 1 ? k : 1); break;
        case kGHeavy: R *= double(k > 1 ? k : 1); break;
        case kGDiv: R /= double(k > 1 ? k : 1); if (R < 1.0) { C *= R; R = 1.0; } break;
        case kGReservoir: C *= 1.3; break;
        case kGMystery: C *= 1.5; break;
        case kGPi: C *= 3.0; R *= 355.0 / 339.0; break;
        default: break;
    }
}

struct Barrier {
    float z = 20, x0 = -2, x1 = 2;
    i64 health = 100;
    float amp = 0, period = 4, phase = 0;  // a sliding wall
    u8 dormant = 0;                        // rises with a move (a ward wall)
};

struct Bumper {
    float x = 0, z = 20, r = 0.7f;
};

struct Snuffer {
    float z = 20, xa = -3, xb = 3, speed = 2.5f, phase = 0;
};

enum GeodeKind : u8 { kGeodePlain, kGeodeShielded, kGeodePair, kGeodeVault, kGeodeRunner, kGeodeCache,
                     kGeodeBoost };  // a boost orb: its upgrade for kBoostSeconds only (the owner: "temporary powerups")
constexpr float kBoostSeconds = 8.0f;

struct Geode {
    float t = 5;         // seconds after the start it appears (a cache: when its threshold falls)
    float x = 0, z0 = 0; // z0 0: at the mountain's foot
    float speed = 1.5f, amp = 0, period = 4, phase = 0, radius = 0.9f;
    float leaveAt = 0;   // a vault: anchored until then
    i64 hp = 50, shield = 0;
    u8 upgrade = kUQuickfire;
    u8 power = 0;        // a boost orb: its power-up (content.h)
    u8 kind = kGeodePlain;
    u8 group = 0;        // a choice pair shares a group
    u8 threshold = 0;    // a cache: 1, 2 or 3 (75, 50, 25%)
};

struct Ring {
    float t = 5, x = 0, z = 15;
    i64 charge = 200;
    u8 upgrade = kUCannon;
};

enum WaveSource : u8 { kFromFace, kFromDoor, kFromRift, kFromSky, kFromBurrow };
enum WaveTrigger : u8 { kAtTime, kAtThreshold };

struct Wave {
    float at = 10;  // seconds (kAtTime) or a share of the mountain's health (kAtThreshold)
    u8 trigger = kAtTime;
    u8 kind = kEGloom;
    u8 count = 8;
    u8 source = kFromFace;
    u8 elite = 0;   // elite traits (world_enemy.cpp)
    u8 formation = 0;  // 0 spread, 1 column, 2 row
    float x = 0;    // where (a column's x)
};

struct Door {
    i8 side = 1;  // -1 left, +1 right
    float z = 20;
};

struct Current {
    float z0 = 12, z1 = 18, x0 = -4, x1 = 0, push = 1.5f;
};

// A formula row (PROGRESSION 2): gates in a column that spell an equation; a shot through all of them in order hits
// three times as hard.
struct FormulaRow {
    u8 gates[3] = {};
    u8 n = 0;
    char label[20] = {};  // as shown over the first gate, e.g. "(x+3)²÷2"
};
constexpr int kMaxFormulas = 2;

struct LevelDef {
    int number = 1, world = 0, local = 1;
    int stage = 0;                // ENDLESS: the stage (0 in the campaign)
    u8 kind = kSiege;
    u8 recipe = 0;
    u8 plan = kPlanSteady;
    u8 laneClass = kStandard;
    u8 mountain = 1;              // kMountains index
    u8 baseKind = kEGloom;
    u8 mirror = 0;
    u8 handMade = 0;
    u8 ability = 0;       // PULSE (from level 11)
    u8 overcharge = 0;    // OVERCHARGE (from level 14)
    FormulaRow formulas[kMaxFormulas];
    u8 formulaCount = 0;
    u64 seed = 1;
    float len = 40;
    float targetT = 30;
    i64 P = 1, U = 1, H = 300;    // power unit, health unit, the mountain's health (GD 7.4)
    float baseFlow = 3;           // base-flow enemies a second (each of baseKind's health)
    float partScale = 1;          // the parts' health, times their share of H

    Gate gates[kMaxGates];
    int gateCount = 0;
    Barrier barriers[kMaxBarriers];
    int barrierCount = 0;
    Bumper bumpers[kMaxBumpers];
    int bumperCount = 0;
    Snuffer snuffers[kMaxSnuffers];
    int snufferCount = 0;
    Geode geodes[kMaxGeodes];
    int geodeCount = 0;
    Ring rings[kMaxRings];
    int ringCount = 0;
    Wave waves[kMaxWaves];
    int waveCount = 0;
    Door doors[kMaxDoors];
    int doorCount = 0;
    Current currents[kMaxCurrents];
    int currentCount = 0;
    u8 pool[kMaxPool] = {};       // the upgrades on offer
    int poolCount = 0;
    // First meetings shown as cards: kind of thing (1 enemy, 2 upgrade, 3 mountain, 4 gate kind) and its id.
    u8 newKind[4] = {}, newId[4] = {};
    int newCount = 0;

    bool hasEnemy() const { return kind != kFestival; }
    bool hasMountain() const { return kind != kHoldout && kind != kGauntlet && kind != kFestival; }
};

const char* kindName(int kind);
const char* gateKindName(int kind);

}  // namespace g2::sim
