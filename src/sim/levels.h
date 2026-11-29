#pragma once
// The level machine (GD 12): a level number becomes a LevelDef through the world's calendar, a recipe and a seed; the
// bake's table (levels_baked.h) holds each level's seed and the scales it measured. ENDLESS stages come from the same
// recipes at run time (GD 13).

#include "sim/level.h"

namespace g2::sim {

enum Recipe : u8 {
    kRTerraces, kRFunnel, kRTwinRivers, kRChecker, kRVault, kRTollRoad, kRPendulum, kRStagger, kRIslands, kRCrossfire,
    kRHeavyOrWide, kRBigOne, kRReservoirRun, kRHopscotch, kRGateWar, kRBreathing, kRNarrows, kRMysteryRow, kRFlipLane,
    kRChargeIt, kRCountdown, kRFestivalField, kRDawnLine,
    // the calculator's (2026-11-28)
    kRPlusTimes, kRMinusField, kRSquareCombo, kRHazardSweep, kRAlgebraRows, kRTrapWeave, kRPiPath, kRFactorialVault,
    kRBoostRush, kRCalculator,
    // teach levels (PROGRESSION 7)
    kRTeachCharge, kRTeachFormula, kRecipeCount
};

struct BakedRow {
    u32 seed;      // 0: the level number's own
    float uScale;  // multiplies the formula's health unit
    float hScale;  // multiplies the formula's mountain health
    u8 flags;      // 1: accepted by every contract line
};

const char* recipeName(int r);
int levelKindOfLocal(int local);
bool isHardSpike(int local);
// A headline's teach level (PROGRESSION 2: PULSE 11, OVERCHARGE 14, formula rows 17, bombs 23 ...).
bool isTeachLevel(int number);
// The difficulty curve (PROGRESSION 6): the share of the best play's shots a player can miss on this level and still
// win. The bake sizes each level past the tutorial to it.
float levelSlack(int number);

// Level `number` (1, 2, ...). `seedOverride` != 0 lays it out with that seed instead of the baked one (the bake's search).
LevelDef makeLevel(int number, u32 seedOverride = 0, const BakedRow* row = nullptr);
// An ENDLESS stage (GD 13): the run's seed, the stage (1, 2, ...), the furthest world reached (0-9).
LevelDef makeStage(u64 runSeed, int stage, int worldsReached);
// The formula's health unit and mountain health for a level (before the bake's scales): its estimate of the stream.
void sizeLevel(LevelDef& d, float uScale, float hScale);

// The baked table: kCampaignLevels rows (levels_baked.inc).
const BakedRow& bakedRow(int number);
void setBakedRow(int number, const BakedRow& row);  // the bake's working copy

}  // namespace g2::sim
