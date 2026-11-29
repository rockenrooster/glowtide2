// The mountain (GD 9, CT 4): its core and parts, thresholds and a Titan's phases, and the mechanisms ("moves") its row
// lists. Strikes and pools live here too: most of them are the mountain's.

#include <cmath>

#include "core/tuning.h"
#include "sim/world.h"

namespace g2::sim {

namespace {

constexpr int kFinaleForm = 50;  // THE GLOOMHEART, level 600

inline i64 shareOf(i64 v, float f) {
    const double d = double(v) * double(f);
    return d > double(INT64_MAX / 4) ? INT64_MAX / 4 : i64(d + 0.5);
}

bool partAlive(const Mountain& m, int type, int k = -1) {
    int seen = 0;
    for (int p = 0; p < m.partCount; ++p) {
        if (m.parts[p].type != type) continue;
        if (k < 0 && m.parts[p].alive) return true;
        if (seen++ == k) return m.parts[p].alive;
    }
    return false;
}

int partsAlive(const Mountain& m, int type) {
    int n = 0;
    for (int p = 0; p < m.partCount; ++p) n += (m.parts[p].type == type && m.parts[p].alive) ? 1 : 0;
    return n;
}

int partsOf(const Mountain& m, int type) {
    int n = 0;
    for (int p = 0; p < m.partCount; ++p) n += m.parts[p].type == type ? 1 : 0;
    return n;
}

}  // namespace

void World::addMove(const MoveDef& d) {
    if (d.type == kMvNone || m.moveCount >= kMaxMoves) return;
    ActiveMove& A = m.moves[m.moveCount++];
    A.def = d;
    A.t = 0;
    A.s = 0;
    A.i = 0;
    switch (d.type) {
        case kMvBubble:
            m.bubbleMax = shareOf(m.hpMax, d.p[0]);
            m.bubble = m.bubbleMax;
            break;
        case kMvWalk:
            m.walking = true;
            m.loseZ = d.p[1];
            break;
        case kMvSandWalls:
            for (int k = 0; k < int(d.p[0]); ++k)
                raiseWall(m.faceZ - 4.0f - 4.0f * float(k), -1.6f, 1.6f, shareOf(m.hpMax, d.p[1]), 2.6f, 5.0f + float(k));
            break;
        case kMvThorns:
            if (d.p[1] <= 0) raiseWall(m.faceZ - 6.0f, -kHW, kHW, shareOf(m.hpMax, d.p[0]), 0, 4);
            A.t = d.p[1] * 0.5f;
            break;
        case kMvSwarm:
            if (d.p[2] <= 0) A.t = -1;  // once, now (below)
            break;
        default:
            A.t = 0;
            break;
    }
    addEvent(kEvMountainMove, 0, m.faceZ, d.type, 0);
}

void World::mountainInit() {
    m = Mountain{};
    m.faceZ = def.len;
    if (!def.hasMountain() && def.kind != kHoldout) {
        m.form = 0;
        m.hp = m.hpMax = 1;
        return;
    }
    m.form = clampv(int(def.mountain), 1, 50);
    const MountainDef& M = kMountains[m.form];
    const i64 H = maxv<i64>(1, def.H);
    m.hp = m.hpMax = H;
    if (M.moves[0].type == kMvTwin) {
        m.hp = m.hpMax = maxv<i64>(1, H / 2);
        m.hp2 = m.hp2Max = maxv<i64>(1, H - H / 2);
    }
    m.partCount = minv(int(M.partCount), kMaxParts);
    for (int p = 0; p < m.partCount; ++p) {
        Part& P = m.parts[p];
        P.type = M.partType;
        P.x = -3.6f + 7.2f * (float(p) + 0.5f) / float(m.partCount);
        if (m.partCount == 1) P.x = 0;
        if (M.partType == kPartNest || M.partType == kPartArm || M.partType == kPartDock) P.x = p == 0 ? -3.4f : 3.4f;
        P.hp = P.hpMax = maxv<i64>(1, shareOf(H, M.partShare * def.partScale));
        P.alive = true;
        P.timer = float(p) * 0.37f;
    }
    if (def.kind == kHoldout) m.partCount = 0;  // a night spire: nothing to break
    for (int k = 0; k < 3; ++k) addMove(M.moves[k]);
    m.baseMoves = m.moveCount;
}

// ---- mechanisms --------------------------------------------------------------------------------------------------
void World::raiseWall(float z, float x0, float x1, i64 hp, float amp, float period) {
    int slot = -1;
    for (int b = 0; b < def.barrierCount; ++b)
        if (barrierHealth[b] <= 0) {
            slot = b;
            break;
        }
    if (slot < 0) {
        if (def.barrierCount >= kMaxBarriers) return;
        slot = def.barrierCount++;
    }
    Barrier& B = def.barriers[slot];
    B.z = z;
    B.x0 = x0;
    B.x1 = x1;
    B.health = hp;
    B.amp = amp;
    B.period = period;
    B.phase = 0;
    B.dormant = 0;
    barrierHealth[slot] = hp;
    barrierShift[slot] = 0;
    addEvent(kEvBarrierRise, (x0 + x1) * 0.5f, z, slot);
}

void World::strike(float x, float z, float r, float warn, int kind) {
    for (int k = 0; k < kMaxStrikes; ++k) {
        if (strikes[k].alive) continue;
        strikes[k] = Strike{x, z, r, warn, u8(kind), true};
        addEvent(kEvStrikeWarn, x, z, kind, int(r * 100));
        return;
    }
}

void World::addPool(float x, float z, float r, float life, int kind) {
    int slot = -1;
    float oldest = 1e9f;
    for (int k = 0; k < kMaxPools; ++k) {
        if (!pools[k].alive) {
            slot = k;
            break;
        }
        if (pools[k].life < oldest) oldest = pools[k].life, slot = k;
    }
    pools[slot] = Pool{x, z, r, life, u8(kind), true};
    if (kind != kPoolTrail) addEvent(kEvPool, x, z, kind, int(r * 100));
}

// Where the stream is thickest at a depth: a strike's aim.
static float streamX(const World& w, float zLo, float zHi, Rng& rng) {
    double sum = 0, n = 0;
    for (int i = 0; i < w.s.n; i += 3)
        if (w.s.power[i] > 0 && w.s.z[i] >= zLo && w.s.z[i] <= zHi) sum += w.s.x[i], n += 1;
    return n > 0 ? float(sum / n) + rng.range(-1.2f, 1.2f) : rng.range(-3.5f, 3.5f);
}

void World::mountainTick(float dt) {
    if (m.form == 0) return;
    const float t = time();
    const float face = m.faceZ;
    enemyArmorBonus = runArmor;
    enemySpeedBonus = runSpeed;
    enemyRegenBonus = 0;
    waveEliteBonus = 0;
    m.gearOffset = 0;
    for (int k = 0; k < m.moveCount; ++k) {
        ActiveMove& A = m.moves[k];
        const float* p = A.def.p;
        A.t += dt;
        switch (A.def.type) {
            case kMvNests:
                if (A.t >= p[1]) {
                    A.t = 0;
                    for (int q = 0; q < m.partCount; ++q) {
                        const Part& P = m.parts[q];
                        if (!P.alive || (P.type != kPartNest && P.type != kPartArm)) continue;
                        for (int j = 0; j < kMaxProjectiles; ++j) {
                            if (proj[j].alive) continue;
                            Projectile& J = proj[j];
                            J = Projectile{};
                            J.alive = true;
                            J.kind = 3;
                            J.tower = -2;
                            J.x = P.x + m.driftX;
                            J.z = face - 0.5f;
                            J.tx = streamX(*this, face * 0.45f, face - 2.0f, rng_);
                            J.tz = face * 0.6f + rng_.range(-2.0f, 2.0f);
                            const float dx = J.tx - J.x, dz = J.tz - J.z, d = maxv(0.1f, std::sqrt(dx * dx + dz * dz));
                            J.vx = dx / d * 16.0f;
                            J.vz = dz / d * 16.0f;
                            break;
                        }
                    }
                }
                break;
            case kMvErupt:
                if (A.t >= p[1]) {
                    A.t = 0;
                    if (partsOf(m, kPartVent) && !partAlive(m, kPartVent)) break;
                    for (int b = 0; b < int(p[0]); ++b) {
                        const float z = rng_.range(6.0f, face - 4.0f);
                        strike(b == 0 ? streamX(*this, z - 4, z + 4, rng_) : rng_.range(-4.0f, 4.0f), z, p[2], 2.0f, kStLava);
                    }
                }
                break;
            case kMvForge:
                if (partsOf(m, kPartForge) && !partAlive(m, kPartForge)) break;
                {
                    const float zf = face - p[1];
                    int d = int(p[0]);
                    const int pur = rank(kUPurify);
                    if (pur == 1) d = maxv(1, d / 2);
                    for (int i = 0; i < s.n; ++i) {
                        if (s.power[i] <= 0 || !(s.zp[i] < zf && s.z[i] >= zf) || (s.flags[i] & (kSfLob | kSfBeam))) continue;
                        if (pur >= 2) {
                            s.power[i] *= 2;
                            continue;
                        }
                        if (d <= 1) continue;
                        const i64 total = m.forgeCarry + s.power[i];
                        s.power[i] = total / d;
                        m.forgeCarry = total % d;
                    }
                }
                break;
            case kMvAsh: {
                float c = A.t / maxv(1.0f, p[0]);
                const float dur = p[1] * (0.5f + 0.5f * float(partsAlive(m, kPartVent)) / float(maxv(1, partsOf(m, kPartVent))));
                c -= std::floor(c);
                const float was = A.s;
                A.s = (c * p[0] < dur && t > 4.0f) ? 1.0f : 0.0f;
                if (A.s > 0 && was <= 0) addEvent(kEvMountainMove, 0, face, kMvAsh, 0);
                break;
            }
            case kMvWalk:
                if (p[2] > 0 && m.walked >= p[2]) break;
                {
                    const float step = p[0] * dt * (timeWarped() ? 0.3f : 1.0f);
                    m.faceZ = maxv(p[1] > 0 ? p[1] - 0.01f : 4.0f, m.faceZ - step);
                    m.walked += step;
                }
                break;
            case kMvRing: {
                const float extra = float(partsOf(m, kPartPylon) - partsAlive(m, kPartPylon));
                A.s = p[1] + extra;  // the gaps' width now
                m.ringPos += p[2] * dt;
                break;
            }
            case kMvAvalanche:
                if (A.i == 0 && A.t >= p[0]) {  // warn, then roll
                    A.t = 0;
                    A.i = 1;
                    A.s = float(rng_.next() % 3u);
                    strike(-10.0f / 3.0f + 10.0f / 3.0f * A.s, face - 3.0f, 1.6f, 1.5f, kStAvalanche);
                } else if (A.i == 1 && A.t >= 1.5f) {
                    A.i = 2;
                    A.t = 0;
                } else if (A.i == 2) {
                    const float front = face - A.t * 12.0f;
                    const float x0 = -5.0f + 10.0f / 3.0f * A.s, x1 = x0 + 10.0f / 3.0f;
                    int erased = 0;
                    for (int i = 0; i < s.n; ++i)
                        if (s.power[i] > 0 && s.x[i] >= x0 && s.x[i] <= x1 && std::fabs(s.z[i] - front) < 1.0f) s.power[i] = 0, ++erased;
                    for (int i = 0; i < e.n; ++i)
                        if (e.x[i] >= x0 && e.x[i] <= x1 && e.z[i] < front && e.z[i] > front - 3.0f) e.z[i] -= 3.0f * dt;
                    if (erased) addEvent(kEvShotErased, (x0 + x1) * 0.5f, front, erased);
                    if (front < 0) A.i = 0, A.t = 0;
                }
                break;
            case kMvRegen:
                if (m.hp > 0 && t - m.lastHitT > p[1]) {
                    const float rate = p[0] + 0.01f * float(partsAlive(m, kPartSpur));
                    m.hp = minv(m.hpMax, m.hp + maxv<i64>(1, shareOf(m.hpMax, rate * dt)));
                }
                break;
            case kMvThorns:
                if (p[1] > 0 && A.t >= p[1]) {
                    A.t = 0;
                    float z = face - 6.0f;
                    if (def.gateCount > 0) z = def.gates[rng_.next() % u32(def.gateCount)].z - 1.2f;
                    const bool left = (rng_.next() & 1) != 0;
                    const float w = 10.0f * p[2];
                    raiseWall(z, left ? -kHW : kHW - w, left ? -kHW + w : kHW, shareOf(m.hpMax, p[0]), 0, 4);
                }
                break;
            case kMvSpores:
                if (A.t >= p[0]) {
                    A.t = 0;
                    if (partsOf(m, kPartPod) && !partAlive(m, kPartPod)) break;
                    addPool(rng_.range(-3.5f, 3.5f), rng_.range(face * 0.45f, face - 3.0f), p[1], 6.0f, kPoolSpore);
                }
                break;
            case kMvRoots:
                if (A.t >= p[0] && def.gateCount > 0) {
                    A.t = 0;
                    if (partsOf(m, kPartRoot) && !partAlive(m, kPartRoot)) break;
                    int best = 0;
                    for (int g = 1; g < def.gateCount; ++g)
                        if (gatePassTotal[g] > gatePassTotal[best] && !gateGone[g]) best = g;
                    gateOffUntil[best] = tickCount + int(p[1] * 60.0f);
                    addEvent(kEvGateChange, gateX[best], def.gates[best].z, best, 7);
                }
                break;
            case kMvTotems: {
                if (partAlive(m, kPartTotem, 0)) enemyArmorBonus += i64(p[0]) * maxv<i64>(1, def.P);
                if (partAlive(m, kPartTotem, 1)) enemySpeedBonus *= p[1];
                if (partAlive(m, kPartTotem, 2)) enemyRegenBonus += p[2];
                break;
            }
            case kMvDrift: m.driftX = p[0] * easedWave(t / maxv(1.0f, p[1])); break;
            case kMvLightning:
                if (A.t >= p[1]) {
                    A.t = 0;
                    const int n = int(p[0]) + partsAlive(m, kPartRod) - (partsOf(m, kPartRod) ? 1 : 0);
                    for (int b = 0; b < maxv(1, n); ++b) {
                        const float z = rng_.range(5.0f, face - 3.0f);
                        float x = b == 0 ? streamX(*this, z - 3, z + 3, rng_) : rng_.range(-4.0f, 4.0f);
                        float zz = z;
                        if (b == 1) {  // one aimed at a tower when there is one
                            for (int q = 0; q < kMaxTowers; ++q)
                                if (towers[q].kind && towers[q].pips > 0 && towers[q].kind != kUMinefield) {
                                    x = towers[q].x;
                                    zz = towers[q].z;
                                    break;
                                }
                        }
                        strike(x, zz, p[2], 1.0f, kStLightning);
                    }
                }
                break;
            case kMvDocks:
                if (A.t >= p[0]) {
                    A.t = 0;
                    for (int q = 0; q < m.partCount; ++q) {
                        if (m.parts[q].type != kPartDock || !m.parts[q].alive) continue;
                        const bool barge = (A.i % 3) == 2;
                        const int n = barge ? 1 : int(p[1]);
                        for (int k2 = 0; k2 < n; ++k2) spawnEnemy(barge ? kESkyBarge : kEStormBat, m.parts[q].x + rng_.range(-1.0f, 1.0f), face - 1.0f);
                    }
                    if (!partsOf(m, kPartDock))
                        for (int k2 = 0; k2 < int(p[1]); ++k2) spawnEnemy(kEStormBat, rng_.range(-3.0f, 3.0f), face - 1.0f);
                    ++A.i;
                }
                break;
            case kMvWind:
                if (A.t >= p[2]) A.t = 0, ++A.i;
                break;
            case kMvTide:
                if (A.t >= p[0]) {
                    A.t = 0;
                    A.s = face;
                    addEvent(kEvMountainMove, 0, face, kMvTide, 0);
                }
                if (A.s > 0) {
                    const float before = A.s;
                    A.s -= 8.0f * dt;
                    int erased = 0;
                    for (int i = 0; i < s.n; ++i)
                        if (s.power[i] > 0 && s.z[i] <= before && s.z[i] > A.s && ((u32(s.seed[i]) * 13u) % 100u) < u32(p[2] * 100.0f))
                            s.power[i] = 0, ++erased;
                    for (int i = 0; i < e.n; ++i)
                        if (std::fabs(e.z[i] - A.s) < 1.5f) e.z[i] -= 1.5f * dt;  // enemies ride the tide
                    if (erased) addEvent(kEvShotErased, 0, A.s, erased);
                    if (A.s < 0) A.s = 0;
                }
                break;
            case kMvBubble:
                if (m.bubble <= 0) {
                    m.bubbleT += dt;
                    if (m.bubbleT >= p[1]) m.bubble = m.bubbleMax, m.bubbleT = 0, addEvent(kEvMountainMove, 0, face, kMvBubble, 0);
                }
                break;
            case kMvWhirl: {
                const float cx = m.driftX, cz = face - 2.2f, r = p[0];
                for (int i = 0; i < s.n; ++i) {
                    if (s.power[i] <= 0 || (s.flags[i] & (kSfLob | kSfResist))) continue;
                    const float dx = s.x[i] - cx, dz = s.z[i] - cz;
                    if (dx * dx + dz * dz >= r * r || std::fabs(dx) < 0.7f) continue;  // the eye lets shots through
                    // flung: a new heading from its seed
                    const float a = float((u32(s.seed[i]) * 37u + u32(tickCount / 30)) % 360u) * (kPi / 180.0f);
                    s.vx[i] = 6.0f * dcos(a);
                    s.vz[i] = s.vz[i] > 0 ? tune.wispSpeed * (0.3f + 0.7f * std::fabs(dsin(a))) : s.vz[i];
                    s.z[i] -= 0.05f;
                }
                break;
            }
            case kMvSandglass:
                if (A.t >= p[0]) A.t = 0, A.s = A.s > 0 ? 0.0f : 1.0f;
                if (partsOf(m, kPartBulb) && !partAlive(m, kPartBulb)) A.s = 0.5f;  // broken: time runs plain
                break;
            case kMvPrism:
                if (A.t >= p[3]) A.t = 0, m.prismLit = (m.prismLit + 1 + int(rng_.next() % 2u)) % maxv(1, int(p[0]));
                break;
            case kMvSandWalls:
                if (A.t >= 8.0f) {  // broken walls regrow
                    A.t = 0;
                    int alive = 0;
                    for (int b = 0; b < def.barrierCount; ++b) alive += barrierHealth[b] > 0 && def.barriers[b].amp > 0 ? 1 : 0;
                    if (alive < int(p[0])) raiseWall(face - 4.0f - 4.0f * float(alive), -1.6f, 1.6f, shareOf(m.hpMax, p[1]), 2.6f, 5.0f + float(alive));
                }
                break;
            case kMvChime: {
                const float period = p[0] + 4.0f * float(partsOf(m, kPartGear) - partsAlive(m, kPartGear));
                if (A.t >= period) A.t = 0, A.s = p[2], addEvent(kEvMountainMove, 0, face, kMvChime, 0);
                if (A.s > 0) A.s -= dt;
                break;
            }
            case kMvArmory:
                for (int q = 0; q < m.partCount; ++q) {
                    const Part& P = m.parts[q];
                    if (P.type != kPartForge || !P.alive) continue;
                    for (int i = 0; i < e.n; ++i)
                        if (!(e.flags[i] & kEfHomed) && e.z[i] > face - 4.0f && std::fabs(e.x[i] - P.x) < 2.0f) {
                            e.armor[i] += i64(p[0]) * maxv<i64>(1, def.P);
                            e.flags[i] |= kEfHomed;
                        }
                }
                break;
            case kMvLayers: {
                // Layer tops at 100%, 75%, 50% of H; a layer first hit must break within p0 s or it regrows.
                const float share = float(m.hp) / float(maxv<i64>(1, m.hpMax));
                const int layer = share > 0.75f ? 0 : share > 0.5f ? 1 : 2;
                if (layer != m.layer) m.layer = layer, m.layerHitT = -1;
                if (layer < 2) {
                    const float top = layer == 0 ? 1.0f : 0.75f;
                    if (share < top - 0.001f && m.layerHitT < 0) m.layerHitT = t;
                    if (m.layerHitT >= 0 && t - m.layerHitT > p[0]) {
                        m.hp = shareOf(m.hpMax, top);
                        m.layerHitT = -1;
                        addEvent(kEvMountainMove, 0, face, kMvLayers, 0);
                    }
                }
                break;
            }
            case kMvCannon:
                if (A.t >= p[0]) {
                    A.t = 0;
                    if (partsOf(m, kPartBarrel) && !partAlive(m, kPartBarrel)) break;
                    int best = -1;
                    for (int q = 0; q < kMaxTowers; ++q)
                        if (towers[q].kind && towers[q].pips > 0 && towers[q].kind != kUMinefield && towers[q].kind != kUSpikes) {
                            best = q;
                            if (rng_.next() & 1) break;
                        }
                    if (best >= 0) strike(towers[best].x, towers[best].z, 1.2f, 2.0f, kStShell);
                    else strike(launcherX, kMuzzleZ, 1.2f, 2.0f, kStShell);
                }
                break;
            case kMvGravity:
                if (A.t >= p[0]) A.t = 0, m.gravity = -m.gravity, addEvent(kEvMountainMove, 0, face, kMvGravity, m.gravity > 0 ? 0 : 1);
                break;
            case kMvNull: {
                const float band = maxv(1.0f, p[0] - 2.0f * float(partsOf(m, kPartEmitter) - partsAlive(m, kPartEmitter)));
                const i64 floorP = i64(p[1]) * maxv<i64>(1, def.P);
                int erased = 0;
                for (int i = 0; i < s.n; ++i)
                    if (s.power[i] > 0 && s.power[i] < floorP && s.z[i] > face - band && s.zp[i] <= face - band) s.power[i] = 0, ++erased;
                if (erased) addEvent(kEvShotErased, 0, face - band, erased);
                break;
            }
            case kMvShadow:
                if (A.t >= p[0]) A.t = 0, m.shadowReal = !m.shadowReal, addEvent(kEvMountainMove, 0, face, kMvShadow, m.shadowReal);
                break;
            case kMvHeart:
                if (A.t >= p[0]) {
                    A.t = 0;
                    int conv = 0;
                    for (int i = 0; i < s.n && conv < 12; ++i) {  // at most 12 a beat: a bigger flood is not a bigger army
                        if (s.power[i] <= 0 || s.z[i] < face - p[2]) continue;
                        if (((u32(s.seed[i]) * 11u + u32(tickCount)) % 1000u) < u32(p[1] * 1000.0f)) {
                            s.power[i] = 0;
                            ++conv;
                            if (e.n < capE_) spawnEnemy(kEReflected, s.x[i], s.z[i]);
                        }
                    }
                    addEvent(kEvMountainMove, 0, face, kMvHeart, 0);
                    if (conv) addEvent(kEvConvert, 0, face, conv);
                }
                break;
            case kMvCorrupt:
                if (A.t >= p[0] && def.gateCount > 0) {
                    A.t = 0;
                    if (partsOf(m, kPartSpire) && !partAlive(m, kPartSpire)) break;
                    // the top p1 rows (gates sorted by z: the highest ones)
                    float rowsZ[2] = {-1, -1};
                    for (int r = 0; r < int(p[1]) && r < 2; ++r) {
                        float best = -1;
                        for (int g = 0; g < def.gateCount; ++g) {
                            const float z = def.gates[g].z;
                            if (z > best && (r == 0 || z < rowsZ[0] - 0.5f)) best = z;
                        }
                        rowsZ[r] = best;
                    }
                    for (int g = 0; g < def.gateCount; ++g)
                        for (int r = 0; r < 2; ++r)
                            if (rowsZ[r] > 0 && std::fabs(def.gates[g].z - rowsZ[r]) < 0.5f) {
                                gateCorruptUntil[g] = tickCount + int(p[2] * 60.0f);
                                addEvent(kEvGateChange, gateX[g], def.gates[g].z, g, 1);
                            }
                }
                break;
            case kMvMaw: {
                const float cycle = p[0] + p[1];
                float c = A.t / cycle;
                c -= std::floor(c);
                const bool was = m.inhale;
                m.inhale = c * cycle < p[0];
                if (was && !m.inhale) {  // the exhale: shots in the top half slow and some die; a wave
                    int killed = 0;
                    for (int i = 0; i < s.n; ++i)
                        if (s.power[i] > 0 && s.z[i] > face * 0.5f && ((u32(s.seed[i]) * 17u) % 100u) < u32(p[3] * 100.0f)) s.power[i] = 0, ++killed;
                    for (int k2 = 0; k2 < 6; ++k2) spawnEnemy(def.baseKind ? def.baseKind : kEGloom, rng_.range(-3.0f, 3.0f), face - 0.6f);
                    addEvent(kEvMountainMove, 0, face, kMvMaw, 1);
                    if (killed) addEvent(kEvShotErased, 0, face, killed);
                } else if (!was && m.inhale) {
                    addEvent(kEvMountainMove, 0, face, kMvMaw, 0);
                }
                break;
            }
            case kMvThrone: {
                const int n = partsAlive(m, kPartBrazier);
                waveEliteBonus = u8(n >= 3 ? (kElArmored | kElSwift) : n == 2 ? kElArmored : n == 1 ? kElSwift : 0);
                if (n == 0) waveEliteBonus = 0;
                break;
            }
            case kMvFlameWave:
                if (A.i == 0 && A.t >= p[0]) A.i = 1, A.t = 0, addEvent(kEvMountainMove, 0, face, kMvFlameWave, 0);
                if (A.i == 1) {
                    const float x = -kHW + A.t * (10.0f / 3.0f);
                    int erased = 0;
                    for (int i = 0; i < s.n; ++i)
                        if (s.power[i] > 0 && std::fabs(s.x[i] - x) < 0.6f && s.z[i] > 4.0f) s.power[i] = 0, ++erased;
                    A.s = x;
                    if (erased) addEvent(kEvShotErased, x, face * 0.5f, erased);
                    if (x > kHW) A.i = 0, A.t = 0;
                }
                break;
            case kMvLavaPaths: {
                int erased = 0;
                for (int i = 0; i < s.n; ++i) {
                    if (s.power[i] <= 0 || s.z[i] < face * 0.5f || (s.flags[i] & kSfLob)) continue;
                    if (std::fabs(std::fabs(s.x[i]) - 2.0f) > p[0] * 0.5f) s.power[i] = 0, ++erased;
                }
                if (erased && tickCount % 6 == 0) addEvent(kEvShotErased, 0, face * 0.75f, erased);
                break;
            }
            case kMvFreezeRows:
                if (A.t >= p[0] && def.gateCount > 0) {
                    A.t = 0;
                    const float z = def.gates[rng_.next() % u32(def.gateCount)].z;
                    for (int g = 0; g < def.gateCount; ++g)
                        if (std::fabs(def.gates[g].z - z) < 0.5f) {
                            gateOffUntil[g] = tickCount + int(p[1] * 60.0f);
                            addEvent(kEvGateChange, gateX[g], def.gates[g].z, g, 5);
                        }
                }
                break;
            case kMvShell: {
                float c = A.t / maxv(1.0f, p[2]);
                c -= std::floor(c);
                const bool was = m.shellOpen;
                m.shellOpen = c * p[2] < p[1];
                if (was != m.shellOpen) addEvent(kEvMountainMove, 0, face, kMvShell, m.shellOpen ? 0 : 1);
                break;
            }
            case kMvMirage:
                if (A.t >= p[1]) A.t = 0, m.mirageReal = int(rng_.next() % u32(maxv(1, int(p[0]))));
                break;
            case kMvSunbeam:
                if (A.i == 0 && A.t >= p[0]) A.i = 1, A.t = 0, addEvent(kEvMountainMove, 0, face, kMvSunbeam, 0);
                if (A.i == 1) {
                    const float z = face - A.t * 6.0f;
                    int erased = 0;
                    for (int i = 0; i < s.n; ++i)
                        if (s.power[i] > 0 && std::fabs(s.z[i] - z) < 0.5f) s.power[i] = 0, ++erased;
                    A.s = z;
                    if (erased) addEvent(kEvShotErased, 0, z, erased);
                    if (z < 1.0f) A.i = 0, A.t = 0;
                }
                break;
            case kMvGears: m.gearOffset = p[0] * easedWave(t / maxv(1.0f, p[1])); break;
            case kMvEatRow:
                if (A.t >= p[0] && def.gateCount > 0) {
                    A.t = 0;
                    int best = -1;
                    for (int g = 0; g < def.gateCount; ++g)
                        if (!gateGone[g] && (best < 0 || def.gates[g].z > def.gates[best].z)) best = g;
                    if (best >= 0) gateGone[best] = 1, addEvent(kEvGateChange, gateX[best], def.gates[best].z, best, 4);
                }
                if (std::fmod(A.t + 0.001f, maxv(1.0f, p[2])) < dt)
                    for (int b = 0; b < int(p[1]); ++b) strike(rng_.range(-4.0f, 4.0f), rng_.range(5.0f, face - 3.0f), 1.5f, 1.0f, kStMeteor);
                break;
            case kMvLightWall:
                if (A.i == 0 && A.t >= p[0]) A.i = 1, A.t = 0, addEvent(kEvMountainMove, 0, face, kMvLightWall, 0);
                if (A.i == 1) {
                    const float z = face - A.t * 10.0f;
                    int erased = 0;
                    for (int i = 0; i < s.n; ++i)
                        if (s.power[i] > 0 && std::fabs(s.z[i] - z) < 0.6f) s.power[i] = 0, ++erased;
                    A.s = z;
                    if (erased) addEvent(kEvShotErased, 0, z, erased);
                    if (z < 1.0f) A.i = 0, A.t = 0;
                }
                break;
            case kMvSwarm:
                if (A.t < 0 || (p[2] > 0 && A.t >= p[2])) {
                    A.t = 0;
                    for (int k2 = 0; k2 < int(p[1]) && e.n < capE_; ++k2)
                        spawnEnemy(int(p[0]), rng_.range(-3.0f, 3.0f), face - 0.8f - 0.4f * float(k2), waveEliteBonus);
                    addEvent(kEvWave, 0, face, -1, int(p[0]), i64(p[1]));
                    if (p[2] <= 0) A.def.type = kMvNone;  // once
                }
                break;
            default: break;
        }
    }
    // Parts with jobs of their own: a vent smokes, a nest turns; nothing more here (their jobs are in the moves).
}

// A shot at the face (GD 9): what it hits there, with every mechanism's say. Returns the damage dealt.
i64 World::mountainTake(float x, i64 power, u32 sflags, int upg, bool* reflected) {
    *reflected = false;
    if (m.form == 0 || noDamage) return 0;
    const float rx = x - m.driftX;
    const float t = time();
    double mult = 1.0;
    for (int k = 0; k < m.moveCount; ++k) {
        const ActiveMove& A = m.moves[k];
        const float* p = A.def.p;
        switch (A.def.type) {
            case kMvMirage:
                if (t - m.mirageRevealT > 3.0f) {
                    const float cx = -3.0f + 3.0f * float(m.mirageReal % 3);
                    if (std::fabs(rx - cx) > 1.6f) return 0;
                }
                break;
            case kMvRing: {
                bool inGap = false;
                for (int g = 0; g < int(p[0]); ++g) {
                    float c = std::fmod(m.ringPos + float(g) * 10.0f / p[0], 10.0f);
                    if (c < 0) c += 10.0f;
                    c -= 5.0f;
                    if (std::fabs(rx - c) < A.s * 0.5f) inGap = true;
                }
                if (!inGap) return 0;
                break;
            }
            case kMvWarren:
                if (partsOf(m, kPartCave) && !partAlive(m, kPartCave)) mult *= p[0];
                break;
            case kMvPrism: {
                const int facet = clampv(int((rx + 5.0f) / 10.0f * p[0]), 0, int(p[0]) - 1);
                mult *= facet == m.prismLit ? p[1] : p[2];
                break;
            }
            case kMvHeart: mult *= p[3]; break;
            case kMvMaw: if (m.inhale) mult *= p[2]; break;
            case kMvShell:
                if (m.shellOpen) mult *= p[3] > 0 ? p[3] : 1.0;
                else if (!(sflags & kSfPierceArmor)) {
                    const i64 armor = i64(p[0]) * maxv<i64>(1, def.P);
                    if (power <= armor) return 0;
                    power -= armor;
                }
                break;
            case kMvGravity: if (m.gravity > 0) mult *= p[2]; break;
            case kMvWhirl: if (std::fabs(rx) < 0.8f) mult *= p[1]; break;
            case kMvMirror:
                if (std::fabs(rx) < 5.0f / 3.0f && !(sflags & kSfBeam) && ((u64(power) + u64(tickCount)) % 100u) < u64(p[0] * 100.0f)) {
                    *reflected = true;
                    if (e.n < capE_) {
                        const int r = spawnEnemy(kEReflected, x, m.faceZ - 0.8f);
                        if (r >= 0) e.hp[r] = e.hpMax[r] = maxv<i64>(1, minv(power, def.U));
                    }
                    return 0;
                }
                break;
            case kMvShadow:
                if ((rx < 0) != m.shadowReal) {  // the shadow: hits heal the real one
                    m.hp = minv(m.hpMax, m.hp + shareOf(power, p[1]));
                    return 0;
                }
                break;
            default: break;
        }
    }
    if (m.bubble > 0) {
        const i64 give = minv(power, m.bubble);
        m.bubble -= give;
        addEvent(kEvPartHit, x, m.faceZ, -1, 0, give);
        if (m.bubble <= 0) addEvent(kEvPartDown, x, m.faceZ, -1);
        return 0;
    }
    // A part in its slot takes the hit first.
    for (int q = 0; q < m.partCount; ++q) {
        Part& P = m.parts[q];
        if (!P.alive || std::fabs(rx - P.x) > 0.9f) continue;
        const i64 d = minv(power, P.hp);
        P.hp -= d;
        damageBy[upg] += d;
        delivered += d;
        addEvent(kEvPartHit, P.x + m.driftX, m.faceZ, q, 0, d);
        if (P.hp <= 0) {
            P.alive = false;
            addEvent(kEvPartDown, P.x + m.driftX, m.faceZ, q);
        }
        return d;
    }
    const i64 eff = mult == 1.0 ? power : shareOf(power, float(mult));
    i64* hpp = &m.hp;
    if (m.hp2Max > 0 && rx >= 0) hpp = &m.hp2;
    if (*hpp <= 0) return 0;  // that summit has fallen: wasted
    const i64 d = minv(eff, *hpp);
    *hpp -= d;
    m.lastHitT = t;
    damageBy[upg] += d;
    delivered += d;
    return d;
}

void World::mountainThresholds() {
    if (m.form == 0 || !def.hasMountain()) return;
    const float left = goalLeft();
    static const float kStages[3] = {0.75f, 0.5f, 0.25f};
    while (m.stage < 3 && left <= kStages[m.stage]) {
        ++m.stage;
        addEvent(kEvMountainStage, 0, m.faceZ, m.stage);
        for (int k = 0; k < m.moveCount; ++k)
            if (m.moves[k].def.type == kMvAvalanche && m.moves[k].i == 0) m.moves[k].t = m.moves[k].def.p[0];
    }
    const MountainDef& M = kMountains[m.form];
    while (m.phase < 4 && M.phaseAt[m.phase] > 0 && left <= M.phaseAt[m.phase]) {
        // THE GLOOMHEART (CONTENT M50: "a move from every world's Titan in turn"): each phase's pair replaces the last
        // one's and the heart stays (stacked, its last phase ran nine moves at once and no stream could stand them)
        if (m.form == kFinaleForm) m.moveCount = m.baseMoves;
        for (int k = 0; k < 2; ++k) addMove(M.adds[m.phase][k]);
        ++m.phase;
        addEvent(kEvMountainPhase, 0, m.faceZ, m.phase);
    }
}

void World::strikesTick(float dt) {
    for (int k = 0; k < kMaxStrikes; ++k) {
        Strike& S = strikes[k];
        if (!S.alive) continue;
        S.warn -= dt * (timeWarped() ? 0.3f : 1.0f);
        if (S.warn > 0) continue;
        S.alive = false;
        addEvent(kEvStrike, S.x, S.z, S.kind, int(S.r * 100));
        if (S.kind == kStAvalanche) continue;  // its band rolls on its own
        int erased = 0;
        for (int i = 0; i < s.n; ++i) {
            const float dx = s.x[i] - S.x, dz = s.z[i] - S.z;
            if (s.power[i] > 0 && !(s.flags[i] & kSfLob) && dx * dx + dz * dz < S.r * S.r) s.power[i] = 0, ++erased;
        }
        if (erased) addEvent(kEvShotErased, S.x, S.z, erased);
        if (S.kind == kStLava) addPool(S.x, S.z, S.r, 4.0f, kPoolLava);
        for (int q = 0; q < kMaxTowers; ++q) {
            Tower& T = towers[q];
            if (!T.kind || T.pips <= 0) continue;
            const float dx = T.x - S.x, dz = T.z - S.z;
            if (dx * dx + dz * dz > (S.r + 0.6f) * (S.r + 0.6f)) continue;
            T.pips = S.kind == kStShell ? 0.0f : maxv(0.0f, T.pips - 2.0f);
            addEvent(kEvTowerHit, T.x, T.z, q);
            if (T.pips <= 0) T.rebuild = 12.0f, addEvent(kEvTowerDown, T.x, T.z, q);
        }
        if (S.kind == kStShell && S.z < 2.5f && std::fabs(S.x - launcherX) < S.r + 0.6f) {
            int pips = 2;
            for (int q = 0; q < m.moveCount; ++q)
                if (m.moves[q].def.type == kMvCannon) pips = int(m.moves[q].def.p[1]);
            spendPips(pips, 0);
        }
    }
}

void World::poolsTick(float dt) {
    for (int k = 0; k < kMaxPools; ++k) {
        Pool& P = pools[k];
        if (!P.alive) continue;
        P.life -= dt;
        if (P.life <= 0) {
            P.alive = false;
            continue;
        }
        if (P.kind == kPoolAcid || P.kind == kPoolCrater) {  // the player's pools hurt enemies inside them
            if (tickCount % 10 != 0) continue;
            for (int i = 0; i < e.n; ++i) {
                if (e.hp[i] <= 0 || enemyAir(i)) continue;
                const float dx = e.x[i] - P.x, dz = e.z[i] - P.z;
                if (dx * dx + dz * dz >= P.r * P.r) continue;
                if (P.kind == kPoolAcid) {
                    e.armor[i] = maxv<i64>(0, e.armor[i] - maxv<i64>(1, def.P) / 2);
                    damageEnemy(i, maxv<i64>(1, def.U / 6), kUAcid, true);
                } else {
                    damageEnemy(i, maxv<i64>(1, def.U / 2), kUMeteor, true);
                }
            }
        } else if (P.kind == kPoolSpore) {  // shots entering a spore cloud turn to gloom
            int conv = 0;
            for (int i = 0; i < s.n; ++i) {
                if (s.power[i] <= 0) continue;
                const float dx = s.x[i] - P.x, dz = s.z[i] - P.z, dxp = s.xp[i] - P.x, dzp = s.zp[i] - P.z;
                const float r2 = P.r * P.r;
                if (dx * dx + dz * dz >= r2 || dxp * dxp + dzp * dzp < r2) continue;
                if ((u32(s.seed[i]) * 29u % 100u) < 10u) {
                    s.power[i] = 0;
                    ++conv;
                    if (e.n < capE_) spawnEnemy(kESporeling, s.x[i], s.z[i]);
                }
            }
            if (conv) addEvent(kEvConvert, P.x, P.z, conv);
        }
    }
}

}  // namespace g2::sim
