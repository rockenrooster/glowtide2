// The enemy (GD 8, CT 3): spawning, the base flow and waves, the verbs, effects over time, bites, the enemy's
// projectiles. Every kind is a row of kEnemies; this file holds one small piece of code per verb.

#include <cmath>

#include "core/tuning.h"
#include "sim/world.h"

namespace g2::sim {

namespace {

inline i64 scaleI(i64 v, float f) {
    const double d = double(v) * double(f);
    return d > double(INT64_MAX / 4) ? INT64_MAX / 4 : i64(d + 0.5);
}

}  // namespace

int World::spawnEnemy(int kind, float x, float z, int elite, int gen) {
    if (e.n >= capE_ || kind <= 0 || kind >= kEKindsTotal) return -1;
    const EnemyDef& D = kEnemies[kind];
    const int i = e.n++;
    e.x[i] = e.xp[i] = clampv(x, -kHW + D.radius, kHW - D.radius);
    e.z[i] = e.zp[i] = z;
    e.vx[i] = e.push[i] = 0;
    e.timer[i] = 0;
    e.phase[i] = rng_.f01();
    e.height[i] = (D.traits & kTAir) ? 2.4f : 0.0f;
    e.chill[i] = e.frozen[i] = e.burnT[i] = e.acidT[i] = 0;
    e.speedMul[i] = 1;
    i64 hp;
    if (D.traits & kTNull) hp = i64(D.hp * (1.0f + 0.6f * float(def.world)));
    else hp = maxv<i64>(1, scaleI(maxv<i64>(1, def.U), D.hp));
    if (elite) hp = hp * 3;
    if (D.traits & kTHeads) hp = maxv<i64>(1, hp / 3);
    e.hp[i] = e.hpMax[i] = hp;
    e.hp2[i] = e.hp3[i] = (D.traits & kTHeads) ? hp : 0;
    e.shield[i] = (D.shield > 0) ? scaleI(maxv<i64>(1, def.U), D.shield) : 0;
    if (elite & kElShielded) e.shield[i] += hp * 3 / 10;
    e.armor[i] = scaleI(maxv<i64>(1, def.P), D.armor) + ((elite & kElArmored) ? 2 * maxv<i64>(1, def.P) : 0);
    e.burn[i] = e.acid[i] = 0;
    e.lastHit[i] = -1000;
    e.born[i] = tickCount;
    e.kind[i] = u8(kind);
    e.state[i] = D.verb == kVBurrow ? kEsBurrowed : kEsWalk;
    e.elite[i] = u8(elite);
    e.chillN[i] = 0;
    e.gen[i] = u8(gen);
    e.seed[i] = u8(rng_.next());
    e.carry[i] = 0;
    e.flags[i] = 0;
    e.target[i] = -1;
    e.group[i] = 0;
    if (D.verb == kVCarry && def.poolCount > 0) e.carry[i] = def.pool[rng_.next() % u32(def.poolCount)];
    if (D.verb == kVRepair) {
        e.z[i] = e.zp[i] = m.faceZ - 0.7f;
        e.state[i] = kEsStopped;
    }
    if (D.verb == kVEdge) e.x[i] = e.xp[i] = (rng_.next() & 1) ? kHW - 0.5f : -kHW + 0.5f;
    if ((D.traits & kTBig) || elite) addEvent(kEvSpawn, e.x[i], e.z[i], kind, elite);
    return i;
}

// The flow's emitters: the mountain's living caves, else across its face.
static float emitterX(const World& w, Rng& rng) {
    int caves[kMaxParts];
    int n = 0;
    for (int p = 0; p < w.m.partCount; ++p)
        if (w.m.parts[p].type == kPartCave && w.m.parts[p].alive) caves[n++] = p;
    if (n) return w.m.parts[caves[rng.next() % u32(n)]].x + rng.range(-0.6f, 0.6f) + w.m.driftX;
    return rng.range(-3.0f, 3.0f) + w.m.driftX;
}

void World::spawnWave(int w) {
    const Wave& W = def.waves[w];
    waveDone[w] = 1;
    const int count = maxv(1, int(float(W.count) * enemyScale + 0.5f));
    addEvent(kEvWave, 0, m.faceZ, w, W.kind, count);
    const EnemyDef& D = kEnemies[W.kind];
    for (int k = 0; k < count; ++k) {
        float x, z = m.faceZ - 0.6f - 0.25f * float(k % 4);
        switch (W.source) {
            case kFromDoor: {
                const Door& Dr = def.doors[k % maxv(1, def.doorCount)];
                x = float(Dr.side) * (kHW - 0.5f);
                z = Dr.z + rng_.range(-1.0f, 1.0f);
                break;
            }
            case kFromRift: x = (k & 1 ? 2.2f : -2.2f) + rng_.range(-0.5f, 0.5f), z = def.len * 0.55f + rng_.range(-1.5f, 1.5f); break;
            case kFromSky: x = rng_.range(-3.5f, 3.5f), z = m.faceZ - 2.0f - rng_.range(0.0f, 4.0f); break;
            default:
                if (W.formation == 1) x = W.x + rng_.range(-0.4f, 0.4f), z = m.faceZ - 0.6f - 0.9f * float(k);
                else if (W.formation == 2) x = -3.6f + 7.2f * (float(k % 8) + 0.5f) / float(minv(8, count)), z = m.faceZ - 0.6f - 1.2f * float(k / 8);
                else x = emitterX(*this, rng_);
                break;
        }
        const int i = spawnEnemy(W.kind, x, z, W.elite);
        if (i < 0) break;
        e.flags[i] |= kEfSpawnedByWave;
        if (D.traits & kTPhalanx) e.group[i] = u16(w + 1);
        if (W.source == kFromDoor) {
            e.vx[i] = -float(def.doors[k % maxv(1, def.doorCount)].side) * 1.5f;
            e.flags[i] |= kEfStepping;
        }
    }
}

void World::enemiesSpawn(float t) {
    // Waves (GD 8.2).
    for (int w = 0; w < def.waveCount; ++w) {
        if (waveDone[w]) continue;
        const Wave& W = def.waves[w];
        const bool due = W.trigger == kAtTime ? t >= W.at : (m.hpMax > 0 && float(m.hp) <= W.at * float(m.hpMax));
        if (due) spawnWave(w);
    }
    if (t < tune.emitterDelay || def.kind == kGauntlet) return;
    // The base flow, shaped by the plan, ramped after 1.5 T (G1 5.9).
    float mult = 1.0f;
    if (def.kind == kHoldout) mult *= 0.6f + 0.8f * minv(1.0f, t / maxv(1.0f, def.targetT));
    float ramp = 1.0f;
    const float rampT = tune.rampStart * def.targetT;
    if (t > rampT && def.kind != kHoldout) ramp += (t - rampT) / tune.rampSlope;
    for (int k = 0; k < m.moveCount; ++k)
        if (m.moves[k].def.type == kMvHive) mult *= 1.0f + m.moves[k].def.p[0] * (1.0f - goalLeft());
    int cavesAll = 0, cavesDead = 0;
    for (int p = 0; p < m.partCount; ++p)
        if (m.parts[p].type == kPartCave) {
            ++cavesAll;
            cavesDead += m.parts[p].alive ? 0 : 1;
        }
    if (cavesAll) mult *= 1.0f - 0.5f * float(cavesDead) / float(cavesAll);
    owed_ += def.baseFlow * enemyScale * mult * ramp * planFlow(def.plan, t, def.targetT) * kTick;
    const int base = def.baseKind ? def.baseKind : kEGloom;
    int spawned = 0;
    while (owed_ >= 1.0f && spawned < 20 && e.n < capE_) {
        float x;
        float z = m.faceZ - 0.6f;
        if (def.plan == kPlanPincer) x = (int(t / 4.0f) & 1 ? 2.8f : -2.8f) + rng_.range(-0.5f, 0.5f);
        else x = emitterX(*this, rng_);
        bool door = false;
        if (def.plan == kPlanFlank && def.doorCount > 0 && (rng_.next() % 3u) == 0) {
            const Door& D = def.doors[doorNext_ % def.doorCount];
            doorNext_++;
            x = float(D.side) * (kHW - 0.5f);
            z = D.z;
            door = true;
        }
        const int i = spawnEnemy(base, x, z);
        if (i >= 0 && door) {
            e.vx[i] = -(x > 0 ? 1.0f : -1.0f) * 1.5f;
            e.flags[i] |= kEfStepping;
        }
        owed_ -= 1.0f;
        ++spawned;
    }
    if (def.plan == kPlanBruteLine && t >= lineT_) {
        lineT_ += 4.0f;
        const int i = spawnEnemy(kEBrute, emitterX(*this, rng_), m.faceZ - 0.8f);
        if (i >= 0) {
            e.hp[i] = e.hpMax[i] = maxv<i64>(1, scaleI(def.U, def.baseFlow * 4.0f * 0.4f * enemyScale));
        }
    }
    if (def.plan == kPlanRunnerPacks && t >= packT_) {
        packT_ += 6.0f;
        const int pack = 8 + int(rng_.next() % 7u);
        const float x = emitterX(*this, rng_);
        for (int k = 0; k < int(float(pack) * enemyScale) && e.n < capE_; ++k) spawnEnemy(kESkitter, x + rng_.range(-0.8f, 0.8f), m.faceZ - 0.6f - 0.3f * float(k));
    }
}

// ---- verbs ---------------------------------------------------------------------------------------------------
void World::enemiesThink(float dt) {
    // Saboteurs hold their gates again this tick; buffs are applied afresh.
    for (int g = 0; g < def.gateCount; ++g) gateSabotage[g] = -1;
    for (int i = 0; i < e.n; ++i) {
        e.flags[i] &= u8(~(kEfInBubble | kEfBuffed));
        e.speedMul[i] = (e.elite[i] & kElSwift) ? 1.4f : 1.0f;
    }
    const float len = m.faceZ;
    for (int i = 0; i < e.n; ++i) {
        if (e.hp[i] <= 0) continue;
        const EnemyDef& D = kEnemies[e.kind[i]];
        e.timer[i] += dt;
        e.phase[i] += dt;
        if (e.frozen[i] > 0) continue;
        switch (D.verb) {
            case kVCharge:
                if (e.state[i] == kEsDash) {
                    if (e.timer[i] >= D.p[1] / maxv(1.0f, D.p[2])) e.state[i] = kEsWalk, e.timer[i] = 0;
                } else if (e.timer[i] >= D.p[0]) {
                    e.state[i] = kEsDash;
                    e.timer[i] = 0;
                    addEvent(kEvEnemyAct, e.x[i], e.z[i], e.kind[i], 0);
                }
                break;
            case kVLeap:
                if (e.state[i] == kEsLeap) {
                    const float u = e.timer[i] / 0.6f;
                    e.height[i] = 1.4f * 4.0f * u * (1.0f - u);
                    if (u >= 1.0f) e.state[i] = kEsWalk, e.timer[i] = 0, e.height[i] = 0;
                } else if (e.timer[i] >= D.p[0]) {
                    e.state[i] = kEsLeap;
                    e.timer[i] = 0;
                    addEvent(kEvEnemyAct, e.x[i], e.z[i], e.kind[i], 1);
                }
                break;
            case kVFly: {
                // Swoops: low for p0 of every 5 s cycle (and always over the bottom 6 m); divers dive at the lantern.
                float c = (e.phase[i] + float(e.seed[i]) * 0.02f) / 5.0f;
                c -= std::floor(c);
                const bool low = c < D.p[0] || e.z[i] < 6.0f;
                e.state[i] = low ? kEsSwoop : kEsWalk;
                e.height[i] += ((low ? 0.5f : 2.4f) - e.height[i]) * minv(1.0f, dt * 3.0f);
                if (D.p[2] > 0 && e.timer[i] >= D.p[2]) {
                    e.timer[i] = 0;
                    if (D.p[3] > 2) {  // a barge drops glooms
                        for (int k = 0; k < int(D.p[3]) && e.n < capE_; ++k) spawnEnemy(kEGloom, e.x[i] + rng_.range(-1.0f, 1.0f), e.z[i] - rng_.range(0.0f, 1.0f));
                        addEvent(kEvEnemyAct, e.x[i], e.z[i], e.kind[i], 8);
                    } else {  // a thunderbird's bolt erases shots below it
                        const float r = D.p[3];
                        int erased = 0;
                        for (int q = 0; q < s.n; ++q) {
                            const float dx = s.x[q] - e.x[i], dz = s.z[q] - e.z[i];
                            if (s.power[q] > 0 && dx * dx + dz * dz < r * r) s.power[q] = 0, ++erased;
                        }
                        addEvent(kEvEnemyAct, e.x[i], e.z[i], e.kind[i], 7);
                        if (erased) addEvent(kEvShotErased, e.x[i], e.z[i], erased);
                    }
                }
                break;
            }
            case kVBurrow:
                if (e.state[i] == kEsBurrowed && e.z[i] <= D.p[0]) {
                    e.state[i] = kEsSurfaced;
                    e.timer[i] = 0;
                    addEvent(kEvEnemyAct, e.x[i], e.z[i], e.kind[i], 6);
                    if (D.p[2] > 0) {  // a sand worm surfaces along a line, swallowing shots on it
                        int erased = 0;
                        for (int q = 0; q < s.n; ++q)
                            if (s.power[q] > 0 && std::fabs(s.x[q] - e.x[i]) < 0.8f && s.z[q] > e.z[i] - 1.0f && s.z[q] < e.z[i] + D.p[2])
                                s.power[q] = 0, ++erased;
                        if (erased) addEvent(kEvShotErased, e.x[i], e.z[i], erased);
                    }
                }
                break;
            case kVBlink:
                if (e.timer[i] >= D.p[0]) {
                    e.timer[i] = 0;
                    addEvent(kEvEnemyAct, e.x[i], e.z[i], e.kind[i], 2);
                    e.z[i] = maxv(kCoreZ + 0.5f, e.z[i] - D.p[1]);
                    e.zp[i] = e.z[i];
                }
                break;
            case kVShoot: {
                if (D.p[0] > 0 && e.z[i] <= D.p[0] * len) e.state[i] = kEsStopped;
                if (e.timer[i] >= D.p[1]) {
                    e.timer[i] = 0;
                    for (int p = 0; p < kMaxProjectiles; ++p) {
                        if (proj[p].alive) continue;
                        Projectile& P = proj[p];
                        P = Projectile{};
                        P.alive = true;
                        P.x = e.x[i];
                        P.z = e.z[i] - 0.5f;
                        P.kind = D.p[3] >= 2 ? 1 : 0;
                        P.pips = D.p[3];
                        int best = -1;
                        float bd = 1e9f;
                        for (int t = 0; t < kMaxTowers; ++t) {
                            if (!towers[t].kind || towers[t].pips <= 0) continue;
                            const float dd = std::fabs(towers[t].x - e.x[i]) + std::fabs(towers[t].z - e.z[i]);
                            if (dd < bd) bd = dd, best = t;
                        }
                        if (best >= 0) {
                            P.tower = i8(best);
                            P.tx = towers[best].x;
                            P.tz = towers[best].z;
                        } else if (P.kind == 1) {  // a tank's shell on the stream ahead of it
                            P.tower = -2;
                            P.tx = launcherX;
                            P.tz = maxv(3.0f, e.z[i] - 6.0f);
                        } else {
                            P.tower = -1;
                            P.tx = launcherX;
                            P.tz = kMuzzleZ;
                        }
                        const float dx = P.tx - P.x, dz = P.tz - P.z, d = maxv(0.1f, std::sqrt(dx * dx + dz * dz));
                        const float sp = P.kind == 1 ? 9.0f : 11.0f;
                        P.vx = dx / d * sp;
                        P.vz = dz / d * sp;
                        addEvent(kEvEnemyAct, e.x[i], e.z[i], e.kind[i], 4);
                        break;
                    }
                }
                break;
            }
            case kVSupport:
                if (D.p[2] > 0 && e.z[i] <= D.p[2] * len) e.state[i] = kEsStopped;
                if (D.traits & kTBubble) {
                    if (e.shield[i] <= 0) {
                        if (e.timer[i] >= D.p[1]) {
                            e.shield[i] = scaleI(maxv<i64>(1, def.U), D.shield);
                            e.timer[i] = 0;
                        }
                    } else {
                        e.timer[i] = 0;
                        for (int j = 0; j < e.n; ++j) {
                            if (j == i || e.hp[j] <= 0) continue;
                            const float dx = e.x[j] - e.x[i], dz = e.z[j] - e.z[i];
                            if (dx * dx + dz * dz < D.p[0] * D.p[0]) e.flags[j] |= kEfInBubble, e.target[j] = i16(i);
                        }
                    }
                } else if ((tickCount + i) % 15 == 0) {  // a weaver heals its neighbours
                    for (int j = 0; j < e.n; ++j) {
                        if (j == i || e.hp[j] <= 0) continue;
                        const float dx = e.x[j] - e.x[i], dz = e.z[j] - e.z[i];
                        if (dx * dx + dz * dz >= D.p[0] * D.p[0]) continue;
                        e.hp[j] = minv(e.hpMax[j], e.hp[j] + maxv<i64>(1, scaleI(e.hpMax[j], D.p[1] * 0.25f)));
                    }
                    addEvent(kEvEnemyAct, e.x[i], e.z[i], e.kind[i], 10);
                }
                break;
            case kVSummon:
                if (e.timer[i] >= D.p[0]) {
                    e.timer[i] = 0;
                    int kind = int(D.p[2]);
                    if (kind == kEIllusion) {  // copies of the nearest other kind
                        for (int j = 0; j < e.n; ++j)
                            if (j != i && e.hp[j] > 0 && e.kind[j] != kEIllusion && e.kind[j] != e.kind[i]) {
                                kind = kEIllusion;
                                break;
                            }
                    }
                    for (int k = 0; k < int(D.p[1]) && e.n < capE_; ++k) {
                        const int c = spawnEnemy(kind, e.x[i] + rng_.range(-1.2f, 1.2f), e.z[i] + rng_.range(-0.6f, 0.6f));
                        if (c >= 0 && kind == kEIllusion) e.hp[c] = e.hpMax[c] = 1;
                    }
                    addEvent(kEvEnemyAct, e.x[i], e.z[i], e.kind[i], 3);
                }
                break;
            case kVSabotage: {
                // The working multiply gate the stream uses most (GD 8.3).
                if (e.target[i] < 0 || e.target[i] >= def.gateCount || gateGone[e.target[i]]) {
                    int best = -1;
                    i64 bp = -1;
                    for (int g = 0; g < def.gateCount; ++g) {
                        if (gateGone[g] || def.gates[g].z > e.z[i] + 1.0f) continue;
                        const int k = gateKindNow(g);
                        if (k != kGMul && k != kGCharge && k != kGCountdown && k != kGHeavy) continue;
                        if (gatePassTotal[g] > bp) bp = gatePassTotal[g], best = g;
                    }
                    e.target[i] = i16(best);
                }
                const int g = e.target[i];
                if (g >= 0) {
                    const float dx = gateX[g] - e.x[i], dz = def.gates[g].z - e.z[i];
                    if (std::fabs(dx) < 0.6f && std::fabs(dz) < 0.6f) {
                        e.state[i] = kEsAtGate;
                        const int mode = int(D.p[0]);
                        if (rank(kUPurify) >= 3 && mode == 0) break;  // PURIFY III: gates cannot be corrupted
                        if (gateSabotage[g] < 0) gateSabotage[g] = i, gateSabMode[g] = u8(mode);
                        if (mode == 2) {
                            gateEatT[g] += dt;
                            if (gateEatT[g] >= D.p[1]) {
                                gateGone[g] = 1;
                                addEvent(kEvGateChange, gateX[g], def.gates[g].z, g, 4);
                                e.target[i] = -1;
                                e.state[i] = kEsWalk;
                            }
                        }
                    } else {
                        e.state[i] = kEsWalk;
                    }
                }
                break;
            }
            case kVField: {
                const int type = int(D.p[0]);
                if ((type == 1 || type == 2) && e.z[i] <= 0.62f * len) e.state[i] = kEsStopped;
                const float r = D.p[1];
                if (type == 0 || type == 3 || type == 4 || type == 5) {
                    const int c0 = cellOf(e.x[i] - r, e.z[i] - r), c1 = cellOf(e.x[i] + r, e.z[i] + r);
                    int converted = 0;
                    for (int cz = c0 / kGridW; cz <= c1 / kGridW; ++cz)
                        for (int cx = c0 % kGridW; cx <= c1 % kGridW; ++cx) {
                            const int c = cz * kGridW + cx;
                            for (int q = sStart_[c]; q < sStart_[c + 1]; ++q) {
                                const int j = sOrder_[q];
                                if (j >= s.n || s.power[j] <= 0 || (s.flags[j] & (kSfLob | kSfBeam))) continue;
                                const float dx = e.x[i] - s.x[j], dz = e.z[i] - s.z[j], d2 = dx * dx + dz * dz;
                                if (d2 >= r * r) continue;
                                if (type == 0 && !(s.flags[j] & kSfResist)) {  // a lure bends the stream
                                    const float d = maxv(0.2f, std::sqrt(d2));
                                    s.x[j] += dx / d * D.p[2] * dt;
                                } else if (type == 3 && !(s.state[j] & kSsDark)) {  // darkness halves a shot once
                                    s.power[j] = maxv<i64>(1, s.power[j] / 2);
                                    s.state[j] |= kSsDark;
                                } else if (type == 4 && !(s.flags[j] & kSfResist)) {  // caught in orbit
                                    s.state[j] |= kSsOrbit;
                                    const float d = maxv(0.3f, std::sqrt(d2));
                                    const float ox = -dz / d, oz = dx / d;  // tangent
                                    s.x[j] = e.x[i] - dx / d * minv(d, r * 0.8f) + ox * 3.0f * dt;
                                    s.z[j] = e.z[i] - dz / d * minv(d, r * 0.8f) + oz * 3.0f * dt;
                                    s.power[j] = maxv<i64>(0, s.power[j] - maxv<i64>(1, scaleI(s.power[j], D.p[2] * dt)));
                                } else if (type == 5) {  // corruption turns shots into glooms
                                    if (((u32(s.seed[j]) + u32(tickCount)) % 600u) < u32(D.p[2] * 60.0f)) {
                                        s.power[j] = 0;
                                        ++converted;
                                        if (e.n < capE_) spawnEnemy(kEReflected, s.x[j], s.z[j]);
                                    }
                                }
                            }
                        }
                    if (converted) addEvent(kEvConvert, e.x[i], e.z[i], converted);
                } else if (type == 1) {  // gusts: every p3 s for 3 s, a band of the lane pushes shots sideways
                    float c = e.timer[i] / maxv(1.0f, D.p[3]);
                    c -= std::floor(c);
                    if (c * D.p[3] < 3.0f) {
                        const float dir = (e.seed[i] & 1) ? 1.0f : -1.0f;
                        for (int j = 0; j < s.n; ++j)
                            if (s.power[j] > 0 && !(s.flags[j] & kSfResist) && std::fabs(s.z[j] - (e.z[i] - 3.0f)) < D.p[1] * 0.5f)
                                s.x[j] = clampv(s.x[j] + dir * D.p[2] * dt, -kHW + 0.2f, kHW - 0.2f);
                    }
                } else if (type == 2) {  // tide waves down the lane
                    if (e.timer[i] >= D.p[3]) {
                        e.timer[i] = 0;
                        e.phase[i] = e.z[i];  // the wave's front starts here and runs down
                        addEvent(kEvEnemyAct, e.x[i], e.z[i], e.kind[i], 8);
                    }
                    if (e.phase[i] > 0.5f) {
                        const float front = e.phase[i];
                        for (int j = 0; j < s.n; ++j) {
                            if (s.power[j] <= 0 || std::fabs(s.z[j] - front) > 0.8f) continue;
                            s.z[j] -= s.vz[j] * (1.0f - D.p[2]) * dt;
                            if (((u32(s.seed[j]) * 7u + u32(tickCount)) % 100u) < 2u) s.power[j] = 0;
                        }
                        e.phase[i] -= 8.0f * dt;
                    }
                }
                break;
            }
            case kVHunt: {
                // Spark drones and piston rams go for towers (rams also for the barricade); reapers for allies, then towers.
                int best = -1;
                float bd = 1e9f;
                for (int t = 0; t < kMaxTowers; ++t) {
                    if (!towers[t].kind || towers[t].pips <= 0 || towers[t].kind == kUMinefield) continue;
                    const float dd = std::fabs(towers[t].x - e.x[i]) + std::fabs(towers[t].z - e.z[i]);
                    if (dd < bd) bd = dd, best = t;
                }
                e.target[i] = i16(best);
                if (best >= 0) {
                    Tower& T = towers[best];
                    const float dx = T.x - e.x[i], dz = T.z - e.z[i];
                    if (dx * dx + dz * dz < 1.0f) {
                        const float dmg = e.kind[i] == kEPistonRam ? T.pips : (e.kind[i] == kESparkDrone ? D.p[1] : 1.0f);
                        T.pips = maxv(0.0f, T.pips - dmg);
                        addEvent(kEvTowerHit, T.x, T.z, best);
                        if (T.pips <= 0) T.rebuild = 12.0f, addEvent(kEvTowerDown, T.x, T.z, best);
                        if (e.kind[i] == kESoulReaper) e.hp[i] = minv(e.hpMax[i], e.hp[i] + scaleI(e.hpMax[i], D.p[2] * dmg));
                        if (e.kind[i] == kESparkDrone) e.hp[i] = 0, addEvent(kEvKill, e.x[i], e.z[i], e.kind[i], 0, e.hpMax[i]);
                        else e.timer[i] = 0;
                    }
                }
                break;
            }
            case kVRepair:
                if ((tickCount + i) % 15 == 0 && m.hp > 0 && def.hasMountain()) {
                    m.hp = minv(m.hpMax, m.hp + maxv<i64>(1, scaleI(m.hpMax, D.p[0] * 0.25f)));
                    addEvent(kEvEnemyAct, e.x[i], e.z[i], e.kind[i], 11);
                }
                break;
            case kVEdge:
                if (e.timer[i] >= D.p[0]) {
                    e.timer[i] = 0;
                    addPool(e.x[i] * 0.85f, e.z[i], D.p[1], 5.0f, kPoolTimeMine);
                }
                break;
            case kVRoll:
                if (e.z[i] <= D.p[0] * len) {
                    for (int k = 0; k < int(D.p[1]) && e.n < capE_; ++k) spawnEnemy(kEMite, e.x[i] + rng_.range(-1.5f, 1.5f), e.z[i] + rng_.range(-1.0f, 1.0f));
                    addEvent(kEvEnemyAct, e.x[i], e.z[i], e.kind[i], 9);
                    e.hp[i] = 0;
                    e.state[i] = kEsDead;
                }
                break;
            default: break;
        }
        // Ember runners leave trails; ice golems leave frost.
        if ((D.traits & kTTrail) && (tickCount + i) % 12 == 0) addPool(e.x[i], e.z[i], 0.5f, D.p[1], kPoolTrail);
        if ((D.traits & kTFrostTrail) && (tickCount + i) % 30 == 0) addPool(e.x[i], e.z[i], 0.9f, 3.0f, kPoolFrost);
    }
    // The mountain's buffs: totems, the armory's forges.
    for (int k = 0; k < m.moveCount; ++k) {
        const ActiveMove& A = m.moves[k];
        if (A.def.type == kMvTotems) {
            int alive = 0;
            for (int p = 0; p < m.partCount; ++p) alive += (m.parts[p].type == kPartTotem && m.parts[p].alive) ? 1 : 0;
            if (!alive) continue;
            for (int i = 0; i < e.n; ++i) {
                if (alive >= 2) e.speedMul[i] *= A.def.p[1];
                e.flags[i] |= kEfBuffed;
            }
        }
    }
}

void World::enemiesMove(float dt) {
    const float worldF = enemySpeedFactor();
    const float homeStep = tune.homing * (pw(kPwMagnet) ? 4.0f : 1.0f) * dt;  // MAGNET: the swarm drifts into the line
    for (int i = 0; i < e.n; ++i) {
        e.xp[i] = e.x[i];
        e.zp[i] = e.z[i];
        if (e.hp[i] <= 0) continue;
        const EnemyDef& D = kEnemies[e.kind[i]];
        const float r = enemyRadius(i);
        if (e.push[i] > 0) {  // knockback up the lane over 0.3 s
            const float step = minv(e.push[i], 20.0f * dt);
            e.z[i] = minv(m.faceZ - 0.5f, e.z[i] + step);
            e.push[i] -= step;
            continue;
        }
        if (e.frozen[i] > 0) continue;
        if (e.flags[i] & kEfStepping) {  // steps in from a side door
            e.x[i] = clampv(e.x[i] + e.vx[i] * dt, -kHW + r, kHW - r);
            if (float(tickCount - e.born[i]) * kTick >= 1.0f) e.flags[i] &= u8(~kEfStepping), e.vx[i] = 0;
            continue;
        }
        if (e.state[i] == kEsStopped || e.state[i] == kEsAtGate) {
            if (D.verb == kVSabotage && e.state[i] == kEsAtGate && e.target[i] >= 0) e.x[i] = gateX[e.target[i]];
            continue;
        }
        float speed = D.speed * e.speedMul[i] * worldF;
        if (e.chill[i] > 0 && !(D.traits & kTNoSlow)) speed *= 0.65f;
        if (e.state[i] == kEsDash) speed = D.p[2];
        if (e.state[i] == kEsLeap) speed *= 1.0f + D.p[1] / 0.6f / maxv(0.5f, D.speed) * 0.5f;
        if (e.state[i] == kEsBurrowed) speed *= 1.3f;
        float x = e.x[i];
        float z = e.z[i] - speed * dt;
        switch (D.verb) {
            case kVSabotage:
                if (e.target[i] >= 0 && e.target[i] < def.gateCount) {
                    const float gx = gateX[e.target[i]], gz = def.gates[e.target[i]].z;
                    x += clampv(gx - x, -2.0f * dt, 2.0f * dt);
                    z = e.z[i] + clampv(gz - e.z[i], -speed * dt, speed * dt);
                }
                break;
            case kVHunt:
                if (e.target[i] >= 0) {
                    const Tower& T = towers[e.target[i]];
                    const float dx = T.x - x, dz = T.z - e.z[i], d = maxv(0.1f, std::sqrt(dx * dx + dz * dz));
                    const float sp = e.kind[i] == kEPistonRam && d < 9.0f ? D.p[1] : speed;
                    x += dx / d * sp * dt;
                    z = e.z[i] + dz / d * sp * dt;
                } else {
                    x += clampv(launcherX - x, -homeStep * 3, homeStep * 3);
                }
                break;
            case kVSideways: x = D.p[0] * easedWave(e.phase[i] / 2.0f + float(e.seed[i]) * 0.01f); break;
            case kVEdge: break;  // keeps to its edge
            case kVFly:
                if (D.p[1] > 0 && e.z[i] < 9.0f) x += clampv(launcherX - x, -2.5f * dt, 2.5f * dt);
                else x += clampv(launcherX - x, -0.5f * dt, 0.5f * dt);
                break;
            default: {
                const float h = D.p[0] > 0 ? D.p[0] * dt : homeStep;
                x += clampv(launcherX - x, -h, h);
                break;
            }
        }
        e.x[i] = clampv(x, -kHW + r, kHW - r);
        e.z[i] = z;
        lowestEnemyZ = minv(lowestEnemyZ, e.z[i]);
    }
}

void World::enemiesStatus(float dt) {
    const bool pulse = (tickCount % 10) == 0;  // effects over time land six times a second
    for (int i = 0; i < e.n; ++i) {
        if (e.hp[i] <= 0 && !(kEnemies[e.kind[i]].traits & kTHeads)) continue;
        const EnemyDef& D = kEnemies[e.kind[i]];
        if (e.chill[i] > 0) e.chill[i] = maxv(0.0f, e.chill[i] - dt);
        else e.chillN[i] = 0;
        if (e.frozen[i] > 0) e.frozen[i] = maxv(0.0f, e.frozen[i] - dt);
        if (e.burnT[i] > 0) {
            e.burnT[i] -= dt;
            if (pulse) damageEnemy(i, maxv<i64>(1, e.burn[i] / 6), kUEmber, true);
            if (e.burnT[i] <= 0) e.burn[i] = 0;
        }
        if (e.acidT[i] > 0) {
            e.acidT[i] -= dt;
            if (pulse) damageEnemy(i, maxv<i64>(1, e.acid[i] / 6), kUAcid, true);
            if (e.acidT[i] <= 0) e.acid[i] = 0;
        }
        if (e.hp[i] <= 0 && !(D.traits & kTHeads)) continue;
        const bool regen = (D.traits & kTRegen) || (e.elite[i] & kElRegrow);
        if (regen && pulse && e.burnT[i] <= 0 && e.acidT[i] <= 0 && float(tickCount - e.lastHit[i]) * kTick > (D.p[2] > 0 ? D.p[2] : 1.5f)) {
            const float rate = (D.traits & kTRegen) ? D.p[1] : 0.03f;
            e.hp[i] = minv(e.hpMax[i], e.hp[i] + maxv<i64>(1, scaleI(e.hpMax[i], rate / 6.0f)));
        }
        if (D.traits & kTHeads) {  // a head regrows unless all three fell within the window
            i64* heads[3] = {&e.hp[i], &e.hp2[i], &e.hp3[i]};
            int dead = 0;
            for (int h = 0; h < 3; ++h) dead += *heads[h] <= 0 ? 1 : 0;
            if (dead == 3) continue;
            if (dead > 0) {
                e.timer[i] += 0;  // (the walk verb's timer doubles as the regrow clock)
                if (e.phase[i] > D.p[1]) {
                    for (int h = 0; h < 3; ++h)
                        if (*heads[h] <= 0) *heads[h] = e.hpMax[i];
                    e.phase[i] = 0;
                }
            } else {
                e.phase[i] = 0;
            }
        }
    }
}

void World::enemiesBite() {
    for (int i = 0; i < e.n; ++i) {
        if (e.hp[i] <= 0 && !((kEnemies[e.kind[i]].traits & kTHeads) && (e.hp2[i] > 0 || e.hp3[i] > 0))) continue;
        if (e.z[i] > kCoreZ) continue;
        if (wrap) {
            e.z[i] = m.faceZ - 0.5f;
            continue;
        }
        spendPips(kEnemies[e.kind[i]].bite, e.kind[i]);
        e.hp[i] = e.hp2[i] = e.hp3[i] = 0;
        e.state[i] = kEsDead;
    }
}

void World::killEnemy(int i, int byUpgrade) {
    if (e.state[i] == kEsDead) return;
    const EnemyDef& D = kEnemies[e.kind[i]];
    e.hp[i] = e.hp2[i] = e.hp3[i] = 0;
    e.state[i] = kEsDead;
    ++kills;
    addEvent(kEvKill, e.x[i], e.z[i], e.kind[i], e.elite[i], e.hpMax[i]);
    // Splits (GD 8.1): jellies in three twice; glass golems into shards; elite splitters into two halves once.
    if ((D.traits & kTSplit) && e.kind[i] == kEJelly && e.gen[i] < u8(D.p[2])) {
        for (int k = 0; k < int(D.p[1]) && e.n < capE_; ++k) {
            const int c = spawnEnemy(kEJelly, e.x[i] + float(k - 1) * 0.6f, e.z[i] + 0.2f, 0, e.gen[i] + 1);
            if (c >= 0) e.hp[c] = e.hpMax[c] = maxv<i64>(1, e.hpMax[i] / 3);
        }
        addEvent(kEvEnemyAct, e.x[i], e.z[i], e.kind[i], 9);
    }
    if ((D.traits & kTSplit) && e.kind[i] == kEGlassGolem) {
        for (int k = 0; k < int(D.p[1]) && e.n < capE_; ++k) spawnEnemy(kEShard, e.x[i] + rng_.range(-1.0f, 1.0f), e.z[i] + rng_.range(-0.5f, 0.5f));
        addEvent(kEvEnemyAct, e.x[i], e.z[i], e.kind[i], 9);
    }
    if ((e.elite[i] & kElSplitting) && e.gen[i] == 0) {
        for (int k = 0; k < 2 && e.n < capE_; ++k) {
            const int c = spawnEnemy(e.kind[i], e.x[i] + (k ? 0.5f : -0.5f), e.z[i], 0, 1);
            if (c >= 0) e.hp[c] = e.hpMax[c] = maxv<i64>(1, e.hpMax[i] / 2);
        }
    }
    if (D.traits & kTPoolOnDeath) addPool(e.x[i], e.z[i], D.p[1], D.p[2], kPoolLava);
    if (D.verb == kVCarry && e.carry[i]) {
        ++upgradesOpened;
        addEvent(kEvGeodeOpen, e.x[i], e.z[i], -1, e.carry[i]);
        grant(e.carry[i]);
    }
    onKill(i, byUpgrade);
}

void World::removeDeadEnemies() {
    int o = 0;
    for (int i = 0; i < e.n; ++i) {
        const bool heads = (kEnemies[e.kind[i]].traits & kTHeads) && (e.hp2[i] > 0 || e.hp3[i] > 0) && e.state[i] != kEsDead;
        if ((e.hp[i] <= 0 && !heads) || e.state[i] == kEsDead) continue;
        if (o != i) {
            e.x[o] = e.x[i]; e.z[o] = e.z[i]; e.xp[o] = e.xp[i]; e.zp[o] = e.zp[i]; e.vx[o] = e.vx[i]; e.push[o] = e.push[i];
            e.timer[o] = e.timer[i]; e.phase[o] = e.phase[i]; e.height[o] = e.height[i]; e.chill[o] = e.chill[i];
            e.frozen[o] = e.frozen[i]; e.burnT[o] = e.burnT[i]; e.acidT[o] = e.acidT[i]; e.speedMul[o] = e.speedMul[i];
            e.hp[o] = e.hp[i]; e.hpMax[o] = e.hpMax[i]; e.shield[o] = e.shield[i]; e.armor[o] = e.armor[i]; e.burn[o] = e.burn[i];
            e.acid[o] = e.acid[i]; e.hp2[o] = e.hp2[i]; e.hp3[o] = e.hp3[i]; e.lastHit[o] = e.lastHit[i]; e.born[o] = e.born[i];
            e.kind[o] = e.kind[i]; e.state[o] = e.state[i]; e.elite[o] = e.elite[i]; e.chillN[o] = e.chillN[i]; e.gen[o] = e.gen[i];
            e.seed[o] = e.seed[i]; e.carry[o] = e.carry[i]; e.flags[o] = e.flags[i]; e.target[o] = e.target[i]; e.group[o] = e.group[i];
        }
        ++o;
    }
    // Indices into the array moved: a bubble's owner and a hunter's target are found again next tick.
    if (o != e.n)
        for (int i = 0; i < o; ++i)
            if (e.flags[i] & kEfInBubble) e.target[i] = -1;
    e.n = o;
}

// The enemy's projectiles: spit at towers or the lantern, shells at towers or the stream.
void World::projectiles(float dt) {
    for (int p = 0; p < kMaxProjectiles; ++p) {
        Projectile& P = proj[p];
        if (!P.alive) continue;
        P.x += P.vx * dt;
        P.z += P.vz * dt;
        const float dx = P.tx - P.x, dz = P.tz - P.z;
        if (dx * dx + dz * dz > 0.36f && P.z > 0.0f) continue;
        P.alive = false;
        if (P.tower >= 0) {
            Tower& T = towers[P.tower];
            if (T.kind && T.pips > 0) {
                T.pips = maxv(0.0f, T.pips - P.pips);
                addEvent(kEvTowerHit, T.x, T.z, P.tower);
                if (T.pips <= 0) T.rebuild = 12.0f, addEvent(kEvTowerDown, T.x, T.z, P.tower);
            }
        } else if (P.tower == -1) {
            if (P.kind == 0) fireSlowUntil = time() + 2.0f;
            else spendPips(int(P.pips), kESteamTank);
            addEvent(kEvStrike, P.x, P.z, kStIcicle, 60);
        } else {
            int erased = 0;
            for (int i = 0; i < s.n; ++i) {
                const float ex = s.x[i] - P.x, ez = s.z[i] - P.z;
                if (s.power[i] > 0 && ex * ex + ez * ez < 2.25f) s.power[i] = 0, ++erased;
            }
            addEvent(kEvStrike, P.x, P.z, kStShell, 150);
            if (erased) addEvent(kEvShotErased, P.x, P.z, erased);
        }
    }
}

}  // namespace g2::sim
