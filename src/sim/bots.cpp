#include "sim/bots.h"

#include <cmath>
#include <cstring>

#include "core/tuning.h"

namespace g2::sim {

namespace {

constexpr int kCandidates = 45;  // aim points across the rail (16 cm apart: 23 stepped over the narrow lines between gates)

// What an upgrade is worth to the greedy bot (its draft and its detours): towers, barrels and lantern upgrades first.
float upgradeWorth(int u) {
    switch (kUpgrades[u].family) {
        case kFamLantern: return 1.3f;
        case kFamBarrel: return 1.2f;
        case kFamTower: return 1.1f;
        case kFamGatecraft: return 1.15f;
        case kFamAlly: return 1.0f;
        case kFamPower: return 1.0f;
        case kFamCharm: return 1.0f;
        default: return 0.9f;
    }
}

}  // namespace

const char* botName(int policy) {
    static const char* const k[kBotPolicies] = {"greedy", "novice", "podless", "drafter"};
    return policy >= 0 && policy < kBotPolicies ? k[policy] : "";
}

int botByName(const char* name) {
    for (int p = 0; p < kBotPolicies; ++p)
        if (std::strcmp(name, botName(p)) == 0) return p;
    return -1;
}

namespace {

// A straight line's gain through the working gates before zMax, as they will stand `look` seconds on: the shots it ends
// with times each one's power, over a fresh shot's. In lane order: the calculator's gates do not commute (+3 then X^2
// is 16, X^2 then +3 is 4).
double lineGain(const World& w, float x, float t, float look, float zMax) {
    int on[kMaxGates];
    int n = 0;
    for (int g = 0; g < w.def.gateCount; ++g) {
        if (!w.gateWorking(g)) continue;
        const Gate& G = w.def.gates[g];
        if (G.z >= zMax) continue;
        const float gx = (G.motion == kMoveSlide || G.motion == kMoveHop) ? gateXAt(G, t + look * (G.z / 9.0f)) : w.gateX[g];
        if (std::fabs(x - gx) > w.gateHwNow(g)) continue;
        int k = n++;
        for (; k > 0 && w.def.gates[on[k - 1]].z > G.z; --k) on[k] = on[k - 1];
        on[k] = g;
    }
    const double r0 = double(maxv<i64>(1, w.wispPower() / maxv<i64>(1, w.def.P)));
    double C = 1.0, R = r0;
    const double rate = double(w.fireRate());  // a calculator gate works on the shots it takes a second
    for (int q = 0; q < n; ++q) {
        const int g = on[q];
        const Gate& G = w.def.gates[g];
        const int kind = w.gateKindNow(g);
        if (kind >= kGAdd) {
            gateModel(kind, G.k, C, R, rate);
            continue;
        }
        const float f = w.gateFactorShown(g);  // with KINDLE, GOLDEN TOUCH, sabotage
        if (kind == kGDiv) gateModel(kGDiv, i32(maxv(1.0f, f)), C, R, rate);
        else if (kind == kGMystery || kind == kGReservoir) gateModel(kind, 0, C, R, rate);
        else if (kind == kGHeavy) gateModel(kGHeavy, i32(f), C, R, rate);
        else if (f > 0) C *= double(f);
    }
    for (int f = 0; f < w.def.formulaCount; ++f) {  // a formula row the line runs all the way through
        bool all = w.def.formulas[f].n >= 2;
        for (int q = 0; q < w.def.formulas[f].n; ++q) {
            const int g = w.def.formulas[f].gates[q];
            all = all && w.def.gates[g].z < zMax && w.gateWorking(g) && std::fabs(x - w.gateX[g]) <= w.gateHwNow(g);
        }
        if (all) C *= 3.0;
    }
    return C * R / r0;
}

}  // namespace

Input Bot::act(const World& w) {
    Input in;
    in.firing = true;
    in.aimX = aim;
    // PULSE when the low lane is crowded (the novice waits for more)
    if (w.def.ability && w.pulseCharge >= 1.0f && (w.tickCount % 20) == 0) {
        int low = 0;
        for (int i = 0; i < w.e.n; ++i) low += (w.e.hp[i] > 0 && w.e.z[i] < 6.0f) ? 1 : 0;
        in.ability = low >= (policy == kBotNovice ? 8 : 5);
    }
    // A NULL erases every shot under its floor near the face. Once its wisps have kept coming up to it for 3 s and none got
    // past (a big stream's heavy shots, a calculator's overflow, do: there it keeps firing, as a pause would thin them),
    // it charges comets for 20 s, each held until it clears the floor by half again (the novice: the full three
    // seconds), then fires plain to look again.
    if (w.def.overcharge) {
        i64 floorP = 0;
        float band = 0;
        for (int k = 0; k < w.m.moveCount; ++k)
            if (w.m.moves[k].def.type == kMvNull)
                floorP = maxv(floorP, i64(w.m.moves[k].def.p[1]) * maxv<i64>(1, w.def.P)), band = maxv(band, w.m.moves[k].def.p[0]);
        if (floorP <= 0) {
            charging = false, nullT = 0;
        } else if (charging) {
            if (w.bankT >= 3.0f || (policy != kBotNovice && w.bank * 5 / 4 / maxv(1, w.lanternCount()) >= floorP * 3 / 2))
                charging = false;  // let go: the comet flies
        } else if (w.time() < chargeUntil) {
            charging = true;
        } else {
            const float z1 = w.m.faceZ - band;
            int coming = 0, past = 0;
            for (int i = 0; i < w.s.n; ++i) {
                if (w.s.power[i] <= 0 || w.s.kind[i] != 0 || (w.s.state[i] & kSsComet)) continue;
                if (w.s.z[i] > z1 + 0.5f) ++past;  // half a metre in: one that just crossed dies on the next tick
                else if (w.s.z[i] > z1 - 10.0f && w.s.z[i] <= z1) ++coming;
            }
            nullT = past > 0 ? 0.0f : coming >= 3 ? nullT + kTick : nullT;
            if (nullT >= 3.0f) chargeUntil = w.time() + 20.0f, nullT = 0, charging = true;
        }
        in.charge = charging;
    }
    const int period = policy == kBotNovice ? 36 : 15;
    if (w.tickCount < nextDecide) return in;
    nextDecide = w.tickCount + period;
    const float t = w.time();
    const float look = 1.0f;  // gates as they will stand in a second
    float best = -1e9f, bestX = aim;
    const float lo = w.aimMin(), hi = w.aimMax();
    // threat: enemies low on the lane, by bite and health
    float threatX[64], threatW[64];
    int nt = 0;
    const float danger = w.core <= 4 ? 3.0f : w.core <= 7 ? 1.8f : 1.0f;
    for (int i = 0; i < w.e.n && nt < 64; ++i) {
        if (w.e.hp[i] <= 0 || w.e.z[i] > 15.0f || w.enemyHidden(i)) continue;
        const float hpU = float(double(w.e.hp[i]) / double(maxv<i64>(1, w.def.U)));
        threatX[nt] = w.e.x[i];
        threatW[nt++] = (float(kEnemies[w.e.kind[i]].bite) + minv(6.0f, 0.3f * hpU)) * (15.0f - w.e.z[i]) / 15.0f;
    }
    // A geode a line could not open in twenty times the seconds before it slips by only eats that line's stream (the
    // finale's sank under its gates and their plates took every wisp for seconds): the line is blocked while it stands
    // on it, and it is no prize. The plate is wider. (Closer calls keep the old reading: the line model is rough.)
    auto geodeTouch = [&](int gI) {
        const Geode& G = w.def.geodes[gI];
        return (w.geodeShield[gI] > 0 ? maxv(G.radius, 0.5f * tune.plateWidth) : G.radius) + 0.35f;
    };
    auto geodeOpens = [&](int gI, float x) {
        const Geode& G = w.def.geodes[gI];
        if (G.speed <= 0) return true;
        const double below = lineGain(w, x, t, 0.0f, w.geodeZ[gI] - (w.geodeShield[gI] > 0 ? tune.plateGap : 0.0f));
        const double rate = double(w.fireRate()) * double(w.wispPower()) * maxv(0.1, below);
        const double secs = (double(w.geodeHp[gI]) + double(maxv<i64>(0, w.geodeShield[gI]))) / maxv(1.0, rate);
        return secs <= 20.0 * double((w.geodeZ[gI] - tune.geodeSlipZ) / G.speed);
    };
    for (int c = 0; c < kCandidates; ++c) {
        const float x = lo + (hi - lo) * float(c) / float(kCandidates - 1);
        // the straight line's gain through the gates as they will stand
        double prod = lineGain(w, x, t, look, 1e9f);
        if (policy != kBotPodless)
            for (int gI = 0; gI < w.def.geodeCount; ++gI)
                if (w.geodeState[gI] == 1 && w.geodeZ[gI] >= 3.0f && std::fabs(x - w.geodeX[gI]) < geodeTouch(gI) && !geodeOpens(gI, x)) prod = 0;
        float score = float(std::log2(maxv(0.05, prod)));
        // walls on the line cost time: the seconds of this line's stream they would take
        for (int b = 0; b < w.def.barrierCount; ++b) {
            if (w.barrierHealth[b] <= 0) continue;
            const Barrier& B = w.def.barriers[b];
            const float x0 = B.x0 + w.barrierShift[b], x1 = B.x1 + w.barrierShift[b];
            if (x < x0 || x > x1) continue;
            const double below = lineGain(w, x, t, 0.0f, B.z);  // the gain under the wall
            const double rate = double(w.fireRate()) * double(w.wispPower()) * maxv(0.1, below);
            const double secs = double(w.barrierHealth[b]) / maxv(1.0, rate);
            score -= float(minv(6.0, std::log2(1.0 + secs)));
        }
        for (int k = 0; k < nt; ++k) score += danger * threatW[k] * maxv(0.0f, 1.0f - std::fabs(x - threatX[k]) / 1.6f);
        // lava, trails and spore clouds eat the stream, and a strike about to land makes one: keep the line out of them
        for (int p = 0; p < kMaxPools; ++p) {
            const Pool& P = w.pools[p];
            if (!P.alive || (P.kind != kPoolLava && P.kind != kPoolTrail && P.kind != kPoolSpore)) continue;
            if (std::fabs(x - P.x) < P.r + 0.35f) score -= P.z < 16.0f ? 4.0f : 2.5f;
        }
        for (int k = 0; k < kMaxStrikes; ++k) {
            const Strike& S = w.strikes[k];
            if (S.alive && S.kind == kStLava && std::fabs(x - S.x) < S.r + 0.35f) score -= 2.0f;
        }
        // the mountain's own rules for where a stream can land: lava paths (two lanes through the fire), a mirror's face
        for (int k = 0; k < w.m.moveCount; ++k) {
            const ActiveMove& A = w.m.moves[k];
            if (A.def.type == kMvLavaPaths) score += std::fabs(std::fabs(x) - 2.0f) < A.def.p[0] * 0.4f ? 3.0f : -3.0f;
            else if (A.def.type == kMvMirror) score += std::fabs(x - w.m.driftX) > 1.8f ? 1.5f : -1.5f;
        }
        // saboteurs at gates; carriers
        for (int i = 0; i < w.e.n; ++i) {
            if (w.e.hp[i] <= 0) continue;
            const float d = std::fabs(x - w.e.x[i]);
            if (d > 1.4f) continue;
            if (w.e.state[i] == kEsAtGate) score += 2.5f * (1.0f - d / 1.4f);
            if (kEnemies[w.e.kind[i]].verb == kVCarry && policy != kBotPodless) score += 1.2f * (1.0f - d / 1.4f);
            if (kEnemies[w.e.kind[i]].verb == kVRepair) score += 1.0f * (1.0f - d / 1.4f);
        }
        // geodes and rings: worth over what is left of the level
        if (policy != kBotPodless) {
            const float left = maxv(0.0f, 1.0f - t / maxv(1.0f, w.def.targetT));
            for (int gI = 0; gI < w.def.geodeCount; ++gI) {
                if (w.geodeState[gI] != 1 || w.geodeZ[gI] < 3.0f) continue;
                const Geode& G = w.def.geodes[gI];
                const float d = std::fabs(x - w.geodeX[gI]);
                const float reach = policy == kBotNovice ? 0.9f : 1.3f;
                if (d > reach) continue;
                if (G.kind == kGeodeBoost) continue;  // a power-up is a bonus the bake does not count on
                if (!geodeOpens(gI, x)) continue;     // one it cannot open is no prize
                score += 2.6f * upgradeWorth(G.upgrade) * (0.4f + left) * (1.0f - d / reach);
            }
            for (int r = 0; r < w.def.ringCount; ++r) {
                if (w.ringState[r] != 1) continue;
                const float d = std::fabs(x - w.def.rings[r].x);
                if (d < 1.2f) score += 1.2f * (1.0f - d / 1.2f);
            }
        }
        // strikes about to land low on the lane
        if (policy != kBotNovice)
            for (int k = 0; k < kMaxStrikes; ++k) {
                const Strike& S = w.strikes[k];
                if (!S.alive || S.z > 14.0f) continue;
                if (std::fabs(x - S.x) < S.r + 0.4f) score -= 1.5f;
            }
        // a shell falling on the lantern (it costs pips): step out of it late, to keep the line as long as it can (the
        // novice sooner, with room for its wobble)
        for (int k = 0; k < kMaxStrikes; ++k) {
            const Strike& S = w.strikes[k];
            if (!S.alive || S.kind != kStShell || S.z > 2.5f || S.warn > (policy == kBotNovice ? 1.3f : 0.7f)) continue;
            if (std::fabs(x - S.x) < S.r + 0.6f + 0.45f) score -= 40.0f;
        }
        if (std::fabs(x - aim) < 0.3f) score += 0.25f;  // keep a line
        if (score > best) best = score, bestX = x;
    }
    if (policy == kBotNovice) bestX += rng.range(-0.4f, 0.4f);
    aim = clampv(bestX, lo, hi);
    in.aimX = aim;
    return in;
}

int Bot::draft(const World& w, const u8* offers, int n, const u8* nextEnemies, int nextCount) {
    int best = 0;
    float bs = -1e9f;
    for (int k = 0; k < n; ++k) {
        const int u = offers[k];
        float s = upgradeWorth(u) + 0.15f * float(w.rank(u) == 0 ? 1 : 0);
        if (w.rank(u) >= w.rankMax) s -= 5.0f;
        // an answer to what comes next (CT 3's counters as the bot knows them: by trait)
        for (int e = 0; e < nextCount; ++e) {
            const u32 tr = kEnemies[nextEnemies[e]].traits;
            const u32 f = kUpgrades[u].flags;
            if ((tr & kTAir) && (f & kSfAir)) s += 0.6f;
            if (kEnemies[nextEnemies[e]].armor > 0 && (f & kSfPierceArmor || u == kURadiant || u == kUAcid)) s += 0.6f;
            if ((tr & kTNull) && (u == kUQuickfire || u == kUFanfire || u == kUTwinLantern)) s += 0.6f;
            if ((tr & kTShield) && (f & kSfSplash || u == kUPhasing || u == kUSaw)) s += 0.5f;
        }
        if (s > bs) bs = s, best = k;
    }
    return best;
}

RunResult runLevel(const LevelDef& d, const RunOptions& o, World* scratch) {
    World local;
    World& w = scratch ? *scratch : local;
    w.init(d, o.noise);
    w.enemyScale = o.enemyScale;
    w.missRate = o.miss;
    Bot bot;
    bot.reset(o.policy, d.seed ^ (o.noise * 0x9E3779B97F4A7C15ULL));
    const float maxS = o.maxSeconds > 0 ? o.maxSeconds : maxv(30.0f, 3.5f * d.targetT);
    const int maxTicks = int(maxS * 60.0f);
    bool given = o.giveCount == 0;
    while (w.result == Result::None && w.tickCount < maxTicks) {
        if (!given && (w.time() >= o.giveAt || (o.giveCore > 0 && w.core <= o.giveCore))) {
            for (int k = 0; k < o.giveCount; ++k) w.grant(o.give[k]);
            given = true;
        }
        if (o.noUpgrades) {  // geodes and rings never open: their health is beyond reach
            for (int g = 0; g < w.def.geodeCount; ++g) w.geodeHp[g] = INT64_MAX / 8;
            for (int r = 0; r < w.def.ringCount; ++r) w.ringCharge[r] = -(INT64_MAX / 8);
        }
        w.tick(bot.act(w));
    }
    RunResult r;
    r.won = w.result == Result::Win;
    r.seconds = w.time();
    r.core = w.core;
    r.delivered = w.delivered;
    r.spent = w.spent;
    r.peakTide = w.peakTide;
    r.peakShots = w.peakShots;
    r.peakEnemies = w.peakEnemies;
    r.opened = w.upgradesOpened;
    r.left = float(double(maxv<i64>(0, w.m.hp) + maxv<i64>(0, w.m.hp2)) / double(maxv<i64>(1, w.m.hpMax + w.m.hp2Max)));
    for (int u = 0; u < kUCount; ++u) r.damageBy[u] = w.damageBy[u];
    return r;
}

}  // namespace g2::sim
