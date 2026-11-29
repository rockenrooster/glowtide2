#include "sim/world.h"

#include <cmath>
#include <cstring>

#include "core/tuning.h"

namespace g2::sim {

namespace {

constexpr i64 kTideMarks[] = {100, 1000, 10000, 100000, 1000000, 10000000, 100000000, 1000000000LL, 10000000000LL};

template <typename T>
void allocArr(T*& p, int n) {
    p = new T[size_t(n)];
    std::memset(static_cast<void*>(p), 0, sizeof(T) * size_t(n));
}

inline u64 fnv(u64 h, const void* p, size_t n) {
    const u8* b = static_cast<const u8*>(p);
    for (size_t i = 0; i < n; ++i) {
        h ^= b[i];
        h *= 1099511628211ULL;
    }
    return h;
}

inline i64 satMul(i64 a, i64 b) {
    constexpr i64 kMax = INT64_MAX / 4;
    if (a <= 0 || b <= 0) return a * b;
    if (a > kMax / b) return kMax;
    return a * b;
}

inline i64 satAdd(i64 a, i64 b) {
    constexpr i64 kMax = INT64_MAX / 4;
    if (b > 0 && a > kMax - b) return kMax;
    return a + b;
}

inline i64 scaleP(i64 p, float f) {
    const double v = double(p) * double(f);
    return v > double(INT64_MAX / 4) ? INT64_MAX / 4 : i64(v + 0.5);
}

}  // namespace

float easedWave(float p) {
    p -= std::floor(p);
    const float s = p < 0.5f ? p * 2.0f : (1.0f - p) * 2.0f;
    const float e = s * s * (3.0f - 2.0f * s);
    return 2.0f * e - 1.0f;
}

float dsin(float a) {
    const float twoPi = 6.283185307f;
    a = a - twoPi * std::floor(a / twoPi + 0.5f);  // [-pi, pi]
    float x = a;
    if (x > 1.5707963f) x = 3.1415927f - x;
    else if (x < -1.5707963f) x = -3.1415927f - x;
    const float x2 = x * x;
    return x * (1.0f - x2 * (0.16666667f - x2 * (0.0083333333f - x2 * 0.00019841270f)));
}

float dcos(float a) { return dsin(a + 1.5707963f); }

float gateXAt(const Gate& g, float t) {
    if (g.motion == kMoveSlide) return g.cx + g.amp * easedWave(t / g.period + g.phase);
    if (g.motion == kMoveHop) {
        const float cross = 0.25f, cycle = 2.0f * (g.period + cross);
        float p = t / cycle + g.phase;
        p = (p - std::floor(p)) * cycle;
        float s;
        if (p < g.period) s = -1.0f;
        else if (p < g.period + cross) {
            const float u = (p - g.period) / cross;
            s = -1.0f + 2.0f * u * u * (3.0f - 2.0f * u);
        } else if (p < 2.0f * g.period + cross) s = 1.0f;
        else {
            const float u = (p - 2.0f * g.period - cross) / cross;
            s = 1.0f - 2.0f * u * u * (3.0f - 2.0f * u);
        }
        return g.cx + g.amp * s;
    }
    return g.cx;
}

float gateHwAt(const Gate& g, float t) { return g.motion == kMoveBreath ? g.hw * (0.9f + 0.3f * easedWave(t / g.breath + g.phase)) : g.hw; }

float planFlow(int plan, float t, float T) {
    switch (plan) {
        case kPlanPulse: {
            const float P = T / maxv(1.0f, std::floor(T / 5.0f + 0.5f));
            float p = t / P;
            p -= std::floor(p);
            return p < 0.5f ? 1.8f : 0.2f;
        }
        case kPlanLateSurge: return t < 0.5f * T ? 0.6f : 1.4f;
        case kPlanEarlyRush: return t < 8.0f ? 1.6f : (T > 9.0f ? (T - 12.8f) / (T - 8.0f) : 1.0f);
        case kPlanBruteLine: return 0.6f;
        case kPlanRunnerPacks: return 0.7f;
        default: return 1.0f;
    }
}

const char* kindName(int kind) {
    static const char* const k[kKindCount] = {"SIEGE", "FORTRESS", "TITAN", "HOLDOUT", "GAUNTLET", "FESTIVAL"};
    return kind >= 0 && kind < kKindCount ? k[kind] : "";
}

const char* gateKindName(int kind) {
    static const char* const k[kGateKinds] = {"MULTIPLY", "DIVIDE", "HEAVY", "RESERVOIR", "MYSTERY", "FLIP", "CHARGING", "COUNTDOWN",
                                              "PLUS", "MINUS", "POWER", "ROOT", "LOG", "PI", "FACTORIAL", "EQUATION"};
    return kind >= 0 && kind < kGateKinds ? k[kind] : "";
}

// The equations (level.h's note): good ones, ones that turn on a shot's size, traps that snuff a fresh or a strong
// shot, and jackpots. formulaEval's switch follows the rows.
const Formula kFormula[kFormulas] = {
    {"x\xC2\xB2+1", kFxSq, kFxGood},                   // 0  x^2 + 1
    {"2x\xC2\xB2", kFxSq, kFxGood},                    // 1  2x^2
    {"(x+1)\xC2\xB2", kFxSq, kFxGood},                 // 2
    {"x\xC2\xB2+x", kFxSq, kFxGood},                   // 3
    {"(x+x)\xC2\xB2", kFxSq, kFxGood},                 // 4  4x^2
    {"x\xC2\xB2-x", kFxSq, kFxTrap},                   // 5  0 for a fresh shot
    {"x\xC2\xB2\xC3\xB7" "2", kFxSq, kFxTrap},         // 6  x^2 / 2: 0 for a fresh shot
    {"1\xC3\xB7x", 0, kFxTrap},                        // 7  0 for any shot stronger than one
    {"(x\xC2\xB2)\xC2\xB2", kFxSq, kFxOP},             // 8  x^4
    {"\xE2\x88\x9Ax+3", kFxRoot, kFxMixed},            // 9
    {"3\xE2\x88\x9Ax", kFxRoot, kFxMixed},             // 10
    {"\xE2\x88\x9A(x+8)", kFxRoot, kFxMixed},          // 11
    {"x-\xE2\x88\x9Ax", kFxRoot, kFxTrap},             // 12 0 for a fresh shot
    {"\xCF\x80x+1", kFxPi, kFxGood},                   // 13
    {"\xCF\x80x\xC2\xB2", kFxPi | kFxSq, kFxGood},     // 14
    {"x\xC3\xB7\xCF\x80", kFxPi, kFxTrap},             // 15 0 for a fresh shot
    {"x\xC2\xB3-5", kFxCube, kFxMixed},                // 16
    {"x\xC2\xB3\xC3\xB7x", kFxCube, kFxGood},          // 17 x^2 in disguise
    {"(x\xC2\xB3)\xC2\xB2", kFxCube | kFxSq, kFxOP},   // 18 x^6
    {"x!+2", kFxFact, kFxGood},                        // 19
    {"x!-x", kFxFact, kFxTrap},                        // 20 0 for shots of 1 and 2
    {"(x+2)!", kFxFact, kFxOP},                        // 21
    {"(x+3)!", kFxFact, kFxOP},                        // 22
    {"(2x)!", kFxFact, kFxOP},                         // 23
    {"(x!)\xC2\xB2", kFxFact | kFxSq, kFxOP},          // 24
};

namespace {
i64 isqrt(i64 r) {
    i64 s = i64(std::sqrt(double(r)));
    while (s > 0 && s * s > r) --s;
    while ((s + 1) * (s + 1) <= r) ++s;
    return s;
}
i64 factorial(i64 n) {
    i64 f = 1;
    for (i64 k = 2; k <= minv<i64>(n, 20); ++k) f = satMul(f, k);
    return f;
}
i64 piTimes(i64 r) { return satMul(r, 355) / 113; }
}  // namespace

i64 formulaEval(int row, i64 r) {
    r = clampv<i64>(r, 0, INT64_MAX / 4);
    const i64 sq = satMul(r, r);
    switch (row) {
        case 0: return satAdd(sq, 1);
        case 1: return satMul(sq, 2);
        case 2: return satMul(r + 1, r + 1);
        case 3: return satAdd(sq, r);
        case 4: return satMul(sq, 4);
        case 5: return sq - r;
        case 6: return sq / 2;
        case 7: return r == 1 ? 1 : 0;
        case 8: return satMul(sq, sq);
        case 9: return isqrt(r) + 3;
        case 10: return 3 * isqrt(r);
        case 11: return isqrt(satAdd(r, 8));
        case 12: return r - isqrt(r);
        case 13: return satAdd(piTimes(r), 1);
        case 14: return piTimes(sq);
        case 15: return satMul(r, 113) / 355;
        case 16: return maxv<i64>(0, satMul(sq, r) - 5);
        case 17: return sq;
        case 18: {
            const i64 c = satMul(sq, r);
            return satMul(c, c);
        }
        case 19: return satAdd(factorial(r), 2);
        case 20: return maxv<i64>(0, factorial(r) - r);
        case 21: return factorial(r + 2);
        case 22: return factorial(r + 3);
        case 23: return factorial(satMul(r, 2));
        case 24: {
            const i64 f = factorial(r);
            return satMul(f, f);
        }
        default: return r;
    }
}

// ---------------------------------------------------------------------------------------------------------------
World::~World() {
    if (!allocated_) return;
    delete[] s.x; delete[] s.z; delete[] s.xp; delete[] s.zp; delete[] s.vx; delete[] s.vz; delete[] s.z0;
    delete[] s.tx; delete[] s.tz; delete[] s.power; delete[] s.power0; delete[] s.bits; delete[] s.flags; delete[] s.state;
    delete[] s.kind; delete[] s.aux; delete[] s.hits; delete[] s.chain; delete[] s.seed; delete[] s.born; delete[] s.lastEnemy;
    delete[] e.x; delete[] e.z; delete[] e.xp; delete[] e.zp; delete[] e.vx; delete[] e.push; delete[] e.timer; delete[] e.phase;
    delete[] e.height; delete[] e.chill; delete[] e.frozen; delete[] e.burnT; delete[] e.acidT; delete[] e.speedMul;
    delete[] e.hp; delete[] e.hpMax; delete[] e.shield; delete[] e.armor; delete[] e.burn; delete[] e.acid; delete[] e.hp2;
    delete[] e.hp3; delete[] e.lastHit; delete[] e.born; delete[] e.kind; delete[] e.state; delete[] e.elite; delete[] e.chillN;
    delete[] e.gen; delete[] e.seed; delete[] e.carry; delete[] e.flags; delete[] e.target; delete[] e.group;
    delete[] sStart_; delete[] sOrder_; delete[] eStart_; delete[] eOrder_; delete[] cursor_;
    delete[] pushX_; delete[] pushZ_; delete[] sx_; delete[] sz_; delete[] sr_;
}

void World::allocate() {
    const int S = kMaxShots, E = kMaxEnemies;
    allocArr(s.x, S); allocArr(s.z, S); allocArr(s.xp, S); allocArr(s.zp, S); allocArr(s.vx, S); allocArr(s.vz, S);
    allocArr(s.z0, S); allocArr(s.tx, S); allocArr(s.tz, S); allocArr(s.power, S); allocArr(s.power0, S); allocArr(s.bits, S);
    allocArr(s.flags, S); allocArr(s.state, S); allocArr(s.kind, S); allocArr(s.aux, S); allocArr(s.hits, S); allocArr(s.chain, S);
    allocArr(s.seed, S); allocArr(s.born, S); allocArr(s.lastEnemy, S);
    allocArr(e.x, E); allocArr(e.z, E); allocArr(e.xp, E); allocArr(e.zp, E); allocArr(e.vx, E); allocArr(e.push, E);
    allocArr(e.timer, E); allocArr(e.phase, E); allocArr(e.height, E); allocArr(e.chill, E); allocArr(e.frozen, E);
    allocArr(e.burnT, E); allocArr(e.acidT, E); allocArr(e.speedMul, E); allocArr(e.hp, E); allocArr(e.hpMax, E);
    allocArr(e.shield, E); allocArr(e.armor, E); allocArr(e.burn, E); allocArr(e.acid, E); allocArr(e.hp2, E); allocArr(e.hp3, E);
    allocArr(e.lastHit, E); allocArr(e.born, E); allocArr(e.kind, E); allocArr(e.state, E); allocArr(e.elite, E);
    allocArr(e.chillN, E); allocArr(e.gen, E); allocArr(e.seed, E); allocArr(e.carry, E); allocArr(e.flags, E);
    allocArr(e.target, E); allocArr(e.group, E);
    const int cells = kGridW * kGridMaxH + 1;
    allocArr(sStart_, cells + 1); allocArr(eStart_, cells + 1); allocArr(cursor_, cells);
    allocArr(sOrder_, S); allocArr(eOrder_, E);
    allocArr(pushX_, S); allocArr(pushZ_, S); allocArr(sx_, S); allocArr(sz_, S); allocArr(sr_, S);
    allocated_ = true;
}

void World::init(const LevelDef& d, u64 noiseSeed) {
    if (!allocated_) allocate();
    def = d;
    tickCount = 0;
    launcherX = 0;
    shotCredit = 1;
    firing = false;
    s.n = e.n = 0;
    eventCount = 0;
    fizzleCount = 0;
    comboShown = 0;
    pulseCharge = 1;
    bankT = 0;
    bank = 0;
    charging = false;
    missAcc = 0;
    runArmor = 0, runSpeed = 1, enemyArmorBonus = 0, enemySpeedBonus = 1;  // ENDLESS sets its curses after init
    rng_.reseed(def.seed ^ hash64(noiseSeed + 0x51ED27u), 0x2545F4914F6CDD1DULL);
    for (int g = 0; g < def.gateCount; ++g) {
        const Gate& G = def.gates[g];
        gateX[g] = gateXAt(G, 0);
        gateHw[g] = gateHwAt(G, 0);
        gateCarry[g] = 0;
        gateBatchN[g] = 0;
        gateBatchStart[g] = -1000;
        formulaLast[g] = -1;
        gateKind[g] = G.kind;
        gateK[g] = G.kind == kGCharge ? 2 : G.k;
        gateFill[g] = G.kind == kGReservoir ? G.k : 0;
        gateSabotage[g] = -1;
        gateSabMode[g] = 0;
        gateEatT[g] = 0;
        gateGone[g] = 0;
        gateOffUntil[g] = gateCorruptUntil[g] = gateGoldUntil[g] = 0;
        gateRevealed[g] = G.kind != kGMystery;
        gatePassTotal[g] = 0;
    }
    for (int f = 0; f < def.formulaCount; ++f)  // the gate each formula row ends at
        if (def.formulas[f].n >= 2) formulaLast[def.formulas[f].gates[def.formulas[f].n - 1]] = i8(f);
    for (int b = 0; b < def.barrierCount; ++b) {
        barrierHealth[b] = def.barriers[b].dormant ? 0 : def.barriers[b].health;
        barrierShift[b] = 0;
    }
    for (int i = 0; i < def.snufferCount; ++i) {
        const Snuffer& S = def.snuffers[i];
        snufferX[i] = (S.xa + S.xb) * 0.5f + (S.xb - S.xa) * 0.5f * easedWave(S.phase);
    }
    for (int i = 0; i < kMaxGeodes; ++i) {
        geodeState[i] = 0;
        geodeX[i] = geodeZ[i] = geodePrevZ_[i] = 0;
        geodeHp[i] = i < def.geodeCount ? maxv<i64>(1, def.geodes[i].hp) : 0;
        geodeShield[i] = i < def.geodeCount ? maxv<i64>(0, def.geodes[i].shield) : 0;
    }
    for (int i = 0; i < kMaxRings; ++i) ringState[i] = 0, ringCharge[i] = 0;
    for (int i = 0; i < kMaxWaves; ++i) waveDone[i] = 0;
    for (int i = 0; i < kMaxProjectiles; ++i) proj[i].alive = false;
    for (int i = 0; i < kMaxStrikes; ++i) strikes[i].alive = false;
    for (int i = 0; i < kMaxPools; ++i) pools[i].alive = false;
    coreMax = int(tune.coreHealth);
    core = coreMax;
    result = Result::None;
    endTick = -1;
    produced = delivered = spent = cancelled = 0;
    tide = peakTide = 0;
    peakShots = peakEnemies = 0;
    kills = 0;
    lowestEnemyZ = 1e9f;
    coreHit = false;
    for (int k = 0; k < kEKindsTotal; ++k) pipsLostTo[k] = 0;
    upgradesOpened = upgradesShown = 0;
    owed_ = 0;
    packT_ = tune.emitterDelay + 3.0f;
    lineT_ = tune.emitterDelay + 2.0f;
    doorNext_ = 0;
    tideMark_ = 0;
    capS_ = clampv(int(tune.capS), 256, kMaxShots - 64);
    capE_ = clampv(int(tune.capE), 64, kMaxEnemies - 32);
    reserve_ = clampv(int(tune.capReserve), 0, capS_ / 4);
    smooth_ = kTick / (tune.dragSmoothing + kTick);
    fanKeep_ = tune.fanDecay / (tune.fanDecay + kTick);
    gridH_ = clampv(int((def.len + 10.0f) / kCell) + 1, 8, kGridMaxH);
    upgradesInit();
    mountainInit();
}

void World::addEvent(u8 type, float x, float z, i32 a, i32 b, i64 v, float x2, float z2) {
    if (eventCount < kMaxEvents) events[eventCount++] = {type, x, z, x2, z2, a, b, v};
}

// ---- queries ---------------------------------------------------------------------------------------------------
int World::lanternCount() const {
    const int r = rank(kUTwinLantern);
    return r ? int(kUpgrades[kUTwinLantern].extra[ri(kUTwinLantern)]) : 1;
}

float World::lanternX(int k) const {
    // The first at the aim point; the others alternate right and left of it (CT U01), 0.9 m apart.
    const float gap = tune.lanternGap;
    if (k == 0) return launcherX;
    const int side = (k & 1) ? 1 : -1;
    const int step = (k + 1) / 2;
    return launcherX + float(side * step) * gap;
}

float World::aimMin() const {
    const int n = lanternCount();
    return -kLauncherRange + float(n / 2) * tune.lanternGap;
}

float World::aimMax() const {
    const int n = lanternCount();
    return kLauncherRange - float((n - 1 + 1) / 2) * tune.lanternGap;
}

float World::fireRate() const {
    float r = tune.fireRate;
    if (rank(kUQuickfire)) r *= kUpgrades[kUQuickfire].rate[ri(kUQuickfire)] * over(kUQuickfire);
    if (time() < overdriveUntil) r *= kUpgrades[kUOverdrive].power[0];
    if (time() < rallyUntil) r *= 1.5f;
    if (time() < fireSlowUntil) r *= 0.5f;
    if (pw(kPwRapid)) r *= 2.0f;   // power-ups
    if (pw(kPwFrenzy)) r *= 1.6f;
    return r;
}

i64 World::wispPower() const {
    i64 p = maxv<i64>(1, def.P);
    if (rank(kURadiant)) p = satMul(p, i64(kUpgrades[kURadiant].power[ri(kURadiant)] * over(kURadiant)));
    if (pw(kPwGiant) || pw(kPwFrenzy)) p = satMul(p, 2);  // power-ups
    if (pw(kPwDrift)) p = satMul(p, 2);  // DRIFT: half the speed, twice the hit
    return p;
}

float World::shotRadius(int i) const {
    const int k = s.kind[i];
    if (k == 0) {
        const i64 rel = s.power[i] / maxv<i64>(1, def.P);
        return rel < 10 ? 0.22f : rel < 100 ? 0.30f : rel < 1000 ? 0.40f : rel < 10000 ? 0.52f : 0.65f;
    }
    switch (k) {
        case kUCannon: return 0.34f;
        case kUSaw: return 0.40f;
        case kUGlaive: return 0.38f;
        case kUPlasma: return 0.55f;
        case kUMortar: return 0.30f;
        case kURocket: return 0.24f;
        default: return 0.2f;
    }
}

float World::enemyRadius(int i) const { return kEnemies[e.kind[i]].radius * (e.elite[i] ? 1.12f : 1.0f); }

bool World::enemyAir(int i) const {
    const u32 tr = kEnemies[e.kind[i]].traits;
    if (tr & kTAir) return e.state[i] != kEsSwoop && e.z[i] > 6.0f;
    return e.state[i] == kEsLeap && e.height[i] > 0.4f;
}

bool World::enemyPhased(int i) const {
    if (!(kEnemies[e.kind[i]].traits & kTPhase)) return false;
    if (e.flags[i] & kEfRevealed) return false;
    const float cyc = kEnemies[e.kind[i]].p[1];
    float p = (time() + float(e.seed[i]) * 0.013f) / maxv(0.5f, cyc);
    p -= std::floor(p);
    return p >= 0.5f;
}

bool World::enemyHidden(int i) const {
    if (!(kEnemies[e.kind[i]].traits & kTStealth)) return e.state[i] == kEsBurrowed;
    return !(e.flags[i] & kEfRevealed) && e.z[i] > 10.0f;
}

float World::goalLeft() const {
    switch (def.kind) {
        case kHoldout: return 1.0f - minv(1.0f, time() / maxv(1.0f, def.targetT));
        case kFestival: return 1.0f - minv(1.0f, time() / tune.festivalSeconds);
        case kGauntlet: {
            int left = 0;
            for (int w = 0; w < def.waveCount; ++w) left += waveDone[w] ? 0 : 1;
            return float(left + (e.n > 0 ? 1 : 0)) / float(maxv(1, def.waveCount + 1));
        }
        default: {
            const double tot = double(m.hpMax) + double(m.hp2Max);
            return float((double(maxv<i64>(0, m.hp)) + double(maxv<i64>(0, m.hp2))) / maxv(1.0, tot));
        }
    }
}

int World::gateKindNow(int g) const {
    if (!gateRevealed[g]) return kGMystery;
    int k = gateKind[g];
    if (k == kGFlip) {
        float p = (time() + def.gates[g].phase * 6.0f) / 6.0f;
        p -= std::floor(p);
        k = p < 0.5f ? kGMul : kGDiv;
    }
    if ((k == kGMul || k == kGCharge || k == kGCountdown) &&
        ((gateSabotage[g] >= 0 && gateSabMode[g] == 0) || tickCount < gateCorruptUntil[g]))
        return rank(kUPurify) >= 3 ? k : kGDiv;
    if (k == kGDiv && rank(kUPurify) >= 2) return kGMul;
    return k;
}

float World::gateFactorShown(int g) const {
    const int k = gateKindNow(g);
    const Gate& G = def.gates[g];
    const bool corrupted = (gateSabotage[g] >= 0 && gateSabMode[g] == 0) || tickCount < gateCorruptUntil[g];
    const bool gold = tickCount < gateGoldUntil[g];
    if (k == kGMystery) return 0;
    if (k == kGDiv) {
        if (corrupted && gateKind[g] != kGDiv && gateKind[g] != kGFlip) return 2;
        int d = gateKind[g] == kGFlip ? G.k : G.k;
        if (rank(kUPurify) == 1) d = maxv(1, d / 2);
        return gold ? 1.0f : float(d);
    }
    if (k == kGMul && gateKind[g] == kGDiv && rank(kUPurify) >= 2) return gold ? 4.0f : 2.0f;
    if (k == kGReservoir) return float(gateFill[g]);
    switch (k) {  // the calculator: what a fresh shot gains, for the notes and the bots' quick reads
        case kGAdd: return float(1 + G.k);
        case kGSub: case kGRoot: case kGLog: return float(maxv(2, G.k));
        case kGPow: return G.k >= 3 ? 8.0f : 4.0f;
        case kGPi: return gold ? 6.28f : 3.14f;
        case kGFact: return 6.0f;
        case kGEquation: return float(clampv<i64>(formulaEval(clampv(G.k, 0, kFormulas - 1), 1), 2, 99));
        default: break;
    }
    float f = float(k == kGCharge || k == kGCountdown ? gateK[g] : G.k);
    if (k == kGMul || k == kGCharge || k == kGCountdown) {
        if (rank(kUKindle)) f = std::ceil(f * kUpgrades[kUKindle].power[ri(kUKindle)]);
    } else if (k == kGHeavy) {
        if (rank(kUKindle) >= 3) f += 1;
    }
    if (gold) f *= 2;
    return f;
}

float World::gateHwNow(int g) const {
    float hw = gateHw[g];
    if (rank(kUWiden)) hw *= kUpgrades[kUWiden].power[ri(kUWiden)];
    if (pw(kPwFrenzy)) hw *= 1.3f;
    return hw;
}

bool World::gateWorking(int g) const {
    const Gate& G = def.gates[g];
    if (!gatePresent(G, time())) return false;  // a temporary gate not there now
    return !gateGone[g] && tickCount >= gateOffUntil[g] && !(gateSabotage[g] >= 0 && gateSabMode[g] == 1);
}

// A calculator gate on a shot's x (Shots::val, in units of P; GateKind's note): f(x). A raising gate makes at most
// max(kMaxShotUnits, x) (level.h).
i64 World::applyMath(int kind, int g, i64 x) const {
    const Gate& G = def.gates[g];
    x = maxv<i64>(1, x);
    const i64 cap = maxv(kMaxShotUnits, x);
    switch (kind) {
        case kGAdd: return minv(satAdd(x, maxv(1, G.k)), cap);
        case kGSub: return maxv<i64>(0, x - maxv(1, G.k));
        case kGPow: {
            i64 out = x;
            for (int e = 1; e < clampv(G.k, 2, 3); ++e) out = satMul(out, x);
            return minv(out, cap);
        }
        case kGRoot: return maxv<i64>(1, isqrt(x));
        case kGLog: {
            i64 q = x, d = 1;
            while (q >= 10) q /= 10, ++d;
            return d;
        }
        case kGFact: return minv(factorial(x), cap);
        case kGEquation: return minv(formulaEval(clampv(G.k, 0, kFormulas - 1), x), cap);
        default: return x;
    }
}

float World::enemySpeedFactor() const {
    float f = (pw(kPwSlow) ? 0.35f : 1.0f) * enemySpeedBonus;  // SLOW-MO; totems, ENDLESS's curse
    for (int k = 0; k < m.moveCount; ++k) {
        const ActiveMove& A = m.moves[k];
        switch (A.def.type) {
            case kMvAsh: if (A.s > 0) f *= A.def.p[2]; break;
            case kMvChime: if (A.s > 0) f *= A.def.p[1]; break;
            case kMvSandglass: f *= A.s > 0 ? A.def.p[1] : A.def.p[2]; break;
            case kMvGravity: if (m.gravity < 0) f *= 1.3f; break;
            default: break;
        }
    }
    if (timeWarped()) f *= kUpgrades[kUTimeWarp].power[0];
    return f;
}

float World::shotSpeedFactor(float x, float z) const {
    float f = 1.0f;
    const float face = m.faceZ;
    for (int k = 0; k < m.moveCount; ++k) {
        const ActiveMove& A = m.moves[k];
        switch (A.def.type) {
            case kMvIce: {
                const float band = A.def.p[0] * float(m.hp) / float(maxv<i64>(1, m.hpMax));
                if (z > face - band) f *= A.def.p[1];
                break;
            }
            case kMvTide: if (A.s > 0 && std::fabs(z - A.s) < 1.5f) f *= A.def.p[1]; break;
            case kMvGravity: f *= m.gravity > 0 ? A.def.p[1] : A.def.p[3]; break;
            case kMvMaw: if (m.inhale) f *= 1.5f; else f *= 0.6f; break;
            default: break;
        }
    }
    for (int p = 0; p < kMaxPools; ++p) {
        const Pool& P = pools[p];
        if (!P.alive || (P.kind != kPoolTimeMine && P.kind != kPoolFrost)) continue;
        const float dx = x - P.x, dz = z - P.z;
        if (dx * dx + dz * dz < P.r * P.r) f *= P.kind == kPoolTimeMine ? 0.4f : 0.6f;
    }
    return f;
}

// ---- grid ------------------------------------------------------------------------------------------------------
int World::cellOf(float x, float z) const {
    const int cx = clampv(int((x + 6.0f) * (1.0f / kCell)), 0, kGridW - 1);
    const int cz = clampv(int((z + 4.0f) * (1.0f / kCell)), 0, gridH_ - 1);
    return cz * kGridW + cx;
}

void World::buildGrid() {
    const int cells = kGridW * gridH_;
    std::memset(sStart_, 0, sizeof(int) * size_t(cells + 1));
    for (int i = 0; i < s.n; ++i) ++sStart_[cellOf(s.x[i], s.z[i]) + 1];
    for (int c = 0; c < cells; ++c) sStart_[c + 1] += sStart_[c];
    std::memcpy(cursor_, sStart_, sizeof(int) * size_t(cells));
    for (int i = 0; i < s.n; ++i) sOrder_[cursor_[cellOf(s.x[i], s.z[i])]++] = i;
    std::memset(eStart_, 0, sizeof(int) * size_t(cells + 1));
    for (int i = 0; i < e.n; ++i) ++eStart_[cellOf(e.x[i], e.z[i]) + 1];
    for (int c = 0; c < cells; ++c) eStart_[c + 1] += eStart_[c];
    std::memcpy(cursor_, eStart_, sizeof(int) * size_t(cells));
    for (int i = 0; i < e.n; ++i) eOrder_[cursor_[cellOf(e.x[i], e.z[i])]++] = i;
}

// Pairs push apart (G1 5.5): wisps among wisps, enemies among enemies; each pair once (the cell, then E, NW, N, NE).
void World::separate() {
    const float k = tune.sepRadius, maxPush = tune.sepSpeed * kTick;
    const int W = kGridW;
    for (int team = 0; team < 2; ++team) {
        const int n = team == 0 ? s.n : e.n;
        const int* start = team == 0 ? sStart_ : eStart_;
        const int* order = team == 0 ? sOrder_ : eOrder_;
        for (int q = 0; q < n; ++q) {
            const int i = order[q];
            if (team == 0) {
                sx_[q] = s.x[i];
                sz_[q] = s.z[i];
                // Only wisps crowd; other ammunition and lobbed or orbiting shots pass through the crowd.
                sr_[q] = (s.kind[i] == 0 && !(s.state[i] & kSsOrbit)) ? shotRadius(i) : 0.0f;
            } else {
                sx_[q] = e.x[i];
                sz_[q] = e.z[i];
                sr_[q] = (enemyAir(i) || e.state[i] == kEsBurrowed) ? 0.0f : enemyRadius(i);
            }
            pushX_[q] = pushZ_[q] = 0;
        }
        for (int cz = 0; cz < gridH_; ++cz) {
            for (int cx = 0; cx < W; ++cx) {
                const int c = cz * W + cx;
                const int a0 = start[c], a1 = start[c + 1];
                if (a0 == a1) continue;
                int rb[2], re[2], nr = 0;
                if (cx + 1 < W) rb[nr] = start[c + 1], re[nr++] = start[c + 2];
                if (cz + 1 < gridH_) {
                    const int x0 = maxv(0, cx - 1), x1 = minv(W - 1, cx + 1);
                    rb[nr] = start[c + W + (x0 - cx)];
                    re[nr++] = start[c + W + (x1 - cx) + 1];
                }
                for (int q = a0; q < a1; ++q) {
                    const float ri = sr_[q];
                    if (ri <= 0) continue;
                    const float xi = sx_[q], zi = sz_[q];
                    float px = 0, pz = 0;
                    auto pair = [&](int t) {
                        if (sr_[t] <= 0) return;
                        const float dx = xi - sx_[t], dz = zi - sz_[t];
                        const float minD = (ri + sr_[t]) * k;
                        const float d2 = dx * dx + dz * dz;
                        if (d2 >= minD * minD) return;
                        if (d2 < 1e-8f) {
                            px += 0.25f * minD;
                            pushX_[t] -= 0.25f * minD;
                            return;
                        }
                        const float d = std::sqrt(d2);
                        const float o = (minD - d) * 0.5f / d;
                        px += dx * o;
                        pz += dz * o;
                        pushX_[t] -= dx * o;
                        pushZ_[t] -= dz * o;
                    };
                    for (int t = q + 1; t < a1; ++t) pair(t);
                    for (int r = 0; r < nr; ++r)
                        for (int t = rb[r]; t < re[r]; ++t) pair(t);
                    pushX_[q] += px;
                    pushZ_[q] += pz;
                }
            }
        }
        for (int q = 0; q < n; ++q) {
            const int i = order[q];
            float px = pushX_[q], pz = pushZ_[q];
            if (team == 0 && pz < 0) pz = 0;
            if (team == 1 && pz > 0) pz = 0;
            const float l2 = px * px + pz * pz;
            if (l2 > maxPush * maxPush) {
                const float sc = maxPush / std::sqrt(l2);
                px *= sc;
                pz *= sc;
            }
            const float r = sr_[q];
            if (team == 0) {
                s.x[i] = clampv(s.x[i] + px, -kHW + r, kHW - r);
                s.z[i] += pz;
            } else {
                e.x[i] = clampv(e.x[i] + px, -kHW + r, kHW - r);
                e.z[i] += pz;
            }
        }
    }
}

// ---- shots -----------------------------------------------------------------------------------------------------
int World::emitShot(float x, float z, i64 power, int kind, u32 sflags, float speed) {
    if (power <= 0) return -1;
    if (s.n >= capS_) {
        // Past the cap the power joins the most recent shot of its kind near the lantern (G1 5.3).
        for (int i = s.n - 1; i >= 0 && i >= s.n - 400; --i) {
            if (s.power[i] > 0 && s.kind[i] == kind && s.bits[i] == 0 && s.z[i] < kMuzzleZ + 4.0f && !(s.state[i] & kSsLanded)) {
                s.power[i] += power;
                produced += power;
                return i;
            }
        }
        return -1;
    }
    const int i = s.n++;
    s.x[i] = s.xp[i] = x;
    s.z[i] = s.zp[i] = s.z0[i] = z;
    s.vx[i] = 0;
    s.vz[i] = speed;
    s.tx[i] = 0;
    s.tz[i] = 0;
    s.power[i] = s.power0[i] = power;
    s.bits[i] = 0;
    s.flags[i] = sflags;
    s.state[i] = 0;
    s.kind[i] = u8(kind);
    s.aux[i] = 0;
    s.hits[i] = 0;
    s.chain[i] = 0;
    s.seed[i] = u8(rng_.next());
    s.born[i] = tickCount;
    s.lastEnemy[i] = 0xFFFF;
    produced += power;
    // Charms that mark a shot as it leaves (GD 10.2: they apply to wisps and barrels alike).
    if (rank(kUEmber)) s.state[i] |= kSsBurn;
    if (rank(kULucky)) {
        if (float(s.seed[i]) < 255.0f * kUpgrades[kULucky].power[ri(kULucky)]) {
            s.state[i] |= kSsStar;
            s.power[i] = s.power0[i] = satMul(power, i64(kUpgrades[kULucky].extra[0]));
            s.flags[i] |= kSfPierceArmor;
            produced += s.power[i] - power;
        }
    }
    if (kind == 0) {  // the lantern's wisps carry what the power-ups give
        s.vz[i] *= wispSpeedK();  // TURBO, DRIFT (marked for their look)
        if (pw(kPwTurbo)) s.state[i] |= kSsTurbo;
        if (pw(kPwDrift)) s.state[i] |= kSsDrift;
        if (pw(kPwStarfall) && !(s.state[i] & kSsStar)) {
            s.state[i] |= kSsStar;
            s.power[i] = s.power0[i] = satMul(power, i64(kUpgrades[kULucky].extra[0]));
            s.flags[i] |= kSfPierceArmor;
        }
        if (pw(kPwHoming)) s.flags[i] |= kSfHoming;
        if (pw(kPwExplosive)) s.flags[i] |= kSfSplash;
        if (pw(kPwFrost)) s.flags[i] |= kSfChill;
        if (pw(kPwChain)) s.flags[i] |= kSfChain;
        if (pw(kPwAcid)) s.flags[i] |= kSfAcid;
        if (pw(kPwComets) && ++pwFired % 6 == 0) {
            s.state[i] |= kSsComet;
            s.power[i] = s.power0[i] = satMul(s.power[i], 4);
            s.flags[i] |= kSfPierceArmor;
        }
        if (pw(kPwWave)) s.tx[i] = 3.2f * dsin(time() * 5.0f);  // the stream snakes across the lane
    }
    if (rank(kUPhasing)) s.aux[i] = u8(kUpgrades[kUPhasing].rate[ri(kUPhasing)]);
    if (time() < rallyUntil && kind == 0) s.state[i] |= kSsRally;
    return i;
}

void World::fire() {
    const float dt = kTick;
    shotCredit = minv(1.0f, shotCredit + fireRate() * dt);
    // OVERCHARGE (PROGRESSION 2; the owner, 2026-11-28: "you should have to manually charge a shot, which pauses
    // bullets until you let go"): held (the HUD's CHARGE button, Shift), the lantern stops firing and charges its shots,
    // three seconds of fire at most, and glows; let go, it looses them as one comet a lantern, a quarter stronger, that
    // pierces armour. Never by itself (it once banked whenever the lantern stood still, and the fire seemed to pause).
    if (def.overcharge) {
        if (charging) {
            if (bankT < 3.0f && shotCredit >= 1.0f) {
                shotCredit -= 1.0f;
                if (missRate > 0 && (missAcc += missRate) >= 1.0f) missAcc -= 1.0f;  // a missed shot charges nothing
                else bank = satAdd(bank, satMul(wispPower(), lanternCount()));
                bankT = minv(3.0f, bankT + 1.0f / maxv(0.5f, fireRate()));
                if (tickCount % 15 == 0 || bankT >= 3.0f) addEvent(kEvBank, launcherX, kMuzzleZ, 0, 0, i64(bankT / 3.0f * 100.0f));
            }
            return;  // the stream waits while it charges
        }
        if (bank > 0) {
            const int n = lanternCount();
            const i64 p = maxv<i64>(1, satMul(bank, 5) / 4 / n);
            for (int k = 0; k < n; ++k) {
                const int i = emitShot(lanternX(k), kMuzzleZ, p, 0, kSfPierceArmor, tune.wispSpeed * 1.25f);
                if (i >= 0) s.state[i] |= kSsComet;
            }
            addEvent(kEvComet, launcherX, kMuzzleZ, n, 0, p);
            bank = 0, bankT = 0;
        }
    }
    if (!firing || shotCredit < 1.0f) return;
    shotCredit -= 1.0f;
    const int n = lanternCount();
    const i64 p = wispPower();
    const int fan = rank(kUFanfire) ? int(kUpgrades[kUFanfire].rate[ri(kUFanfire)]) : 1;
    const float spread = kUpgrades[kUFanfire].radius * (kPi / 180.0f);
    for (int k = 0; k < n; ++k) {
        const float lx = lanternX(k);
        for (int f = 0; f < fan; ++f) {
            const int j = f == 0 ? 0 : ((f & 1) ? (f + 1) / 2 : -(f / 2));
            const float a = float(j) * spread;
            if (missRate > 0 && (missAcc += missRate) >= 1.0f) {  // the bake's missed shot (PROGRESSION 6)
                missAcc -= 1.0f;
                continue;
            }
            const int i = emitShot(lx + rng_.range(-0.07f, 0.07f), kMuzzleZ, j == 0 ? p : maxv<i64>(1, p * 2 / 3), 0, 0, tune.wispSpeed * dcos(a));
            if (i >= 0 && j != 0 && s.born[i] == tickCount) s.tx[i] = tune.wispSpeed * wispSpeedK() * dsin(a);  // a fan stream keeps its slant
        }
    }
    addEvent(kEvFire, launcherX, kMuzzleZ, n, fan);
}

void World::moveShots(float dt) {
    const float len = m.faceZ;
    const float funnelZ = len - tune.funnelLen;
    const float funnelStep = tune.funnelSpeed * dt;
    // Wind columns (the Wind Temple) and lure, gravity and darkness fields of enemies are applied here.
    float windX0[4] = {}, windX1[4] = {}, windPush[4] = {};
    int winds = 0;
    for (int k = 0; k < m.moveCount && winds < 4; ++k) {
        const ActiveMove& A = m.moves[k];
        if (A.def.type != kMvWind) continue;
        for (int c = 0; c < int(A.def.p[0]) && winds < 4; ++c) {
            const float zc = 8.0f + std::fmod(float(A.i * 7 + c * 11), maxv(4.0f, len - 14.0f));
            windX0[winds] = zc;
            windX1[winds] = zc + 4.0f;
            windPush[winds] = ((A.i + c) & 1 ? 1.0f : -1.0f) * A.def.p[1];
            ++winds;
        }
    }
    for (int i = 0; i < s.n; ++i) {
        if (s.power[i] <= 0) continue;
        s.xp[i] = s.x[i];
        s.zp[i] = s.z[i];
        const u32 f = s.flags[i];
        const float r = shotRadius(i);
        if (f & kSfLob) {  // a mortar shell: straight to its landing point, over everything
            const float dx = s.tx[i] - s.x[i], dz = s.tz[i] - s.z[i];
            const float d = std::sqrt(dx * dx + dz * dz);
            const float step = s.vz[i] * dt;
            if (d <= step) {
                s.x[i] = s.tx[i];
                s.z[i] = s.tz[i];
                s.state[i] |= kSsLanded;
            } else {
                s.x[i] += dx / d * step;
                s.z[i] += dz / d * step;
            }
            continue;
        }
        if (s.state[i] & kSsOrbit) continue;  // moved by its gravity well
        const float sp = (f & kSfResist) ? 1.0f : shotSpeedFactor(s.x[i], s.z[i]);
        float x = s.x[i] + (s.vx[i] + s.tx[i] * (s.kind[i] == 0 || s.kind[i] == kUScatter ? 1.0f : 0.0f)) * dt;
        s.vx[i] *= fanKeep_;
        float z = s.z[i] + s.vz[i] * sp * dt;
        if (f & kSfHoming) {  // steer toward the nearest enemy ahead within 6 m of the path
            if ((tickCount + s.seed[i]) % 6 == 0) {
                const int t = nearestEnemy(s.x[i], s.z[i] + 3.0f, 6.0f, true);
                s.tx[i] = t >= 0 ? e.x[t] : s.x[i];
            }
            x += clampv(s.tx[i] - x, -4.0f * dt, 4.0f * dt);
        }
        if (s.kind[i] == kUGlaive) {
            const float reach = kUpgrades[kUGlaive].extra[ri(kUGlaive)];
            if (!(s.state[i] & kSsReturning) && z - s.z0[i] >= reach) {
                s.state[i] |= kSsReturning;
                s.vz[i] = -std::fabs(s.vz[i]);
                s.lastEnemy[i] = 0xFFFF;
            }
            if ((s.state[i] & kSsReturning) && z <= kMuzzleZ) {
                s.power[i] = 0;
                s.state[i] |= kSsSpent;
                continue;
            }
        }
        if (s.kind[i] == kUPlasma) {
            s.tz[i] -= dt;  // its life
            if (s.tz[i] <= 0) {
                splash(x, z, 2.0f, s.power[i], kSfAir, kUPlasma);
                addEvent(kEvSplash, x, z, kUPlasma, 200);
                s.power[i] = 0;
                s.state[i] |= kSsSpent;
                continue;
            }
        }
        if (s.kind[i] == kUScatter && z - s.z0[i] > kUpgrades[kUScatter].radius) {
            s.power[i] = 0, s.state[i] |= kSsSpent;  // pellets fade beyond their range
            continue;
        }
        for (int w = 0; w < winds; ++w)
            if (!(f & kSfResist) && z >= windX0[w] && z <= windX1[w]) x += windPush[w] * dt;
        for (int c = 0; c < def.currentCount; ++c) {
            const Current& C = def.currents[c];
            if (z >= C.z0 && z <= C.z1 && x >= C.x0 && x <= C.x1) x += C.push * dt;
        }
        if (z > funnelZ && s.vz[i] > 0 && !(f & kSfBounce)) {
            // In the last metres wisps steer toward a living target on the face (G1 5.10).
            float lo = -3.2f + m.driftX, hi = 3.2f + m.driftX;
            if (def.mountain && kMountains[m.form].moves[0].type == kMvTwin) {
                if (m.hp <= 0) lo = 0.2f;
                if (m.hp2 <= 0) hi = -0.2f;
            }
            const float fx = clampv(x, lo, hi);
            x += clampv(fx - x, -funnelStep, funnelStep);
        }
        const bool bounce = (f & kSfBounce) || rank(kURicochet);
        if (bounce && (x < -kHW + r || x > kHW - r)) {
            const float v = s.vx[i] + s.tx[i];
            if (f & kSfBounce) {  // a saw keeps bouncing while it has bounces left (always with RICOCHET)
                if (s.aux[i] > 0 || rank(kURicochet)) {
                    s.aux[i] = u8(s.aux[i] > 0 ? s.aux[i] - 1 : 0);
                    s.vx[i] = std::fabs(v) < 1.0f ? (x < 0 ? 2.5f : -2.5f) : -v;
                    s.tx[i] = 0;
                }
            } else if ((x < 0) == (v < 0)) {  // RICOCHET: a shot flying into the edge comes off it; one sliding along stays
                s.vx[i] = -v;
                s.tx[i] = 0;
            }
        }
        s.x[i] = clampv(x, -kHW + r, kHW - r);
        s.z[i] = z;
    }
}

// Gates (GD 5): each shot that crossed a gate this tick inside its opening; once a gate a shot.
void World::gates() {
    const float tNow = time();
    i32 passes[kMaxGates] = {};
    float passX[kMaxGates] = {};
    i32 snuffed[kMaxGates] = {};
    i32 poured[kMaxGates] = {};
    i64 mathOut[kMaxGates];  // the calculator: the last shot's power after it, in units (-1: none this tick)
    i8 mathDown[kMaxGates] = {};
    i32 formulaHit[kMaxFormulas] = {};
    for (int g = 0; g < def.gateCount; ++g) mathOut[g] = -1;
    const int nBefore = s.n;
    const int kindle = rank(kUKindle);
    const int purify = rank(kUPurify);
    const int chainRank = rank(kUChainlink);
    for (int i = 0; i < nBefore; ++i) {
        if (s.power[i] <= 0 || (s.flags[i] & (kSfLob | kSfBeam))) continue;
        if (s.vz[i] <= 0) continue;  // returning glaives do not use gates
        for (int g = 0; g < def.gateCount; ++g) {
            const Gate& G = def.gates[g];
            if (!(s.zp[i] < G.z && s.z[i] >= G.z)) continue;
            const float hw = gateHwNow(g) + (rank(kUWiden) ? kUpgrades[kUWiden].radius : 0.0f);
            if (std::fabs(s.x[i] - gateX[g]) > hw) continue;
            const u64 bit = 1ULL << g;
            if (s.bits[i] & bit) continue;
            s.bits[i] |= bit;
            if (gateGone[g] || tickCount < gateOffUntil[g]) continue;
            if (!gatePresent(G, tNow)) continue;  // a temporary gate not there now
            if (formulaLast[g] >= 0) {  // the last gate of a formula row: a shot that came through all of it, in order
                const FormulaRow& F = def.formulas[formulaLast[g]];
                bool all = true;
                for (int q = 0; q + 1 < F.n; ++q) all = all && ((s.bits[i] >> F.gates[q]) & 1u);
                if (all) s.power[i] = satMul(s.power[i], 3), ++formulaHit[formulaLast[g]];
            }
            if (gateSabotage[g] >= 0 && gateSabMode[g] == 1) {  // jammed: it passes nothing
                s.power[i] = 0;
                ++snuffed[g];
                continue;
            }
            ++gatePassTotal[g];
            if (!gateRevealed[g]) {
                gateRevealed[g] = 1;
                gateKind[g] = G.hiddenKind;
                addEvent(kEvGateReveal, gateX[g], G.z, g);
            }
            if (goldArmed && s.kind[i] == 0) {  // GOLDEN TOUCH (CT U34)
                goldArmed = false;
                gateGoldUntil[g] = tickCount + int(kUpgrades[kUGolden].extra[ri(kUGolden)] * over(kUGolden) * 60.0f);
                addEvent(kEvGateChange, gateX[g], G.z, g, 6);
            }
            const int kind = gateKindNow(g);
            const bool gold = tickCount < gateGoldUntil[g] || pw(kPwGolden);
            const bool safe = gold || pw(kPwNoTraps);  // NO TRAPS: a bad gate passes it unharmed
            if (kind == kGDiv) {
                const bool corrupted = gateKind[g] != kGDiv && gateKind[g] != kGFlip;
                int d = corrupted ? 2 : G.k;
                if (!corrupted && purify == 1) d = maxv(1, d / 2);
                if (safe || d <= 1) {
                    ++passes[g];
                    passX[g] += s.x[i];
                    continue;
                }
                const i64 total = gateCarry[g] + s.power[i];
                s.power[i] = total / d;
                gateCarry[g] = total % d;
                if (s.power[i] <= 0) ++snuffed[g];
                s.chain[i] = 0;
                ++passes[g];
                passX[g] += s.x[i];
                continue;
            }
            if (kind == kGReservoir) {
                ++passes[g];
                passX[g] += s.x[i];
                continue;  // it pours while touched (below)
            }
            // The calculator (the owner, 2026-11-28): a gate keeps a buffer, the shots it has taken this second, and
            // that count is its x ("change x to the buffer amount"). The k-th shot of the second brings f(k) - f(k-1)
            // shots, fanned out as a multiplier's clones are ("they should spread the bullets just like the multiply
            // gates do"), or none: it is absorbed. A second's total is f(x): six a second through -2 is four, through
            // x²÷2 eighteen, through x² thirty-six.
            int calcK = 0;
            if (kind >= kGAdd && kind <= kGEquation && kind != kGPi) {
                if (tickCount - gateBatchStart[g] >= 60) gateBatchStart[g] = tickCount, gateBatchN[g] = 0;
                const int step = pw(kPwCalc2) ? 2 : 1;  // CALC OVERDRIVE: each shot counts twice
                const i64 k1 = gateBatchN[g] += step;
                const i64 fk = applyMath(kind, g, k1), before = k1 > step ? applyMath(kind, g, k1 - step) : 0;
                i64 copies = maxv<i64>(0, fk - before);
                if (gold) copies = maxv<i64>(1, satMul(copies, 2));  // GOLDEN TOUCH: no harm, twice the good
                if (safe) copies = maxv<i64>(1, copies);
                mathOut[g] = fk;
                mathDown[g] = copies == 0 ? 1 : 0;
                if ((gateHurts(kind) && !safe) || copies == 0) s.chain[i] = 0;  // the combo: a good gate counts
                else s.chain[i] = u8(minv(250, s.chain[i] + 1));
                if (copies == 0) {
                    s.power[i] = 0;
                    ++snuffed[g];
                } else if (copies >= 2) {
                    // at most a x50's burst, the biggest multiplier: past it the sum is only shown (squares of a
                    // dense stream had sized level 10's mountain at eleven billion)
                    calcK = int(minv<i64>(copies, 50));
                }
                if (!calcK) {
                    ++passes[g];
                    passX[g] += s.x[i];
                    continue;
                }
            }
            if (kind == kGHeavy) {
                int k = G.k + (kindle >= 3 ? 1 : 0);
                if (gold) k *= 2;
                s.power[i] = satMul(s.power[i], k);
                s.chain[i] = u8(minv(250, s.chain[i] + 1));
                produced += s.power[i] - s.power[i] / k;
                ++passes[g];
                passX[g] += s.x[i];
                continue;
            }
            // Multiply (also a purified divider, a charging or a counting-down gate, and a calculator's spread).
            int k = calcK;
            if (!calcK) {
                k = (kind == kGCharge || kind == kGCountdown) ? gateK[g] : (gateKind[g] == kGDiv ? 2 : kind == kGPi ? 3 : G.k);
                if (kind == kGPi) s.power[i] = maxv<i64>(1, satMul(s.power[i], 355) / 339);  // x pi: three of them, each pi/3
                if (kind == kGCharge) gateFill[g] += s.power[i];
                if (kind == kGCountdown) ++gateFill[g];
                if (kindle) k = int(std::ceil(float(k) * kUpgrades[kUKindle].power[minv(2, kindle - 1)]));
                if (gold) k *= 2;
                if (s.state[i] & kSsRally) {
                    k += 1;
                    s.state[i] &= u16(~kSsRally);
                }
                s.chain[i] = u8(minv(250, s.chain[i] + 1));  // the combo (and CHAINLINK's count)
                if (chainRank && s.chain[i] >= 2)
                    s.power[i] = scaleP(s.power[i], 1.0f + kUpgrades[kUChainlink].power[minv(2, chainRank - 1)] * over(kUChainlink));
                k = maxv(1, k);
            }
            k = maxv(1, k);
            const i64 p = s.power[i];
            const int room = maxv(0, capS_ - reserve_ - s.n);
            const int c = minv(k - 1, room);
            const float fan = minv(tune.fanBase + tune.fanPerK * float(k), 5.0f);
            const int r0 = int(rng_.next() % u32(k));
            auto spread = [&](int slot) {
                const int q = (slot + r0) % k;
                return fan * (-1.0f + 2.0f * (float(q) + 0.5f) / float(k) + rng_.range(-0.5f, 0.5f) / float(k));
            };
            s.vx[i] = spread(0);
            for (int j = 1; j <= c; ++j) {
                const int n = s.n++;
                float ox = rng_.range(-0.03f, 0.03f), oz = rng_.range(0.0f, 0.12f);
                if (k >= 10) {  // a burst: placed on a ring round the parent (GD 5.2)
                    const float a = 6.2831853f * float(j) / float(c + 1);
                    ox = 0.3f * dcos(a);
                    oz = 0.15f + 0.15f * dsin(a);
                }
                s.x[n] = s.x[i] + ox;
                s.z[n] = s.z[i] + oz;
                s.xp[n] = s.x[n];
                s.zp[n] = s.z[n];
                s.vx[n] = spread(j);
                s.vz[n] = s.vz[i];
                s.z0[n] = s.z0[i];
                s.tx[n] = s.tx[i];
                s.tz[n] = s.tz[i];
                s.power[n] = p;
                s.power0[n] = p;
                s.bits[n] = s.bits[i];
                s.flags[n] = s.flags[i];
                s.state[n] = s.state[i];
                s.kind[n] = s.kind[i];
                s.aux[n] = s.aux[i];
                s.hits[n] = 0;
                s.chain[n] = s.chain[i];
                s.seed[n] = u8(rng_.next());
                s.born[n] = tickCount;
                s.lastEnemy[n] = 0xFFFF;
            }
            if (c < k - 1) s.power[i] = satMul(p, k - c);
            produced += satMul(p, k - 1);
            ++passes[g];
            passX[g] += s.x[i];
        }
    }
    // Reservoirs pour while the stream touches them; charging gates grow; counting-down gates fall.
    const float t = time();
    for (int g = 0; g < def.gateCount; ++g) {
        const Gate& G = def.gates[g];
        if (G.t1 > 0) {  // a temporary gate comes, and goes
            const bool now = gatePresent(G, t), before = gatePresent(G, t - kTick);
            if (now != before) addEvent(kEvGateChange, gateX[g], G.z, g, now ? 8 : 9);
        }
        if (gateKind[g] == kGReservoir && passes[g] > 0 && gateFill[g] > 0 && gateRevealed[g]) {
            const int pour = int(minv<i64>(gateFill[g], 2));
            for (int q = 0; q < pour; ++q) {
                const int j = emitShot(gateX[g] + rng_.range(-G.hw, G.hw) * 0.6f, G.z + 0.2f, maxv<i64>(1, def.P), 0, 0, tune.wispSpeed);
                if (j >= 0 && s.born[j] == tickCount) s.bits[j] |= 1ULL << g;
            }
            gateFill[g] -= pour;
            poured[g] = pour;
            if (gateFill[g] <= 0) {
                gateGone[g] = 1;
                addEvent(kEvGateChange, gateX[g], G.z, g, 4);
            }
        }
        if (gateKind[g] == kGCharge) {
            const i64 step = maxv<i64>(1, 40 * def.P);
            const int top = G.k;
            const int want = minv(top, 2 + int(gateFill[g] / step));
            if (want > gateK[g]) gateK[g] = want;
            if (passes[g] == 0 && (tickCount % 60) == 0 && gateK[g] > 2) {
                gateK[g] -= 1;
                gateFill[g] = maxv<i64>(0, gateFill[g] - step);
            }
        }
        if (gateKind[g] == kGCountdown) gateK[g] = maxv(2, G.k - int(gateFill[g] / 100));
        if (!passes[g]) continue;
        const int kind = gateKindNow(g);
        if (mathOut[g] >= 0) addEvent(kEvGateMath, passX[g] / float(passes[g]), G.z, g, mathDown[g], mathOut[g]);
        if (gateHurts(kind))
            addEvent(kEvGateDiv, passX[g] / float(passes[g]), G.z, g, snuffed[g]);
        else if (kind == kGReservoir)
            addEvent(kEvReservoir, gateX[g], G.z, g, poured[g]);
        else
            addEvent(kEvGatePass, passX[g] / float(passes[g]), G.z, g, passes[g], i64(gateFactorShown(g)));
    }
    for (int f = 0; f < def.formulaCount; ++f)
        if (formulaHit[f]) {
            const Gate& L = def.gates[def.formulas[f].gates[def.formulas[f].n - 1]];
            addEvent(kEvFormula, L.cx, L.z, f, formulaHit[f]);
        }
    (void)t;
}

// Barriers, geodes, rings, snuffers, pools that erase shots (G1 5.6-5.8, VD 2).
void World::lane() {
    for (int b = 0; b < def.barrierCount; ++b) {
        if (barrierHealth[b] <= 0) continue;
        const Barrier& B = def.barriers[b];
        const float bx0 = B.x0 + barrierShift[b], bx1 = B.x1 + barrierShift[b];
        i64 dmg = 0;
        for (int i = 0; i < s.n && barrierHealth[b] > 0; ++i) {
            if (s.power[i] <= 0 || (s.flags[i] & kSfLob) || !(s.zp[i] < B.z && s.z[i] >= B.z) || s.x[i] < bx0 || s.x[i] > bx1) continue;
            const i64 give = minv(s.power[i], barrierHealth[b]);
            barrierHealth[b] -= give;
            s.power[i] -= give;
            dmg += give;
        }
        if (dmg) addEvent(kEvBarrierHit, (bx0 + bx1) * 0.5f, B.z, b, 0, dmg);
        if (barrierHealth[b] <= 0) addEvent(kEvBarrierBreak, (bx0 + bx1) * 0.5f, B.z, b);
    }
    for (int g = 0; g < def.geodeCount; ++g) {
        if (geodeState[g] != 1) continue;
        const Geode& G = def.geodes[g];
        const float gx = geodeX[g], gz = geodeZ[g];
        if (geodeShield[g] > 0) {
            const float pz0 = geodePrevZ_[g] - tune.plateGap, pz1 = gz - tune.plateGap, half = 0.5f * tune.plateWidth;
            i64 dmg = 0;
            for (int i = 0; i < s.n && geodeShield[g] > 0; ++i) {
                if (s.power[i] <= 0 || (s.flags[i] & kSfLob) || !(s.zp[i] < pz0 + 0.05f && s.z[i] >= pz1) || std::fabs(s.x[i] - gx) > half) continue;
                const i64 give = minv(s.power[i], geodeShield[g]);
                geodeShield[g] -= give;
                s.power[i] -= give;
                dmg += give;
            }
            spent += dmg;
            if (dmg) addEvent(kEvPlateHit, gx, pz1, g, 0, dmg);
            if (geodeShield[g] <= 0) addEvent(kEvPlateBreak, gx, pz1, g);
            if (geodeShield[g] > 0) continue;
        }
        i64 dmg = 0;
        for (int i = 0; i < s.n && geodeHp[g] > 0; ++i) {
            if (s.power[i] <= 0 || (s.flags[i] & kSfLob)) continue;
            const float rr = G.radius + shotRadius(i), dz = s.z[i] - gz;
            if (dz >= rr || dz <= -rr) continue;
            const float dx = s.x[i] - gx;
            if (dx * dx + dz * dz >= rr * rr) continue;
            const i64 give = minv(s.power[i], geodeHp[g]);
            geodeHp[g] -= give;
            s.power[i] -= give;
            dmg += give;
        }
        spent += dmg;
        if (dmg) addEvent(kEvGeodeHit, gx, gz, g, 0, dmg);
        if (geodeHp[g] <= 0) {
            geodeState[g] = 2;
            ++upgradesOpened;
            addEvent(kEvGeodeOpen, gx, gz, g, G.upgrade);
            if (G.kind == kGeodeBoost) grantPower(G.power);
            else grant(G.upgrade);
            if (G.group) {
                for (int j = 0; j < def.geodeCount; ++j) {
                    if (j == g || def.geodes[j].group != G.group || geodeState[j] >= 2) continue;
                    geodeState[j] = 3;
                    addEvent(kEvGeodeLost, geodeX[j], geodeZ[j], j, 1);
                }
            }
        }
    }
    for (int r = 0; r < def.ringCount; ++r) {
        if (ringState[r] != 1) continue;
        const Ring& R = def.rings[r];
        i64 add = 0;
        for (int i = 0; i < s.n; ++i) {
            if (s.power[i] <= 0 || (s.flags[i] & kSfLob) || !(s.zp[i] < R.z && s.z[i] >= R.z) || std::fabs(s.x[i] - R.x) > 1.2f) continue;
            add += s.power[i];
        }
        if (!add) continue;
        ringCharge[r] += add;
        addEvent(kEvRingCharge, R.x, R.z, r, 0, add);
        if (ringCharge[r] >= R.charge) {
            ringState[r] = 2;
            ++upgradesOpened;
            addEvent(kEvRingOpen, R.x, R.z, r, R.upgrade);
            grant(R.upgrade);
        }
    }
    for (int k = 0; k < def.snufferCount; ++k) {
        const float sx = snufferX[k], sz = def.snuffers[k].z;
        for (int i = 0; i < s.n; ++i) {
            if (s.power[i] <= 0 || (s.flags[i] & kSfLob)) continue;
            const float dz = s.z[i] - sz;
            if (dz > 1.3f || dz < -1.3f) continue;
            const float dx = s.x[i] - sx, rr = 0.6f + shotRadius(i);
            if (dx * dx + dz * dz < rr * rr) s.power[i] = 0;
        }
    }
    // Pools and trails that erase shots: lava, the ember runners' trails.
    int erased = 0;
    for (int p = 0; p < kMaxPools; ++p) {
        const Pool& P = pools[p];
        if (!P.alive || (P.kind != kPoolLava && P.kind != kPoolTrail)) continue;
        const int c0 = cellOf(P.x - P.r, P.z - P.r), c1 = cellOf(P.x + P.r, P.z + P.r);
        const int x0 = c0 % kGridW, z0 = c0 / kGridW, x1 = c1 % kGridW, z1 = c1 / kGridW;
        for (int cz = z0; cz <= z1; ++cz)
            for (int cx = x0; cx <= x1; ++cx) {
                const int c = cz * kGridW + cx;
                for (int q = sStart_[c]; q < sStart_[c + 1]; ++q) {
                    const int i = sOrder_[q];
                    if (s.power[i] <= 0 || (s.flags[i] & (kSfLob | kSfResist))) continue;
                    if (s.z[i] < kMuzzleZ + 2.5f) continue;  // the lantern's own glow keeps its lens clear (no death spiral)
                    const float dx = s.x[i] - P.x, dz = s.z[i] - P.z;
                    if (dx * dx + dz * dz < P.r * P.r) {
                        // lava erases a shot; an ember trail burns half of it, once (a crowd of runners cannot snuff the stream)
                        if (P.kind == kPoolTrail) {
                            if (s.state[i] & kSsDark) continue;  // dimmed once (as an eclipse priest dims)
                            s.power[i] /= 2;
                            s.state[i] |= kSsDark;
                        } else {
                            s.power[i] = 0;
                        }
                        ++erased;
                    }
                }
            }
    }
    if (erased) addEvent(kEvShotErased, 0, 0, erased);
}

// Shots against enemies (GD 7.1): each shot hits at most one enemy a tick; piercing shots skip the one they just hit.
void World::shotsHitEnemies() {
    for (int i = 0; i < s.n; ++i) {
        if (s.power[i] <= 0) continue;
        const u32 f = s.flags[i];
        if ((f & kSfLob) && !(s.state[i] & kSsLanded)) continue;
        if (s.state[i] & kSsLanded) {  // a mortar shell lands: splash inside shields and bubbles
            splash(s.x[i], s.z[i], kUpgrades[kUMortar].radius, s.power[i], f, kUMortar);
            addEvent(kEvSplash, s.x[i], s.z[i], kUMortar, int(kUpgrades[kUMortar].radius * 100));
            s.power[i] = 0;
            s.state[i] |= kSsSpent;
            continue;
        }
        const float rs = shotRadius(i);
        const int c = cellOf(s.x[i], s.z[i]);
        const int cx = c % kGridW, cz = c / kGridW;
        int best = -1;
        float bestD = 1e9f;
        for (int zz = maxv(0, cz - 1); zz <= minv(gridH_ - 1, cz + 1); ++zz)
            for (int xx = maxv(0, cx - 1); xx <= minv(kGridW - 1, cx + 1); ++xx) {
                const int cell = zz * kGridW + xx;
                for (int q = eStart_[cell]; q < eStart_[cell + 1]; ++q) {
                    const int j = eOrder_[q];
                    if (e.hp[j] <= 0 || e.state[j] == kEsBurrowed || e.state[j] == kEsDead) continue;
                    if (s.lastEnemy[i] == u16(e.born[j] * 7 + e.seed[j])) continue;
                    if (enemyAir(j) && !(f & kSfAir)) continue;
                    if (enemyPhased(j) && !(f & kSfPhaseHit)) continue;
                    const float dx = e.x[j] - s.x[i], dz = e.z[j] - s.z[i];
                    const float rr = enemyRadius(j) + rs;
                    const float d2 = dx * dx + dz * dz;
                    if (d2 < rr * rr && d2 < bestD) {
                        bestD = d2;
                        best = j;
                    }
                }
            }
        if (best < 0) continue;
        const bool phasing = s.aux[i] > 0 && s.kind[i] != kUSaw;
        const i64 own = s.power[i];
        const float mk = momentumK(i) * comboK(i);  // MOMENTUM: the shot has grown on its way; the combo
        const i64 before = mk > 1.0f ? scaleP(own, mk) : own;
        const i64 loss = hitEnemy(best, before, f | ((s.state[i] & kSsStar) ? kSfPierceArmor : 0u), s.kind[i], s.xp[i] - s.vx[i] * 0.1f,
                                  s.zp[i] - s.vz[i] * 0.1f, phasing);
        s.lastEnemy[i] = u16(e.born[best] * 7 + e.seed[best]);
        if (phasing && loss == 0) s.aux[i] = u8(s.aux[i] - 1);
        s.power[i] = loss >= before ? 0 : mk > 1.0f ? maxv<i64>(0, own - i64(double(loss) / double(mk))) : own - loss;
        if (s.power[i] <= 0) s.state[i] |= kSsSpent;  // its hit shows (kEvHit)
        s.hits[i] = u8(minv(255, s.hits[i] + 1));
        // On-hit charms and ammunition (GD 7.3; CT 2).
        if ((s.state[i] & kSsBurn) && e.hp[best] > 0 && !(kEnemies[e.kind[best]].traits & kTNoBurn)) {
            e.burn[best] = maxv(e.burn[best], scaleP(minv(before, e.hpMax[best]), kUpgrades[kUEmber].power[ri(kUEmber)] * over(kUEmber)));
            e.burnT[best] = 3.0f;
        }
        if (f & kSfChain) chain(best, before, int(kUpgrades[kUArc].extra[ri(kUArc)]), kUpgrades[kUArc].radius, kUArc);
        if (rank(kUStatic)) {
            const int every = maxv(1, int(kUpgrades[kUStatic].rate[ri(kUStatic)]));
            if (++staticHits % u32(every) == 0) chain(best, scaleP(before, kUpgrades[kUStatic].power[ri(kUStatic)]), 3, kUpgrades[kUStatic].radius, kUStatic);
        }
        if (f & kSfSplash) {
            const float rad = s.kind[i] ? kUpgrades[s.kind[i]].radius : 1.1f;  // EXPLOSIVE's wisps: 1.1 m
            splash(s.x[i], s.z[i], rad, before, f, s.kind[i], best);
            addEvent(kEvSplash, s.x[i], s.z[i], s.kind[i], int(rad * 100));
            s.power[i] = 0;
            s.state[i] |= kSsSpent;
        }
        if (s.power[i] <= 0 && rank(kUShrapnel) && !(s.state[i] & kSsFragment) && s.kind[i] != kUPlasma) {
            const int nf = int(kUpgrades[kUShrapnel].rate[ri(kUShrapnel)]);
            const i64 fp = maxv<i64>(1, scaleP(s.power0[i], kUpgrades[kUShrapnel].power[0]));
            for (int q = 0; q < nf; ++q) {
                const float a = (float(q) - 0.5f * float(nf - 1)) * 0.26f;
                const int j = emitShot(s.x[i], s.z[i] + 0.2f, fp, 0, 0, kUpgrades[kUShrapnel].speed * dcos(a));
                if (j >= 0 && s.born[j] == tickCount) {
                    s.tx[j] = kUpgrades[kUShrapnel].speed * dsin(a);
                    s.state[j] |= kSsFragment;
                    s.bits[j] = s.bits[i];
                    s.lastEnemy[j] = s.lastEnemy[i];
                }
            }
        }
    }
}

// The face (GD 9.1): a shot that reaches it gives its power to the part in its slot or to the core.
void World::shotsHitMountain() {
    i64 dmg = 0;
    float sumX = 0;
    int n = 0;
    const float face = m.faceZ;
    if (faceBurn > 0) {  // EMBER's fire on the face burns out over about three seconds
        const i64 take = faceBurn / 180 + 1;
        faceBurn = maxv<i64>(0, faceBurn - take);
        bool refl = false;
        if (def.hasMountain()) dmg += mountainTake(m.driftX, take, kSfPierceArmor | kSfBeam, kUEmber, &refl);
    }
    for (int i = 0; i < s.n; ++i) {
        if (s.power[i] <= 0 || s.z[i] < face - 0.3f || s.vz[i] <= 0) continue;
        if (s.flags[i] & kSfLob) continue;
        if (!def.hasMountain()) {
            if (def.kind == kFestival || def.kind == kHoldout || def.kind == kGauntlet) delivered += s.power[i];
            s.power[i] = 0;
            s.state[i] |= kSsSpent;
            continue;
        }
        bool reflected = false;
        const float mk = momentumK(i) * comboK(i);
        const i64 d = mountainTake(s.x[i], mk > 1.0f ? scaleP(s.power[i], mk) : s.power[i], s.flags[i], s.kind[i], &reflected);
        if (d > 0 && (s.state[i] & kSsBurn)) faceBurn = minv<i64>(INT64_MAX / 8, faceBurn + scaleP(d, kUpgrades[kUEmber].power[ri(kUEmber)] * over(kUEmber)));
        dmg += d;
        sumX += s.x[i];
        ++n;
        if (rank(kURicochet) && !(s.state[i] & kSsReturning) && s.kind[i] == 0 && !reflected) {
            s.state[i] |= kSsReturning;  // a ricochet off the face: it falls back and strikes again (a quarter; half from rank II)
            s.vz[i] = -2.0f;
            s.power[i] = maxv<i64>(1, s.power[i] / (rank(kURicochet) >= 2 ? 2 : 4));
            continue;
        }
        s.power[i] = 0;
        s.state[i] |= kSsSpent;  // the face's sparks show it
    }
    // returned ricochets climb again
    for (int i = 0; i < s.n; ++i)
        if (s.kind[i] == 0 && (s.state[i] & kSsReturning) && s.z[i] < face - 2.5f) {
            s.vz[i] = tune.wispSpeed;
            s.state[i] &= u16(~kSsReturning);
        }
    if (dmg > 0) addEvent(kEvMountainHit, n ? sumX / float(n) : 0, face, 0, 0, dmg);
}

void World::removeDeadShots() {
    int o = 0, best = 0;
    for (int i = 0; i < s.n; ++i) {
        if (s.power[i] > 0 && s.chain[i] > best) best = s.chain[i];
        if (s.power[i] <= 0 && !(s.state[i] & kSsSpent) && fizzleCount < kMaxFizzles) {
            fizzleX[fizzleCount] = s.x[i], fizzleZ[fizzleCount] = s.z[i], fizzleKind[fizzleCount] = s.kind[i];
            ++fizzleCount;
        }
        if (s.power[i] <= 0 || s.z[i] < -2.0f) continue;
        if (o != i) {
            s.x[o] = s.x[i]; s.z[o] = s.z[i]; s.xp[o] = s.xp[i]; s.zp[o] = s.zp[i]; s.vx[o] = s.vx[i]; s.vz[o] = s.vz[i];
            s.z0[o] = s.z0[i]; s.tx[o] = s.tx[i]; s.tz[o] = s.tz[i]; s.power[o] = s.power[i]; s.power0[o] = s.power0[i];
            s.bits[o] = s.bits[i]; s.flags[o] = s.flags[i]; s.state[o] = s.state[i]; s.kind[o] = s.kind[i]; s.aux[o] = s.aux[i];
            s.hits[o] = s.hits[i]; s.chain[o] = s.chain[i]; s.seed[o] = s.seed[i]; s.born[o] = s.born[i]; s.lastEnemy[o] = s.lastEnemy[i];
        }
        ++o;
    }
    s.n = o;
    // the combo's steps (3, 5, 8, 10) as it climbs
    static const int kSteps[4] = {3, 5, 8, 10};
    for (int k = 0; k < 4; ++k)
        if (comboShown < kSteps[k] && best >= kSteps[k]) addEvent(kEvCombo, launcherX, kMuzzleZ, kSteps[k]);
    comboShown = best;
}

float World::momentumK(int i) const {
    if (!rank(kUMomentum)) return 1.0f;
    const UpgradeDef& U = kUpgrades[kUMomentum];
    return 1.0f + U.power[ri(kUMomentum)] * over(kUMomentum) * maxv(0.0f, s.z[i] - s.z0[i] - U.radius);
}

// ---- the damage model (GD 7) --------------------------------------------------------------------------------------
i64 World::hitEnemy(int i, i64 power, u32 sflags, int upg, float fromX, float fromZ, bool phasing) {
    if (timeWarped()) power = satMul(power, 3) / 2;  // TIME WARP: a slowed enemy takes half again
    const EnemyDef& D = kEnemies[e.kind[i]];
    const u32 tr = D.traits;
    const float dx = e.x[i] - fromX, dz = e.z[i] - fromZ;
    const bool front = dz > std::fabs(dx) * 0.6f;  // coming up the lane at it
    e.lastHit[i] = tickCount;
    // A pearl guard's bubble covers its neighbours: the guard's bubble takes the hit first.
    if ((e.flags[i] & kEfInBubble) && !phasing && e.target[i] >= 0 && e.target[i] < e.n) {
        const int gI = e.target[i];
        if (e.shield[gI] > 0 && e.hp[gI] > 0) {
            const i64 give = minv(power, e.shield[gI]);
            e.shield[gI] -= give;
            addEvent(kEvHit, e.x[i], e.z[i], e.kind[i], 6);
            if (e.shield[gI] <= 0) e.timer[gI] = kEnemies[e.kind[gI]].p[1];  // regrows after
            return give;
        }
    }
    if ((tr & kTShield || (e.elite[i] & kElShielded)) && e.shield[i] > 0 && front) {
        if (phasing) return 0;
        const i64 give = minv(power, e.shield[i]);
        e.shield[i] -= give;
        addEvent(kEvHit, e.x[i], e.z[i], e.kind[i], 2);
        return give;
    }
    if (tr & kTNull) {
        e.hp[i] -= 1;
        damageBy[upg] += 1;
        addEvent(kEvHit, e.x[i], e.z[i], e.kind[i], 3);
        if (e.hp[i] <= 0) killEnemy(i, upg);
        return power;
    }
    if ((tr & kTAbsorb) && power <= i64(D.p[1] * float(def.P)) && !(sflags & kSfPierceArmor)) {
        e.hp[i] = minv(e.hp[i] + power, e.hpMax[i] * 2);
        addEvent(kEvHit, e.x[i], e.z[i], e.kind[i], 4);
        return power;
    }
    if ((tr & kTReflect) && front && !(sflags & kSfBeam)) {
        if (((u32(e.seed[i]) * 31u + u32(tickCount)) % 100u) < u32(D.p[1] * 100.0f)) {
            if (e.n < capE_) {
                const int r = spawnEnemy(kEReflected, e.x[i], e.z[i] - 0.6f);
                if (r >= 0) e.hp[r] = e.hpMax[r] = maxv<i64>(1, minv(power, def.U));
            }
            addEvent(kEvHit, e.x[i], e.z[i], e.kind[i], 5);
            return power;
        }
    }
    i64 armor = e.armor[i] + enemyArmorBonus;
    if ((tr & kTFrontArmor) && !front) armor = enemyArmorBonus;
    i64 eff = power;
    bool glance = false;
    if (armor > 0 && !(sflags & kSfPierceArmor)) {
        if (power <= armor) {
            // A weak shot glances off for a quarter of its power and is spent: a flood still grinds armour down, heavy and
            // piercing shots do it fast (GD 12.6's counter test: a level featuring the kind is won without its counters).
            eff = (power + 3) / 4;
            glance = true;
            addEvent(kEvHit, e.x[i], e.z[i], e.kind[i], 1);
        } else {
            eff = power - armor;
        }
    }
    // A hydra's heads: the damage goes to the first living head.
    i64* hpp = &e.hp[i];
    if (tr & kTHeads) {
        if (e.hp[i] <= 0 && e.hp2[i] > 0) hpp = &e.hp2[i];
        else if (e.hp[i] <= 0 && e.hp2[i] <= 0) hpp = &e.hp3[i];
    }
    const i64 d = minv(eff, *hpp);
    *hpp -= d;
    damageBy[upg] += d;
    cancelled += d;
    if (sflags & kSfChill) {
        if (!(tr & kTNoSlow)) {
            e.chill[i] = 2.0f;
            e.chillN[i] = u8(minv(3, e.chillN[i] + 1));
            if (e.chillN[i] >= 3) {
                e.frozen[i] = kUpgrades[kUFrostLance].extra[ri(kUFrostLance)];
                e.chillN[i] = 0;
            }
        }
    }
    if (sflags & kSfAcid) {
        e.armor[i] = maxv<i64>(0, e.armor[i] - (rank(kUAcid) >= 3 ? 2 : 1) * def.P);
        e.acid[i] = maxv(e.acid[i], power);
        e.acidT[i] = 4.0f;
    }
    if (e.frozen[i] > 0 && d > 0) {  // frozen: double damage
        const i64 extra = minv(d, *hpp);
        *hpp -= extra;
        damageBy[upg] += extra;
    }
    const bool dead = (tr & kTHeads) ? (e.hp[i] <= 0 && e.hp2[i] <= 0 && e.hp3[i] <= 0) : e.hp[i] <= 0;
    if (dead) killEnemy(i, upg);
    else if (!glance && tickCount % 3 == 0) addEvent(kEvHit, e.x[i], e.z[i], e.kind[i], 0);
    if (glance) return power;
    if (phasing) return 0;
    // Pierce: tungsten loses half of the damage it deals, saws and glaives a quarter.
    float lossK = 1.0f;
    if (upg == kUTungsten) lossK = kUpgrades[kUTungsten].extra[0];
    else if (upg == kUSaw || upg == kUGlaive) lossK = 0.25f;
    return (power - eff) + i64(float(d) * lossK + 0.5f);
}

void World::damageEnemy(int i, i64 dmg, int upg, bool pierceArmor) {
    if (i < 0 || e.hp[i] <= 0 || dmg <= 0) return;
    const u32 tr = kEnemies[e.kind[i]].traits;
    if (tr & kTNull) dmg = 1;
    const i64 armor = e.armor[i] + enemyArmorBonus;
    if (!pierceArmor && armor > 0) dmg = dmg <= armor ? (dmg + 3) / 4 : dmg - armor;  // a glance, as hitEnemy
    i64* hpp = &e.hp[i];
    if ((tr & kTHeads) && e.hp[i] <= 0) hpp = e.hp2[i] > 0 ? &e.hp2[i] : &e.hp3[i];
    const i64 d = minv(dmg, *hpp);
    *hpp -= d;
    damageBy[upg] += d;
    e.lastHit[i] = tickCount;
    const bool dead = (tr & kTHeads) ? (e.hp[i] <= 0 && e.hp2[i] <= 0 && e.hp3[i] <= 0) : e.hp[i] <= 0;
    if (dead) killEnemy(i, upg);
}

void World::splash(float x, float z, float r, i64 power, u32 sflags, int upg, int skip) {
    const int c0 = cellOf(x - r, z - r), c1 = cellOf(x + r, z + r);
    const int x0 = c0 % kGridW, z0 = c0 / kGridW, x1 = c1 % kGridW, z1 = c1 / kGridW;
    const bool air = (sflags & kSfAir) != 0;
    for (int cz = z0; cz <= z1; ++cz)
        for (int cx = x0; cx <= x1; ++cx) {
            const int c = cz * kGridW + cx;
            for (int q = eStart_[c]; q < eStart_[c + 1]; ++q) {
                const int j = eOrder_[q];
                if (j == skip || e.hp[j] <= 0 || e.state[j] == kEsBurrowed) continue;
                if (enemyAir(j) && !air) continue;
                const float dx = e.x[j] - x, dz = e.z[j] - z, rr = r + enemyRadius(j) * 0.5f;
                if (dx * dx + dz * dz >= rr * rr) continue;
                damageEnemy(j, power, upg, (sflags & kSfPierceArmor) != 0);
            }
        }
    // pearl bubbles and the mountain's own bubble are not reached by splash from outside (GD 7.2): nothing more here
}

void World::chain(int from, i64 power, int jumps, float range, int upg) {
    int hit[12];
    int nh = 0;
    hit[nh++] = from;
    float x = e.x[from], z = e.z[from];
    i64 p = power;
    for (int j = 0; j < jumps && nh < 12; ++j) {
        p = p * 3 / 4;
        if (p <= 0) break;
        int best = -1;
        float bestD = range * range;
        const int c0 = cellOf(x - range, z - range), c1 = cellOf(x + range, z + range);
        for (int cz = c0 / kGridW; cz <= c1 / kGridW; ++cz)
            for (int cx = c0 % kGridW; cx <= c1 % kGridW; ++cx) {
                const int c = cz * kGridW + cx;
                for (int q = eStart_[c]; q < eStart_[c + 1]; ++q) {
                    const int k = eOrder_[q];
                    if (e.hp[k] <= 0 || e.state[k] == kEsBurrowed) continue;
                    bool seen = false;
                    for (int h = 0; h < nh; ++h) seen = seen || hit[h] == k;
                    if (seen) continue;
                    const float dx = e.x[k] - x, dz = e.z[k] - z, d2 = dx * dx + dz * dz;
                    if (d2 < bestD) {
                        bestD = d2;
                        best = k;
                    }
                }
            }
        if (best < 0) break;
        addEvent(kEvChain, x, z, upg, 0, 0, e.x[best], e.z[best]);
        x = e.x[best];
        z = e.z[best];
        hit[nh++] = best;
        damageEnemy(best, p, upg, true);
    }
}

int World::nearestEnemy(float x, float z, float range, bool air, int skip) const {
    int best = -1;
    float bestD = range * range;
    for (int i = 0; i < e.n; ++i) {
        if (i == skip || e.hp[i] <= 0 || e.state[i] == kEsBurrowed || enemyHidden(i)) continue;
        if (!air && enemyAir(i)) continue;
        const float dx = e.x[i] - x, dz = e.z[i] - z, d2 = dx * dx + dz * dz;
        if (d2 < bestD) {
            bestD = d2;
            best = i;
        }
    }
    return best;
}

int World::toughestEnemy(float x, float z, float range, bool air) const {
    int best = -1;
    i64 bestHp = 0;
    for (int i = 0; i < e.n; ++i) {
        if (e.hp[i] <= 0 || e.state[i] == kEsBurrowed || enemyHidden(i)) continue;
        if (!air && enemyAir(i)) continue;
        const float dx = e.x[i] - x, dz = e.z[i] - z;
        if (dx * dx + dz * dz > range * range) continue;
        const i64 h = e.hp[i] + e.shield[i] + e.hp2[i] + e.hp3[i];
        if (h > bestHp) {
            bestHp = h;
            best = i;
        }
    }
    return best;
}

int World::densestEnemy(float range, float* outX, float* outZ) const {
    // The 2 x 2 m block of cells with the most enemy health (coarse; enough for meteors and black holes).
    int bestC = -1;
    i64 bestH = 0;
    (void)range;
    for (int cz = 0; cz + 1 < gridH_; ++cz)
        for (int cx = 0; cx + 1 < kGridW; ++cx) {
            i64 h = 0;
            for (int dz = 0; dz < 2; ++dz)
                for (int dx = 0; dx < 2; ++dx) {
                    const int c = (cz + dz) * kGridW + cx + dx;
                    for (int q = eStart_[c]; q < eStart_[c + 1]; ++q) {
                        const int j = eOrder_[q];
                        if (e.hp[j] > 0 && e.state[j] != kEsBurrowed) h += e.hp[j] + 1;
                    }
                }
            if (h > bestH) {
                bestH = h;
                bestC = cz * kGridW + cx;
            }
        }
    if (bestC < 0) return -1;
    *outX = float(bestC % kGridW) * kCell - 6.0f + kCell;
    *outZ = float(bestC / kGridW) * kCell - 4.0f + kCell;
    return bestC;
}

void World::spendPips(int pips, int kind) {
    if (pips <= 0) return;
    coreHit = true;
    if (kind >= 0 && kind < kEKindsTotal) pipsLostTo[kind] += pips;
    if (!noDamage && !pw(kPwShield)) core -= pips;
    if (comboShown >= 3) addEvent(kEvComboBreak, launcherX, kCoreZ, comboShown);
    for (int i = 0; i < s.n; ++i) s.chain[i] = 0;  // a bite breaks every shot's combo
    comboShown = 0;
    addEvent(kEvCoreHit, launcherX, kCoreZ, pips, kind);
}

// ---- the tick (TS 3.2) -------------------------------------------------------------------------------------------
void World::tick(const Input& in) {
    eventCount = 0;
    fizzleCount = 0;
    if (result != Result::None) return;
    const float dt = kTick;
    const float t = time();

    // 1. Input.
    const float target = clampv(in.aimX, aimMin(), aimMax());
    launcherX += (target - launcherX) * smooth_;
    launcherX = clampv(launcherX, aimMin(), aimMax());
    firing = in.firing;
    charging = in.charge && def.overcharge;
    if (def.ability) {  // PULSE (PROGRESSION 2): recharges in twelve seconds
        pulseCharge = minv(1.0f, pulseCharge + dt / 12.0f);
        if (in.ability) pulse();
    }

    // 2. Fire.
    fire();
    if (firing) barrelsFire(dt);

    // 3. The mountain, the enemy's flow and waves, geodes and rings that are due.
    mountainTick(dt);
    if (def.hasEnemy() && !enemyOff) enemiesSpawn(t);
    for (int g = 0; g < def.geodeCount; ++g) {
        const Geode& G = def.geodes[g];
        if (geodeState[g] != 0) continue;
        if (G.threshold ? m.stage < G.threshold : t < G.t) continue;
        geodeState[g] = 1;
        geodeX[g] = G.amp > 0 ? G.x + G.amp * easedWave(t / G.period + G.phase) : G.x;
        geodeZ[g] = geodePrevZ_[g] = G.z0 > 0 ? G.z0 : m.faceZ - 3.0f;
        ++upgradesShown;
        addEvent(kEvGeodeAppear, geodeX[g], geodeZ[g], g, G.upgrade);
    }
    for (int r = 0; r < def.ringCount; ++r)
        if (ringState[r] == 0 && t >= def.rings[r].t) {
            ringState[r] = 1;
            ++upgradesShown;
        }

    // 4-6. Enemies think; everything moves.
    enemiesThink(dt);
    moveShots(dt);
    enemiesMove(dt);
    const float t1 = t + dt;
    for (int g = 0; g < def.gateCount; ++g) {
        const Gate& G = def.gates[g];
        if (G.motion != kMoveStill) gateX[g] = gateXAt(G, t1);
        if (G.motion == kMoveBreath) gateHw[g] = gateHwAt(G, t1);
    }
    for (int b = 0; b < def.barrierCount; ++b)
        if (def.barriers[b].amp > 0) barrierShift[b] = def.barriers[b].amp * easedWave(t1 / def.barriers[b].period + def.barriers[b].phase);
    for (int k = 0; k < def.snufferCount; ++k) {
        const Snuffer& S = def.snuffers[k];
        const float span = maxv(0.1f, S.xb - S.xa), period = 2.0f * span / maxv(0.1f, S.speed);
        snufferX[k] = (S.xa + S.xb) * 0.5f + span * 0.5f * easedWave(t1 / period + S.phase);
    }
    for (int g = 0; g < def.geodeCount; ++g) {
        if (geodeState[g] != 1) continue;
        const Geode& G = def.geodes[g];
        geodePrevZ_[g] = geodeZ[g];
        if (!(G.leaveAt > 0 && t1 < G.leaveAt)) geodeZ[g] -= G.speed * dt;
        if (G.amp > 0) geodeX[g] = G.x + G.amp * easedWave(t1 / G.period + G.phase);
        if (geodeZ[g] <= tune.geodeSlipZ) {
            geodeState[g] = 3;
            addEvent(kEvGeodeLost, geodeX[g], geodeZ[g], g, 0);
        }
    }

    // 7-9. Grid, separation, bumpers.
    buildGrid();
    separate();
    for (int b = 0; b < def.bumperCount; ++b) {
        const Bumper& B = def.bumpers[b];
        for (int i = 0; i < s.n; ++i) {
            if (s.flags[i] & kSfLob) continue;
            const float dz = s.z[i] - B.z, r = shotRadius(i), minD = B.r + r;
            if (dz >= minD || dz <= -minD) continue;
            const float dx = s.x[i] - B.x;
            if (dx * dx + dz * dz >= minD * minD) continue;
            if ((s.flags[i] & kSfBounce) || rank(kURicochet)) {
                s.vx[i] = dx >= 0 ? 3.0f : -3.0f;
                s.tx[i] = 0;
            }
            const float side = dx > 0.0f || (dx == 0.0f && (i & 1)) ? 1.0f : -1.0f;
            s.x[i] = clampv(B.x + side * std::sqrt(minD * minD - dz * dz), -kHW + r, kHW - r);
        }
        for (int i = 0; i < e.n; ++i) {
            if (enemyAir(i)) continue;
            const float dz = e.z[i] - B.z, r = enemyRadius(i), minD = B.r + r;
            if (dz >= minD || dz <= -minD) continue;
            const float dx = e.x[i] - B.x;
            if (dx * dx + dz * dz >= minD * minD) continue;
            const float side = dx > 0.0f || (dx == 0.0f && (i & 1)) ? 1.0f : -1.0f;
            e.x[i] = clampv(B.x + side * std::sqrt(minD * minD - dz * dz), -kHW + r, kHW - r);
        }
    }

    // 10-11. Gates; barriers, geodes, rings, snuffers, pools.
    gates();
    lane();

    // 12. Hits.
    shotsHitEnemies();

    // 13. Towers, allies, powers.
    towersTick(dt);
    alliesTick(dt);
    powersTick(dt);

    // 14. Effects over time; the enemy's projectiles, strikes and pools.
    enemiesStatus(dt);
    projectiles(dt);
    strikesTick(dt);
    poolsTick(dt);

    // 15. The mountain takes its hits; thresholds.
    shotsHitMountain();
    mountainThresholds();

    // 16. Bites; the dead.
    enemiesBite();
    removeDeadShots();
    removeDeadEnemies();
    finish();
}

void World::finish() {
    tide = 0;
    for (int i = 0; i < s.n; ++i) tide += s.power[i];
    peakTide = maxv(peakTide, tide);
    peakShots = maxv(peakShots, s.n);
    peakEnemies = maxv(peakEnemies, e.n);
    while (tideMark_ < countOf(kTideMarks) && tide >= kTideMarks[tideMark_] * maxv<i64>(1, def.P)) {
        addEvent(kEvTideMark, 0, 0, 0, 0, kTideMarks[tideMark_]);
        ++tideMark_;
    }
    ++tickCount;
    const float now = time();
    bool won = false;
    switch (def.kind) {
        case kHoldout: won = !noDamage && now >= def.targetT && core > 0; break;
        case kFestival: won = !noDamage && now >= tune.festivalSeconds; break;
        case kGauntlet: {
            bool all = true;
            for (int w = 0; w < def.waveCount; ++w) all = all && waveDone[w];
            won = !noDamage && all && e.n == 0 && now > 3.0f;
            break;
        }
        default: won = !noDamage && m.hp <= 0 && (m.hp2Max == 0 || m.hp2 <= 0); break;
    }
    if (won) {
        m.hp = maxv<i64>(0, m.hp);
        m.hp2 = maxv<i64>(0, m.hp2);
        result = Result::Win;
        endTick = tickCount;
        for (int i = 0; i < e.n; ++i) e.hp[i] = 0;  // every enemy pops (GD 9.6)
        if (def.kind == kHoldout) addEvent(kEvDawn, 0, def.len);
        addEvent(kEvWin, 0, m.faceZ);
    } else if (!noDamage && m.walking && m.loseZ > 0 && m.faceZ <= m.loseZ) {
        result = Result::Lose;
        endTick = tickCount;
        addEvent(kEvLose, launcherX, 0);
    } else if (!noDamage && core <= 0 && def.kind != kFestival) {
        core = 0;
        result = Result::Lose;
        endTick = tickCount;
        addEvent(kEvLose, launcherX, 0);
    }
}

u64 World::hash() const {
    u64 h = 1469598103934665603ULL;
    h = fnv(h, &tickCount, sizeof tickCount);
    h = fnv(h, &launcherX, sizeof launcherX);
    h = fnv(h, &shotCredit, sizeof shotCredit);
    h = fnv(h, &s.n, sizeof s.n);
    h = fnv(h, &e.n, sizeof e.n);
    h = fnv(h, s.x, sizeof(float) * size_t(s.n));
    h = fnv(h, s.z, sizeof(float) * size_t(s.n));
    h = fnv(h, s.power, sizeof(i64) * size_t(s.n));
    h = fnv(h, s.bits, sizeof(u64) * size_t(s.n));
    h = fnv(h, e.x, sizeof(float) * size_t(e.n));
    h = fnv(h, e.z, sizeof(float) * size_t(e.n));
    h = fnv(h, e.hp, sizeof(i64) * size_t(e.n));
    h = fnv(h, &m.hp, sizeof m.hp);
    h = fnv(h, &m.hp2, sizeof m.hp2);
    h = fnv(h, &m.faceZ, sizeof m.faceZ);
    h = fnv(h, &core, sizeof core);
    h = fnv(h, &owed_, sizeof owed_);
    h = fnv(h, barrierHealth, sizeof barrierHealth);
    h = fnv(h, gateCarry, sizeof gateCarry);
    h = fnv(h, geodeHp, sizeof geodeHp);
    h = fnv(h, ranks, sizeof ranks);
    h = fnv(h, &rng_.state, sizeof rng_.state);
    return h;
}

}  // namespace g2::sim
