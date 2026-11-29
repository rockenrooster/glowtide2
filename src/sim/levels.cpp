#include "sim/levels.h"

#include <cmath>
#include <cstdio>
#include <utility>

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
    "Mystery row", "Flip lane", "Charge it", "Countdown", "Festival field", "Dawn line",
    "Plus or times", "Mind the minus", "Square it", "Sweepers", "Algebra", "Trap field", "Pi road", "The factorial",
    "Rush hour", "The calculator", "Charge it up", "The formula"};

// What the generator works with: the level, its world's numbers, a difficulty in 0..1 and the random stream.
struct Gen {
    LevelDef& d;
    const WorldDef& W;
    Rng rng;
    float h;          // the level's place in its world, 0..1
    float hard;       // 1 + extra for a hard spike
    int world, local;
    bool divOK, resOK, heavyOK, mysteryOK, flipOK, chargeOK, countOK;
    // the calculator's keys, hazards and boosts open level by level (mathFlags)
    bool addOK = false, subOK = false, powOK = false, cubeOK = false, rootOK = false, logOK = false, piOK = false,
         factOK = false, linOK = false, hazardOK = false, boostOK = false, jackpotOK = false;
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

// An equation (level.h's kFormula) the level's open keys can write (x² from level 5, √ 9, π 12, x³ 40, x! 45).
// `want`: 0 any, 1 a good one, 2 a trap, 3 a trap that snuffs a fresh shot; any or good is now and then a jackpot.
// -1 when none fits.
int pickFormula(Gen& g, int want) {
    const int open = (g.powOK ? kFxSq : 0) | (g.cubeOK ? kFxCube : 0) | (g.rootOK ? kFxRoot : 0) | (g.piOK ? kFxPi : 0) |
                     (g.factOK ? kFxFact : 0);
    const bool jackpot = want <= 1 && g.jackpotOK && g.rng.f01() < 0.15f;
    int rows[kFormulas];
    for (int pass = jackpot ? 0 : 1; pass < 2; ++pass) {  // pass 0: the jackpots only; 1: the rest
        int n = 0;
        for (int f = 0; f < kFormulas; ++f) {
            const Formula& F = kFormula[f];
            if ((F.needs & ~open) != 0 || (F.flavor == kFxOP) != (pass == 0)) continue;
            if (want == 1 && F.flavor != kFxGood && pass == 1) continue;
            if (want >= 2 && F.flavor != kFxTrap) continue;
            if (want == 3 && formulaEval(f, 1) != 0) continue;
            rows[n++] = f;
        }
        if (n) return rows[g.rng.next() % u32(n)];
    }
    return -1;
}

int addMulGate(Gen& g, float z, float x, float strength) {
    const int k = pickMul(g, strength);
    // now and then an equation in its place (the owner, 2026-11-28: algebra "with all the complicated symbols")
    if (g.linOK && g.rng.f01() < 0.1f) {
        const int f = pickFormula(g, 0);
        if (f >= 0) return addGate(g.d, z, x, 1.4f, kGEquation, f);
    }
    return addGate(g.d, z, x, hwFor(kGMul, k, g.rng), kGMul, k);
}

// ---- the calculator's gates, hazards and boosts (the owner, 2026-11-28) ------------------------------------------
// What opens when, by the campaign's level number (ENDLESS: its stage's world and local).
void mathFlags(Gen& g) {
    const int L = g.world * 60 + g.local;
    g.addOK = L >= 2;
    g.subOK = L >= 4;
    g.powOK = L >= 5;
    g.hazardOK = g.boostOK = L >= 6;
    g.linOK = L >= 8;
    // the symbols one at a time (PROGRESSION 2): √x 18, LOG 28, ×π 39, the riddles 49, x³ 77, x! 93
    g.rootOK = L >= 18;
    g.logOK = L >= 28;
    g.piOK = L >= 39;
    g.jackpotOK = L >= 49;
    g.cubeOK = L >= 77;
    g.factOK = L >= 93;
}

int addCalc(Gen& g, float z, float x, int kind, int k, float hw = 1.4f) { return addGate(g.d, z, x, hw, kind, k); }

int pickAdd(Gen& g) { return 2 + int(g.rng.next() % u32(maxv(1, 2 + g.world * 4 + int(g.h * 6.0f)))); }
int pickSub(Gen& g) { return 2 + int(g.rng.next() % u32(maxv(1, 1 + g.world * 3 + int(g.h * 5.0f)))); }

// A good key of the calculator (+N, an equation, x pi), or a multiplier while none is open.
int goodCalc(Gen& g, float z, float x) {
    int opts[3], n = 0;
    if (g.addOK) opts[n++] = kGAdd;
    if (g.linOK) opts[n++] = kGEquation;
    if (g.piOK) opts[n++] = kGPi;
    if (!n) return addMulGate(g, z, x, 0.2f);
    const int kind = opts[g.rng.next() % u32(n)];
    if (kind == kGPi) return addCalc(g, z, x, kGPi, 3, 1.25f);
    const int f = kind == kGEquation ? pickFormula(g, 1) : -1;
    if (f >= 0) return addCalc(g, z, x, kGEquation, f);
    return addCalc(g, z, x, kGAdd, pickAdd(g));
}

// A bad key (-N, the root, the log, a trap equation), or a divider while none is open. The root and the log only
// shrink a shot something has made stronger (the root of 1 is 1), so a row that must hurt a fresh stream asks for
// `fresh`. `hw` 0: the kind's own width.
int badCalc(Gen& g, float z, float x, bool fresh = false, float hw = 0) {
    int opts[5], n = 0;
    if (g.subOK) opts[n++] = kGSub, opts[n++] = kGSub;
    if (g.rootOK && !fresh) opts[n++] = kGRoot;
    if (g.logOK && !fresh) opts[n++] = kGLog;
    if (g.linOK) opts[n++] = kGEquation;
    if (!n) return addGate(g.d, z, x, hw > 0 ? hw : hwFor(kGDiv, 0, g.rng), kGDiv, pickDiv(g));
    const int kind = opts[g.rng.next() % u32(n)];
    if (kind == kGEquation) {
        const int f = pickFormula(g, fresh ? 3 : 2);
        if (f >= 0) return addCalc(g, z, x, kGEquation, f, hw > 0 ? hw : 1.4f);
    }
    if (kind == kGSub || kind == kGEquation) return addCalc(g, z, x, kGSub, pickSub(g), hw > 0 ? hw : 1.6f);
    return addCalc(g, z, x, kind, 2, hw > 0 ? hw : 1.5f);
}

// A hazard: a bad gate that comes for `dur` seconds from t0, sweeping across the lane.
void addHazard(Gen& g, float z, float t0, float dur) {
    const int i = (g.rng.f01() < 0.5f || !g.subOK) ? addGate(g.d, z, 0.0f, 1.5f, kGDiv, maxv(2, pickDiv(g))) : badCalc(g, z, 0.0f, true);
    if (i < 0) return;
    Gate& G = g.d.gates[i];
    G.cx = 0;
    G.motion = kMoveSlide;
    G.amp = kHW - G.hw - 0.3f;
    G.period = g.rng.range(3.5f, 5.5f);
    G.phase = g.rng.f01();
    G.t0 = t0;
    G.t1 = t0 + dur;
    if (g.rng.f01() < 0.35f) G.cycle = dur + g.rng.range(4.0f, 7.0f);  // now and then it keeps coming back
}

// A bonus gate that comes for `dur` seconds from t0 (the owner, 2026-11-28: "some of those gates can be temporary
// too"): an equation (now and then a jackpot), a big +N or a big multiplier; still or sliding; sometimes it comes back.
void addBonusGate(Gen& g, float z, float t0, float dur) {
    const float x = g.rng.range(-3.0f, 3.0f), u = g.rng.f01();
    int i = -1;
    if (g.linOK && u < 0.5f) {
        const int f = pickFormula(g, 1);
        if (f >= 0) i = addCalc(g, z, x, kGEquation, f, 1.3f);
    } else if (g.addOK && u < 0.75f) {
        i = addCalc(g, z, x, kGAdd, pickAdd(g) + 2, 1.3f);
    }
    if (i < 0) i = addGate(g.d, z, x, 1.3f, kGMul, pickMul(g, 0.9f));
    if (i < 0) return;
    Gate& G = g.d.gates[i];
    if (g.rng.f01() < 0.5f) {
        G.cx = 0;
        G.motion = kMoveSlide;
        G.amp = kHW - G.hw - 0.3f;
        G.period = g.rng.range(4.0f, 6.5f);
        G.phase = g.rng.f01();
    }
    G.t0 = t0;
    G.t1 = t0 + dur;
    if (g.rng.f01() < 0.3f) G.cycle = dur + g.rng.range(5.0f, 9.0f);
}

// A level's look (the owner, 2026-11-28: "make gates lots of different sizes and even stagger alternate them"): its
// gates' sizes (as built; mixed from tiny to huge; thin and fat in turn along each row) and its rows' shape (flat;
// zig-zag; bricks, every other row shifted; chevrons). A gate with a wall just below keeps its size (the wall fits it).
// A formula row (PROGRESSION 2: "gates that spell an equation in a row"): two or three gates in a column, in the widest
// gap between the rows (or at x, from z0 to z1), from a template the level's symbols can write. A shot through all of
// them in order hits three times as hard.
void addFormula(Gen& g, float x, float z0, float z1) {
    LevelDef& d = g.d;
    if (d.formulaCount >= kMaxFormulas || d.gateCount + 3 > kMaxGates) return;
    struct Template { u8 kinds[3]; i8 ks[3]; u8 n; const char* fmt; };  // a k of -1: +N with N of 2 to 4
    static const Template kT[] = {
        {{kGAdd, kGPow, kGDiv}, {-1, 2, 2}, 3, "(x+%d)\xC2\xB2\xC3\xB7" "2"},
        {{kGMul, kGAdd, 0}, {2, -1, 0}, 2, "2x+%d"},
        {{kGAdd, kGMul, 0}, {-1, 3, 0}, 2, "(x+%d)\xC3\x97" "3"},
        {{kGPow, kGAdd, 0}, {2, -1, 0}, 2, "x\xC2\xB2+%d"},
        {{kGPow, kGRoot, kGMul}, {2, 2, 5}, 3, "\xE2\x88\x9A(x\xC2\xB2)\xC3\x97" "5"},
    };
    int open[5], n = 0;
    for (int t = 0; t < 5; ++t) {
        bool ok = true;
        for (int q = 0; q < kT[t].n; ++q) {
            const int k = kT[t].kinds[q];
            ok = ok && (k != kGPow || g.powOK) && (k != kGRoot || g.rootOK) && (k != kGAdd || g.addOK) && (k != kGDiv || g.divOK);
        }
        if (ok) open[n++] = t;
    }
    if (!n) return;
    const Template& T = kT[open[g.rng.next() % u32(n)]];
    const int N = 2 + int(g.rng.next() % 3u);
    FormulaRow& F = d.formulas[d.formulaCount];
    F = FormulaRow{};
    for (int q = 0; q < T.n; ++q) {
        const float z = z0 + (z1 - z0) * (T.n == 1 ? 0.5f : float(q) / float(T.n - 1));
        const int i = addGate(d, z, x, 1.25f, T.kinds[q], T.ks[q] < 0 ? N : T.ks[q]);
        if (i < 0) return;
        F.gates[F.n++] = u8(i);
    }
    std::snprintf(F.label, sizeof F.label, T.fmt, N);
    ++d.formulaCount;
}

// The widest gap between two rows of a level's gates: where a formula row can stand.
bool formulaGap(const LevelDef& d, float& z0, float& z1) {
    float zs[kMaxGates];
    int n = 0;
    for (int i = 0; i < d.gateCount; ++i)
        if (d.gates[i].t1 <= 0) {
            int k = n++;
            for (; k > 0 && zs[k - 1] > d.gates[i].z; --k) zs[k] = zs[k - 1];
            zs[k] = d.gates[i].z;
        }
    float best = 0;
    for (int k = 1; k < n; ++k)
        if (zs[k] - zs[k - 1] > best) best = zs[k] - zs[k - 1], z0 = zs[k - 1] + 1.6f, z1 = zs[k] - 1.6f;
    return best >= 6.0f;
}

void varyGates(Gen& g) {
    LevelDef& d = g.d;
    const int sizes = int(g.rng.next() % 3u), shape = int(g.rng.next() % 4u);
    auto walled = [&](const Gate& G) {
        for (int b = 0; b < d.barrierCount; ++b)
            if (d.barriers[b].z < G.z && d.barriers[b].z > G.z - 3.0f && d.barriers[b].x1 > G.cx - G.hw && d.barriers[b].x0 < G.cx + G.hw)
                return true;
        return false;
    };
    // the rows: gates sharing a z, in order across the lane
    int row[kMaxGates], nr = 0;
    float rowZ[kMaxGates];
    for (int i = 0; i < d.gateCount; ++i) {
        row[i] = -1;
        if (d.gates[i].t1 > 0) continue;
        for (int r = 0; r < nr; ++r)
            if (std::fabs(rowZ[r] - d.gates[i].z) < 0.6f) row[i] = r;
        if (row[i] < 0) rowZ[nr] = d.gates[i].z, row[i] = nr++;
    }
    static const float kMixed[5] = {0.55f, 0.8f, 1.0f, 1.35f, 1.8f};
    for (int r = 0; r < nr; ++r) {
        int ids[kMaxGates], n = 0;
        for (int i = 0; i < d.gateCount; ++i)
            if (row[i] == r) {
                int k = n++;
                for (; k > 0 && d.gates[ids[k - 1]].cx > d.gates[i].cx; --k) ids[k] = ids[k - 1];
                ids[k] = i;
            }
        const float zig = g.rng.range(0.9f, 1.7f), shift = (r & 1) ? 1.2f : -1.2f, tilt = (r & 1) ? 1.5f : -1.5f;
        for (int j = 0; j < n; ++j) {
            Gate& G = d.gates[ids[j]];
            const bool keep = walled(G) || G.kind == kGReservoir;
            if (!keep && sizes == 1) G.hw *= kMixed[g.rng.next() % 5u];
            if (!keep && sizes == 2) G.hw *= (j & 1) ? 0.6f : 1.45f;
            G.hw = clampv(G.hw, 0.55f, 3.2f);
            if (keep) continue;
            if (shape == 1 && n > 1) G.z += (j & 1) ? zig : -zig;
            if (shape == 2) G.cx += shift;
            if (shape == 3) G.z += tilt * std::fabs(G.cx) / kHW;
            G.cx = clampv(G.cx, -kHW + G.hw + 0.1f, kHW - G.hw - 0.1f);
        }
        // neighbours that now touch (on the same z) share the room between them
        for (int j = 1; j < n; ++j) {
            Gate& A = d.gates[ids[j - 1]];
            Gate& B = d.gates[ids[j]];
            if (std::fabs(A.z - B.z) > 0.6f) continue;
            const float room = std::fabs(B.cx - A.cx) - 0.35f, need = A.hw + B.hw;
            if (need > room && room > 0.2f) {
                const float s = room / need;
                A.hw = maxv(0.5f, A.hw * s), B.hw = maxv(0.5f, B.hw * s);
            }
        }
    }
}

// One of the rows' gates blinks in and out for the rest of the level (a stateful kind never: it would lose its count).
void addBlinker(Gen& g, int i) {
    if (i < 0 || i >= g.d.gateCount) return;
    Gate& G = g.d.gates[i];
    if (G.t1 > 0 || G.kind == kGReservoir || G.kind == kGMystery || G.kind == kGCharge || G.kind == kGCountdown) return;
    const float on = g.rng.range(4.0f, 7.0f);
    G.t0 = g.rng.range(0.0f, 4.0f);
    G.t1 = G.t0 + on;
    G.cycle = on + g.rng.range(3.0f, 5.0f);
}

// A boost orb: one of these upgrades for kBoostSeconds (each reads its rank every tick, so it can come and go).
// The power-ups a level may offer (PROGRESSION 3): those come by its campaign number. The newest most often; a power-up
// coming at this very level is the first orb, so the player meets it.
int pickPower(Gen& g, bool first) {
    const int L = g.world * 60 + g.local;
    int open[kPowerUps], n = 0, fresh = 0;
    for (int p = 1; p < kPowerUps; ++p)
        if (kPowerUpDefs[p].unlock <= L) {
            open[n++] = p;
            if (kPowerUpDefs[p].unlock == L) fresh = p;
        }
    for (int a = 1; a < n; ++a)  // by the level each opens at (the table is in id order): the newest last
        for (int b = a; b > 0 && kPowerUpDefs[open[b]].unlock < kPowerUpDefs[open[b - 1]].unlock; --b) std::swap(open[b], open[b - 1]);
    if (!n) return 0;
    if (first && fresh) return fresh;
    if (g.rng.f01() < 0.5f) return open[maxv(0, n - 1 - int(g.rng.next() % 4u))];  // one of the newest four
    return open[g.rng.next() % u32(n)];
}

void addBoost(Gen& g, float t, float x, bool first = false) {
    LevelDef& d = g.d;
    int p = pickPower(g, first);
    for (int tries = 0; tries < 4; ++tries) {  // a level's orbs differ when they can
        bool seen = false;
        for (int k = 0; k < d.geodeCount; ++k) seen = seen || (d.geodes[k].kind == kGeodeBoost && d.geodes[k].power == p);
        if (!seen) break;
        p = pickPower(g, false);
    }
    if (d.geodeCount >= kMaxGeodes || !p) return;
    Geode& G = d.geodes[d.geodeCount++];
    G = Geode{};
    G.kind = kGeodeBoost;
    G.power = u8(p);
    G.upgrade = kPowerUpDefs[p].upgrade;
    G.t = t;
    G.x = clampv(x, -3.8f, 3.8f);
    G.speed = 2.2f;
    G.radius = 0.7f;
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
            if ((g.subOK || g.rootOK) && g.rng.f01() < 0.4f) badCalc(g, z, x);
            else addGate(g.d, z, x, hwFor(kGDiv, 0, g.rng), kGDiv, pickDiv(g));
        } else if (g.heavyOK && u < 0.45f) addGate(g.d, z, x, 1.25f, kGHeavy, pickHeavy(g));
        else if (g.resOK && u < 0.5f && g.d.gateCount > 2) addGate(g.d, z, x, 1.5f, kGReservoir, 60 + int(g.rng.f01() * 120.0f * float(1 + g.world)));
        else if ((g.addOK || g.linOK) && g.rng.f01() < 0.25f) goodCalc(g, z, x);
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
        case kRPlusTimes: {  // Plus or times: +1, +2, +3 up one side, x2s up the other (a fresh shot: +3 is four times)
            const float side = g.rng.f01() < 0.5f ? -1.0f : 1.0f;
            for (int r = 0; r < rows; ++r) {
                addCalc(g, z[r], side * 2.4f, g.addOK ? kGAdd : kGMul, g.addOK ? 1 + r : 2, 1.6f);
                addGate(d, z[r], -side * 2.4f, 1.6f, kGMul, 2);
            }
            break;
        }
        case kRMinusField: {  // Mind the minus: each row a multiplier, a +N and a -N in a new order: weave through
            static const int kOrder[6][3] = {{0, 1, 2}, {0, 2, 1}, {1, 0, 2}, {1, 2, 0}, {2, 0, 1}, {2, 1, 0}};
            const float cols[3] = {-3.2f, 0.0f, 3.2f};
            // a shot flies straight: one column never meets a -N (a level of nothing but dead columns could not be won)
            const int clean = int(g.rng.next() % 3u);
            for (int r = 0; r < rows; ++r) {
                const int* pick = kOrder[g.rng.next() % 6u];
                int o[3] = {pick[0], pick[1], pick[2]};
                if (o[clean] == 2) std::swap(o[clean], o[(clean + 1) % 3]);
                for (int c = 0; c < 3; ++c) {
                    if (o[c] == 0) addMulGate(g, z[r], cols[c], 0.3f);
                    else if (o[c] == 1) addCalc(g, z[r], cols[c], g.addOK ? kGAdd : kGMul, g.addOK ? pickAdd(g) : 2, 1.3f);
                    else addCalc(g, z[r], cols[c], g.subOK ? kGSub : kGDiv, g.subOK ? pickSub(g) : 2, 1.3f);
                }
            }
            break;
        }
        case kRSquareCombo: {  // Square it: +N gates, then an X^2 on that line, then multipliers; plain x gates beside
            const float xs = g.rng.f01() < 0.5f ? -2.2f : 2.2f;
            for (int r = 0; r < rows; ++r) {
                if (r < rows / 2) addCalc(g, z[r], xs, kGAdd, 1 + int(g.rng.next() % 3u), 1.4f);
                else if (r == rows / 2) addCalc(g, z[r], xs, g.powOK ? kGPow : kGHeavy, (g.cubeOK && g.rng.f01() < 0.3f) ? 3 : 2, 1.1f);
                else addMulGate(g, z[r], xs, 0.2f);
                addMulGate(g, z[r], -xs, 0.4f);
            }
            if (g.subOK) addCalc(g, z[rows / 2] - 2.5f, xs * 0.1f, kGSub, pickSub(g), 1.0f);  // a trap between the lines
            break;
        }
        case kRHazardSweep: {  // Sweepers: terraces, and bad gates that come for a few seconds sweeping across
            for (int r = 0; r < rows; ++r) terraceRow(g, z[r]);
            const int n = 2 + (g.h > 0.5f ? 1 : 0);
            for (int k = 0; k < n; ++k)
                addHazard(g, z[0] + (z[rows - 1] - z[0]) * (0.2f + 0.3f * float(k)) + 1.5f, d.targetT * (0.12f + 0.25f * float(k)), 7.0f);
            break;
        }
        case kRAlgebraRows: {  // Algebra: multipliers build x, then rows of equations, one good in each: which is best
                               // turns on the x the line has gathered (one equation row in the hand-made eighth, two
                               // later: squares row on row grow past any enemy the lane can hold)
            const int eqRows = d.handMade ? 1 : 2;
            for (int r = 0; r < rows; ++r) {
                if (r < rows - eqRows) {
                    for (int c = 0; c < 2; ++c) {
                        const int k = pickMul(g, 0.2f);
                        addGate(d, z[r], c ? 2.3f : -2.3f, hwFor(kGMul, k, g.rng), kGMul, k);
                    }
                    continue;
                }
                const int n = 2 + (g.rng.f01() < 0.3f ? 1 : 0);
                const int good = int(g.rng.next() % u32(n));
                for (int c = 0; c < n; ++c) {
                    const float x = -3.4f + 6.8f * (float(c) + 0.5f) / float(n);
                    const int f = g.linOK ? pickFormula(g, c == good ? 1 : 0) : -1;
                    if (f >= 0) addCalc(g, z[r], x, kGEquation, f, 1.3f);
                    else addMulGate(g, z[r], x, 0.2f);
                }
            }
            break;
        }
        case kRTrapWeave: {  // Trap field: narrow traps across each row and one safe multiplier that moves row to row
            float safe = g.rng.range(-3.0f, 3.0f);
            for (int r = 0; r < rows; ++r) {
                const int k = pickMul(g, 0.3f);
                addGate(d, z[r], safe, hwFor(kGMul, k, g.rng), kGMul, k);
                for (int c = 0; c < 3; ++c) {
                    const float x = -3.6f + 3.6f * float(c);
                    if (std::fabs(x - safe) < 2.4f) continue;
                    badCalc(g, z[r], x, true, 1.15f);
                }
                safe = clampv(safe + (g.rng.f01() < 0.5f ? -2.4f : 2.4f), -3.4f, 3.4f);
            }
            break;
        }
        case kRPiPath: {  // Pi road: x pi up one side, x3 with a divider up the other
            const float side = g.rng.f01() < 0.5f ? -2.4f : 2.4f;
            for (int r = 0; r < rows; ++r) {
                addCalc(g, z[r], side, g.piOK ? kGPi : kGMul, 3, 1.25f);
                if (r == rows / 2 && g.divOK) addGate(d, z[r], -side, 1.4f, kGDiv, 2);
                else addGate(d, z[r], -side, 1.4f, kGMul, 3);
            }
            break;
        }
        case kRFactorialVault: {  // The factorial: +N gates feed an X! behind a wall
            const float x = g.rng.range(-2.0f, 2.0f);
            for (int r = 0; r < rows - 1; ++r) {
                if (r < 2) addCalc(g, z[r], x, kGAdd, 1 + int(g.rng.next() % 2u), 1.3f);
                else terraceRow(g, z[r]);
            }
            const int f = addCalc(g, z[rows - 1], x, g.factOK ? kGFact : kGPow, 2, 1.1f);
            if (f >= 0 && d.barrierCount < kMaxBarriers) {
                Barrier& B = d.barriers[d.barrierCount++];
                B = Barrier{};
                B.z = z[rows - 1] - 1.4f;
                B.x0 = d.gates[f].cx - 1.3f;
                B.x1 = d.gates[f].cx + 1.3f;
                B.health = -3;  // sized later: 3 s of the stream
            }
            addMulGate(g, z[rows - 1], x > 0 ? x - 4.0f : x + 4.0f, 0.2f);
            break;
        }
        case kRBoostRush: {  // Rush hour: sparse rows, and boost orbs one after another
            for (int r = 0; r < rows; ++r) {
                addMulGate(g, z[r], g.rng.range(-3.0f, 3.0f), 0.3f);
                if (r & 1) goodCalc(g, z[r], g.rng.range(-3.0f, 3.0f));
            }
            for (int k = 0; k < 3; ++k) addBoost(g, d.targetT * (0.1f + 0.22f * float(k)), g.rng.range(-3.0f, 3.0f));
            break;
        }
        case kRTeachCharge: {  // Charge it up (OVERCHARGE's teach level): a ×3 then a ×5 straight ahead, nothing else
            addGate(d, z[0], 0.0f, 1.7f, kGMul, 3);
            addGate(d, z[rows - 1], 0.0f, 1.6f, kGMul, 5);
            break;
        }
        case kRTeachFormula: {  // The formula (FORMULA ROWS' teach level): ×2 at each side, the row straight ahead
            addGate(d, z[0], -3.0f, 1.5f, kGMul, 2);
            addGate(d, z[0], 3.0f, 1.5f, kGMul, 2);
            for (int r = 1; r < rows; ++r) {
                addGate(d, z[r] + 1.5f, -3.2f, 1.3f, kGMul, 2);
                addGate(d, z[r] + 1.5f, 3.2f, 1.3f, kGMul, 2);
            }
            break;  // the formula row itself: addFormula
        }
        case kRCalculator: {  // The calculator: every row three different keys
            const float xs[3] = {-3.3f, 0.0f, 3.3f};
            for (int r = 0; r < rows; ++r) {
                const int bad = int(g.rng.next() % 3u);
                for (int c = 0; c < 3; ++c) {
                    if (c == bad) badCalc(g, z[r], xs[c]);
                    else if (c == (bad + 1) % 3) goodCalc(g, z[r], xs[c]);
                    else if (g.powOK && r == rows - 2 && g.rng.f01() < 0.6f) {
                        // x² would leave a fresh shot at 1 (nothing below it powers its column): an equation that
                        // works on any shot instead, (x+1)² and its like
                        const int f = pickFormula(g, 1);
                        if (f >= 0) addCalc(g, z[r], xs[c], kGEquation, f, 1.2f);
                        else addMulGate(g, z[r], xs[c], 0.3f);
                    }
                    else addMulGate(g, z[r], xs[c], 0.3f);
                }
            }
            break;
        }
        default:  // Terraces
            for (int r = 0; r < rows; ++r) terraceRow(g, z[r]);
            break;
    }
}

// The recipes a level may draw (by its world and local), the pick a hash makes, and the hand-made first ten.
int recipePool(int world, int local, int* pool) {
    int n = 0;
    const int basic[] = {kRTerraces, kRFunnel, kRTwinRivers, kRChecker, kRVault, kRTollRoad, kRPendulum, kRStagger, kRIslands,
                         kRCrossfire, kRHopscotch, kRGateWar, kRBreathing, kRNarrows, kRBigOne,
                         kRPlusTimes, kRMinusField, kRSquareCombo, kRHazardSweep, kRAlgebraRows, kRTrapWeave, kRPiPath,
                         kRCalculator, kRBoostRush, kRFactorialVault};
    const int unlock[] = {1, 6, 9, 13, 16, 21, 18, 24, 28, 32, 36, 41, 44, 47, 30, 11, 13, 15, 14, 18, 22, 26, 30, 16, 45};
    for (int k = 0; k < countOf(basic); ++k)
        if (world > 0 || local >= unlock[k]) pool[n++] = basic[k];
    if (world > 0 || local >= 12) pool[n++] = kRReservoirRun;
    if (world >= 1) pool[n++] = kRHeavyOrWide;
    if (world >= 2) pool[n++] = kRMysteryRow, pool[n++] = kRFlipLane;
    if (world >= 4) pool[n++] = kRChargeIt;
    if (world >= 5) pool[n++] = kRCountdown;
    return n;
}
int pickRecipe(int world, int local) {
    int pool[kRecipeCount];
    const int n = recipePool(world, local, pool);
    return pool[hash64(u64(world * 60 + local) * 131u + 7u) % u64(n)];
}

// The product of a straight stream from x, as the gates stand at t = 0.
float lineProduct(const LevelDef& d, float x, float zMax = 1e9f) {
    int on[kMaxGates];
    int n = 0;
    for (int i = 0; i < d.gateCount; ++i) {  // in lane order: the calculator's gates do not commute
        const Gate& G = d.gates[i];
        if (G.z > zMax || G.t1 > 0 || std::fabs(x - G.cx) > G.hw) continue;  // hazards come and go
        int k = n++;
        for (; k > 0 && d.gates[on[k - 1]].z > G.z; --k) on[k] = on[k - 1];
        on[k] = i;
    }
    double C = 1.0, R = 1.0;
    for (int q = 0; q < n; ++q) {
        const Gate& G = d.gates[on[q]];
        const int kind = G.kind == kGMystery ? G.hiddenKind : G.kind;
        if (kind == kGFlip || kind == kGReservoir) continue;
        if (kind == kGCharge) C *= double(maxv(2, G.k / 3));
        else gateModel(kind, G.k, C, R, double(tune.fireRate));
    }
    for (int f = 0; f < d.formulaCount; ++f) {  // a formula row the line runs all the way through: three times as hard
        bool all = d.formulas[f].n >= 2;
        for (int q = 0; q < d.formulas[f].n; ++q) {
            const Gate& G = d.gates[d.formulas[f].gates[q]];
            all = all && G.z <= zMax && std::fabs(x - G.cx) <= G.hw;
        }
        if (all) C *= 3.0;
    }
    return float(minv(C * R, 1e30));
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
    // power-up orbs (PROGRESSION 3): from level 6 one a level, often a second, from 20 sometimes a third (Rush hour
    // brings its own); the first is a power-up new at this level when there is one
    if (g.boostOK && d.recipe != kRBoostRush && !(d.handMade && g.local == 6)) {
        const int L = g.world * 60 + g.local;
        const int n = 1 + (g.rng.f01() < 0.5f ? 1 : 0) + (L >= 20 && g.rng.f01() < 0.25f ? 1 : 0);
        for (int k = 0; k < n; ++k)
            addBoost(g, d.targetT * (0.12f + 0.55f * (float(k) + g.rng.f01()) / float(n)), bestX + g.rng.range(-2.5f, 2.5f), k == 0);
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

bool isTeachLevel(int number) {
    static const int kTeach[] = {11, 14, 17, 23, 27, 33, 36, 43, 47, 53, 63, 73, 83};
    for (const int t : kTeach)
        if (number == t) return true;
    return false;
}

// The owner (2026-11-28): "once we get past the tutorial levels they should become harder like minimum only beatable
// while missing 20% or lower of most optimal shots", with "easy spots and difficult spots so it flows well". Each world
// tightens from its first level to its Titan; inside it every ten levels breathe: a breather after each Fortress, a
// climb, a short rest at 7, the hardest at 9 and the Fortress. Hard spikes, teach levels and the levels after them
// as PROGRESSION 6 says.
float levelSlack(int number) {
    if (number <= 10) return 0.6f;  // the tutorial (sized by the novice as well)
    const int local = localOfLevel(number), world = worldOfLevel(number);
    const int kind = levelKindOfLocal(local);
    if (kind == kTitan) return 0.15f;  // the world's exam
    // softened (the owner, 2026-11-28: "soften curve"): most levels 0.20-0.30, the Fortresses and ninths about 0.18,
    // the hard spikes about 0.15, never under 0.15
    const float span = clampv(float(local - 1) / 59.0f, 0.0f, 1.0f);
    float s = world == 0 ? 0.26f - 0.04f * clampv(float(local - 11) / 49.0f, 0.0f, 1.0f)
                         : 0.23f - 0.005f * float(minv(world, 9) - 1) - 0.02f * span;
    static const float kTen[10] = {-0.05f, 0.12f, 0.06f, 0.03f, 0.01f, 0.0f, -0.01f, 0.04f, -0.02f, -0.04f};  // by local % 10
    s += kTen[local % 10];
    if (isHardSpike(local)) s -= 0.03f;
    if (isTeachLevel(number)) s = maxv(s, 0.40f);  // the player must not fail the level that shows something new
    else if (isTeachLevel(number - 1)) s = maxv(s, 0.30f);
    return clampv(s, 0.15f, 0.6f);
}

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
    // Where the enemy meets the stream. An ENDLESS stage has no bake to correct this: it sizes on the stream lower down,
    // since a swarm of one-shot glooms that outruns the stream there walks it down the lane (stage 1 lost a run).
    const float productMeet = maxv(1.0f, lineProduct(d, bx, d.len * (d.stage > 0 ? 0.4f : 0.6f)));
    d.P = W.powerUnit;
    const float h = float(d.local) / 60.0f;
    const float upgradeBoost = 1.0f + 0.3f * float(d.poolCount) * (0.6f + 0.4f * h);
    const double out = double(tune.fireRate) * double(d.P) * double(product) * double(upgradeBoost);  // power a second
    float fight = W.fight + 0.03f * h;
    if (isHardSpike(d.local)) fight *= 1.12f;
    if (d.kind == kGauntlet) fight *= 1.15f;
    if (d.stage > 0) fight = minv(0.45f, 0.15f + 0.01f * float(d.stage));
    // The enemy's health a second is the fight share of the stream (G1 5.9), times the bake's strength. A gloom is one
    // shot's power, as in G1 (the owner, 2026-11-28: its gloom is 1 HP), so the count a second carries the strength;
    // past kMaxFlow glooms a second they grow heavier instead of crowding the lane (G1 merged them at its cap). The
    // first ten keep every gloom at one shot with up to 48 a second (G1's level 9 sent 43).
    const double kMaxFlow = d.handMade ? 48.0 : 24.0;
    double waveHp = 0;
    for (int w = 0; w < d.waveCount; ++w) waveHp += double(d.waves[w].count) * double(kEnemies[d.waves[w].kind].hp) * (d.waves[w].elite ? 3.0 : 1.0);
    const double outMeet = double(tune.fireRate) * double(d.P) * double(productMeet) * double(upgradeBoost);
    const double E = double(fight) * outMeet * double(uScale);
    const double waveRate = waveHp / maxv(10.0, double(d.targetT));  // in U a second
    double count = clampv(E / double(d.P) - waveRate, 1.0, kMaxFlow);
    if (d.kind == kFestival) count = 0;
    d.baseFlow = float(count);
    // A strength under one shot a gloom cannot come as lighter glooms: it comes as smaller waves (down to a fifth), so
    // the bake still finds an enemy greedy beats on a level of big waves (55 was rejected without it).
    const double light = E / maxv(0.5, count + waveRate) / double(d.P);
    if (light < 1.0)
        for (int w = 0; w < d.waveCount; ++w) d.waves[w].count = u8(maxv(1, int(double(d.waves[w].count) * maxv(0.2, light) + 0.5)));
    // The first ten: every gloom one shot, whatever the stream (the owner's 1 HP); the flow's cap bounds their strength.
    const double U = d.handMade ? double(d.P) : maxv(double(d.P), E / maxv(0.5, count + waveRate));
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
            case kGeodeBoost: share = 0.008; break;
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
    // the recipe (the owner, 2026-11-28: the first ten "feel very samey"): the first ten are each their own idea; after
    // them a hash picks one, never the level before's
    int recipe = kRTerraces;
    if (kind == kFestival) recipe = kRFestivalField;
    else if (kind == kHoldout) recipe = kRDawnLine;
    else if (d.handMade) {
        static const u8 kFirstTen[10] = {kRFunnel,      kRPlusTimes, kRStagger,    kRMinusField, kRSquareCombo,
                                         kRHazardSweep, kRVault,     kRAlgebraRows, kRTrapWeave, kRCalculator};
        recipe = kFirstTen[clampv(g.local, 1, 10) - 1];
    } else {
        recipe = pickRecipe(g.world, g.local);
        const int before = g.local > 1 ? pickRecipe(g.world, g.local - 1) : -1;
        if (recipe == before) {
            int pool[kRecipeCount];
            const int n = recipePool(g.world, g.local, pool);
            for (int k = 0; k < n; ++k)
                if (pool[k] == recipe) {
                    recipe = pool[(k + 1 + int(hash64(u64(d.number) * 17u) % u64(maxv(1, n - 1)))) % n];
                    break;
                }
        }
    }
    if (!d.handMade && d.stage == 0 && g.world == 0 && kind == kSiege) {  // the teach levels (PROGRESSION 7)
        if (g.local == 14) recipe = kRTeachCharge;
        if (g.local == 17) recipe = kRTeachFormula;
    }
    if (g.world == 0 && g.local == 11 && d.stage == 0) d.plan = kPlanEarlyRush;  // PULSE's: a swarm on the low lane
    d.recipe = u8(recipe);
    buildRecipe(g, recipe, rows);
    const bool teach = recipe == kRTeachCharge || recipe == kRTeachFormula;
    if (g.world * 60 + g.local >= 4 && kind != kHoldout && !teach) varyGates(g);  // sizes and row shapes from level 4
    {
        const int L = g.world * 60 + g.local;
        d.ability = u8(L >= 11);     // PULSE (PROGRESSION 2)
        d.overcharge = u8(L >= 14);  // OVERCHARGE
        // formula rows from 17: straight ahead on its teach level, then in about two levels in five
        float z0 = 0, z1 = 0;
        if (recipe == kRTeachFormula) addFormula(g, 0.0f, d.len * 0.3f, d.len * 0.3f + 6.0f);
        else if (L >= 17 && kind != kHoldout && g.rng.f01() < 0.4f && formulaGap(d, z0, z1)) addFormula(g, g.rng.range(-2.8f, 2.8f), z0, z1);
    }
    // a hazard now and then past the first ten; the hand-made sixth shows the first boost orb
    if (!d.handMade && g.hazardOK && kind != kHoldout && recipe != kRHazardSweep && g.rng.f01() < 0.3f + 0.2f * g.h) {
        float zs[8];
        rowsFor(d, rows, zs);
        addHazard(g, zs[rows / 2] + 1.5f, d.targetT * g.rng.range(0.25f, 0.55f), 7.0f);
    }
    if (d.handMade && g.local == 6) addBoost(g, d.targetT * 0.3f, 0.0f, true);  // the first power-up, alone
    // temporary gates from level 7 (the hand-made seventh and tenth show one each): a bonus between two rows, and now
    // and then a gate of the rows that blinks in and out
    if (kind != kHoldout && g.world * 60 + g.local >= 7) {
        if (d.handMade ? (g.local == 7 || g.local == 10) : g.rng.f01() < 0.45f) {
            float zs[8];
            rowsFor(d, rows, zs);
            const int r = int(g.rng.next() % u32(maxv(1, rows - 1)));
            addBonusGate(g, (zs[r] + zs[minv(r + 1, rows - 1)]) * 0.5f, d.targetT * g.rng.range(0.15f, 0.55f), g.rng.range(6.0f, 9.0f));
        }
        if (!d.handMade && d.gateCount > 3 && g.rng.f01() < 0.35f) addBlinker(g, int(g.rng.next() % u32(d.gateCount)));
    }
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
    mathFlags(g);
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
    mathFlags(g);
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
