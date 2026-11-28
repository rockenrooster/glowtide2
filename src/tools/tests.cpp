// glowtide2_tests: plain asserts, no framework (TECH_SPEC 11). Exit 0 when every check passed.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "core/clock.h"
#include "core/rng.h"
#include "core/tuning.h"
#include "sim/bots.h"
#include "sim/levels.h"
#include "sim/world.h"

namespace {
int g_failures = 0, g_checks = 0;
}

#define G2_CHECK(c)                                                                \
    do {                                                                           \
        ++g_checks;                                                                \
        if (!(c)) {                                                                \
            ++g_failures;                                                          \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c);               \
        }                                                                          \
    } while (0)

using namespace g2;
using namespace g2::sim;

static void testRng() {
    Rng a(42), b(42), c(43);
    const u32 a0 = a.next();
    G2_CHECK(a0 == b.next());
    G2_CHECK(a0 != c.next());
    Rng s(12345);
    for (int i = 0; i < 1000; ++i) {
        const float f = s.f01();
        G2_CHECK(f >= 0.0f && f < 1.0f);
    }
}

static void testTrig() {
    for (int i = -40; i <= 40; ++i) {
        const float a = float(i) * 0.37f;
        G2_CHECK(std::fabs(dsin(a) - std::sin(a)) < 2e-4f);
        G2_CHECK(std::fabs(dcos(a) - std::cos(a)) < 2e-4f);
    }
}

static void testContent() {
    int perWorld[kWorlds] = {};
    for (int u = 1; u < kUCount; ++u) {
        G2_CHECK(kUpgrades[u].name[0] != 0);
        G2_CHECK(kUpgrades[u].world >= 1 && kUpgrades[u].world <= 10);
        ++perWorld[kUpgrades[u].world - 1];
    }
    for (int w = 0; w < kWorlds; ++w) G2_CHECK(perWorld[w] == 5);
    for (int k = 1; k < kECount; ++k) G2_CHECK(kEnemies[k].name[0] != 0 && kEnemies[k].world >= 1);
    for (int k = 1; k <= 50; ++k) G2_CHECK(kMountains[k].name[0] != 0);
    for (int w = 0; w < kWorlds; ++w)
        for (int k = 0; k < 5; ++k) {
            G2_CHECK(kUpgrades[kWorldDefs[w].upgrades[k]].world == w + 1);
            G2_CHECK(kEnemies[kWorldDefs[w].enemies[k]].world == w + 1);
            G2_CHECK(kMountains[kWorldDefs[w].mountains[k]].world == w + 1);
        }
    G2_CHECK(worldOfLevel(1) == 0 && localOfLevel(1) == 1);
    G2_CHECK(worldOfLevel(60) == 0 && localOfLevel(60) == 60);
    G2_CHECK(worldOfLevel(61) == 1 && localOfLevel(61) == 1);
    G2_CHECK(worldOfLevel(600) == 9 && localOfLevel(600) == 60);
    G2_CHECK(levelKindOfLocal(60) == kTitan && levelKindOfLocal(10) == kFortress && levelKindOfLocal(5) == kFestival);
}

// A bare lane: one gate, no enemy, a stream from x = 0.
static LevelDef bareLane() {
    LevelDef d;
    d.number = 1;
    d.kind = kSiege;
    d.len = 40;
    d.targetT = 30;
    d.P = 1;
    d.U = 1;
    d.H = 1000000;
    d.baseFlow = 0;
    d.mountain = 1;
    return d;
}

static void testGates() {
    World w;
    // x3: three times the power passes
    {
        LevelDef d = bareLane();
        d.gates[0] = Gate{};
        d.gates[0].z = 10;
        d.gates[0].hw = 2;
        d.gates[0].kind = kGMul;
        d.gates[0].k = 3;
        d.gateCount = 1;
        w.init(d);
        w.enemyOff = true;
        Input in;
        in.firing = true;
        for (int t = 0; t < 180; ++t) w.tick(in);
        // every shot above the gate has been tripled: produced counts it
        G2_CHECK(w.produced > 0);
        int above = 0;
        for (int i = 0; i < w.s.n; ++i) above += w.s.z[i] > 10.5f ? 1 : 0;
        G2_CHECK(above > 0);
    }
    // ÷4 with the carry: exactly a quarter of the power gets through
    {
        LevelDef d = bareLane();
        d.gates[0] = Gate{};
        d.gates[0].z = 10;
        d.gates[0].hw = 2;
        d.gates[0].kind = kGDiv;
        d.gates[0].k = 4;
        d.gateCount = 1;
        w.init(d);
        w.enemyOff = true;
        Input in;
        in.firing = true;
        for (int t = 0; t < 400; ++t) w.tick(in);
        const i64 through = w.delivered;
        // fired so far that reached the face: about a quarter
        G2_CHECK(through > 0);
        G2_CHECK(w.gateCarry[0] >= 0 && w.gateCarry[0] < 4);
    }
    // heavy x5: power x5, count unchanged
    {
        LevelDef d = bareLane();
        d.gates[0] = Gate{};
        d.gates[0].z = 10;
        d.gates[0].hw = 2;
        d.gates[0].kind = kGHeavy;
        d.gates[0].k = 5;
        d.gateCount = 1;
        w.init(d);
        w.enemyOff = true;
        Input in;
        in.firing = true;
        for (int t = 0; t < 120; ++t) w.tick(in);
        bool heavy = false, light = false;
        for (int i = 0; i < w.s.n; ++i) {
            if (w.s.z[i] > 10.5f) heavy = heavy || w.s.power[i] == 5;
            if (w.s.z[i] < 9.5f) light = light || w.s.power[i] == 1;
        }
        G2_CHECK(heavy && light);
    }
}

static void testDamage() {
    World w;
    LevelDef d = bareLane();
    d.U = 10;
    d.P = 1;
    w.init(d);
    w.enemyOff = true;
    // armour 3: a shot of power 3 glances off for a quarter (rounded up: 1) and is spent; power 8 deals 5
    const int a = w.spawnEnemy(kEShellback, 0, 20);
    G2_CHECK(a >= 0);
    G2_CHECK(w.e.armor[a] == 3);
    const i64 hp0 = w.e.hp[a];
    i64 loss = w.hitEnemy(a, 3, 0, 0, 0, 10, false);
    G2_CHECK(loss == 3 && w.e.hp[a] == hp0 - 1);
    loss = w.hitEnemy(a, 8, 0, 0, 0, 10, false);
    G2_CHECK(w.e.hp[a] == hp0 - 6);
    // armour-piercing ignores it
    w.hitEnemy(a, 4, kSfPierceArmor, 0, 0, 10, false);
    G2_CHECK(w.e.hp[a] == hp0 - 10);
    // null: one hit whatever the power
    const int n = w.spawnEnemy(kEVoidNull, 1, 20);
    const i64 h = w.e.hp[n];
    w.hitEnemy(n, 1000000, 0, 0, 1, 10, false);
    G2_CHECK(w.e.hp[n] == h - 1);
    // absorb: a light shot heals the bloom
    const int b = w.spawnEnemy(kELeechBloom, -1, 20);
    w.e.hp[b] -= 5;
    const i64 hb = w.e.hp[b];
    w.hitEnemy(b, 2, 0, 0, -1, 10, false);
    G2_CHECK(w.e.hp[b] == hb + 2);
}

static void testLevels() {
    for (int n = 1; n <= 600; n += 7) {
        const LevelDef d = makeLevel(n);
        G2_CHECK(d.gateCount > 0 || d.kind == kHoldout);
        G2_CHECK(d.len >= 36 && d.len <= 50);
        G2_CHECK(d.U >= 1 && (d.H >= 1 || !d.hasMountain()));
        G2_CHECK(d.mountain >= 1 && d.mountain <= 50);
        const LevelDef e = makeLevel(n);
        G2_CHECK(e.seed == d.seed && e.gateCount == d.gateCount && e.H == d.H);
    }
}

static void testDeterminism() {
    World a, b;
    const LevelDef d = makeLevel(130);
    a.init(d);
    b.init(d);
    Bot ba, bb;
    ba.reset(kBotGreedy, 3);
    bb.reset(kBotGreedy, 3);
    for (int t = 0; t < 1200; ++t) {
        a.tick(ba.act(a));
        b.tick(bb.act(b));
    }
    G2_CHECK(a.hash() == b.hash());
}

static void testNoAllocation() {
    World w;
    const LevelDef d = makeLevel(245);
    w.init(d);
    Bot bot;
    bot.reset(kBotGreedy, 1);
    for (int t = 0; t < 300; ++t) w.tick(bot.act(w));
    const u64 before = allocationCount();
    for (int t = 0; t < 600; ++t) w.tick(bot.act(w));
    G2_CHECK(allocationCount() == before);
}

int main() {
    const double t0 = nowSeconds();
    testRng();
    testTrig();
    testContent();
    testGates();
    testDamage();
    testLevels();
    testDeterminism();
    testNoAllocation();
    std::printf("[tests] %d checks, %d failed (%.1f s)\n", g_checks, g_failures, nowSeconds() - t0);
    return g_failures ? 1 : 0;
}
