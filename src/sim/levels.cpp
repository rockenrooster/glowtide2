#include "sim/levels.h"

#include <cmath>

#include "core/rng.h"
#include "core/tuning.h"

namespace g2::sim {

namespace {

BakedRow gBaked[kCampaignLevels] = {
#include "sim/levels_baked.inc"
};

#include "sim/stage_scales.inc"

constexpr int kMuls[] = {2, 3, 4, 5, 6, 8, 10, 12, 15, 20, 25, 30, 40, 50};
constexpr int kDivs[] = {2, 3, 4, 5, 8, 10, 15, 20};
constexpr int kHeavies[] = {2, 3, 5, 10};

const char* const kRecipeNames[kRecipeCount] = {
    "Terraces", "Funnel", "Twin rivers", "Checker", "The vault", "Toll road", "Pendulum", "Stagger", "Islands", "Crossfire",
    "Heavy or wide", "The big one", "Reservoir run", "Hopscotch", "Gate war", "Breathing ladder", "The narrows",
    "Mystery row", "Flip lane", "Charge it", "Countdown", "Festival field", "Dawn line"};

// What the generator works with: the level, its world's numbers, a difficulty in 0..1 and the random stream.
struct Gen {
    LevelDef& d;
    const WorldDef& W;
    Rng rng;
    float h;          // the level's place in its world, 0..1
    float hard;       // 1 + extra for a hard spike
    int world, local;
    bool divOK, resOK, heavyOK, mysteryOK, flipOK, chargeOK, countOK;
};

float hwFor(int kind, int k, Rng& rng) {
    switch (kind) {
        case kGDiv: return rng.range(1.6f, 2.3f);
        case kGHeavy: return rng.range(1.1f, 1.4f);
        case kGReservoir: return 1.5f;
        default:
            if (k <= 5) return 1.85f - 0.1f * float(k) + rng.range(-0.1f, 0.1f);
            if (k <= 15) return rng.range(1.2f, 1.45f);
            return rng.range(0.95f, 1.2f);
    }
}

// A multiplier for this place: small ones early in a world, the world's top only as a reward.
int pickMul(Gen& g, float strength) {
    int top = 0;
    while (top + 1 < countOf(kMuls) && kMuls[top + 1] <= g.W.maxMul) ++top;
    if (g.world == 0) top = g.local < 6 ? 1 : g.local < 20 ? 2 : 3;  // world 1: x2-x3, then x4, then x5
    const float u = minv(1.0f, g.rng.f01() * (0.55f + 0.45f * g.h) + strength * 0.5f);
    const int idx = clampv(int(u * u * float(top + 1)), 0, top);
    return kMuls[idx];
}

int pickDiv(Gen& g) {
    int top = 0;
    while (top + 1 < countOf(kDivs) && kDivs[top + 1] <= g.W.maxDiv) ++top;
    const float u = g.rng.f01() * (0.4f + 0.6f * g.h);
    return kDivs[clampv(int(u * float(top + 1)), 0, top)];
}

int pickHeavy(Gen& g) {
    int top = 0;
    while (top + 1 < countOf(kHeavies) && kHeavies[top + 1] <= g.W.maxHeavy) ++top;
    return kHeavies[clampv(int(g.rng.f01() * float(top + 1)), 0, top)];
}

int addGate(LevelDef& d, float z, float x, float hw, int kind, int k) {
    if (d.gateCount >= kMaxGates) return -1;
    Gate& G = d.gates[d.gateCount];
    G = Gate{};
    G.z = z;
    G.cx = clampv(x, -kHW + hw + 0.1f, kHW - hw - 0.1f);
    G.hw = hw;
    G.kind = u8(kind);
    G.k = k;
    return d.gateCount++;
}

int addMulGate(Gen& g, float z, float x, float strength) {
    const int k = pickMul(g, strength);
    return addGate(g.d, z, x, hwFor(kGMul, k, g.rng), kGMul, k);
}

void rowsFor(const LevelDef& d, int n, float* z) {
    const float z0 = 8.0f, z1 = d.len - 10.0f;
    for (int r = 0; r < n; ++r) z[r] = n == 1 ? (z0 + z1) * 0.5f : z0 + (z1 - z0) * float(r) / float(n - 1);
}

// A row of gates across the lane: at least one multiplier; maybe a divider, a heavy gate, a reservoir.
void terraceRow(Gen& g, float z) {
    const int n = 2 + (g.rng.f01() < 0.35f + 0.3f * g.h ? 1 : 0);
    const float span = 8.4f;
    for (int k = 0; k < n; ++k) {
        const float x = -span * 0.5f + span * (float(k) + 0.5f) / float(n) + g.rng.range(-0.3f, 0.3f);
        const float u = g.rng.f01();
        if (k > 0 && g.divOK && u < 0.28f + 0.15f * g.h) {
            const float hw = hwFor(kGDiv, 0, g.rng);
            addGate(g.d, z, x, hw, kGDiv, pickDiv(g));
        } else if (g.heavyOK && u < 0.45f) addGate(g.d, z, x, 1.25f, kGHeavy, pickHeavy(g));
        else if (g.resOK && u < 0.5f && g.d.gateCount > 2) addGate(g.d, z, x, 1.5f, kGReservoir, 60 + int(g.rng.f01() * 120.0f * float(1 + g.world)));
        else addMulGate(g, z, x, float(k) * 0.15f);
    }
}

void buildRecipe(Gen& g, int recipe, int rows) {
    LevelDef& d = g.d;
    float z[8];
    rowsFor(d, rows, z);
    switch (recipe) {
        case kRFunnel: {
            float x = g.rng.range(-1.5f, 1.5f);
            for (int r = 0; r < rows; ++r) {
                const int i = addMulGate(g, z[r], x, 0.15f * float(r));
                if (i >= 0) d.gates[i].hw = 1.8f - 0.18f * float(r);
                x = clampv(x + g.rng.range(-0.6f, 0.6f), -3.0f, 3.0f);
            }
            if (g.divOK) {
                const int a = addGate(d, z[rows - 1], -4.0f, 1.0f, kGDiv, pickDiv(g));
                const int b = addGate(d, z[rows - 1], 4.0f, 1.0f, kGDiv, pickDiv(g));
                (void)a, (void)b;
            }
            break;
        }
        case kRTwinRivers: {
            for (int k = 0; k < 4 && d.bumperCount < kMaxBumpers; ++k) d.bumpers[d.bumperCount++] = {0.0f, 10.0f + (d.len - 20.0f) * float(k) / 3.0f, 0.8f};
            for (int r = 0; r < rows; ++r) {
                addMulGate(g, z[r], -2.6f, 0.1f);
                if (g.divOK && r == rows / 2) addGate(d, z[r], 2.6f, 1.6f, kGDiv, pickDiv(g));
                else addMulGate(g, z[r], 2.6f, 0.4f);
            }
            break;
        }
        case kRChecker: {
            const float cols[3] = {-3.2f, 0.0f, 3.2f};
            const int clean = int(g.rng.next() % 3u), rich = (clean + 1 + int(g.rng.next() % 2u)) % 3;
            for (int r = 0; r < rows; ++r)
                for (int c = 0; c < 3; ++c) {
                    if (c == clean) addMulGate(g, z[r], cols[c], 0.0f);
                    else if (c == rich) {
                        if (r == rows / 2 && g.divOK) addGate(d, z[r], cols[c], 1.3f, kGDiv, 2);
                        else addMulGate(g, z[r], cols[c], 0.5f);
                    } else if (g.rng.f01() < 0.5f && g.divOK) {
                        addGate(d, z[r], cols[c], 1.3f, kGDiv, pickDiv(g));
                    }
                }
            break;
        }
        case kRVault: {
            for (int r = 0; r < rows - 1; ++r) terraceRow(g, z[r]);
            const float x = g.rng.range(-2.5f, 2.5f);
            const int big = addGate(d, z[rows - 1], x, 1.2f, kGMul, maxv(5, pickMul(g, 0.9f)));
            if (big >= 0 && d.barrierCount < kMaxBarriers) {
                Barrier& B = d.barriers[d.barrierCount++];
                B = Barrier{};
                B.z = z[rows - 1] - 1.4f;
                B.x0 = d.gates[big].cx - 1.4f;
                B.x1 = d.gates[big].cx + 1.4f;
                B.health = -4;  // sized later: 4 s of the stream
            }
            addMulGate(g, z[rows - 1], x > 0 ? x - 4.5f : x + 4.5f, 0.0f);
            break;
        }
        case kRTollRoad: {
            for (int r = 0; r < rows; ++r) terraceRow(g, z[r]);
            const float wz[2] = {z[0] + (z[1] - z[0]) * 0.5f, z[rows - 2] + (z[rows - 1] - z[rows - 2]) * 0.5f};
            for (int w = 0; w < 2; ++w) {
                const int perm = int(g.rng.next() % 6u);
                const int order[6][3] = {{1, 2, 4}, {1, 4, 2}, {2, 1, 4}, {2, 4, 1}, {4, 1, 2}, {4, 2, 1}};
                for (int k = 0; k < 3 && d.barrierCount < kMaxBarriers; ++k) {
                    Barrier& B = d.barriers[d.barrierCount++];
                    B = Barrier{};
                    B.z = wz[w];
                    B.x0 = -kHW + float(k) * 10.0f / 3.0f;
                    B.x1 = B.x0 + 10.0f / 3.0f;
                    B.health = -order[perm][k];  // shares, sized later
                }
            }
            break;
        }
        case kRPendulum: {
            const float period = g.rng.range(3.0f, 5.0f);
            for (int r = 0; r < rows; ++r) {
                const int i = addMulGate(g, z[r], 0.0f, 0.2f * float(r));
                if (i < 0) continue;
                d.gates[i].motion = kMoveSlide;
                d.gates[i].amp = kHW - d.gates[i].hw - 0.4f;
                d.gates[i].period = period;
                d.gates[i].phase = float(r) / 3.0f;
                if (g.divOK && r % 2 == 1) addGate(d, z[r], g.rng.range(-3.0f, 3.0f), 1.4f, kGDiv, pickDiv(g));
            }
            break;
        }
        case kRStagger: {
            for (int r = 0; r < rows; ++r) {
                const int i = addMulGate(g, z[r], (r & 1) ? 1.7f : -1.7f, 0.2f);
                if (i >= 0) d.gates[i].hw = 1.2f;
            }
            break;
        }
        case kRIslands: {
            for (int c = 0; c < 2; ++c) {
                const float zc = z[0] + (z[rows - 1] - z[0]) * (0.3f + 0.4f * float(c));
                const float xc = c ? 1.2f : -1.2f;
                for (int k = 0; k < 3 && d.bumperCount < kMaxBumpers; ++k)
                    d.bumpers[d.bumperCount++] = {xc + float(k - 1) * 1.6f, zc + (k == 1 ? 0.8f : 0.0f), 0.6f};
            }
            for (int r = 0; r < rows; ++r) terraceRow(g, z[r] + 1.5f);
            break;
        }
        case kRCrossfire: {
            for (int r = 0; r < rows; ++r) addMulGate(g, z[r], g.rng.range(-1.0f, 1.0f), 0.3f);
            d.doors[d.doorCount++] = {-1, d.len * 0.55f};
            d.doors[d.doorCount++] = {1, d.len * 0.72f};
            d.plan = kPlanFlank;
            break;
        }
        case kRHeavyOrWide: {
            const float xh = g.rng.f01() < 0.5f ? -2.6f : 2.6f;
            for (int r = 0; r < rows; ++r) {
                if (g.heavyOK) addGate(d, z[r], xh, 1.25f, kGHeavy, pickHeavy(g));
                else addMulGate(g, z[r], xh, 0.0f);
                addMulGate(g, z[r], -xh, 0.3f);
            }
            break;
        }
        case kRBigOne: {
            for (int r = 0; r < rows - 1; ++r) terraceRow(g, z[r]);
            const float x = g.rng.range(-2.0f, 2.0f);
            int k = 5;
            for (int q = 0; q < countOf(kMuls); ++q)
                if (kMuls[q] <= g.W.maxMul) k = kMuls[q];
            if (g.world == 0) k = g.local < 20 ? 4 : 5;
            addGate(d, z[rows - 1], x, 0.95f, kGMul, k);
            if (g.divOK) {
                addGate(d, z[rows - 1] - 3.0f, x - 1.6f, 1.3f, kGDiv, pickDiv(g));
                addGate(d, z[rows - 1] - 3.0f, x + 1.6f, 1.3f, kGDiv, pickDiv(g));
            }
            addMulGate(g, z[rows - 1], x > 0 ? x - 4.0f : x + 4.0f, 0.0f);
            break;
        }
        case kRReservoirRun: {
            addGate(d, z[0], -3.0f, 1.5f, kGReservoir, 80 + int(g.rng.f01() * 160.0f * float(1 + g.world)));
            addGate(d, z[0], 3.0f, 1.5f, kGReservoir, 80 + int(g.rng.f01() * 160.0f * float(1 + g.world)));
            for (int r = 1; r < rows; ++r) terraceRow(g, z[r]);
            break;
        }
        case kRHopscotch: {
            for (int r = 0; r < rows; ++r) {
                const int i = addMulGate(g, z[r], 0.0f, 0.25f);
                if (i < 0) continue;
                d.gates[i].motion = kMoveHop;
                d.gates[i].amp = g.rng.range(1.8f, 3.0f);
                d.gates[i].period = g.rng.range(1.5f, 2.5f);
                d.gates[i].phase = g.rng.f01();
            }
            break;
        }
        case kRGateWar: {
            for (int r = 0; r < rows; ++r) {
                addMulGate(g, z[r], -2.4f, 0.4f);
                addMulGate(g, z[r], 2.4f, 0.1f);
            }
            break;
        }
        case kRBreathing: {
            for (int r = 0; r < rows; ++r) {
                const int i = addMulGate(g, z[r], g.rng.range(-2.5f, 2.5f), 0.2f);
                if (i < 0) continue;
                d.gates[i].motion = kMoveBreath;
                d.gates[i].breath = g.rng.range(3.0f, 5.0f);
                d.gates[i].phase = g.rng.f01();
                if (g.divOK && (r & 1)) addGate(d, z[r], d.gates[i].cx > 0 ? -3.4f : 3.4f, 1.3f, kGDiv, pickDiv(g));
            }
            break;
        }
        case kRNarrows: {
            const float zc = z[rows / 2] - 2.0f;
            if (d.barrierCount + 2 <= kMaxBarriers) {
                Barrier& A = d.barriers[d.barrierCount++];
                A = Barrier{};
                A.z = zc;
                A.x0 = -kHW;
                A.x1 = -1.5f;
                A.health = -6;
                Barrier& B = d.barriers[d.barrierCount++];
                B = Barrier{};
                B.z = zc;
                B.x0 = 1.5f;
                B.x1 = kHW;
                B.health = -6;
            }
            for (int r = 0; r < rows; ++r) {
                if (r == rows / 2) addMulGate(g, z[r], 0.0f, 0.7f);
                else terraceRow(g, z[r]);
            }
            break;
        }
        case kRMysteryRow: {
            for (int r = 0; r < rows; ++r) {
                if (r == rows / 2 && g.mysteryOK) {
                    for (int c = 0; c < 3; ++c) {
                        const int i = addGate(d, z[r], -3.0f + 3.0f * float(c), 1.3f, kGMystery, 0);
                        if (i < 0) continue;
                        const float u = g.rng.f01();
                        d.gates[i].hiddenKind = u < 0.55f ? kGMul : u < 0.8f ? kGDiv : kGHeavy;
                        d.gates[i].k = d.gates[i].hiddenKind == kGMul ? pickMul(g, 0.6f) : d.gates[i].hiddenKind == kGDiv ? pickDiv(g) : pickHeavy(g);
                        if (d.gates[i].hiddenKind == kGHeavy && !g.heavyOK) d.gates[i].hiddenKind = kGMul;
                    }
                } else {
                    terraceRow(g, z[r]);
                }
            }
            break;
        }
        case kRFlipLane: {
            for (int r = 0; r < rows; ++r) {
                if (g.flipOK && (r & 1)) {
                    const int i = addGate(d, z[r], g.rng.range(-2.0f, 2.0f), 1.4f, kGFlip, clampv(pickMul(g, 0.3f), 2, 10));
                    if (i >= 0) d.gates[i].phase = g.rng.f01();
                } else {
                    terraceRow(g, z[r]);
                }
            }
            break;
        }
        case kRChargeIt: {
            for (int r = 0; r < rows; ++r) {
                if (r == rows / 2 && g.chargeOK) addGate(d, z[r], 0.0f, 1.3f, kGCharge, clampv(g.W.maxMul, 10, 50));
                else terraceRow(g, z[r]);
            }
            break;
        }
        case kRCountdown: {
            for (int r = 0; r < rows; ++r) {
                if (r == 0 && g.countOK) addGate(d, z[r], g.rng.range(-2.0f, 2.0f), 1.3f, kGCountdown, clampv(g.W.maxMul, 20, 50));
                else terraceRow(g, z[r]);
            }
            break;
        }
        case kRFestivalField:
            for (int r = 0; r < rows; ++r) {
                addMulGate(g, z[r], -2.5f, 0.8f);
                addMulGate(g, z[r], 2.5f, 0.8f);
                d.gates[d.gateCount - 1].hw = d.gates[d.gateCount - 2].hw = 2.2f;
            }
            break;
        case kRDawnLine:
            addMulGate(g, 7.0f, -2.5f, 0.3f);
            addMulGate(g, 7.0f, 2.5f, 0.3f);
            for (int r = 1; r < rows; ++r) terraceRow(g, z[r]);
            break;
        default:  // Terraces
            for (int r = 0; r < rows; ++r) terraceRow(g, z[r]);
            break;
    }
}

// The product of a straight stream from x, as the gates stand at t = 0.
float lineProduct(const LevelDef& d, float x, float zMax = 1e9f) {
    float p = 1;
    for (int i = 0; i < d.gateCount; ++i) {
        const Gate& G = d.gates[i];
        if (G.z > zMax || std::fabs(x - G.cx) > G.hw) continue;
        const int kind = G.kind == kGMystery ? G.hiddenKind : G.kind;
        if (kind == kGMul || kind == kGCharge || kind == kGCountdown) p *= float(kind == kGCharge ? maxv(2, G.k / 3) : G.k);
        else if (kind == kGHeavy) p *= float(G.k);
        else if (kind == kGDiv) p /= float(G.k);
        else if (kind == kGFlip) p *= std::sqrt(float(G.k)) / std::sqrt(float(G.k));
    }
    return p;
}

float bestLine(const LevelDef& d, float* bestX) {
    float best = 0, bx = 0;
    for (int k = 0; k <= 44; ++k) {
        const float x = -4.4f + 0.2f * float(k);
        const float p = lineProduct(d, x);
        if (p > best) best = p, bx = x;
    }
    if (bestX) *bestX = bx;
    return maxv(1.0f, best);
}

void choosePool(Gen& g, int count) {
    LevelDef& d = g.d;
    // Unlocked: earlier worlds' five, and this world's by its calendar (GD 12.3).
    u8 unlocked[kUCount];
    int n = 0;
    static const int kUpgradeAt[5] = {2, 6, 12, 22, 32};
    for (int w = 0; w < g.world; ++w)
        for (int k = 0; k < 5; ++k) unlocked[n++] = kWorldDefs[w].upgrades[k];
    int newest = -1;
    for (int k = 0; k < 5; ++k)
        if (g.local >= kUpgradeAt[k]) {
            unlocked[n++] = kWorldDefs[g.world].upgrades[k];
            if (g.local - kUpgradeAt[k] < 4) newest = kWorldDefs[g.world].upgrades[k];
        }
    if (!n) return;
    d.poolCount = 0;
    if (newest > 0) d.pool[d.poolCount++] = u8(newest);
    int guard = 0;
    while (d.poolCount < minv(count, n) && guard++ < 64) {
        // this world's upgrades weighted three to one
        int pick;
        const int own = n - (g.world * 5);
        if (own > 0 && g.rng.f01() < 0.55f) pick = unlocked[g.world * 5 + int(g.rng.next() % u32(own))];
        else pick = unlocked[g.rng.next() % u32(n)];
        bool seen = false;
        for (int k = 0; k < d.poolCount; ++k) seen = seen || d.pool[k] == pick;
        // a level never offers a fifth barrel kind or two blessings
        if (!seen) d.pool[d.poolCount++] = u8(pick);
    }
}

void chooseWaves(Gen& g) {
    LevelDef& d = g.d;
    static const int kEnemyAt[5] = {1, 8, 16, 26, 38};
    u8 kinds[64];
    float weight[64];
    int n = 0;
    int featured = -1;
    for (int k = 0; k < 5; ++k)
        if (g.local >= kEnemyAt[k] && kWorldDefs[g.world].enemies[k] != kEGloom) {
            kinds[n] = kWorldDefs[g.world].enemies[k];
            weight[n++] = 3.0f;
            if (g.local - kEnemyAt[k] < 3) featured = kWorldDefs[g.world].enemies[k];
        }
    for (int w = maxv(0, g.world - 3); w < g.world; ++w)
        for (int k = 0; k < 5; ++k)
            if (kWorldDefs[w].enemies[k] != kEGloom) kinds[n] = kWorldDefs[w].enemies[k], weight[n++] = 1.0f;
    if (!n) return;
    int waves = 1 + (g.local > 20 ? 1 : 0) + (g.local > 40 ? 1 : 0);
    if (d.kind == kGauntlet) waves = 4 + int(g.h * 2.0f + 0.5f);
    if (d.kind == kHoldout) waves = 3 + int(g.h * 2.0f);
    if (d.kind == kFortress) waves = 3;
    if (d.kind == kTitan) waves = 3;
    if (g.world == 0 && g.local < 8) waves = 0;
    float total = 0;
    for (int k = 0; k < n; ++k) total += weight[k];
    for (int w = 0; w < waves && d.waveCount < kMaxWaves; ++w) {
        int kind;
        if (w == 0 && featured > 0) kind = featured;
        else {
            float u = g.rng.f01() * total;
            int k = 0;
            while (k + 1 < n && u > weight[k]) u -= weight[k++];
            kind = kinds[k];
        }
        const EnemyDef& E = kEnemies[kind];
        Wave& W = d.waves[d.waveCount++];
        W = Wave{};
        W.kind = u8(kind);
        const float big = (E.traits & kTBig) ? 0.5f : 1.0f;
        W.count = u8(clampv(int(float(maxv(1, int(E.pack))) * (1.0f + 1.5f * g.h) * big * (d.kind == kGauntlet ? 1.6f : 1.0f) + 0.5f), 1, 40));
        if (kind == kEDread || kind == kECarrier) W.count = 1;
        if (d.kind == kFortress || d.kind == kTitan) {
            W.trigger = kAtThreshold;
            W.at = 0.75f - 0.25f * float(w);
        } else {
            W.trigger = kAtTime;
            W.at = d.targetT * (0.14f + 0.62f * (float(w) + g.rng.f01() * 0.5f) / float(maxv(1, waves)));
        }
        if (E.traits & kTAir) W.source = kFromSky;
        else if (d.doorCount && g.rng.f01() < 0.3f) W.source = kFromDoor;
        W.formation = (E.traits & kTPhalanx) ? 2 : (g.rng.f01() < 0.2f ? 1 : 0);
        W.x = g.rng.range(-3.0f, 3.0f);
        if (g.local >= 30 && g.rng.f01() < 0.15f + 0.4f * g.h && !(E.traits & kTBig)) W.elite = u8(1u << (g.rng.next() % 5u));
    }
}

// Upgrade sources (GD 10.1): geodes on the calendar's pace, rings, caches at Fortress and Titan thresholds.
void chooseSources(Gen& g, float bestX) {
    LevelDef& d = g.d;
    if (!d.poolCount) return;
    const int ngeo = d.kind == kFestival ? 10 + int(g.rng.next() % 5u) : clampv(1 + g.world / 3 + (g.local > 30 ? 1 : 0) + int(g.rng.next() % 2u), 1, 4);
    float t = d.targetT * g.rng.range(0.08f, 0.22f);
    for (int k = 0; k < ngeo && d.geodeCount < kMaxGeodes; ++k) {
        Geode& G = d.geodes[d.geodeCount++];
        G = Geode{};
        G.upgrade = d.pool[k % d.poolCount];
        G.t = d.kind == kFestival ? 1.0f + 1.4f * float(k) : t;
        const bool detour = (k % 2) == 0;
        G.x = detour ? (bestX > 0 ? bestX - g.rng.range(2.2f, 4.0f) : bestX + g.rng.range(2.2f, 4.0f)) : bestX + g.rng.range(-0.8f, 0.8f);
        G.x = clampv(G.x, -3.8f, 3.8f);
        G.speed = g.rng.range(1.2f, 2.0f);
        G.kind = kGeodePlain;
        if (g.local >= 11 || g.world > 0) {
            const float u = g.rng.f01();
            if (u < 0.25f) G.kind = kGeodeShielded;
            else if (u < 0.35f && g.world > 0) G.kind = kGeodeVault;
            else if (u < 0.45f && g.world > 0) G.kind = kGeodeRunner;
        }
        if (G.kind == kGeodeVault) {
            G.speed = 0;
            G.x = G.x > 0 ? 3.6f : -3.6f;
            G.z0 = d.len * 0.55f;
            G.leaveAt = d.targetT * 0.8f;
        }
        if (G.kind == kGeodeRunner) G.speed = 3.0f, G.radius = 0.6f;
        t += maxv(5.0f, d.targetT * 0.6f / float(ngeo));
        if (t > d.targetT * 0.75f) t = d.targetT * g.rng.range(0.3f, 0.7f);
    }
    // a choice pair now and then (world 1 from level 26)
    if (d.poolCount >= 2 && d.kind == kSiege && (g.world > 0 || g.local >= 26) && g.rng.f01() < 0.3f && d.geodeCount + 2 <= kMaxGeodes) {
        const float tt = d.targetT * g.rng.range(0.25f, 0.5f);
        for (int k = 0; k < 2; ++k) {
            Geode& G = d.geodes[d.geodeCount++];
            G = Geode{};
            G.upgrade = d.pool[(k + 1) % d.poolCount];
            G.kind = kGeodePair;
            G.group = 1;
            G.t = tt;
            G.x = clampv(bestX + (k ? 1.5f : -1.5f) + (bestX > 0 ? -1.5f : 1.5f), -3.8f, 3.8f);
            G.speed = 1.4f;
        }
    }
    // armory rings (world 1 from level 14)
    if ((g.world > 0 || g.local >= 14) && d.kind != kFestival && g.rng.f01() < 0.3f && d.ringCount < kMaxRings) {
        Ring& R = d.rings[d.ringCount++];
        R = Ring{};
        R.upgrade = d.pool[g.rng.next() % u32(d.poolCount)];
        R.t = d.targetT * g.rng.range(0.1f, 0.4f);
        R.x = clampv(bestX > 0 ? bestX - 3.0f : bestX + 3.0f, -3.8f, 3.8f);
        R.z = g.rng.range(10.0f, d.len - 12.0f);
    }
    // caches at the thresholds
    if (d.kind == kFortress || d.kind == kTitan)
        for (int k = 1; k <= 3 && d.geodeCount < kMaxGeodes; ++k) {
            Geode& G = d.geodes[d.geodeCount++];
            G = Geode{};
            G.upgrade = d.pool[(k + 1) % d.poolCount];
            G.kind = kGeodeCache;
            G.threshold = u8(k);
            G.x = g.rng.range(-3.0f, 3.0f);
            G.speed = 1.6f;
        }
}

}  // namespace

const char* recipeName(int r) { return r >= 0 && r < kRecipeCount ? kRecipeNames[r] : ""; }

int levelKindOfLocal(int local) {
    if (local == 60) return kTitan;
    if (local % 10 == 0) return kFortress;
    // Locals 5 and 35 were festivals (no enemy, no mountain, an upgrade rain that ends with the level): the owner,
    // 2026-11-28, "get rid of the geode levels that are meaningless". They are sieges now.
    // ponytail: the festival's code paths stay, unused; delete them if the kind is not brought back.
    if (local == 15 || local == 45) return kHoldout;
    if (local == 25 || local == 55) return kGauntlet;
    return kSiege;
}

bool isHardSpike(int local) { return local == 9 || local == 19 || local == 29 || local == 39 || local == 49 || local == 58; }

const BakedRow& bakedRow(int number) {
    static const BakedRow kNone{0, 1.0f, 1.0f, 0};
    if (number < 1 || number > kCampaignLevels) return kNone;
    return gBaked[number - 1];
}

void setBakedRow(int number, const BakedRow& row) {
    if (number >= 1 && number <= kCampaignLevels) gBaked[number - 1] = row;
}

void sizeLevel(LevelDef& d, float uScale, float hScale) {
    const WorldDef& W = kWorldDefs[clampv(d.world, 0, kWorlds - 1)];
    float bx = 0;
    const float product = bestLine(d, &bx);
    const float productMeet = maxv(1.0f, lineProduct(d, bx, d.len * 0.6f));  // where the enemy meets the stream
    d.P = W.powerUnit;
    const float h = float(d.local) / 60.0f;
    const float upgradeBoost = 1.0f + 0.3f * float(d.poolCount) * (0.6f + 0.4f * h);
    const double out = double(tune.fireRate) * double(d.P) * double(product) * double(upgradeBoost);  // power a second
    float fight = W.fight + 0.03f * h;
    if (isHardSpike(d.local)) fight *= 1.12f;
    if (d.kind == kGauntlet) fight *= 1.15f;
    if (d.stage > 0) fight = minv(0.45f, 0.15f + 0.01f * float(d.stage));
    // The enemy's health a second is the fight share of the stream (G1 5.9). It comes as many light enemies early (a
    // gloom about two shots' worth) and heavier ones once the flow would crowd the lane: the count a second stays in 1.2-8.
    double waveHp = 0;
    for (int w = 0; w < d.waveCount; ++w) waveHp += double(d.waves[w].count) * double(kEnemies[d.waves[w].kind].hp) * (d.waves[w].elite ? 3.0 : 1.0);
    const double outMeet = double(tune.fireRate) * double(d.P) * double(productMeet) * double(upgradeBoost);
    const double E = double(fight) * outMeet;
    const double waveRate = waveHp / maxv(10.0, double(d.targetT));          // in U a second
    const double unitGuess = 2.2 * double(d.P);                               // a gloom's health before crowding
    double count = E / unitGuess - waveRate;
    count = clampv(count, 1.2, 8.0);
    if (d.kind == kFestival) count = 0;
    if (d.world == 0 && d.local <= 3) count = minv(count, 1.2 + 0.4 * double(d.local));
    d.baseFlow = float(count);
    const double U = maxv(1.0, E / maxv(0.5, count + waveRate) * double(uScale));
    d.U = i64(minv(U, 4.0e17));
    double H = (1.0 - double(fight)) * out * double(d.targetT) * 0.6 * double(hScale);
    if (d.kind == kFortress) H *= 1.1;
    d.H = i64(maxv(10.0, minv(H, 4.0e17)));
    // Upgrade sources as shares of the level's reference power (VD 2.4): the stream where they meet it.
    const double R = outMeet * double(d.targetT);
    for (int k = 0; k < d.geodeCount; ++k) {
        Geode& G = d.geodes[k];
        double share = 0.05;
        switch (G.kind) {
            case kGeodeShielded: share = 0.025, G.shield = i64(R * 0.07); break;
            case kGeodeVault: share = 0.02; break;
            case kGeodeRunner: share = 0.018; break;
            case kGeodePair: share = 0.045; break;
            case kGeodeCache: share = 0.04; break;
            default: break;
        }
        if (d.kind == kFestival) share = 0.012;
        if (d.world == 0 && d.local < 10) share *= 0.6;
        G.hp = maxv<i64>(1, i64(R * share));
    }
    for (int r = 0; r < d.ringCount; ++r) d.rings[r].charge = maxv<i64>(1, i64(R * 0.06));
    // A wall is worth seconds of the stream where it stands (G1 VD 9.2: the vault's wall, 4 s): its share x 1.5 s.
    for (int b = 0; b < d.barrierCount; ++b) {
        Barrier& B = d.barriers[b];
        if (B.health >= 0) continue;
        const double rate = double(tune.fireRate) * double(d.P) * double(maxv(1.0f, lineProduct(d, bx, B.z - 0.1f))) * double(upgradeBoost);
        B.health = maxv<i64>(1, i64(rate * double(-B.health) * 0.8));
    }
    // A vault geode stands behind a wall of its own.
    for (int k = 0; k < d.geodeCount; ++k) {
        const Geode& G = d.geodes[k];
        if (G.kind != kGeodeVault || d.barrierCount >= kMaxBarriers) continue;
        Barrier& B = d.barriers[d.barrierCount++];
        B = Barrier{};
        B.z = G.z0 - 1.4f;
        B.x0 = G.x - 1.3f;
        B.x1 = G.x + 1.3f;
        B.health = maxv<i64>(1, i64(R * 0.08));
    }
    for (int g = 0; g < d.gateCount; ++g)
        if (d.gates[g].kind == kGReservoir) d.gates[g].k = clampv(d.gates[g].k, 20, 5000);
}

static void fillLevel(LevelDef& d, Gen& g) {
    const int kind = d.kind;
    // lane class and target time (GD 19)
    const float u = g.rng.f01();
    d.laneClass = kind == kTitan ? kLong : u < 0.2f ? kSprint : u < 0.8f ? kStandard : kLong;
    if (g.world == 0 && g.local <= 4) d.laneClass = kSprint;
    d.len = d.laneClass == kSprint ? 36.0f : d.laneClass == kStandard ? (g.rng.f01() < 0.5f ? 40.0f : 44.0f) : (g.rng.f01() < 0.5f ? 48.0f : 50.0f);
    const float classT = d.laneClass == kSprint ? 26.0f : d.laneClass == kStandard ? 36.0f : 48.0f;
    d.targetT = classT * (0.8f + 0.2f * minv(1.0f, float(g.local) / 30.0f));
    if (kind == kFortress) d.targetT *= 1.5f;
    if (kind == kTitan) d.targetT = 120.0f + 6.0f * float(g.world);
    if (kind == kHoldout) d.targetT = 40.0f + 2.0f * float(g.world);
    if (kind == kGauntlet) d.targetT *= 1.2f;
    if (kind == kFestival) d.targetT = tune.festivalSeconds;
    const int rows = d.laneClass == kSprint ? 3 : d.laneClass == kStandard ? 4 + int(g.rng.next() % 2u) : 5 + int(g.rng.next() % 2u);
    // the plan (VD 5.1's calendar, world 1)
    d.plan = kPlanSteady;
    if (kind != kFestival && !(g.world == 0 && g.local < 18)) {
        const int avail = g.world > 0 ? kPlanCount : (g.local >= 37 ? 8 : g.local >= 34 ? 7 : g.local >= 30 ? 6 : g.local >= 28 ? 5 : g.local >= 27 ? 4 : g.local >= 22 ? 3 : 2);
        d.plan = u8(g.rng.next() % u32(avail));
        if (d.plan == kPlanFlank && d.doorCount == 0) {
            d.doors[d.doorCount++] = {i8((g.rng.next() & 1) ? 1 : -1), d.len * g.rng.range(0.5f, 0.7f)};
        }
        if (d.plan == kPlanBruteLine && g.world == 0 && g.local < 37) d.plan = kPlanSteady;
    }
    // the recipe
    int recipe = kRTerraces;
    if (kind == kFestival) recipe = kRFestivalField;
    else if (kind == kHoldout) recipe = kRDawnLine;
    else {
        int pool[kRecipeCount];
        int n = 0;
        const int basic[] = {kRTerraces, kRFunnel, kRTwinRivers, kRChecker, kRVault, kRTollRoad, kRPendulum, kRStagger, kRIslands,
                             kRCrossfire, kRHopscotch, kRGateWar, kRBreathing, kRNarrows, kRBigOne};
        const int unlock[] = {1, 6, 9, 13, 16, 21, 18, 24, 28, 32, 36, 41, 44, 47, 30};
        for (int k = 0; k < countOf(basic); ++k)
            if (g.world > 0 || g.local >= unlock[k]) pool[n++] = basic[k];
        if (g.resOK) pool[n++] = kRReservoirRun;
        if (g.heavyOK) pool[n++] = kRHeavyOrWide;
        if (g.mysteryOK) pool[n++] = kRMysteryRow;
        if (g.flipOK) pool[n++] = kRFlipLane;
        if (g.chargeOK) pool[n++] = kRChargeIt;
        if (g.countOK) pool[n++] = kRCountdown;
        recipe = pool[g.rng.next() % u32(n)];
        if (d.handMade) recipe = g.local <= 2 ? kRFunnel : kRTerraces;
    }
    d.recipe = u8(recipe);
    buildRecipe(g, recipe, rows);
    // world 1's first levels: gentler (no dividers before level 3, two rows on level 1)
    if (g.world == 0 && g.local < 3)
        for (int i = 0; i < d.gateCount; ++i)
            if (d.gates[i].kind == kGDiv) d.gates[i].kind = kGMul, d.gates[i].k = 2, d.gates[i].hw = 1.6f;
    // base flow (glooms a second)
    d.baseFlow = kind == kFestival ? 0.0f : 2.2f + 0.25f * float(g.world) + 1.0f * g.h;
    if (g.world == 0 && g.local <= 3) d.baseFlow = 1.2f + 0.3f * float(g.local);
    d.baseKind = kEGloom;
    chooseWaves(g);
    const int poolSize = kind == kFestival ? 3 : clampv(1 + g.world / 2 + (g.local > 25 ? 1 : 0), 1, 6);
    choosePool(g, poolSize);
    if (g.world == 0 && g.local < 2) d.poolCount = 0;
    float bx = 0;
    bestLine(d, &bx);
    chooseSources(g, bx);
}

LevelDef makeLevel(int number, u32 seedOverride, const BakedRow* row) {
    LevelDef d;
    number = maxv(1, number);
    const BakedRow& baked = row ? *row : bakedRow(number);
    d.number = number;
    d.world = worldOfLevel(number);
    d.local = localOfLevel(number);
    d.mirror = number > kCampaignLevels ? 1 : 0;
    const int base = number > kCampaignLevels ? ((number - kCampaignLevels - 1) % (kCampaignLevels - kLevelsPerWorld)) + kLevelsPerWorld + 1 : number;
    const u32 seed = seedOverride ? seedOverride : (baked.seed ? baked.seed : u32(hash64(u64(base) * 7919u + 17u)));
    d.seed = seed;
    d.kind = u8(levelKindOfLocal(d.local));
    d.handMade = (d.world == 0 && d.local <= 10) ? 1 : 0;
    const WorldDef& W = kWorldDefs[d.world];
    Gen g{d, W, Rng(seed, 77), float(d.local) / 60.0f, isHardSpike(d.local) ? 1.2f : 1.0f, d.world, d.local,
          d.world > 0 || d.local >= 3, d.world > 0 || d.local >= 12, d.world >= 1, d.world >= 2, d.world >= 2, d.world >= 4, d.world >= 5};
    // the mountain: the newest form for its first levels, else any form this world has shown
    static const int kFormAt[4] = {1, 11, 21, 31};
    int forms = 0;
    for (int k = 0; k < 4; ++k) forms += d.local >= kFormAt[k] ? 1 : 0;
    int form = forms - 1;
    if (d.local - kFormAt[form] >= 3) form = int(g.rng.next() % u32(forms));
    d.mountain = W.mountains[form];
    if (d.kind == kTitan) d.mountain = W.mountains[4];
    if (d.kind == kFortress) d.mountain = W.mountains[forms - 1];
    fillLevel(d, g);
    // first meetings (cards)
    static const int kEnemyAt[5] = {1, 8, 16, 26, 38};
    static const int kUpgradeAt[5] = {2, 6, 12, 22, 32};
    for (int k = 0; k < 5 && d.newCount < 4; ++k) {
        if (d.local == kEnemyAt[k] && W.enemies[k] != kEGloom) d.newKind[d.newCount] = 1, d.newId[d.newCount++] = W.enemies[k];
        if (d.local == kUpgradeAt[k]) d.newKind[d.newCount] = 2, d.newId[d.newCount++] = W.upgrades[k];
    }
    for (int k = 0; k < 4 && d.newCount < 4; ++k)
        if (d.local == kFormAt[k]) d.newKind[d.newCount] = 3, d.newId[d.newCount++] = W.mountains[k];
    if (d.kind == kTitan && d.newCount < 4) d.newKind[d.newCount] = 3, d.newId[d.newCount++] = W.mountains[4];
    if (number > kCampaignLevels) d.newCount = 0;
    sizeLevel(d, baked.uScale > 0 ? baked.uScale : 1.0f, baked.hScale > 0 ? baked.hScale : 1.0f);
    if (d.mirror) {  // beyond 600: the same level mirrored (the rules are symmetric)
        for (int i = 0; i < d.gateCount; ++i) d.gates[i].cx = -d.gates[i].cx;
        for (int i = 0; i < d.barrierCount; ++i) {
            const float a = -d.barriers[i].x1, b = -d.barriers[i].x0;
            d.barriers[i].x0 = a, d.barriers[i].x1 = b;
        }
        for (int i = 0; i < d.bumperCount; ++i) d.bumpers[i].x = -d.bumpers[i].x;
        for (int i = 0; i < d.geodeCount; ++i) d.geodes[i].x = -d.geodes[i].x;
        for (int i = 0; i < d.ringCount; ++i) d.rings[i].x = -d.rings[i].x;
        for (int i = 0; i < d.doorCount; ++i) d.doors[i].side = i8(-d.doors[i].side);
    }
    return d;
}

LevelDef makeStage(u64 runSeed, int stage, int worldsReached) {
    LevelDef d;
    stage = maxv(1, stage);
    Rng r(runSeed ^ hash64(u64(stage) * 0x9E37u), 91);
    const int wmax = clampv(worldsReached, 0, kWorlds - 1);
    d.world = clampv(minv(wmax, (stage - 1) / 5 + int(r.next() % 2u)), 0, wmax);
    d.local = clampv(10 + stage * 2, 10, 58);
    d.stage = stage;
    d.number = 0;
    d.seed = u32(hash64(runSeed + u64(stage)));
    d.kind = (stage % 5 == 0) ? kTitan : kSiege;
    const WorldDef& W = kWorldDefs[d.world];
    Gen g{d, W, Rng(d.seed, 77), minv(1.0f, float(stage) / 40.0f), 1.0f, d.world, d.local, true, true, d.world >= 1, d.world >= 2,
          d.world >= 2, d.world >= 4, d.world >= 5};
    // any form of a reached world, dressed in its own world
    const int w = int(r.next() % u32(wmax + 1));
    d.world = d.kind == kTitan ? (stage / 5 - 1) % (wmax + 1) : w;
    const WorldDef& W2 = kWorldDefs[d.world];
    d.mountain = d.kind == kTitan ? W2.mountains[4] : W2.mountains[r.next() % 4u];
    fillLevel(d, g);
    d.targetT = d.kind == kTitan ? 90.0f : 36.0f;
    // As the baked campaign sizes such a level (each form's and world's median scales), the first five stages easing a run
    // in; a stage's mountain never below 2% of the formula's (a Titan's campaign median can be tiny).
    const float early = stage < 6 ? 0.4f + 0.12f * float(stage) : 1.0f;
    sizeLevel(d, kStageU[d.world] * early, maxv(0.02f, kStageH[d.mountain]) * early);
    // Compounding past stage 15 (GD 13 said 16% past 20; measured, a drafted rank-V build outgrew that: 60% past 15).
    if (stage > 15) {
        double f = 1.0;
        for (int k = 15; k < stage; ++k) f *= 1.6;
        d.U = i64(minv(double(d.U) * f, 4.0e17));
        d.H = i64(minv(double(d.H) * f, 4.0e17));
    }
    return d;
}

}  // namespace g2::sim
