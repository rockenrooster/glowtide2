#pragma once
// Bots (TECH_SPEC 3.7): they play through the same input a person does. greedy: the best line with upgrades by worth;
// novice: late, noisy, takes only upgrades near its line; podless: greedy that never takes an upgrade; drafter: greedy
// with ENDLESS's draft choices. The bake, the worth test, the soak and the tests use them.

#include "core/rng.h"
#include "sim/world.h"

namespace g2::sim {

enum BotPolicy : u8 { kBotGreedy, kBotNovice, kBotPodless, kBotDrafter, kBotPolicies };

const char* botName(int policy);
int botByName(const char* name);

struct Bot {
    int policy = kBotGreedy;
    float aim = 0;
    int nextDecide = 0;
    bool charging = false;  // holding CHARGE for a comet past a NULL
    float nullT = 0;        // seconds its wisps have come up to a NULL and none got past
    float chargeUntil = 0;  // it charges comets until then, then fires plain to look again
    Rng rng;
    void reset(int p, u64 seed) {
        policy = p;
        aim = 0;
        nextDecide = 0;
        charging = false;
        nullT = chargeUntil = 0;
        rng.reseed(seed, 1234);
    }
    Input act(const World& w);
    // ENDLESS: which of the offered upgrades it takes (index into `offers`).
    int draft(const World& w, const u8* offers, int n, const u8* nextEnemies, int nextCount);
};

struct RunResult {
    bool won = false;
    float seconds = 0;
    int core = 0;
    i64 delivered = 0, spent = 0;
    i64 peakTide = 0;
    int peakShots = 0, peakEnemies = 0;
    int opened = 0;
    float left = 1;  // the share of the mountain's health still standing at the end
    i64 damageBy[kUCount] = {};
};

struct RunOptions {
    int policy = kBotGreedy;
    u64 noise = 0;
    float maxSeconds = 0;       // 0: 3.5 T
    float enemyScale = 1.0f;
    const u8* give = nullptr;   // upgrades granted at giveAt (the worth test)
    int giveCount = 0;
    float giveAt = 0;
    int giveCore = 0;           // ... or as soon as the core falls to this (a blessing is taken when it is needed)
    bool noUpgrades = false;    // geodes and rings never open (podless's view of the world)
    float miss = 0;             // the share of the lantern's wisps lost (PROGRESSION 6: the difficulty curve)
};

RunResult runLevel(const LevelDef& d, const RunOptions& o, World* scratch = nullptr);

}  // namespace g2::sim
