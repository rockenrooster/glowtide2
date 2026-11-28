#pragma once
// A level as data (TECH_SPEC 3.6): the lane, its objects, the mountain and its numbers, the enemy's plan and waves, where
// upgrades come from. Built by the generator (levels.cpp) from a level number and a seed and sized by the bake.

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
    i32 k = 2;            // factor (divide: divisor; reservoir: wisps; charge and countdown: the top)
    float amp = 0, period = 4, phase = 0, breath = 0;
};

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

enum GeodeKind : u8 { kGeodePlain, kGeodeShielded, kGeodePair, kGeodeVault, kGeodeRunner, kGeodeCache };

struct Geode {
    float t = 5;         // seconds after the start it appears (a cache: when its threshold falls)
    float x = 0, z0 = 0; // z0 0: at the mountain's foot
    float speed = 1.5f, amp = 0, period = 4, phase = 0, radius = 0.9f;
    float leaveAt = 0;   // a vault: anchored until then
    i64 hp = 50, shield = 0;
    u8 upgrade = kUQuickfire;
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
