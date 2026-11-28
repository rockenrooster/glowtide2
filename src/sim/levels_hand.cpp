// Hand-made levels (GAME_DESIGN 7.2; VARIETY_DESIGN 10.1, 10.3): the smallest lane that shows a new thing.
#include "sim/level_build.h"

namespace g2::sim {

LevelDef introLevel(int index) {
    LevelDef L;
    L.index = index;
    L.seed = defaultSeed(index);
    L.world = worldFor(index);
    L.targetT = targetTime(index);
    L.fight = fightFor(index);
    L.hardness = hardnessFor(index);
    switch (index) {
        case 1:
            L.len = 30;
            addRow(L, 12, kPatHand);
            addGate(L, mulGate(0, 1.8f, 12, 2, 0));
            L.spireHealth = 66;  // wins in about 6 s (GAME_DESIGN 8: 6 to 10 s) with shots from the barrel tip
            break;
        case 2:
            L.len = 30;
            addRow(L, 10, kPatHand);
            addGate(L, mulGate(-2.5f, 1.8f, 10, 2, 0));
            addGate(L, mulGate(2.5f, 1.8f, 10, 3, 0));
            addEmitter(L, 0);
            break;
        case 3:
            L.len = 36;
            addRow(L, 9, kPatHand);
            addRow(L, 17, kPatHand);
            addGate(L, mulGate(0, 1.8f, 9, 2, 0));
            addGate(L, mulGate(0, 1.5f, 17, 3, 1));
            addEmitter(L, 2);
            break;
        case 4: {
            L.len = 36;
            addRow(L, 9, kPatHand);
            addRow(L, 17, kPatHand);
            addGate(L, mulGate(-2.7f, 1.5f, 9, 3, 0));
            addGate(L, divGate(2.7f, 1.5f, 9, 2, 0));
            Gate s = mulGate(0, 1.6f, 17, 2, 1);
            s.slides = 1;
            s.amp = 3.0f;
            s.period = 4.0f;
            addGate(L, s);
            addEmitter(L, 2);
            break;
        }
        case 6: {
            // The first geode: one plain LANTERN down the open side of a two-gate lane, while the enemy comes down the
            // gates' side (VARIETY_DESIGN 10.1). Hint: CRACK A GEODE TO GAIN ITS BOON.
            L.len = 32;
            L.world = 1;
            addRow(L, 9, kPatHand);
            addRow(L, 17, kPatHand);
            addGate(L, mulGate(-2.2f, 1.8f, 9, 2, 0));
            addGate(L, mulGate(-2.0f, 1.5f, 17, 3, 1));
            addEmitter(L, -1.6f);
            addTwist(L, kTwistSurge, kTrigTime, 0.6f);
            Geode g;
            g.x = 2.6f;
            g.t = 0.15f * L.targetT;
            g.speed = 1.4f;
            g.boon = kBoonLantern;
            g.hpSeconds = 2.5f;
            L.geodes[L.geodeCount++] = g;
            break;
        }
        case 11: {
            // The first shield: a LANTERN behind a plate down the quiet side. The best line is on the right; the left
            // doubles three times, so the stream that reaches the geode is strong enough to break the plate early.
            // Hint: BREAK ITS SHIELD FIRST.
            L.len = 34;
            L.world = 2;
            addRow(L, 8, kPatHand);
            addRow(L, 15, kPatHand);
            addRow(L, 22, kPatHand);
            addGate(L, mulGate(-2.4f, 1.8f, 8, 2, 0));
            addGate(L, mulGate(2.4f, 1.5f, 8, 3, 0));
            addGate(L, mulGate(2.4f, 1.5f, 15, 3, 1));
            addGate(L, mulGate(-2.4f, 1.5f, 15, 2, 1));
            addGate(L, mulGate(2.2f, 1.3f, 22, 4, 2));
            addGate(L, mulGate(-2.4f, 1.4f, 22, 2, 2));
            addEmitter(L, -2.0f);
            addEmitter(L, 2.0f);
            addTwist(L, kTwistSurge, kTrigTime, 0.4f);
            addTwist(L, kTwistSurge, kTrigTime, 0.75f);
            Geode g;
            g.x = -2.6f;
            g.t = 0.07f * L.targetT;
            g.speed = 1.3f;
            g.boon = kBoonLantern;
            g.hpSeconds = 1.0f;
            g.shieldSeconds = 2.0f;
            L.geodes[L.geodeCount++] = g;
            break;
        }
        case 15: {
            // The first festival: no enemy, rich gates, twelve small geodes falling over twenty seconds. Hint: NOTHING CAN
            // GO WRONG HERE.
            L.kind = kFestival;
            L.targetT = tune.festivalSeconds;
            L.len = 32;
            addRow(L, 9, kPatHand);
            addRow(L, 16, kPatHand);
            addRow(L, 23, kPatHand);
            addGate(L, mulGate(-2.6f, 1.7f, 9, 2, 0));
            addGate(L, mulGate(2.6f, 1.6f, 9, 3, 0));
            addGate(L, mulGate(0, 1.8f, 16, 3, 1));
            addGate(L, mulGate(-2.6f, 1.6f, 23, 2, 2));
            addGate(L, mulGate(2.6f, 1.5f, 23, 4, 2));
            static const u8 boons[12] = {kBoonLantern, kBoonQuicken, kBoonBright, kBoonQuicken, kBoonLantern, kBoonBright,
                                         kBoonQuicken, kBoonComet, kBoonComet, kBoonComet, kBoonComet, kBoonComet};
            static const float xs[12] = {-3.0f, 1.0f, 3.2f, -1.2f, 2.2f, -3.4f, 0.0f, 3.0f, -2.2f, 1.6f, -0.6f, 2.8f};
            for (int k = 0; k < 12; ++k) {
                Geode g;
                g.x = xs[k];
                g.t = 1.0f + 1.3f * float(k);
                g.speed = 2.2f;
                g.radius = 0.6f;
                g.hpSeconds = 0.7f;
                g.boon = boons[k];
                L.geodes[L.geodeCount++] = g;
            }
            break;
        }
        case 22: {
            // The first holdout (VARIETY_DESIGN 10.1 put it on 21, right after a boss: kindFor moved it one on): no spire, a dark gate the enemy pours from; keep them off the lantern until dawn. Plain gates
            // so the night is the new thing. Hint: KEEP THEM OFF YOUR LANTERN UNTIL DAWN.
            L.kind = kHoldout;
            L.len = 34;
            addRow(L, 9, kPatHand);
            addRow(L, 16, kPatHand);
            addRow(L, 23, kPatHand);
            // A halving gate in the middle: a stream that stays put up the middle cannot hold the night.
            addGate(L, mulGate(-2.6f, 1.6f, 9, 2, 0));
            addGate(L, divGate(0.6f, 1.2f, 9, 2, 0));
            addGate(L, mulGate(3.4f, 1.2f, 9, 3, 0));
            addGate(L, mulGate(-2.4f, 1.6f, 16, 3, 1));
            addGate(L, mulGate(2.6f, 1.5f, 16, 2, 1));
            addGate(L, mulGate(-1.0f, 1.6f, 23, 3, 2));
            addEmitter(L, -2.0f);
            addEmitter(L, 2.0f);
            break;
        }
        case 32: {
            // The first colossus (on 32, not 31: see 22): a giant gloom walks down the lane; bring it down before it arrives. The nearer it gets,
            // the fewer gates lie between it and the lantern. Hint: BRING IT DOWN BEFORE IT ARRIVES.
            L.kind = kColossus;
            L.len = 36;
            addRow(L, 9, kPatHand);
            addRow(L, 16, kPatHand);
            addRow(L, 23, kPatHand);
            addGate(L, mulGate(0, 1.8f, 9, 3, 0));
            addGate(L, mulGate(-2.6f, 1.6f, 16, 2, 1));
            addGate(L, mulGate(2.6f, 1.5f, 16, 3, 1));
            addGate(L, mulGate(0, 1.8f, 23, 2, 2));
            addEmitter(L, -2.0f);
            addEmitter(L, 2.0f);
            break;
        }
        case 42: {
            // The first twins (on 42, not 41: see 22): two spires, each with its own emitter that stops when it falls; a stream on a fallen spire's
            // side is wasted, so it must cross over. Hint: BOTH MUST FALL.
            L.kind = kTwins;
            L.len = 36;
            addRow(L, 9, kPatHand);
            addRow(L, 16, kPatHand);
            addRow(L, 23, kPatHand);
            addGate(L, mulGate(-2.6f, 1.6f, 9, 2, 0));
            addGate(L, mulGate(2.6f, 1.6f, 9, 2, 0));
            addGate(L, mulGate(0, 1.8f, 16, 3, 1));
            addGate(L, mulGate(-2.6f, 1.5f, 23, 3, 2));
            addGate(L, mulGate(2.6f, 1.5f, 23, 3, 2));
            addEmitter(L, -tune.twinX);
            addEmitter(L, tune.twinX);
            L.emitters[1].group = 1;
            break;
        }
        case 16: {
            // The first hopper: a x4 jumping across the middle row, its ghost frame where it will land; plain gates below
            // and above it, and nothing else new. Hint: IT JUMPS: WATCH THE GHOST.
            L.len = 34;
            addRow(L, 9, kPatHand);
            addRow(L, 17, kPatHand);
            addRow(L, 25, kPatHand);
            addGate(L, mulGate(-2.6f, 1.6f, 9, 2, 0));
            addGate(L, mulGate(2.6f, 1.4f, 9, 3, 0));
            Gate h = mulGate(0, 1.5f, 17, 4, 1);
            h.slides = kGateHop;
            h.amp = 2.3f;
            h.period = 2.0f;
            addGate(L, h);
            addGate(L, mulGate(-2.4f, 1.5f, 25, 2, 2));
            addGate(L, mulGate(2.4f, 1.5f, 25, 2, 2));
            addEmitter(L, -2.0f);
            addEmitter(L, 2.0f);
            break;  // no geode: one new thing (a geode here sat in some stream's spill, so it was no choice)
        }
        case 38: {
            // The first breathing gates: a x3 in the middle that breathes, a trap, then a breathing x4 beside a plain x2;
            // the enemy pulses.
            L.len = 38;
            L.plan = kPlanPulse;
            addRow(L, 9, kPatHand);
            addRow(L, 16, kPatHand);
            addRow(L, 23, kPatHand);
            addRow(L, 30, kPatHand);
            Gate a = mulGate(0, 1.6f, 9, 3, 0);
            a.breath = 4.0f;
            addGate(L, a);
            addGate(L, mulGate(-2.6f, 1.5f, 16, 3, 1));
            addGate(L, divGate(2.6f, 1.5f, 16, 2, 1));
            Gate b = mulGate(-1.8f, 1.5f, 23, 4, 2);
            b.breath = 3.5f;
            b.phase = 0.5f;
            addGate(L, b);
            addGate(L, mulGate(3.4f, 1.2f, 23, 2, 2));
            addGate(L, mulGate(-2.4f, 1.5f, 30, 2, 3));
            addGate(L, mulGate(2.4f, 1.4f, 30, 3, 3));
            addEmitter(L, -2.5f);
            addEmitter(L, 0);
            addEmitter(L, 2.5f);
            break;  // no geode: one new thing (a KINDLE down the right was cracked by the flood's spill as often as not)
        }
        case 23: {
            // The first WARD: the enemy comes close down the middle. The right holds a x5 behind a wall but halves at the
            // top, so the best line is on the left; a BRIGHT comes down the right (a detour), then a WARD down the middle
            // when the line is at its lowest.
            L.len = 40;
            L.world = 3;
            addRow(L, 9, kPatHand);
            addRow(L, 16, kPatHand);
            addRow(L, 23, kPatHand);
            addRow(L, 30, kPatHand);
            addGate(L, mulGate(-2.6f, 1.6f, 9, 2, 0));
            addGate(L, mulGate(2.6f, 1.6f, 9, 3, 0));
            addGate(L, mulGate(2.6f, 1.5f, 18, 5, 1));
            addGate(L, mulGate(-2.6f, 1.5f, 16, 2, 1));
            L.barriers[L.barrierCount++] = {1.0f, 4.2f, 16.0f, 60};
            addGate(L, mulGate(0, 1.6f, 23, 3, 2));
            addGate(L, mulGate(-2.4f, 1.4f, 30, 4, 3));
            addGate(L, divGate(2.4f, 1.4f, 30, 2, 3));
            addEmitter(L, -1.5f);
            addEmitter(L, 0);
            addEmitter(L, 1.5f);
            addTwist(L, kTwistSurge, kTrigTime, 0.35f);
            addTwist(L, kTwistSurge, kTrigTime, 0.55f);
            L.fight = fightFor(index) + 0.05f;  // the enemy gets close here on purpose
            Geode b;
            b.x = 2.9f;  // a detour: the best line is on the left
            b.t = 0.12f * L.targetT;
            b.speed = 1.5f;
            b.boon = kBoonBright;
            b.hpSeconds = 2.5f;
            L.geodes[L.geodeCount++] = b;
            Geode w;
            w.x = 0;
            w.t = 0.5f * L.targetT;
            w.speed = 1.8f;
            w.boon = kBoonWard;
            w.hpSeconds = 1.7f;
            L.geodes[L.geodeCount++] = w;
            break;
        }
        default: {  // 5
            L.len = 34;
            addRow(L, 8, kPatHand);
            addRow(L, 15, kPatHand);
            addRow(L, 22, kPatHand);
            addGate(L, mulGate(0, 1.8f, 8, 2, 0));
            addGate(L, mulGate(-2.6f, 1.5f, 15, 2, 1));
            addGate(L, mulGate(2.6f, 1.5f, 15, 4, 1));
            L.barriers[L.barrierCount++] = {1.0f, 4.2f, 13.0f, 40};
            addGate(L, mulGate(0, 1.2f, 22, 2, 2));
            L.bumpers[L.bumperCount++] = {-3.1f, 22.0f, 0.7f};
            L.bumpers[L.bumperCount++] = {3.1f, 22.0f, 0.7f};
            addEmitter(L, -2);
            addEmitter(L, 2);
            addTwist(L, kTwistSurge, kTrigGoal, 0.5f);
            break;
        }
    }
    applyEnemyDefaults(L);
    if (index >= 23) {  // SECOND WIND from level 23 on (VARIETY_DESIGN 10.1)
        Rng r(L.seed, 9);
        addTwists(L, r);
    }
    return L;
}

}  // namespace g2::sim
