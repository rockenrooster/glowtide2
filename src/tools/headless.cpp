// glowtide2_headless: simulation runs, bots, the level bake, the worth test, ENDLESS's test (TECH_SPEC 3.8). No window.
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>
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
    float miss = 0;  // run, trace: the share of the lantern's wisps lost (PROGRESSION 6)
    float u = 0, h = 0;  // trace: the bake's scales to try (0: the table's)
    bool endless = false;  // trace: an ENDLESS stage (--stage, --seed) instead of a campaign level
    const char* out = nullptr;
    const char* report = nullptr;
    const char* scene = nullptr;
    const char* list = nullptr;  // bake: --list a,b,c
    u64 seed = 1;
    float seconds = 0;  // render-audio
    int world = 1;
    int worlds = 0;  // endless, trace --endless: the worlds the run has reached (1-10; 0: all, as DAILY)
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
        else if (!std::strcmp(k, "--miss")) o.miss = float(std::atof(take()));
        else if (!std::strcmp(k, "--u")) o.u = float(std::atof(take()));
        else if (!std::strcmp(k, "--endless")) o.endless = true;
        else if (!std::strcmp(k, "--list")) o.list = take();
        else if (!std::strcmp(k, "--h")) o.h = float(std::atof(take()));
        else if (!std::strcmp(k, "--seconds")) o.seconds = float(std::atof(take()));
        else if (!std::strcmp(k, "--world")) o.world = std::atoi(take());
        else if (!std::strcmp(k, "--worlds")) o.worlds = std::atoi(take());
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
    std::printf("  P %lld U %lld H %lld, base flow %.1f/s, slack %.2f\n", (long long)d.P, (long long)d.U, (long long)d.H, d.baseFlow,
                d.stage > 0 ? 0.0f : levelSlack(d.number));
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
    float slack = 0;
    int looser = -1;  // past the tutorial: greedy still wins with 15 points more of its shots missed (1), or not (0)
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
    const float noviceNeed = W.novice;
    // Past the tutorial (PROGRESSION 6; the owner, 2026-11-28: "only beatable while missing 20% or lower of most optimal
    // shots"): the level's slack on the difficulty curve. Greedy, the strongest bot, must win two runs in three with that
    // share of its wisps missed; the strongest such enemy is the level's.
    const bool tutorial = n <= 10;
    const float slack = levelSlack(n);
    best.slack = slack;
    (void)iters;
    // The search (TS 3.8): the strongest enemy (uScale) that still passes; then the mountain's health (hScale) so greedy
    // finishes near 0.9 T (the tutorial) or 0.8 T (past it: missing its slack, about T).
    for (int attempt = 0; attempt < 3; ++attempt) {
        BakedRow row{attempt ? u32(hash64(u64(n) * 31u + u64(attempt))) : 0u, 1.0f, 1.0f, 0};
        float novice = 0;
        auto check = [&](float u) {
            ++best.tries;
            BakedRow r = row;
            r.uScale = u;
            const LevelDef d = makeLevel(n, r.seed, &r);
            if (!tutorial) {
                int wins = 0;
                for (int s2 = 0; s2 < 3 && wins < 2; ++s2) {
                    RunOptions og;
                    og.policy = kBotGreedy;
                    og.noise = u64(s2);
                    og.miss = slack;
                    // won in time: the strongest enemy otherwise came as a grind greedy won near 3 T (42 at 2.1 T)
                    if (kind != kHoldout && kind != kGauntlet) og.maxSeconds = 1.6f * d.targetT;
                    wins += runLevel(d, og, &w).won ? 1 : 0;
                    if (wins + (2 - s2) < 2) return false;  // cannot reach two
                }
                if (wins < 2) return false;
                // and at full aim (the owner: "beatable by a perfect bot"): a Fortress's waves come at its health's
                // thresholds, so the stronger stream can bring them all at once (40, 55, 65, 90 passed the slack and
                // lost at full aim)
                wins = 0;
                for (int s2 = 0; s2 < 3 && wins < 2; ++s2) {
                    RunOptions og;
                    og.policy = kBotGreedy;
                    og.noise = u64(s2);
                    wins += runLevel(d, og, &w).won ? 1 : 0;
                    if (wins + (2 - s2) < 2) return false;
                }
                return wins >= 2;
            }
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
                    // out of time: down until greedy wins at all; its core eaten is the enemy's to answer (past the
                    // tutorial a strong enemy otherwise shrank the mountain to nothing: 46 and 95 came out at h 0.005)
                    if (!tutorial && g.core <= 0) break;
                    row.hScale = maxv(1e-4f, row.hScale * 0.45f);
                    continue;
                }
                const float r = g.seconds / maxv(1.0f, d.targetT);
                best.greedyT = r;
                best.core = g.core;
                const float aim = tutorial ? 0.9f : 0.8f;
                if (r >= aim - 0.08f && r <= aim + 0.1f) break;
                row.hScale *= clampv(aim / r, 0.3f, 3.0f);
            }
        };
        // past the tutorial, for the report: does greedy still win with 15 points more of its shots missed?
        auto looser = [&]() {
            if (tutorial) return -1;
            const LevelDef d = makeLevel(n, row.seed, &row);
            RunOptions o;
            o.policy = kBotGreedy;
            o.miss = minv(0.9f, slack + 0.15f);
            return runLevel(d, o, &w).won ? 1 : 0;
        };
        if (timed) {
            row.uScale = 0.1f;
            tuneH(12);
        }
        for (int pass = 0; pass < 5; ++pass) {
            // enemy strength: a search in log space between 0.02 and 64 (the strength past the tutorial goes far beyond
            // what the novice could hold)
            float lo = 0.02f, hi = tutorial ? 8.0f : 64.0f;
            if (!check(lo)) {
                if (timed) row.hScale *= 0.5f;
                continue;
            }
            float good = lo, goodNovice = novice;
            for (int s = 0; s < (tutorial ? 7 : 8); ++s) {
                const float mid = std::sqrt(lo * hi);
                if (check(mid)) good = lo = mid, goodNovice = novice;
                else hi = mid;
            }
            row.uScale = good;
            novice = goodNovice;
            // past the tutorial a level under 0.3 slack sits at its edge: while greedy still wins with 15 points more
            // missed, the enemy climbs (a step a time, while greedy at the slack still wins)
            auto climb = [&]() {
                for (int k = 0; k < 4 && !tutorial && slack < 0.3f && looser() == 1; ++k) {
                    if (!check(row.uScale * 1.15f)) break;
                    row.uScale *= 1.15f;
                }
            };
            auto accept = [&]() {
                row.flags = 1;
                best.row = row;
                best.margin = marginNeed;
                best.novice = novice;
                best.looser = looser();
                return best;
            };
            if (!timed) {
                climb();
                return accept();
            }
            tuneH(3);
            const bool inTime = tutorial || std::fabs(best.greedyT - 0.8f) <= 0.12f || pass == 4;
            if (inTime && (check(row.uScale) || check(row.uScale *= tutorial ? 0.8f : 0.9f))) {
                climb();
                return accept();
            }
            // a health change moved the contest (or greedy's time is off its mark): search again from here
        }
        best.row = row;
    }
    return best;
}

bool writeTable(const char* path) {
    FILE* f = std::fopen(path, "wb");
    if (!f) return false;
    std::fprintf(f, "// The bake's table (TECH_SPEC 3.8): one row a campaign level: seed, health-unit scale, mountain-health scale, flags\n"
                    "// (1 accepted by the bake, 2 made winnable by --sim verifyfix). Written by glowtide2_headless --sim bake.\n");
    for (int n = 1; n <= kCampaignLevels; ++n) {
        const BakedRow& r = bakedRow(n);
        // nine digits: the float exactly as measured (four decimals moved levels at the edge: 337 passed, then failed)
        std::fprintf(f, "{%uu, %.8ef, %.8ef, %u},\n", r.seed, r.uScale, r.hScale, unsigned(r.flags));
    }
    std::fclose(f);
    return true;
}

// The levels a command runs over: --list a,b,c, else --from..--to.
std::vector<int> levelList(const Opt& o) {
    std::vector<int> levels;
    if (o.list) {
        for (const char* p = o.list; *p;) {
            const int n = std::atoi(p);
            if (n >= 1 && n <= kCampaignLevels) levels.push_back(n);
            while (*p && *p != ',') ++p;
            if (*p == ',') ++p;
        }
    } else {
        const int from = clampv(o.from, 1, kCampaignLevels), to = clampv(o.to, from, kCampaignLevels);
        for (int n = from; n <= to; ++n) levels.push_back(n);
    }
    return levels;
}

int cmdBake(const Opt& o) {
    const std::vector<int> levels = levelList(o);  // --list: a re-bake of the rejected ones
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
            std::printf("[bake] %3d %s slack %.2f u %.3f h %.3f T %.2f %s %.2f tries %d%s\n", n, kindName(levelKindOfLocal(localOfLevel(n))),
                        b.slack, b.row.uScale, b.row.hScale, b.greedyT, b.looser < 0 ? "novice" : "looser", b.looser < 0 ? b.novice : float(b.looser),
                        b.tries, b.row.flags ? "" : "  (not accepted)");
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
    if (o.out && !writeTable(o.out)) return 1;
    if (o.report) {
        FILE* f = std::fopen(o.report, "wb");
        if (f) {
            std::fprintf(f, "| level | kind | slack | u | h | greedy T | novice (tutorial) / wins missing 15 more | accepted |\n"
                            "|---|---|---|---|---|---|---|---|\n");
            for (size_t k = 0; k < levels.size(); ++k) {
                const int n = levels[k];
                const BakeOut& b = outs[k];
                char last[16];
                if (b.looser < 0) std::snprintf(last, sizeof last, "%.2f", b.novice);
                else std::snprintf(last, sizeof last, "%s", b.looser ? "yes" : "no");
                std::fprintf(f, "| %d | %s | %.2f | %.3f | %.3f | %.2f | %s | %s |\n", n, kindName(levelKindOfLocal(localOfLevel(n))), b.slack,
                             b.row.uScale, b.row.hScale, b.greedyT, last, b.row.flags ? "yes" : "no");
            }
            std::fclose(f);
        }
    }
    return accepted == int(levels.size()) ? 0 : 1;
}

// ---- the verify (the owner, 2026-11-28: "make sure all of the levels are beatable by a perfect bot") --------------
// greedy, the strongest bot, on --seeds noise seeds (3 at least) at the real enemy strength: a level passes when greedy
// wins two runs in three. verifyfix makes a level that fails easier, its enemy and its mountain together (the shape the
// level had), by ten times a step until greedy wins, then back up by halves of the gap to the strongest that still
// passes; it writes the table with --out. It makes a level winnable; it does not balance it (the bake does). A level
// that fails even at a millionth is broken in some other way, and is reported.
struct VerifyOut {
    int wins = 0, runs = 0, steps = 0;
    float best = 0, T = 0, factor = 1;
    bool pass = false;
    BakedRow row{0, 1, 1, 0};
};

VerifyOut verifyLevel(int n, int seeds, bool fix) {
    VerifyOut v;
    World w;
    const BakedRow base = bakedRow(n);
    // verifyfix past the tutorial eases a level onto the curve, not to the edge of perfect aim: greedy must also win two
    // in three with the level's slack missed (the bake's line; 369 eased at full aim alone came out at x0.75, a level
    // only perfect play wins)
    const float slack = fix && n > 10 ? levelSlack(n) : 0.0f;
    auto tryAt = [&](float f, float fh) {
        BakedRow r = base;
        r.uScale = maxv(1e-12f, base.uScale * f);
        r.hScale = maxv(1e-12f, base.hScale * fh);
        const LevelDef d = makeLevel(n, r.seed, &r);
        int wins = 0, slackWins = 0;
        float best = 1e9f;
        for (int s = 0; s < seeds; ++s) {
            RunOptions ro;
            ro.policy = kBotGreedy;
            ro.noise = u64(s);
            const RunResult res = runLevel(d, ro, &w);
            if (res.won) ++wins, best = minv(best, res.seconds);
            if (slack > 0) {
                ro.miss = slack;
                slackWins += runLevel(d, ro, &w).won ? 1 : 0;
            }
        }
        ++v.steps;
        v.wins = wins, v.runs = seeds, v.T = d.targetT, v.best = wins ? best : 0;
        v.pass = wins * 3 >= seeds * 2 && (slack <= 0 || slackWins * 3 >= seeds * 2);
        v.row = r;
        return v.pass;
    };
    if (tryAt(1.0f, 1.0f) || !fix) {
        v.steps = 0;
        v.row = base;
        return v;
    }
    float good = 0, bad = 1;
    for (float f = 0.1f; f >= 0.9e-6f; f *= 0.1f) {
        if (tryAt(f, f)) {
            good = f;
            break;
        }
        bad = f;
    }
    if (good <= 0) {  // broken in some other way
        v.row = base;
        v.pass = false;
        return v;
    }
    for (int k = 0; k < 5; ++k) {
        const float mid = std::sqrt(good * bad);
        if (tryAt(mid, mid)) good = mid;
        else bad = mid;
    }
    // the mountain back up as far as greedy still wins (the fight keeps its length: the finale came out a 9 s fight)
    float hGood = good, hBad = 1.0f;
    for (int k = 0; k < 6; ++k) {
        const float mid = std::sqrt(hGood * hBad);
        if (tryAt(good, mid)) hGood = mid;
        else hBad = mid;
    }
    tryAt(good, hGood);  // leaves the passing row and its numbers in v
    v.factor = good;
    v.row.flags = 2;
    return v;
}

int cmdVerify(const Opt& o, bool fix) {
    const int seeds = maxv(3, o.seeds);
    const std::vector<int> levels = levelList(o);
    std::vector<VerifyOut> outs(levels.size());
    std::atomic<int> next{0};
    std::mutex mu;
    const double t0 = nowSeconds();
    auto worker = [&]() {
        for (;;) {
            const int k = next++;
            if (k >= int(levels.size())) return;
            const int n = levels[size_t(k)];
            const VerifyOut v = verifyLevel(n, seeds, fix);
            std::lock_guard<std::mutex> lock(mu);
            outs[size_t(k)] = v;
            char eased[40] = "";
            if (v.factor < 1.0f) std::snprintf(eased, sizeof eased, "  (made easier: x%.3g)", v.factor);
            std::printf("[verify] %3d %-9s greedy %d of %d, best %.1f s of T %.0f%s%s\n", n, kindName(levelKindOfLocal(localOfLevel(n))), v.wins,
                        v.runs, v.best, v.T, eased, v.pass ? "" : "  FAILS");
            std::fflush(stdout);
        }
    };
    std::vector<std::thread> th;
    for (int j = 0; j < maxv(1, o.jobs); ++j) th.emplace_back(worker);
    for (auto& t : th) t.join();
    int passed = 0, eased = 0;
    std::string failed, easedList;
    for (size_t k = 0; k < levels.size(); ++k) {
        const VerifyOut& v = outs[k];
        passed += v.pass ? 1 : 0;
        if (!v.pass) failed += (failed.empty() ? "" : ",") + std::to_string(levels[k]);
        if (v.factor < 1.0f) {
            ++eased;
            easedList += (easedList.empty() ? "" : ",") + std::to_string(levels[k]);
            setBakedRow(levels[k], v.row);
        }
    }
    std::printf("[verify] %d of %d pass (%.0f s)%s%s\n", passed, int(levels.size()), nowSeconds() - t0, failed.empty() ? "" : "; failing: ",
                failed.c_str());
    if (eased) std::printf("[verify] made easier: %s\n", easedList.c_str());
    if (fix && o.out && !writeTable(o.out)) return 1;
    return passed == int(levels.size()) ? 0 : 1;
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
    if (o.out && !writeTable(o.out)) return 1;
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

// ENDLESS's stages built for many runs (the owner, 2026-11-28: the web app froze after stage 11): every seed, stage 1-30,
// one and two worlds reached; the slowest build is reported, and a run that never returns names its seed on stderr.
int cmdStageGen(const Opt& o) {
    double worst = 0;
    int worstSeed = 0, worstStage = 0, worstWorlds = 0;
    const double t0 = nowSeconds();
    for (int s = 1; s <= o.seeds; ++s) {
        for (int wr = 0; wr < 2; ++wr)
            for (int stage = 1; stage <= 30; ++stage) {
                const double a = nowSeconds();
                const LevelDef d = makeStage(u32(s) * 2654435761u, stage, wr);
                const double t = nowSeconds() - a;
                if (t > worst) worst = t, worstSeed = s, worstStage = stage, worstWorlds = wr + 1;
                (void)d;
            }
        if (s % 500 == 0) std::fprintf(stderr, "[stagegen] %d seeds\n", s), std::fflush(stderr);
    }
    std::printf("[stagegen] %d seeds x 30 stages x 2 in %.1f s; slowest %.1f ms (seed %d stage %d worlds %d)\n", o.seeds,
                nowSeconds() - t0, worst * 1000.0, worstSeed, worstStage, worstWorlds);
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
            LevelDef d = makeStage(o.seed * 1000 + u64(s), stage, o.worlds > 0 ? clampv(o.worlds - 1, 0, kWorlds - 1) : kWorlds - 1);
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
                ro.miss = o.miss;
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
        const LevelDef d = o.endless ? makeStage(o.seed, o.stage, o.worlds > 0 ? clampv(o.worlds - 1, 0, kWorlds - 1) : kWorlds - 1) : (o.u > 0 || o.h > 0) ? makeLevel(o.level, 0, &row) : makeLevel(o.level);
        describe(d);
        World w;
        w.init(d, o.seed);
        w.enemyScale = o.scale;
        w.missRate = o.miss;
        Bot bot;
        bot.reset(o.bot, d.seed);
        int erased = 0, converted = 0, fired = 0, snuffed = 0, hits[8] = {};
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
                if (ev.type == kEvFire) ++fired;
                if (ev.type == kEvGateDiv) snuffed += ev.b;
                if (ev.type == kEvHit && ev.b >= 0 && ev.b < 8) ++hits[ev.b];
            }
            if (w.tickCount % 60 == 0) {
                int low = 0, pools = 0;
                for (int i = 0; i < w.e.n; ++i) low += w.e.z[i] < 10.0f ? 1 : 0;
                for (const Pool& P : w.pools) pools += P.alive ? 1 : 0;
                std::printf("t %5.1f aim %5.2f tide %8lld shots %4d enemies %4d (low %3d) lowest %5.1f core %2d hp %lld/%lld deliv %lld canc %lld"
                            " | fired %d snuffed %d erased %d conv %d pools %d moves %d hits %d/%d/%d/%d/%d/%d\n",
                            w.time(), in.aimX, (long long)w.tide, w.s.n, w.e.n, low, w.lowestEnemyZ, w.core, (long long)w.m.hp,
                            (long long)w.m.hpMax, (long long)w.delivered, (long long)w.cancelled, fired, snuffed, erased, converted, pools,
                            w.m.moveCount, hits[0], hits[1], hits[2], hits[3], hits[4], hits[5]);
                w.lowestEnemyZ = 1e9f;
                erased = converted = fired = snuffed = 0;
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
    if (!std::strcmp(o.cmd, "verify")) return cmdVerify(o, false);
    if (!std::strcmp(o.cmd, "verifyfix")) return cmdVerify(o, true);
    if (!std::strcmp(o.cmd, "worth")) return cmdWorth(o);
    if (!std::strcmp(o.cmd, "endless")) return cmdEndless(o);
    if (!std::strcmp(o.cmd, "stagegen")) return cmdStageGen(o);
    if (!std::strcmp(o.cmd, "stagescales")) return cmdStageScales();
    if (!std::strcmp(o.cmd, "titantune")) return cmdTitanTune(o);
    std::fprintf(stderr, "unknown --sim %s\n", o.cmd);
    return 2;
}
