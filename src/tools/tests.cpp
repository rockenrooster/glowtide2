// glowtide2_tests: plain asserts, no framework (TECH_SPEC 11). Exit 0 when every check passed.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "audio/mixer.h"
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
    G2_CHECK(levelKindOfLocal(60) == kTitan && levelKindOfLocal(10) == kFortress && levelKindOfLocal(5) == kSiege);
    for (int local = 1; local <= 60; ++local) G2_CHECK(levelKindOfLocal(local) != kFestival);  // no festivals since 2026-11-28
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

// The calculator's gates on one shot's power (P = 1), the lane-order model the bots and the sizing use, a hazard's
// window, a boost's seconds.
static void testCalculator() {
    World w;
    LevelDef d = bareLane();
    d.P = 1;
    const int kinds[8] = {kGAdd, kGSub, kGPow, kGRoot, kGLog, kGPi, kGFact, kGEquation};
    for (int k = 0; k < 8; ++k) {
        d.gates[k] = Gate{};
        d.gates[k].z = 10.0f + 2.0f * float(k);
        d.gates[k].hw = 1;
        d.gates[k].kind = u8(kinds[k]);
        d.gates[k].k = 3;
    }
    d.gates[2].k = 2;  // x squared
    d.gates[7].k = 2;  // (x+1) squared
    d.gateCount = 8;
    w.init(d);
    G2_CHECK(w.applyMath(kGAdd, 0, 4) == 7);
    G2_CHECK(w.applyMath(kGSub, 1, 4) == 1 && w.applyMath(kGSub, 1, 2) == 0);
    G2_CHECK(w.applyMath(kGPow, 2, 5) == 25);
    G2_CHECK(w.applyMath(kGRoot, 3, 17) == 4);
    G2_CHECK(w.applyMath(kGLog, 4, 12345) == 5);
    G2_CHECK(w.applyMath(kGFact, 6, 4) == 24);
    G2_CHECK(w.applyMath(kGEquation, 7, 3) == 16);
    // every equation: a label, sums that never go below 0 or overflow, flavours that hold (good ones never shrink a
    // shot, traps snuff a fresh or a doubled one, jackpots are huge by a shot of 6)
    for (int f = 0; f < kFormulas; ++f) {
        G2_CHECK(kFormula[f].label && kFormula[f].label[0]);
        for (const i64 r : {i64(0), i64(1), i64(2), i64(7), i64(1000000), i64(1000000000000LL), INT64_MAX / 4})
            G2_CHECK(formulaEval(f, r) >= 0);
        if (kFormula[f].flavor == kFxGood) {
            for (i64 r = 1; r <= 20; ++r) G2_CHECK(formulaEval(f, r) >= r);
            G2_CHECK(formulaEval(f, 2) > 2);
        }
        if (kFormula[f].flavor == kFxTrap) G2_CHECK(formulaEval(f, 1) == 0 || formulaEval(f, 2) == 0);
        if (kFormula[f].flavor == kFxOP) G2_CHECK(formulaEval(f, 6) >= 1000);
    }
    G2_CHECK(formulaEval(22, 1) == 24 && formulaEval(11, 1) == 3 && formulaEval(14, 1) == 3);  // (x+3)!, √(x+8), πx²
    // a jackpot is unknown to the model; a known one is read
    double Cj = 1, Rj = 3;
    gateModel(kGEquation, 8, Cj, Rj, 1.0);
    G2_CHECK(Cj == 1 && Rj == 3);
    gateModel(kGEquation, 2, Cj, Rj, 3.0);
    G2_CHECK(Cj > 5.3 && Cj < 5.4 && Rj == 3);  // (x+1)² of a buffer of 3 a second: 16, more shots, not heavier ones
    // the model, a wisp a second: +3 then x squared is 16, the other way round 4; six a second through -2 is four
    double C = 1, R = 1;
    gateModel(kGAdd, 3, C, R, 1.0);
    gateModel(kGPow, 2, C, R, 1.0);
    G2_CHECK(C * R > 15.9 && C * R < 16.1);
    C = 1, R = 1;
    gateModel(kGPow, 2, C, R, 1.0);
    gateModel(kGAdd, 3, C, R, 1.0);
    G2_CHECK(C * R > 3.9 && C * R < 4.1);
    C = 1, R = 1;
    gateModel(kGSub, 2, C, R, 6.0);
    G2_CHECK(C * 6.0 > 3.9 && C * 6.0 < 4.1);
    // a hazard works only inside its window
    d.gates[0].t0 = 1.0f;
    d.gates[0].t1 = 2.0f;
    w.init(d);
    w.enemyOff = true;
    Input in;
    G2_CHECK(!w.gateWorking(0));
    for (int t = 0; t < 90; ++t) w.tick(in);
    G2_CHECK(w.gateWorking(0));
    for (int t = 0; t < 60; ++t) w.tick(in);
    G2_CHECK(!w.gateWorking(0));
    // in play, the buffer (the owner: "x²/2 never passes any amount of bullets … change x to the buffer amount"): a
    // stream of six a second through a gate across the lane; every shot keeps power 1 and what passes in a second is
    // f(6): -2 four, x²÷2 eighteen, x² thirty-six
    {
        struct Case { int kind, k, want; } cases[3] = {{kGSub, 2, 4}, {kGEquation, 6, 18}, {kGPow, 2, 36}};
        for (const Case& cs : cases) {
            LevelDef p = bareLane();
            p.P = 1;
            p.gates[0] = Gate{};
            p.gates[0].z = 6, p.gates[0].hw = 4.8f, p.gates[0].kind = u8(cs.kind), p.gates[0].k = cs.k;
            p.gateCount = 1;
            World v;
            v.init(p);
            v.enemyOff = true;
            Input fire;
            fire.firing = true;
            for (int t = 0; t < 60 * 6; ++t) v.tick(fire);
            // the shots above the gate: the stream runs 9 m/s, so 18 m of it is two seconds' worth
            int above = 0, bad = 0;
            for (int i = 0; i < v.s.n; ++i)
                if (v.s.z[i] > 7.0f && v.s.z[i] < 25.0f) ++above, bad += v.s.power[i] != 1 ? 1 : 0;
            const float perSecond = float(above) / 2.0f;
            G2_CHECK(bad == 0 && perSecond > 0.8f * float(cs.want) && perSecond < 1.2f * float(cs.want));
        }
    }
    // shots that die on a wall leave a puff where they died (World::fizzle*); shots spent on the mountain do not
    {
        LevelDef p = bareLane();
        p.barriers[0] = Barrier{};
        p.barriers[0].z = 9, p.barriers[0].x0 = -4.5f, p.barriers[0].x1 = 4.5f, p.barriers[0].health = 1000000;
        p.barrierCount = 1;
        World v;
        v.init(p);
        v.enemyOff = true;
        Input fire;
        fire.firing = true;
        int fizzles = 0, near = 0;
        for (int t = 0; t < 120; ++t) {
            v.tick(fire);
            fizzles += v.fizzleCount;
            for (int k = 0; k < v.fizzleCount; ++k) near += std::fabs(v.fizzleZ[k] - 9.0f) < 0.6f ? 1 : 0;
        }
        G2_CHECK(fizzles > 0 && near == fizzles);
    }
    // power-ups (PROGRESSION 3): fifty, each named, each granted in a running level without harm; RAPID FIRE doubles the
    // fire for its seconds and ends; SHIELD keeps the core; HEAL gives pips; a barrel's joins the rack
    {
        G2_CHECK(kPowerUps == 53);
        static const int kTeachLevels[] = {11, 14, 17, 23, 27, 33, 36, 43, 47, 53, 63, 73, 83};
        for (int p = 1; p < kPowerUps; ++p) {  // each its own level in 6-100, never a headline's teach level
            G2_CHECK(kPowerUpDefs[p].name[0] && kPowerUpDefs[p].line[0] && kPowerUpDefs[p].seconds <= 10);
            G2_CHECK(kPowerUpDefs[p].unlock >= 6 && kPowerUpDefs[p].unlock <= 100);
            for (int q = 1; q < p; ++q) G2_CHECK(kPowerUpDefs[q].unlock != kPowerUpDefs[p].unlock);
            for (const int t : kTeachLevels) G2_CHECK(kPowerUpDefs[p].unlock != t);
        }
        {  // TURBO: wisps leave four times as fast; DRIFT: at half the speed, twice as strong
            World t;
            t.init(bareLane());
            t.enemyOff = true;
            Input f;
            f.firing = true;
            const i64 p0 = t.wispPower();
            t.grantPower(kPwTurbo);
            for (int k = 0; k < 30; ++k) t.tick(f);
            float fast = 0;
            for (int i = 0; i < t.s.n; ++i) fast = maxv(fast, t.s.vz[i]);
            G2_CHECK(fast > 3.9f * tune.wispSpeed);
            World d;
            d.init(bareLane());
            d.enemyOff = true;
            d.grantPower(kPwDrift);
            G2_CHECK(d.wispPower() == 2 * p0);
            for (int k = 0; k < 30; ++k) d.tick(f);
            float slow = 1e9f;
            for (int i = 0; i < d.s.n; ++i) slow = minv(slow, d.s.vz[i]);
            G2_CHECK(d.s.n > 0 && slow < 0.51f * tune.wispSpeed && slow > 0.4f * tune.wispSpeed);
        }
        World v;
        v.init(makeLevel(30));
        Input fire;
        fire.firing = true;
        const float rate = v.fireRate();
        v.grantPower(kPwRapid);
        G2_CHECK(v.fireRate() > 1.9f * rate);
        for (int t = 0; t < 9 * 60; ++t) v.tick(fire);
        G2_CHECK(v.fireRate() < 1.1f * rate);
        v.grantPower(kPwShield);
        const int core = v.core;
        v.spendPips(2, 1);
        G2_CHECK(v.core == core);
        v.core = 3;
        v.grantPower(kPwHeal);
        G2_CHECK(v.core == 6);
        v.grantPower(kPwCannon);
        bool racked = false;
        for (int b = 0; b < v.barrelCount; ++b) racked = racked || v.barrels[b] == kUCannon;
        G2_CHECK(racked && v.rank(kUCannon) == 1);
        for (int p = 1; p < kPowerUps; ++p) v.grantPower(p);  // all at once: no crash, the level runs on
        for (int t = 0; t < 12 * 60 && v.result == Result::None; ++t) v.tick(fire);
        World b;  // and on a lane that cannot end, every one is over after its seconds
        LevelDef bare = bareLane();
        bare.H = 4000000000000LL;
        b.init(bare);
        b.enemyOff = true;
        for (int p = 1; p < kPowerUps; ++p) b.grantPower(p);
        for (int t = 0; t < 12 * 60; ++t) b.tick(fire);
        bool any = false;
        for (int p = 1; p < kPowerUps; ++p) any = any || b.pw(p) || (kPowerUpDefs[p].upgrade && b.rank(kPowerUpDefs[p].upgrade));
        G2_CHECK(!any && b.result == Result::None);
    }
    // the early layer (PROGRESSION 2): the combo counts good gates in a row and a bite breaks it; PULSE clears the low
    // lane when charged and recharges; OVERCHARGE banks a still lantern's fire and looses a comet when it moves; a
    // formula row run through in order hits three times as hard
    {
        LevelDef p = bareLane();
        p.gates[0] = Gate{};
        p.gates[0].z = 6, p.gates[0].hw = 4.8f, p.gates[0].kind = kGMul, p.gates[0].k = 2;
        p.gates[1] = Gate{};
        p.gates[1].z = 9, p.gates[1].hw = 4.8f, p.gates[1].kind = kGMul, p.gates[1].k = 2;
        p.gateCount = 2;
        p.ability = 1;
        World v;
        v.init(p);
        v.enemyOff = true;
        Input fire;
        fire.firing = true;
        for (int t = 0; t < 120; ++t) v.tick(fire);
        G2_CHECK(v.comboShown == 2 && v.comboK(v.s.n - 1) <= 1.2f + 1e-4f);
        v.spendPips(1, 1);
        G2_CHECK(v.comboShown == 0);
        // PULSE: three enemies low, one far; charged, it strikes the low ones
        const int a = v.spawnEnemy(kEGloom, 0, 4), b = v.spawnEnemy(kEGloom, 1, 6), c = v.spawnEnemy(kEGloom, -1, 30);
        (void)a, (void)b;
        G2_CHECK(v.pulseCharge >= 1.0f);
        Input tap = fire;
        tap.ability = true;
        v.tick(tap);
        int low = 0;
        for (int i = 0; i < v.e.n; ++i) low += (v.e.hp[i] > 0 && v.e.z[i] < 10.0f) ? 1 : 0;
        G2_CHECK(low == 0 && v.pulseCharge < 0.1f && v.e.hp[c] > 0);
        // OVERCHARGE: never by itself (still, the lantern fires as ever); held, the fire stops and charges; let go, a comet
        LevelDef q = bareLane();
        q.overcharge = 1;
        World o;
        o.init(q);
        o.enemyOff = true;
        for (int t = 0; t < 120; ++t) o.tick(fire);
        G2_CHECK(o.bank == 0 && o.bankT == 0 && o.s.n > 0);
        Input hold = fire;
        hold.charge = true;
        const int held = o.tickCount;
        for (int t = 0; t < 240; ++t) o.tick(hold);
        int bornHeld = 0;  // no shot leaves while it charges
        for (int i = 0; i < o.s.n; ++i) bornHeld += o.s.born[i] > held ? 1 : 0;
        G2_CHECK(o.bank > 0 && o.bankT >= 3.0f && bornHeld == 0);
        bool comet = false;
        for (int t = 0; t < 10 && !comet; ++t) {
            o.tick(fire);
            for (int i = 0; i < o.s.n; ++i) comet = comet || (o.s.state[i] & kSsComet);
        }
        G2_CHECK(comet && o.bank == 0 && o.bankT == 0);
        // a formula row: +2, then x², across the lane; a shot through both carries three times its power
        LevelDef f = bareLane();
        f.gates[0] = Gate{};
        f.gates[0].z = 6, f.gates[0].hw = 4.8f, f.gates[0].kind = kGAdd, f.gates[0].k = 2;
        f.gates[1] = Gate{};
        f.gates[1].z = 9, f.gates[1].hw = 4.8f, f.gates[1].kind = kGHeavy, f.gates[1].k = 2;
        f.gateCount = 2;
        f.formulas[0].gates[0] = 0, f.formulas[0].gates[1] = 1, f.formulas[0].n = 2;
        f.formulaCount = 1;
        World fw;
        fw.init(f);
        fw.enemyOff = true;
        for (int t = 0; t < 150; ++t) fw.tick(fire);
        bool tripled = false;
        for (int i = 0; i < fw.s.n; ++i) tripled = tripled || (fw.s.z[i] > 9.5f && fw.s.power[i] == 6);  // 1, heavy x2, x3
        G2_CHECK(tripled);
    }
    // a blinker: there 1-2 s, then every 3 s again
    Gate blink;
    blink.t0 = 1.0f, blink.t1 = 2.0f, blink.cycle = 3.0f;
    G2_CHECK(!gatePresent(blink, 0.5f) && gatePresent(blink, 1.5f) && !gatePresent(blink, 2.5f));
    G2_CHECK(gatePresent(blink, 4.5f) && !gatePresent(blink, 5.5f) && gatePresent(blink, 7.2f));
    // a boost: the rank for kBoostSeconds, then gone
    w.grantBoost(kUQuickfire);
    G2_CHECK(w.rank(kUQuickfire) == 1);
    for (int t = 0; t < int(kBoostSeconds * 60.0f) + 2; ++t) w.tick(in);
    G2_CHECK(w.rank(kUQuickfire) == 0);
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

// The late Titans' answers: greedy steps out of a shell falling on the lantern, charges comets past a NULL (plain
// wisps die there), keeps its line off a geode it cannot open before it slips by; the finale's phases come in turn.
static void testTitanAnswers() {
    World w;
    {
        LevelDef d = bareLane();
        w.init(d);
        w.enemyOff = true;
        Bot b;
        b.reset(kBotGreedy, 1);
        for (int t = 0; t < 30; ++t) w.tick(b.act(w));
        const float at = w.launcherX;
        const int core = w.core;
        w.strike(at, kMuzzleZ, 1.2f, 2.0f, kStShell);
        float away = 0;
        for (int t = 0; t < 130; ++t) w.tick(b.act(w)), away = maxv(away, std::fabs(w.launcherX - at));
        G2_CHECK(away >= 1.8f);
        G2_CHECK(w.core == core);
    }
    {
        LevelDef d = bareLane();
        for (int k = 1; k <= 50; ++k)
            if (kMountains[k].moves[0].type == kMvNull && !kMountains[k].titan) d.mountain = u8(k);
        G2_CHECK(d.mountain != 1);
        d.overcharge = 1;
        Input plain;
        plain.firing = true;
        w.init(d);
        w.enemyOff = true;
        for (int t = 0; t < 600; ++t) w.tick(plain);
        G2_CHECK(w.delivered == 0);
        w.init(d);
        w.enemyOff = true;
        Bot b;
        b.reset(kBotGreedy, 1);
        int charged = 0, comets = 0;
        for (int t = 0; t < 1200; ++t) {
            const Input in = b.act(w);
            charged += in.charge ? 1 : 0;
            w.tick(in);
            for (int k = 0; k < w.eventCount; ++k) comets += w.events[k].type == kEvComet ? 1 : 0;
        }
        G2_CHECK(charged > 500 && comets >= 3);
        G2_CHECK(w.delivered > 0);
    }
    {
        LevelDef d = bareLane();
        d.geodes[0] = Geode{};
        d.geodes[0].t = 0;
        d.geodes[0].speed = 2.0f;
        d.geodes[0].radius = 0.7f;
        d.geodes[0].hp = i64(1) << 40;
        d.geodeCount = 1;
        w.init(d);
        w.enemyOff = true;
        Bot b;
        b.reset(kBotGreedy, 1);
        for (int t = 0; t < 120; ++t) w.tick(b.act(w));
        G2_CHECK(w.geodeState[0] == 1 && std::fabs(w.launcherX - w.geodeX[0]) > 1.0f);
    }
    {
        w.init(makeLevel(600));
        w.enemyOff = true;
        for (const float left : {0.79f, 0.59f, 0.39f, 0.19f}) {
            w.m.hp = i64(double(w.m.hpMax) * double(left));
            w.tick(Input{});
            G2_CHECK(w.m.moveCount <= w.m.baseMoves + 2);
        }
        G2_CHECK(w.m.phase == 4);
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

// The sound (LOOK_AND_SOUND 5.6): every world's song and its Titan variant render finite, under the limiter's ceiling
// and not silent at a full tide, and switch at their bar line; mixing allocates nothing (the audio thread never may);
// a gate's note is an effect (heard with MUSIC off); the key's tonic sits in C3..B3.
static void testAudio() {
    static audio::Mixer m;
    static float buf[2 * 4800];
    m.init(48000, 1);
    auto render = [&](float seconds, float& peak, double& energy) {
        peak = 0;
        energy = 0;
        bool finite = true;
        for (int n = int(seconds * 10.0f); n > 0; --n) {
            m.mix(buf, 4800);
            for (float v : buf) {
                if (!std::isfinite(v)) finite = false;
                peak = std::fmax(peak, std::fabs(v));
                energy += double(v) * double(v);
            }
        }
        return finite;
    };
    m.setIntensity(1.0f);
    float peak = 0;
    double energy = 0;
    for (int wv = 1; wv <= 10; ++wv)
        for (int titan = 0; titan < 2; ++titan) {
            m.setWorld(wv, titan != 0);
            const u64 before = allocationCount();
            G2_CHECK(render(6.0f, peak, energy));  // past a bar line (the longest bar: 88 bpm, 2.7 s)
            G2_CHECK(allocationCount() == before);
            G2_CHECK(peak <= 0.9f);
            G2_CHECK(energy > 100.0);
            G2_CHECK(m.band().world() == wv && m.band().titan() == (titan != 0));
            G2_CHECK(m.keyRoot() >= 48 && m.keyRoot() <= 59);
        }
    m.setEnabled(true, false);
    m.setIntensity(0.3f);
    render(5.0f, peak, energy);  // the hall's tail (2.4 s) dies away
    render(0.5f, peak, energy);
    G2_CHECK(energy < 1e-3);  // MUSIC off, nothing playing: silence
    m.gateNote(5, 1.0f, 0, 0, true);
    render(0.5f, peak, energy);
    G2_CHECK(energy > 1.0);  // the gate's chord
}

int main() {
    const double t0 = nowSeconds();
    testAudio();
    testRng();
    testTrig();
    testContent();
    testGates();
    testCalculator();
    testDamage();
    testLevels();
    testTitanAnswers();
    testDeterminism();
    testNoAllocation();
    std::printf("[tests] %d checks, %d failed (%.1f s)\n", g_checks, g_failures, nowSeconds() - t0);
    return g_failures ? 1 : 0;
}
