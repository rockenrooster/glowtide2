// glowtide2_headless: simulation runs, bots, the level bake, the worth test, ENDLESS's test (TECH_SPEC 3.8). No window.
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <thread>
#include <vector>

#include "core/clock.h"
#include "core/tuning.h"
#include "sim/bots.h"
#include "sim/levels.h"
#include "sim/world.h"
#include "tools/audio_render.h"

using namespace g2;
using namespace g2::sim;

namespace {

struct Opt {
    const char* cmd = nullptr;
    int level = 1, from = 1, to = 10, seeds = 1, jobs = 4, iters = 6, upgrade = 0, stage = 1;
    int bot = kBotGreedy;
    float scale = 1.0f;
    float u = 0, h = 0;  // trace: the bake's scales to try (0: the table's)
    bool endless = false;  // trace: an ENDLESS stage (--stage, --seed) instead of a campaign level
    const char* out = nullptr;
    const char* report = nullptr;
    const char* scene = nullptr;
    const char* list = nullptr;  // bake: --list a,b,c
    u64 seed = 1;
    float seconds = 0;  // render-audio
    int world = 1;
    bool boss = false;
};

bool parse(int argc, char** argv, Opt& o) {
    for (int i = 1; i < argc; ++i) {
        const char* k = argv[i];
        const char* v = i + 1 < argc ? argv[i + 1] : nullptr;
        auto take = [&]() -> const char* {
            if (!v) {
                std::fprintf(stderr, "%s needs a value\n", k);
                std::exit(2);
            }
            ++i;
            return v;
        };
        if (!std::strcmp(k, "--sim")) o.cmd = take();
        else if (!std::strcmp(k, "--render-audio")) o.cmd = "audio", o.scene = take();
        else if (!std::strcmp(k, "--level")) o.level = o.from = o.to = std::atoi(take());
        else if (!std::strcmp(k, "--from")) o.from = std::atoi(take());
        else if (!std::strcmp(k, "--to")) o.to = std::atoi(take());
        else if (!std::strcmp(k, "--seeds")) o.seeds = std::atoi(take());
        else if (!std::strcmp(k, "--seed")) o.seed = u64(std::atoll(take()));
        else if (!std::strcmp(k, "--jobs")) o.jobs = std::atoi(take());
        else if (!std::strcmp(k, "--iters")) o.iters = std::atoi(take());
        else if (!std::strcmp(k, "--upgrade")) o.upgrade = std::atoi(take());
        else if (!std::strcmp(k, "--stage")) o.stage = std::atoi(take());
        else if (!std::strcmp(k, "--scale")) o.scale = float(std::atof(take()));
        else if (!std::strcmp(k, "--u")) o.u = float(std::atof(take()));
        else if (!std::strcmp(k, "--endless")) o.endless = true;
        else if (!std::strcmp(k, "--list")) o.list = take();
        else if (!std::strcmp(k, "--h")) o.h = float(std::atof(take()));
        else if (!std::strcmp(k, "--seconds")) o.seconds = float(std::atof(take()));
        else if (!std::strcmp(k, "--world")) o.world = std::atoi(take());
        else if (!std::strcmp(k, "--boss")) o.boss = true;
        else if (!std::strcmp(k, "--bot")) {
            o.bot = botByName(take());
            if (o.bot < 0) return false;
        } else if (!std::strcmp(k, "--out")) o.out = take();
        else if (!std::strcmp(k, "--report")) o.report = take();
        else if (!std::strcmp(k, "--set")) {
            if (!setTuningPair(take())) return false;
        } else {
            std::fprintf(stderr, "unknown argument %s\n", k);
            return false;
        }
    }
    return o.cmd != nullptr;
}

void describe(const LevelDef& d) {
    std::printf("level %d (world %d local %d) %s, %s, mountain %s, recipe %s, plan %d, len %.0f, T %.0f s\n", d.number, d.world + 1,
                d.local, kindName(d.kind), kWorldDefs[d.world].name, kMountains[d.mountain].name, recipeName(d.recipe), d.plan, d.len,
                d.targetT);
    std::printf("  P %lld U %lld H %lld, base flow %.1f/s\n", (long long)d.P, (long long)d.U, (long long)d.H, d.baseFlow);
    for (int g = 0; g < d.gateCount; ++g) {
        const Gate& G = d.gates[g];
        std::printf("  gate %2d z %5.1f x %5.1f hw %.2f %s k %d motion %d", g, G.z, G.cx, G.hw, gateKindName(G.kind), G.k, G.motion);
        if (G.t1 > 0) std::printf(" there %.1f-%.1f s", G.t0, G.t1);
        if (G.cycle > 0) std::printf(", every %.1f s", G.cycle);
        std::printf("\n");
    }
    for (int b = 0; b < d.barrierCount; ++b)
        std::printf("  wall %d z %5.1f x %5.1f..%5.1f hp %lld\n", b, d.barriers[b].z, d.barriers[b].x0, d.barriers[b].x1, (long long)d.barriers[b].health);
    for (int w = 0; w < d.waveCount; ++w)
        std::printf("  wave %d at %.2f (%s) %s x%d elite %d\n", w, d.waves[w].at, d.waves[w].trigger ? "threshold" : "s",
                    kEnemies[d.waves[w].kind].name, d.waves[w].count, d.waves[w].elite);
    for (int k = 0; k < d.geodeCount; ++k)
        std::printf("  %s %d t %.1f x %.1f %s hp %lld kind %d\n", d.geodes[k].power ? "power-up" : "geode", k, d.geodes[k].t, d.geodes[k].x,
                    d.geodes[k].power ? kPowerUpDefs[d.geodes[k].power].name : kUpgrades[d.geodes[k].upgrade].name,
                    (long long)d.geodes[k].hp, d.geodes[k].kind);
    for (int k = 0; k < d.poolCount; ++k) std::printf("  pool %s\n", kUpgrades[d.pool[k]].name);
}

void printRun(const LevelDef& d, const RunResult& r, int policy) {
    std::printf("{\"level\":%d,\"bot\":\"%s\",\"won\":%s,\"seconds\":%.1f,\"T\":%.0f,\"core\":%d,\"peakTide\":%lld,\"peakShots\":%d,"
                "\"peakEnemies\":%d,\"opened\":%d}\n",
                d.number, botName(policy), r.won ? "true" : "false", r.seconds, d.targetT, r.core, (long long)r.peakTide, r.peakShots,
                r.peakEnemies, r.opened);
}

// ---- the bake (TS 3.8) ---------------------------------------------------------------------------------------------
struct BakeOut {
    BakedRow row{0, 1, 1, 0};
    float greedyT = 0, margin = 0, novice = 0;
    int core = 0;
    int tries = 0;
};

BakeOut bakeLevel(int n, int iters) {
    BakeOut best;
    World w;
    const int local = localOfLevel(n);
    const WorldDef& W = kWorldDefs[worldOfLevel(n)];
    const int kind = levelKindOfLocal(local);
    float marginNeed = W.margin * (isHardSpike(local) ? 0.5f : 1.0f);
    marginNeed = maxv(0.05f, marginNeed);
    // a teach level (PROGRESSION 6) twice the margin: the player must not fail the level that shows something new
    static const int kTeach[] = {11, 14, 17, 23, 27, 33, 36, 43, 47, 53, 63, 73, 83};
    for (const int t : kTeach) marginNeed *= n == t ? 2.0f : 1.0f;
    const float noviceNeed = W.novice;
    (void)iters;
    // The search (TS 3.8): the strongest enemy (uScale) at which greedy still wins with the world's margin and the novice
    // wins its share of seeds; then the mountain's health (hScale) so greedy finishes near 0.9 T.
    for (int attempt = 0; attempt < 3; ++attempt) {
        BakedRow row{attempt ? u32(hash64(u64(n) * 31u + u64(attempt))) : 0u, 1.0f, 1.0f, 0};
        float novice = 0;
        auto check = [&](float u) {
            ++best.tries;
            BakedRow r = row;
            r.uScale = u;
            const LevelDef d = makeLevel(n, r.seed, &r);
            RunOptions om;
            om.policy = kBotGreedy;
            om.enemyScale = 1.0f + marginNeed;
            if (!runLevel(d, om, &w).won) return false;
            int nw = 0;
            const int ns = 3;
            for (int s2 = 0; s2 < ns; ++s2) {
                RunOptions on;
                on.policy = kBotNovice;
                on.noise = u64(s2 + 1);
                nw += runLevel(d, on, &w).won ? 1 : 0;
                if (float(nw + (ns - 1 - s2)) / float(ns) + 1e-3f < noviceNeed) return false;  // cannot reach the line
            }
            novice = float(nw) / float(ns);
            return novice + 1e-3f >= noviceNeed;
        };
        if (kind == kFestival) {
            row.flags = 1;
            best.row = row;
            return best;
        }
        const bool timed = kind != kHoldout && kind != kGauntlet;
        // the mountain's health: greedy (no margin) finishes near 0.9 T
        auto tuneH = [&](int rounds) {
            for (int k = 0; k < rounds; ++k) {
                const LevelDef d = makeLevel(n, row.seed, &row);
                RunOptions o;
                o.policy = kBotGreedy;
                const RunResult g = runLevel(d, o, &w);
                if (!g.won) {
                    row.hScale = maxv(1e-4f, row.hScale * 0.45f);  // down until greedy wins at all
                    continue;
                }
                const float r = g.seconds / maxv(1.0f, d.targetT);
                best.greedyT = r;
                best.core = g.core;
                if (r >= 0.82f && r <= 1.0f) break;
                row.hScale *= clampv(0.9f / r, 0.3f, 3.0f);
            }
        };
        if (timed) {
            row.uScale = 0.1f;
            tuneH(12);
        }
        for (int pass = 0; pass < 5; ++pass) {
            // enemy strength: a search in log space between 0.02 and 8
            float lo = 0.02f, hi = 8.0f;
            if (!check(lo)) {
                if (timed) row.hScale *= 0.5f;
                continue;
            }
            float good = lo, goodNovice = novice;
            for (int s = 0; s < 7; ++s) {
                const float mid = std::sqrt(lo * hi);
                if (check(mid)) good = lo = mid, goodNovice = novice;
                else hi = mid;
            }
            row.uScale = good;
            novice = goodNovice;
            if (!timed) {
                row.flags = 1;
                best.row = row;
                best.margin = marginNeed;
                best.novice = novice;
                return best;
            }
            tuneH(3);
            if (check(row.uScale) || check(row.uScale *= 0.8f)) {
                row.flags = 1;
                best.row = row;
                best.margin = marginNeed;
                best.novice = novice;
                return best;
            }
            // a health change moved the contest: search again from here
        }
        best.row = row;
    }
    return best;
}

int cmdBake(const Opt& o) {
    const int from = clampv(o.from, 1, kCampaignLevels), to = clampv(o.to, from, kCampaignLevels);
    std::vector<int> levels;  // --list a,b,c: only those (a re-bake of the rejected ones), else from..to
    if (o.list) {
        for (const char* p = o.list; *p;) {
            const int n = std::atoi(p);
            if (n >= 1 && n <= kCampaignLevels) levels.push_back(n);
            while (*p && *p != ',') ++p;
            if (*p == ',') ++p;
        }
    } else {
        for (int n = from; n <= to; ++n) levels.push_back(n);
    }
    std::vector<BakeOut> outs(levels.size());
    std::atomic<int> next{0};
    std::mutex mu;
    const double t0 = nowSeconds();
    auto worker = [&]() {
        for (;;) {
            const int k = next++;
            if (k >= int(levels.size())) return;
            const int n = levels[size_t(k)];
            const BakeOut b = bakeLevel(n, o.iters);
            std::lock_guard<std::mutex> lock(mu);
            outs[size_t(k)] = b;
            std::printf("[bake] %3d %s u %.3f h %.3f T %.2f novice %.2f tries %d%s\n", n, kindName(levelKindOfLocal(localOfLevel(n))),
                        b.row.uScale, b.row.hScale, b.greedyT, b.novice, b.tries, b.row.flags ? "" : "  (not accepted)");
            std::fflush(stdout);
        }
    };
    std::vector<std::thread> th;
    for (int j = 0; j < maxv(1, o.jobs); ++j) th.emplace_back(worker);
    for (auto& t : th) t.join();
    int accepted = 0;
    for (size_t k = 0; k < levels.size(); ++k) {
        setBakedRow(levels[k], outs[k].row);
        accepted += outs[k].row.flags ? 1 : 0;
    }
    std::printf("[bake] %d of %d accepted in %.0f s\n", accepted, int(levels.size()), nowSeconds() - t0);
    if (o.out) {
        FILE* f = std::fopen(o.out, "wb");
        if (!f) return 1;
        std::fprintf(f, "// The bake's table (TECH_SPEC 3.8): one row a campaign level: seed, health-unit scale, mountain-health scale, flags.\n"
                        "// Written by glowtide2_headless --sim bake.\n");
        for (int n = 1; n <= kCampaignLevels; ++n) {
            const BakedRow& r = bakedRow(n);
            std::fprintf(f, "{%uu, %.4ff, %.4ff, %u},\n", r.seed, r.uScale, r.hScale, unsigned(r.flags));
        }
        std::fclose(f);
    }
    if (o.report) {
        FILE* f = std::fopen(o.report, "wb");
        if (f) {
            std::fprintf(f, "| level | kind | u | h | greedy T | novice | accepted |\n|---|---|---|---|---|---|---|\n");
            for (size_t k = 0; k < levels.size(); ++k) {
                const int n = levels[k];
                const BakeOut& b = outs[k];
                std::fprintf(f, "| %d | %s | %.3f | %.3f | %.2f | %.2f | %s |\n", n, kindName(levelKindOfLocal(localOfLevel(n))), b.row.uScale,
                             b.row.hScale, b.greedyT, b.novice, b.row.flags ? "yes" : "no");
            }
            std::fclose(f);
        }
    }
    return accepted == int(levels.size()) ? 0 : 1;
}

// ---- the worth test (GD 12.6) -------------------------------------------------------------------------------------
// A run's worth as a time: the time it won in; a lost or stalled run counts as the cap plus the share of the mountain
// it left standing (a lost level still tells the kit that broke more of the mountain).
float worthTime(const RunResult& r, float T) { return r.won ? r.seconds : 3.0f * T * (1.0f + r.left); }

// podless with geodes and rings shut, given upgrade u (0: nothing) at rank I at 15% of T (WARD, the panic button, when
// the core falls to 6 pips)
RunResult worthRun(int level, int u, int seed, World& w) {
    const LevelDef d = makeLevel(level);
    RunOptions o;
    o.policy = kBotPodless;
    o.noUpgrades = true;
    o.noise = u64(seed);
    o.maxSeconds = 3.0f * d.targetT;
    const u8 give[1] = {u8(u)};
    if (u > 0) {
        o.give = give, o.giveCount = 1, o.giveAt = 0.15f * d.targetT;
        if (u == kUWard) o.giveAt = 1e9f, o.giveCore = 6;
    }
    return runLevel(d, o, &w);
}

float gainOf(const RunResult& bare, const RunResult& with, float T) {
    const float tb = worthTime(bare, T), tg = worthTime(with, T);
    return clampv((tb - tg) / tb + 0.03f * float(with.core - bare.core), -1.0f, 1.0f);  // one flipped level weighs one
}

int cmdWorth(const Opt& o) {
    const int first = o.upgrade ? o.upgrade : 1, last = o.upgrade ? o.upgrade : kUCount - 1;
    // the reference set: twenty sieges spread from the upgrade's world to the campaign's end
    auto refLevels = [](int u, int* out) {
        const int a = (kUpgrades[u].world - 1) * kLevelsPerWorld + 8;
        int n = 0;
        for (int k = 0; k < 20; ++k) {
            int lv = a + (kCampaignLevels - a) * k / 19;
            while (lv < kCampaignLevels && levelKindOfLocal(localOfLevel(lv)) != kSiege) ++lv;
            if (levelKindOfLocal(localOfLevel(lv)) == kSiege && (n == 0 || out[n - 1] != lv)) out[n++] = lv;
        }
        return n;
    };
    auto parallelFor = [&](int n, auto fn) {
        std::atomic<int> next{0};
        std::vector<std::thread> th;
        for (int j = 0; j < maxv(1, o.jobs); ++j)
            th.emplace_back([&]() {
                World w;
                for (int k; (k = next++) < n;) fn(k, w);
            });
        for (auto& t : th) t.join();
    };
    // every (upgrade, level) pair; the bare run and SENTRY's once a level
    std::vector<int> taskU, taskL, levels;
    for (int u = first; u <= last; ++u) {
        int lv[20];
        const int n = refLevels(u, lv);
        for (int k = 0; k < n; ++k) taskU.push_back(u), taskL.push_back(lv[k]), levels.push_back(lv[k]);
    }
    std::sort(levels.begin(), levels.end());
    levels.erase(std::unique(levels.begin(), levels.end()), levels.end());
    const int K = o.seeds > 1 ? o.seeds : 5;  // seeds a level, paired (the bot's lines are chaotic)
    std::vector<RunResult> bare(size_t(kCampaignLevels + 1) * size_t(K)), sentry(bare.size()), with(taskU.size() * size_t(K));
    const double t0 = nowSeconds();
    parallelFor(int(levels.size()) * 2 * K, [&](int k, World& w) {
        const int lv = levels[size_t(k / (2 * K))], sd = k % K;
        (k / K & 1 ? sentry : bare)[size_t(lv * K + sd)] = worthRun(lv, k / K & 1 ? int(kUSentry) : 0, sd, w);
    });
    parallelFor(int(taskU.size()) * K, [&](int k, World& w) {
        with[size_t(k)] = worthRun(taskL[size_t(k / K)], taskU[size_t(k / K)], k % K, w);
    });
    // SENTRY's gain over every reference level (a set's own SENTRY number rests on the one or two levels it flips)
    float global = 0;
    for (const int lv : levels) {
        const float T = makeLevel(lv).targetT;
        for (int sd = 0; sd < K; ++sd) global += gainOf(bare[size_t(lv * K + sd)], sentry[size_t(lv * K + sd)], T);
    }
    global /= float(maxv<size_t>(1, levels.size() * size_t(K)));
    std::printf("[worth] SENTRY over all %d levels: %.3f\n", int(levels.size()), global);
    int pass = 0, tested = 0;
    for (int u = first; u <= last; ++u) {
        float sum = 0, sumS = 0;
        int n = 0;
        for (size_t k = 0; k < taskU.size(); ++k) {
            if (taskU[k] != u) continue;
            const int lv = taskL[k];
            const float T = makeLevel(lv).targetT;
            float g = 0, gs = 0;
            int wb = 0, wg = 0;
            for (int sd = 0; sd < K; ++sd) {
                const RunResult& b = bare[size_t(lv * K + sd)];
                g += gainOf(b, with[k * size_t(K) + size_t(sd)], T) / float(K);
                gs += gainOf(b, sentry[size_t(lv * K + sd)], T) / float(K);
                wb += b.won ? 1 : 0, wg += with[k * size_t(K) + size_t(sd)].won ? 1 : 0;
            }
            sum += g, sumS += gs, ++n;
            std::fprintf(stderr, "  %-16s %3d  bare won %d/%d %.2f left | with won %d/%d %.2f left | gain %6.3f sentry %6.3f\n",
                         kUpgrades[u].name, lv, wb, K, bare[size_t(lv * K)].left, wg, K, with[k * size_t(K)].left, g, gs);
        }
        const float ratio = sumS > 0 ? sum / sumS : 0;
        const bool ok = ratio >= 0.7f && ratio <= 2.0f;
        pass += ok ? 1 : 0, ++tested;
        std::printf("[worth] %2d %-16s gain %6.3f sentry %6.3f ratio %5.2f %s  (to all levels' SENTRY: %.2f)\n", u, kUpgrades[u].name,
                    n ? sum / float(n) : 0, n ? sumS / float(n) : 0, ratio, ok ? "PASS" : "FAIL", global > 0 && n ? sum / float(n) / global : 0.0f);
    }
    std::printf("[worth] %d of %d pass (%.0f s)\n", pass, tested, nowSeconds() - t0);
    return pass == tested ? 0 : 1;
}

// The Titans, tuned on their own (the bake judges greedy on one seed; a Titan is long and chaotic): for two enemy
// strengths, the mountain grows until greedy no longer wins all three seeds or passes its target time; the row whose
// greedy median lands nearest 0.75 T and that the novice wins at least once is kept. Writes the table with --out.
int cmdTitanTune(const Opt& o) {
    std::vector<int> levels;
    for (const char* p = o.list ? o.list : ""; *p;) {
        const int n = std::atoi(p);
        if (n >= 1 && n <= kCampaignLevels) levels.push_back(n);
        while (*p && *p != ',') ++p;
        if (*p == ',') ++p;
    }
    std::vector<BakedRow> out(levels.size());
    std::atomic<int> next{0};
    std::mutex mu;
    auto worker = [&]() {
        World w;
        for (;;) {
            const int k = next++;
            if (k >= int(levels.size())) return;
            const int n = levels[size_t(k)];
            BakedRow best = bakedRow(n);
            float bestScore = 1e9f, bestT = 0;
            int bestNovice = 0;
            for (float u : {0.003f, 0.01f, 0.03f, 0.1f, 0.3f}) {
                for (float h = 0.00005f; h <= 2.0f; h *= 1.8f) {
                    BakedRow r{0, u, h, 1};
                    const LevelDef d = makeLevel(n, 0, &r);
                    float ts[3];
                    int wins = 0;
                    for (int s = 0; s < 3; ++s) {
                        RunOptions ro;
                        ro.policy = kBotGreedy;
                        ro.noise = u64(s);
                        const RunResult g = runLevel(d, ro, &w);
                        ts[s] = g.won ? g.seconds / maxv(1.0f, d.targetT) : 9.0f;
                        wins += g.won ? 1 : 0;
                    }
                    if (wins < 3) break;  // a bigger mountain only gets harder
                    std::sort(ts, ts + 3);
                    const float t = ts[1];
                    int nw = 0;
                    if (t > 0.45f) {
                        for (int s = 0; s < 3; ++s) {
                            RunOptions ro;
                            ro.policy = kBotNovice;
                            ro.noise = u64(s + 1);
                            nw += runLevel(d, ro, &w).won ? 1 : 0;
                        }
                    }
                    const float score = std::fabs(t - 0.75f) + (nw == 0 ? 0.6f : 0.0f);
                    if (score < bestScore) bestScore = score, best = r, bestT = t, bestNovice = nw;
                    if (t > 1.0f) break;
                }
            }
            std::lock_guard<std::mutex> lock(mu);
            out[size_t(k)] = best;
            std::printf("[titan] %3d u %.3f h %.4f greedy T %.2f novice %d/3\n", n, best.uScale, best.hScale, bestT, bestNovice);
            std::fflush(stdout);
        }
    };
    std::vector<std::thread> th;
    for (int j = 0; j < maxv(1, o.jobs); ++j) th.emplace_back(worker);
    for (auto& t : th) t.join();
    for (size_t k = 0; k < levels.size(); ++k) setBakedRow(levels[k], out[k]);
    if (o.out) {
        FILE* f = std::fopen(o.out, "wb");
        if (!f) return 1;
        std::fprintf(f, "// The bake's table (TECH_SPEC 3.8): one row a campaign level: seed, health-unit scale, mountain-health scale, flags.\n"
                        "// Written by glowtide2_headless --sim bake (the Titans by --sim titantune).\n");
        for (int n = 1; n <= kCampaignLevels; ++n) {
            const BakedRow& r = bakedRow(n);
            std::fprintf(f, "{%uu, %.4ff, %.4ff, %u},\n", r.seed, r.uScale, r.hScale, unsigned(r.flags));
        }
        std::fclose(f);
    }
    return 0;
}

// ENDLESS's stage scales from the baked campaign (GD 13: a stage is sized as a campaign level of the same difficulty would
// be): the median mountain-health scale of each form's levels and the median enemy scale of each world's, as C++ rows.
int cmdStageScales() {
    std::vector<float> h[51], u[kWorlds];
    for (int n = 1; n <= kCampaignLevels; ++n) {
        const BakedRow& r = bakedRow(n);
        if (!(r.flags & 1)) continue;
        const LevelDef d = makeLevel(n);
        if (d.hasMountain() && d.mountain >= 1 && d.mountain <= 50) h[d.mountain].push_back(r.hScale);
        if (d.hasEnemy()) u[d.world].push_back(r.uScale);
    }
    auto median = [](std::vector<float>& v, float none) {
        if (v.empty()) return none;
        std::sort(v.begin(), v.end());
        return v[v.size() / 2];
    };
    std::printf("// Written by glowtide2_headless --sim stagescales from the baked table.\n");
    std::printf("constexpr float kStageH[51] = {1.0f");
    for (int m = 1; m <= 50; ++m) std::printf(",%s%.3ff", m % 10 == 1 ? "\n    " : " ", median(h[m], 0.5f));
    std::printf("};\nconstexpr float kStageU[kWorlds] = {");
    for (int w = 0; w < kWorlds; ++w) std::printf("%s%.3ff", w ? ", " : "", median(u[w], 0.5f));
    std::printf("};\n");
    return 0;
}

int cmdEndless(const Opt& o) {
    World w;
    int reached20 = 0;
    for (int s = 0; s < o.seeds; ++s) {
        int stage = 1;
        u8 held[kUCount] = {};
        for (; stage <= 80; ++stage) {
            std::fprintf(stderr, "[endless] seed %d stage %d\n", s, stage);
            std::fflush(stderr);
            LevelDef d = makeStage(o.seed * 1000 + u64(s), stage, kWorlds - 1);
            std::fprintf(stderr, "  made: world %d mountain %d kind %d P %lld U %lld H %lld\n", d.world + 1, d.mountain, d.kind,
                         (long long)d.P, (long long)d.U, (long long)d.H);
            std::fflush(stderr);
            w.init(d, u64(s));
            w.rankMax = 5;
            for (int u = 1; u < kUCount; ++u)
                for (int r = 0; r < held[u]; ++r) w.grant(u);
            Bot bot;
            bot.reset(o.bot, u64(s * 77 + stage));
            const int maxT = int(3.5f * d.targetT * 60.0f);
            while (w.result == Result::None && w.tickCount < maxT) w.tick(bot.act(w));
            if (w.result != Result::Win) break;
            // the draft: three offers
            u8 offers[3];
            Rng r(u64(s) * 31 + u64(stage), 5);
            for (int k = 0; k < 3; ++k) offers[k] = u8(1 + r.next() % u32(kUCount - 1));
            const int pick = bot.draft(w, offers, 3, nullptr, 0);
            for (int u = 1; u < kUCount; ++u) held[u] = w.ranks[u];
            held[offers[pick]] = u8(minv(5, held[offers[pick]] + 1));
        }
        reached20 += stage > 20 ? 1 : 0;
        std::printf("[endless] seed %d reached stage %d (%s at %.0f s of T %.0f, core %d, mountain %.0f%% left)\n", s, stage,
                    w.result == Result::Lose ? "lost" : w.result == Result::Win ? "won" : "stalled", w.time(), w.def.targetT,
                    w.core, 100.0 * double(w.m.hp) / double(maxv<i64>(1, w.m.hpMax)));
    }
    std::printf("[endless] stage 20+ in %d of %d\n", reached20, o.seeds);
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    Opt o;
    if (!parse(argc, argv, o)) {
        std::fprintf(stderr,
                     "usage: glowtide2_headless --sim run|range|describe|determinism|soak|bake|worth|endless [--level N] [--from A --to B]\n"
                     "       [--bot greedy|novice|podless|drafter] [--seeds K] [--jobs J] [--upgrade U] [--out file] [--report file]\n"
                     "       glowtide2_headless --render-audio flood|music|titan|worlds|gates|sfx|ui|win|lose --out x.wav\n"
                     "       [--seconds S] [--level N] [--world W] [--boss]\n");
        return 2;
    }
    if (!std::strcmp(o.cmd, "audio")) return renderAudio(o.scene, o.out, o.seconds, o.level, o.world, o.boss);
    if (!std::strcmp(o.cmd, "describe")) {
        for (int n = o.from; n <= o.to; ++n) describe(makeLevel(n));
        return 0;
    }
    if (!std::strcmp(o.cmd, "run") || !std::strcmp(o.cmd, "range")) {
        World w;
        int wins = 0, runs = 0;
        const double t0 = nowSeconds();
        for (int n = o.from; n <= o.to; ++n) {
            BakedRow row{0, o.u > 0 ? o.u : 1.0f, o.h > 0 ? o.h : 1.0f, 0};
            const LevelDef d = (o.u > 0 || o.h > 0) ? makeLevel(n, 0, &row) : makeLevel(n);
            for (int s = 0; s < o.seeds; ++s) {
                RunOptions ro;
                ro.policy = o.bot;
                ro.noise = u64(s);
                ro.enemyScale = o.scale;
                const RunResult r = runLevel(d, ro, &w);
                printRun(d, r, o.bot);
                wins += r.won ? 1 : 0;
                ++runs;
            }
        }
        std::printf("[run] %d of %d won (%.1f s)\n", wins, runs, nowSeconds() - t0);
        return 0;
    }
    if (!std::strcmp(o.cmd, "trace")) {
        // A second a line: what the bot does and what the lane holds (tuning a level).
        BakedRow row{0, o.u > 0 ? o.u : 1.0f, o.h > 0 ? o.h : 1.0f, 0};
        const LevelDef d = o.endless ? makeStage(o.seed, o.stage, kWorlds - 1) : (o.u > 0 || o.h > 0) ? makeLevel(o.level, 0, &row) : makeLevel(o.level);
        describe(d);
        World w;
        w.init(d, o.seed);
        w.enemyScale = o.scale;
        Bot bot;
        bot.reset(o.bot, d.seed);
        int erased = 0, converted = 0, hits[8] = {};
        bool given = o.upgrade <= 0;  // --upgrade U: the worth test's run (geodes shut, U at 15% of T; -1: nothing)
        while (w.result == Result::None && w.tickCount < int(3.5f * d.targetT * 60.0f)) {
            if (o.upgrade) {
                for (int g = 0; g < w.def.geodeCount; ++g) w.geodeHp[g] = INT64_MAX / 8;
                for (int r = 0; r < w.def.ringCount; ++r) w.ringCharge[r] = -(INT64_MAX / 8);
                if (!given && w.time() >= 0.15f * d.targetT) w.grant(o.upgrade), given = true;
            }
            const Input in = bot.act(w);
            w.tick(in);
            for (int k = 0; k < w.eventCount; ++k) {
                const Event& ev = w.events[k];
                if (ev.type == kEvShotErased) erased += ev.a;
                if (ev.type == kEvConvert) converted += ev.a;
                if (ev.type == kEvHit && ev.b >= 0 && ev.b < 8) ++hits[ev.b];
            }
            if (w.tickCount % 60 == 0) {
                int low = 0, pools = 0;
                for (int i = 0; i < w.e.n; ++i) low += w.e.z[i] < 10.0f ? 1 : 0;
                for (const Pool& P : w.pools) pools += P.alive ? 1 : 0;
                std::printf("t %5.1f aim %5.2f tide %8lld shots %4d enemies %4d (low %3d) lowest %5.1f core %2d hp %lld/%lld deliv %lld canc %lld"
                            " | erased %d conv %d pools %d moves %d hits %d/%d/%d/%d/%d/%d\n",
                            w.time(), in.aimX, (long long)w.tide, w.s.n, w.e.n, low, w.lowestEnemyZ, w.core, (long long)w.m.hp,
                            (long long)w.m.hpMax, (long long)w.delivered, (long long)w.cancelled, erased, converted, pools, w.m.moveCount,
                            hits[0], hits[1], hits[2], hits[3], hits[4], hits[5]);
                w.lowestEnemyZ = 1e9f;
                erased = converted = 0;
                for (int& h : hits) h = 0;
            }
        }
        std::printf("result %s at %.1f s\n", w.result == Result::Win ? "WIN" : "LOSE", w.time());
        return 0;
    }
    if (!std::strcmp(o.cmd, "determinism")) {
        // The same level twice gives the same world; the hashes print for the device and browser checks.
        static const int kHash[] = {1, 3, 7, 10, 25, 60, 77, 130, 245, 300, 333, 420, 488, 555, 600};
        int bad = 0;
        World a, b;
        for (int n : kHash) {
            const LevelDef d = makeLevel(n);
            a.init(d);
            b.init(d);
            Bot ba, bb;
            ba.reset(kBotGreedy, 9);
            bb.reset(kBotGreedy, 9);
            for (int t = 0; t < 1800 && a.result == Result::None; ++t) {
                a.tick(ba.act(a));
                b.tick(bb.act(b));
            }
            const bool same = a.hash() == b.hash();
            bad += same ? 0 : 1;
            std::printf("[hash] level %3d %016llx %s\n", n, (unsigned long long)a.hash(), same ? "ok" : "DIFFERS");
        }
        return bad ? 1 : 0;
    }
    if (!std::strcmp(o.cmd, "soak")) {
        World w;
        const double t0 = nowSeconds();
        int n = 0;
        for (int lv = 1; nowSeconds() - t0 < 60.0 * maxv(0.1f, float(o.seeds)); lv = lv % kCampaignLevels + 37) {
            RunOptions ro;
            ro.policy = kBotGreedy;
            const RunResult r = runLevel(makeLevel(lv), ro, &w);
            ++n;
            if (r.peakShots > 3072 || r.peakEnemies > 1280) return 1;
        }
        std::printf("[soak] %d levels, no fault\n", n);
        return 0;
    }
    if (!std::strcmp(o.cmd, "bake")) return cmdBake(o);
    if (!std::strcmp(o.cmd, "worth")) return cmdWorth(o);
    if (!std::strcmp(o.cmd, "endless")) return cmdEndless(o);
    if (!std::strcmp(o.cmd, "stagescales")) return cmdStageScales();
    if (!std::strcmp(o.cmd, "titantune")) return cmdTitanTune(o);
    std::fprintf(stderr, "unknown --sim %s\n", o.cmd);
    return 2;
}
