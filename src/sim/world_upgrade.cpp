// The player's upgrades (GD 10, CT 2): granting and ranks, barrels, towers, allies, powers, blessings, the charms that
// act when an enemy dies. Numbers come from kUpgrades; the family decides which verb reads them.

#include <cmath>

#include "core/tuning.h"
#include "sim/world.h"

namespace g2::sim {

namespace {

inline i64 mulF(i64 v, float f) {
    const double d = double(v) * double(f);
    return d > double(INT64_MAX / 4) ? INT64_MAX / 4 : i64(d + 0.5);
}

constexpr float kSocketX[6] = {-4.55f, 4.55f, -4.55f, 4.55f, -4.65f, 4.65f};
constexpr float kSocketZ[4] = {2.6f, 2.6f, 5.4f, 5.4f};

int blastDepth = 0;  // BLAST CORE's chain reactions are capped (a kill inside a blast inside a blast...)

}  // namespace

void World::upgradesInit() {
    for (int u = 0; u < kUCount; ++u) {
        ranks[u] = 0;
        boostUntil[u] = 0;
        damageBy[u] = 0;
        upgradeT[u] = 0;
    }
    barrelCount = 0;
    for (int b = 0; b < kMaxBarrels; ++b) barrels[b] = 0, barrelCredit[b] = 0;
    for (int t = 0; t < kMaxTowers; ++t) towers[t] = Tower{};
    mineCount = 0;
    spikeHp = spikeHpMax = 0;
    for (int g = 0; g < 2; ++g) golems[g] = Ally{};
    for (int k = 0; k < kMaxKnights; ++k) knights[k] = Ally{};
    droneAngle = 0;
    for (int d = 0; d < kMaxDrones; ++d) droneCool[d] = 0;
    phoenixT = -1;
    overdriveUntil = 0;
    warpUntil = 0;
    singUntil = 0;
    rallyUntil = 0;
    staticHits = 0;
    faceBurn = 0;
    goldArmed = false;
    fireSlowUntil = 0;
    for (int p = 0; p < kPowerUps; ++p) pwUntil[p] = 0;
    pwFired = 0;
    novaT = 0;
}

int World::placeTower(int kind) {
    // Sockets: four low ones first (two a side), then the two mid ones (world 5 on); the prism spire takes a mid one.
    const bool mid = kind == kUPrism || kind == kUTesla;  // the coil meets the crowd mid-lane, not at the core
    const int first = mid ? 4 : 0, last = mid ? 6 : (def.world >= 4 ? 6 : 4);
    for (int k = first; k < last; ++k) {
        Tower& T = towers[k];
        if (T.kind) continue;
        T = Tower{};
        T.kind = u8(kind);
        T.x = kSocketX[k];
        T.z = k < 4 ? kSocketZ[k] : 0.45f * def.len;
        T.pipsMax = kind == kULighthouse ? 6.0f : 5.0f;
        T.pips = T.pipsMax;
        T.cool = 0.3f * float(k);
        addEvent(kEvTowerUp, T.x, T.z, k, kind);
        return k;
    }
    if (mid) {  // no mid socket free: a low one
        for (int k = 0; k < 4; ++k) {
            Tower& T = towers[k];
            if (T.kind) continue;
            T = Tower{};
            T.kind = u8(kind);
            T.x = kSocketX[k];
            T.z = kSocketZ[k];
            T.pips = T.pipsMax = 5.0f;
            addEvent(kEvTowerUp, T.x, T.z, k, kind);
            return k;
        }
    }
    return -1;
}

void World::grantBoost(int u, float seconds) {
    if (u <= 0 || u >= kUCount) return;
    boostUntil[u] = maxv(boostUntil[u], tickCount) + int(seconds * 60.0f);
}

// PULSE, the active ability (PROGRESSION 2): a wave of light from the lantern that strikes and pushes back every enemy
// on the low lane, then recharges in twelve seconds.
void World::pulse() {
    if (!def.ability || pulseCharge < 1.0f) return;
    pulseCharge = 0;
    const i64 dmg = maxv<i64>(1, def.U) * 30;
    for (int j = 0; j < e.n; ++j) {
        if (e.hp[j] <= 0 || e.z[j] > 10.0f) continue;
        damageEnemy(j, dmg, 0, true);
        if (!(kEnemies[e.kind[j]].traits & kTNoKnock)) e.push[j] += 3.5f;
    }
    addEvent(kEvPulse, launcherX, 1.0f);
}

// A power-up broken (PROGRESSION 3): an upgrade lent for its seconds (a barrel joins the rack, a strike or a charge
// comes at once, a sentry pair stands its seconds), or its own effect while pw() holds.
void World::grantPower(int p) {
    if (p <= 0 || p >= kPowerUps) return;
    const PowerUpDef& D = kPowerUpDefs[p];
    const float secs = float(D.seconds);
    addEvent(kEvPowerUp, launcherX, kMuzzleZ, p, 0, i64(D.seconds));
    if (const int u = D.upgrade; u > kUNone) {
        const UpgradeDef& U = kUpgrades[u];
        grantBoost(u, maxv(secs, 2.0f));
        if (U.family == kFamBarrel) {
            bool have = false;
            for (int b = 0; b < barrelCount; ++b) have = have || barrels[b] == u;
            if (!have && barrelCount < kMaxBarrels) barrels[barrelCount++] = u8(u);
        }
        if (U.family == kFamPower || u == kUKnights || u == kUOverdrive) upgradeT[u] = 0;  // it comes at once
        if (u == kUSentry)
            for (int k = 0; k < 2; ++k) {
                const int t = placeTower(u);
                if (t >= 0) towers[t].life = secs;
            }
        return;
    }
    pwUntil[p] = maxv(pwUntil[p], tickCount) + int(secs * 60.0f);
    if (p == kPwHeal) core = minv(coreMax, core + 3);
    if (p == kPwNova) novaT = 0;
}

void World::grant(int u) {
    if (u <= 0 || u >= kUCount) return;
    const UpgradeDef& U = kUpgrades[u];
    const int before = ranks[u];
    if (U.family != kFamBlessing) ranks[u] = u8(minv(rankMax, before + 1));
    const int r = maxv(1, int(ranks[u]));
    const int ri = minv(2, r - 1);
    addEvent(kEvUpgrade, launcherX, kMuzzleZ, u, r);
    switch (U.family) {
        case kFamBarrel: {
            bool have = false;  // a power-up may have racked it already
            for (int b = 0; b < barrelCount; ++b) have = have || barrels[b] == u;
            if (!have && barrelCount < kMaxBarrels) barrels[barrelCount++] = u8(u);
            break;
        }
        case kFamTower:
            if (u == kUMinefield) {
                const int want = int(U.extra[ri]);
                while (mineCount < minv(want, kMaxMines)) {
                    const int k = mineCount++;
                    mines[k].x = -3.8f + 7.6f * float((k * 5) % 8 + 0.5f) / 8.0f;
                    mines[k].z = def.len * (0.33f + 0.33f * float((k * 3) % 5) / 5.0f);
                    mines[k].armIn = 0.5f;
                }
            } else if (u == kUSpikes) {
                spikeHpMax = U.extra[ri];
                spikeHp = spikeHpMax;
            } else if (!before) {
                placeTower(u);
                if (u == kUSentry && r >= 2) placeTower(u);
            } else if (u == kUSentry && r == 2) {
                placeTower(u);
            } else {
                for (int t = 0; t < kMaxTowers; ++t)
                    if (towers[t].kind == u) towers[t].pips = towers[t].pipsMax;
            }
            break;
        case kFamAlly:
            if (u == kUGolem) {
                const int n = int(U.rate[ri]);
                for (int g = 0; g < n && g < 2; ++g) {
                    if (golems[g].alive && before) {
                        golems[g].hpMax = U.extra[ri];
                        golems[g].hp = golems[g].hpMax;
                        continue;
                    }
                    golems[g] = Ally{};
                    golems[g].alive = true;
                    golems[g].x = g == 0 ? launcherX : -launcherX * 0.5f;
                    golems[g].z = 2.0f;
                    golems[g].hp = golems[g].hpMax = U.extra[ri];
                }
            } else if (u == kUKnights || u == kUPhoenix) {
                upgradeT[u] = U.rate[ri] * 0.7f;  // the first comes soon
            }
            break;
        case kFamPower: upgradeT[u] = U.rate[ri] * 0.5f; break;
        case kFamLantern:
            if (u == kUOverdrive) upgradeT[u] = U.rate[ri] * 0.5f;
            break;
        case kFamBlessing: blessing(u); break;
        default: break;
    }
}

void World::blessing(int u) {
    const UpgradeDef& U = kUpgrades[u];
    addEvent(kEvBlessing, launcherX, kMuzzleZ, u);
    if (u == kUWard) {
        core = coreMax;
        const i64 thresh = mulF(maxv<i64>(1, def.U), U.power[0]);
        for (int i = 0; i < e.n; ++i) {
            if (e.hp[i] <= 0 || e.z[i] >= U.radius) continue;
            if (e.hp[i] < thresh) killEnemy(i, u);
            else if (!(kEnemies[e.kind[i]].traits & kTNoKnock)) e.push[i] += U.extra[0];
        }
    } else if (u == kUComet) {
        const i64 p = mulF(wispPower(), fireRate() * U.power[0]);
        for (int k = 0; k < lanternCount(); ++k) {
            const int i = emitShot(lanternX(k), kMuzzleZ, p, 0, kSfPierceArmor, U.speed);
            if (i >= 0) s.state[i] |= kSsComet;
        }
    } else if (u == kURally) {
        const int n = int(U.power[0]);
        for (int k = 0; k < lanternCount(); ++k)
            for (int j = 0; j < n / maxv(1, lanternCount()); ++j) {
                const int i = emitShot(lanternX(k) + rng_.range(-0.3f, 0.3f), kMuzzleZ + rng_.range(0.0f, 1.5f), wispPower(), 0, 0, tune.wispSpeed);
                if (i >= 0 && s.born[i] == tickCount) {
                    s.tx[i] = rng_.range(-3.0f, 3.0f);
                    s.state[i] |= kSsRally;
                }
            }
        for (int t = 0; t < kMaxTowers; ++t)
            if (towers[t].kind) towers[t].pips = towers[t].pipsMax, towers[t].rebuild = 0;
        for (int g = 0; g < 2; ++g)
            if (golems[g].alive) golems[g].hp = golems[g].hpMax;
        rallyUntil = time() + U.extra[0];
    }
}

// ---- barrels (they fire with the stream from the first lantern) ---------------------------------------------------
void World::barrelsFire(float dt) {
    const float boost = (time() < overdriveUntil ? kUpgrades[kUOverdrive].power[0] : 1.0f) * (time() < rallyUntil ? 1.5f : 1.0f) *
                        (time() < fireSlowUntil ? 0.5f : 1.0f);
    const i64 radiant = rank(kURadiant) ? i64(kUpgrades[kURadiant].power[ri(kURadiant)] * over(kURadiant)) : 1;
    const float x0 = launcherX;
    for (int b = 0; b < barrelCount; ++b) {
        const int u = barrels[b];
        const UpgradeDef& U = kUpgrades[u];
        const int ri = minv(2, rank(u) - 1);
        if (ri < 0) continue;
        barrelCredit[b] += U.rate[ri] * boost * dt;
        if (barrelCredit[b] < 1.0f) continue;
        barrelCredit[b] -= 1.0f;
        // a lobbed shell never meets a gate, a pellet only the first few: their power is in U, like a tower's
        const bool inU = (U.flags & kSfLob) || u == kUScatter;
        const i64 p = inU ? mulF(maxv<i64>(1, def.U), U.power[ri] * over(u)) : mulF(maxv<i64>(1, def.P) * radiant, U.power[ri] * over(u));
        addEvent(kEvBarrelFire, x0, kMuzzleZ, u);
        switch (u) {
            case kUScatter: {
                const int n = int(U.extra[ri]);
                for (int k = 0; k < n; ++k) {
                    const float a = (float(k) / float(maxv(1, n - 1)) - 0.5f) * (14.0f * kPi / 180.0f);
                    const int i = emitShot(x0, kMuzzleZ, p, u, U.flags, U.speed * dcos(a));
                    if (i >= 0 && s.born[i] == tickCount) s.tx[i] = U.speed * dsin(a);
                }
                break;
            }
            case kURocket:
            case kUGlaive:
            case kUMortar: {
                const int n = u == kUGlaive ? (ri >= 2 ? 2 : 1) : int(U.extra[ri]);
                for (int k = 0; k < n; ++k) {
                    const int i = emitShot(x0 + (n > 1 ? (k ? 0.3f : -0.3f) : 0.0f), kMuzzleZ, p, u, U.flags, U.speed);
                    if (i < 0 || s.born[i] != tickCount) continue;
                    if (u == kURocket) s.tx[i] = x0;
                    if (u == kUMortar) {  // the nearest crowd in the aim column (the second shell: the deepest), else the face
                        float tz = m.faceZ - 0.5f, tx = x0;
                        float best = k ? -1.0f : 1e9f;
                        for (int j = 0; j < e.n; ++j) {
                            if (e.hp[j] <= 0 || std::fabs(e.x[j] - x0) > 2.2f || e.z[j] < 2.0f) continue;
                            if (k ? e.z[j] > best : e.z[j] < best) best = e.z[j], tz = e.z[j], tx = e.x[j];
                        }
                        s.tx[i] = tx + (k ? 0.6f : 0.0f);
                        s.tz[i] = tz;
                    }
                }
                break;
            }
            case kUSaw: {
                const int i = emitShot(x0, kMuzzleZ, p, u, U.flags, U.speed);
                if (i >= 0 && s.born[i] == tickCount) {
                    s.aux[i] = u8(U.extra[ri]);
                    s.vx[i] = (b & 1 ? 1.0f : -1.0f) * 4.0f;
                    s.tx[i] = 0;
                }
                break;
            }
            case kUPlasma: {
                const int i = emitShot(x0, kMuzzleZ, p, u, U.flags, U.speed);
                if (i >= 0 && s.born[i] == tickCount) s.tz[i] = 8.0f;
                break;
            }
            case kURailgun: {
                // An instant beam up the aim line, split at multiply gates into fans (CT U31).
                struct Beam {
                    float x, z, dx;
                    i64 power;
                };
                Beam beams[16];
                int nb = 0;
                beams[nb++] = {x0, kMuzzleZ, 0.0f, p};
                // gates in order of z
                int order[kMaxGates];
                int no = 0;
                for (int g = 0; g < def.gateCount; ++g) order[no++] = g;
                for (int a = 1; a < no; ++a)
                    for (int c = a; c > 0 && def.gates[order[c]].z < def.gates[order[c - 1]].z; --c) {
                        const int tmp = order[c];
                        order[c] = order[c - 1];
                        order[c - 1] = tmp;
                    }
                const float face = m.faceZ;
                auto segment = [&](float ax, float az, float bx, float bz, i64 pw) {
                    addEvent(kEvBeam, ax, az, kURailgun, 0, pw, bx, bz);
                    const float lx = bx - ax, lz = bz - az, l2 = maxv(1e-4f, lx * lx + lz * lz);
                    for (int j = 0; j < e.n; ++j) {
                        if (e.hp[j] <= 0 || e.state[j] == kEsBurrowed) continue;
                        const float t = clampv(((e.x[j] - ax) * lx + (e.z[j] - az) * lz) / l2, 0.0f, 1.0f);
                        const float px = ax + lx * t - e.x[j], pz = az + lz * t - e.z[j];
                        const float rr = U.radius + enemyRadius(j);
                        if (px * px + pz * pz < rr * rr) damageEnemy(j, pw, kURailgun, true);
                    }
                };
                for (int q = 0; q < no; ++q) {
                    const int g = order[q];
                    const Gate& G = def.gates[g];
                    if (G.z <= kMuzzleZ || G.z >= face || gateGone[g] || !gateWorking(g)) continue;
                    const int nbNow = nb;
                    for (int k = 0; k < nbNow; ++k) {
                        Beam& B = beams[k];
                        const float bx = B.x + B.dx * (G.z - B.z);
                        segment(B.x, B.z, bx, G.z, B.power);
                        B.x = bx;
                        B.z = G.z;
                        if (std::fabs(bx - gateX[g]) > gateHwNow(g)) continue;
                        const int kind = gateKindNow(g);
                        const float f = gateFactorShown(g);
                        if (kind == kGHeavy) B.power = mulF(B.power, f);
                        else if (kind == kGDiv) B.power = maxv<i64>(1, mulF(B.power, 1.0f / maxv(1.0f, f)));
                        else if (kind == kGMul || kind == kGCharge || kind == kGCountdown) {
                            const int kk = int(f);
                            const int drawn = minv(kk, 7);
                            const i64 each = mulF(B.power, float(kk) / float(drawn));
                            B.power = each;
                            const float baseDx = B.dx;
                            for (int c = 1; c < drawn && nb < 16; ++c) {
                                const float off = (float(c) - 0.5f * float(drawn - 1)) * 0.07f;
                                beams[nb++] = {bx, G.z, baseDx + off, each};
                            }
                            B.dx = baseDx - 0.5f * float(drawn - 1) * 0.07f;
                        }
                    }
                }
                for (int k = 0; k < nb; ++k) {
                    Beam& B = beams[k];
                    const float fx = clampv(B.x + B.dx * (face - B.z), -kHW, kHW);
                    segment(B.x, B.z, fx, face, B.power);
                    bool refl = false;
                    if (def.hasMountain()) {
                        const i64 d = mountainTake(fx, B.power, kSfBeam | kSfPierceArmor, kURailgun, &refl);
                        if (d > 0) addEvent(kEvMountainHit, fx, face, 0, 0, d);
                    }
                }
                break;
            }
            default: emitShot(x0, kMuzzleZ, p, u, U.flags, U.speed); break;
        }
    }
}

// ---- towers ------------------------------------------------------------------------------------------------------
void World::towersTick(float dt) {
    const float t = time();
    const float rally = t < rallyUntil ? 2.0f : 1.0f;
    const i64 U1base = maxv<i64>(1, def.U);
    for (int k = 0; k < kMaxTowers; ++k) {
        Tower& T = towers[k];
        if (!T.kind) continue;
        if (T.life > 0) {  // a power-up's tower stands its seconds
            T.life -= dt;
            if (T.life <= 0) {
                addEvent(kEvTowerDown, T.x, T.z, k);
                T = Tower{};
                continue;
            }
        }
        const UpgradeDef& D = kUpgrades[T.kind];
        const int ri = minv(2, rank(T.kind) - 1);
        if (ri < 0) continue;
        const i64 U1 = maxv<i64>(1, i64(double(U1base) * double(over(T.kind))));
        if (T.pips <= 0) {
            T.rebuild -= dt;
            if (T.rebuild <= 0) {
                T.pips = T.pipsMax * 0.5f;
                addEvent(kEvTowerUp, T.x, T.z, k, T.kind);
            }
            continue;
        }
        T.cool -= dt * rally;
        switch (T.kind) {
            case kUSentry:
                if (T.cool <= 0) {
                    T.cool += 1.0f / D.rate[ri];
                    const int j = nearestEnemy(T.x, T.z + 4.0f, D.radius, true);
                    if (j >= 0) {
                        damageEnemy(j, mulF(U1, D.power[ri]), kUSentry, false);
                        if ((tickCount + k) % 3 == 0) addEvent(kEvTowerFire, T.x, T.z, k, 0, 0, e.x[j], e.z[j]);
                    }
                }
                break;
            case kUTesla:
                if (T.cool <= 0) {
                    T.cool += 1.0f / D.rate[ri];
                    const float range = ri >= 2 ? D.radius + 2.0f : D.radius;
                    int hit = 0;
                    for (int j = 0; j < e.n && hit < int(D.extra[ri]); ++j) {
                        if (e.hp[j] <= 0) continue;
                        const float dx = e.x[j] - T.x, dz = e.z[j] - T.z;
                        if (dx * dx + dz * dz > range * range) continue;
                        if (e.state[j] == kEsBurrowed) continue;
                        damageEnemy(j, mulF(U1, D.power[ri]), kUTesla, true);
                        addEvent(kEvChain, T.x, T.z, kUTesla, 0, 0, e.x[j], e.z[j]);
                        ++hit;
                    }
                }
                break;
            case kUFlak:
                if (T.cool <= 0) {
                    T.cool += 1.0f / D.rate[ri];
                    const float range = D.extra[ri];
                    // projectiles and strikes in range first
                    bool shot = false;
                    for (int p = 0; p < kMaxProjectiles && !shot; ++p) {
                        Projectile& P = proj[p];
                        if (!P.alive) continue;
                        const float dx = P.x - T.x, dz = P.z - T.z;
                        if (dx * dx + dz * dz > range * range) continue;
                        P.alive = false;
                        shot = true;
                        addEvent(kEvTowerFire, T.x, T.z, k, 1, 0, P.x, P.z);
                    }
                    for (int q = 0; q < kMaxStrikes && !shot; ++q) {
                        Strike& S = strikes[q];
                        if (!S.alive || (S.kind != kStShell && S.kind != kStLava) || S.warn < 0.4f) continue;
                        const float dx = S.x - T.x, dz = S.z - T.z;
                        if (dx * dx + dz * dz > range * range) continue;
                        S.alive = false;
                        shot = true;
                        addEvent(kEvTowerFire, T.x, T.z, k, 1, 0, S.x, S.z);
                    }
                    if (!shot) {
                        // flyers first; with the sky clear, the nearest ground crowd at half power
                        int best = -1;
                        bool air = true;
                        for (int pass = 0; pass < 2 && best < 0; ++pass) {
                            air = pass == 0;
                            float bd = range * range;
                            for (int j = 0; j < e.n; ++j) {
                                if (e.hp[j] <= 0 || e.state[j] == kEsBurrowed || ((kEnemies[e.kind[j]].traits & kTAir) != 0) != air) continue;
                                const float dx = e.x[j] - T.x, dz = e.z[j] - T.z, d2 = dx * dx + dz * dz;
                                if (d2 < bd) bd = d2, best = j;
                            }
                        }
                        if (best >= 0) {
                            const float bx = e.x[best], bz = e.z[best];
                            const i64 dmg = mulF(U1, D.power[ri] * (air ? 1.0f : 0.25f));
                            for (int j = 0; j < e.n; ++j) {
                                if (e.hp[j] <= 0 || e.state[j] == kEsBurrowed || ((kEnemies[e.kind[j]].traits & kTAir) != 0) != air) continue;
                                const float dx = e.x[j] - bx, dz = e.z[j] - bz;
                                if (dx * dx + dz * dz < D.radius * D.radius) damageEnemy(j, dmg, kUFlak, true);
                            }
                            addEvent(kEvTowerFire, T.x, T.z, k, 2, 0, bx, bz);
                        }
                    }
                }
                break;
            case kULighthouse:
                if (T.cool <= 0) {
                    T.cool += 1.0f / D.rate[ri];
                    for (int j = 0; j < e.n; ++j) {
                        if (e.hp[j] <= 0 || e.state[j] == kEsBurrowed) continue;
                        e.flags[j] |= kEfRevealed;
                        damageEnemy(j, mulF(U1, D.power[ri]), kULighthouse, true);
                    }
                    m.mirageRevealT = t;
                    addEvent(kEvBeam, T.x, T.z, kULighthouse, 0, 0, -T.x, m.faceZ * 0.7f);
                }
                break;
            case kULaser: {
                const int beams = int(D.rate[ri]);
                int used[2] = {-1, -1};
                for (int bI = 0; bI < beams && bI < 2; ++bI) {
                    int j = -1;
                    i64 bestHp = 0;
                    for (int q = 0; q < e.n; ++q) {
                        if (q == used[0] || e.hp[q] <= 0 || e.state[q] == kEsBurrowed || enemyHidden(q)) continue;
                        const float dx = e.x[q] - T.x, dz = e.z[q] - T.z;
                        if (dx * dx + dz * dz > D.radius * D.radius) continue;
                        const i64 h = e.hp[q] + e.shield[q] + e.hp2[q] + e.hp3[q];
                        if (h > bestHp) bestHp = h, j = q;
                    }
                    used[bI] = j;
                    if (j < 0) {
                        // no enemy: the beam works on a mountain part, then the core
                        if (bI == 0 && def.hasMountain() && m.faceZ - T.z < D.radius + 6.0f) {
                            T.angle = minv(3.0f, T.angle + dt);
                            const float dps = D.power[ri] + (D.extra[ri] - D.power[ri]) * T.angle / 3.0f;
                            bool refl = false;
                            const i64 d = mountainTake(m.driftX, maxv<i64>(1, mulF(U1, dps * dt)), kSfBeam | kSfPierceArmor, kULaser, &refl);
                            if (d > 0 && tickCount % 4 == 0) addEvent(kEvBeam, T.x, T.z, kULaser, 0, d, m.driftX, m.faceZ);
                        }
                        continue;
                    }
                    if (bI == 0) {
                        if (T.target != j) T.angle = 0;
                        T.target = i16(j);
                        T.angle = minv(3.0f, T.angle + dt);
                    }
                    const float ramp = bI == 0 ? T.angle : 1.5f;
                    const float dps = D.power[ri] + (D.extra[ri] - D.power[ri]) * ramp / 3.0f;
                    damageEnemy(j, maxv<i64>(1, mulF(U1, dps * dt)), kULaser, true);
                    if (tickCount % 2 == 0) addEvent(kEvBeam, T.x, T.z, kULaser, 0, 0, e.x[j], e.z[j]);
                }
                break;
            }
            case kUPrism: {
                const float reach = D.extra[ri];
                const int n = int(D.rate[ri]);
                for (int i = 0; i < s.n; ++i) {
                    if (s.power[i] <= 0 || (s.state[i] & (kSsPrism | kSsFragment)) || s.kind[i] == kUPrism) continue;
                    const float dx = s.x[i] - T.x, dz = s.z[i] - T.z;
                    if (dx * dx + dz * dz > reach * reach) continue;
                    s.state[i] |= kSsPrism;
                    const i64 pp = maxv<i64>(1, mulF(s.power[i], D.power[ri]));
                    for (int q = 0; q < n; ++q) {
                        const int j = emitShot(T.x, T.z, pp, kUPrism, kSfHoming | kSfAir, D.speed);
                        if (j >= 0 && s.born[j] == tickCount) {
                            s.state[j] |= kSsPrism;
                            s.tx[j] = T.x - (T.x > 0 ? 3.0f : -3.0f) * float(q + 1) / float(n);
                            s.vx[j] = (T.x > 0 ? -2.5f : 2.5f);
                            s.bits[j] = s.bits[i];
                        }
                    }
                    if (tickCount % 4 == 0) addEvent(kEvTowerFire, T.x, T.z, k, 3, 0, s.x[i], s.z[i]);
                }
                break;
            }
            default: break;
        }
    }
    // Mines in the middle lane.
    if (mineCount) {
        const int ri = minv(2, rank(kUMinefield) - 1);
        const UpgradeDef& D = kUpgrades[kUMinefield];
        for (int k = 0; k < mineCount; ++k) {
            Mine& M = mines[k];
            if (M.armIn > 0) {
                M.armIn -= dt;
                continue;
            }
            for (int j = 0; j < e.n; ++j) {
                if (e.hp[j] <= 0 || enemyAir(j)) continue;
                const float dx = e.x[j] - M.x, dz = e.z[j] - M.z;
                if (dx * dx + dz * dz > 0.6f * 0.6f) continue;
                const bool was = e.state[j] == kEsBurrowed;
                if (was) e.state[j] = kEsSurfaced;  // a mine throws a burrower out
                for (int q = 0; q < e.n; ++q) {
                    if (e.hp[q] <= 0 || enemyAir(q)) continue;
                    const float ex = e.x[q] - M.x, ez = e.z[q] - M.z;
                    if (ex * ex + ez * ez < D.radius * D.radius) damageEnemy(q, mulF(U1base, D.power[maxv(0, ri)] * over(kUMinefield)), kUMinefield, true);
                }
                addEvent(kEvMineBoom, M.x, M.z, k);
                M.armIn = D.rate[maxv(0, ri)];
                break;
            }
        }
    }
    // The spike barricade across the low lane.
    if (spikeHp > 0) {
        const int ri = minv(2, rank(kUSpikes) - 1);
        const UpgradeDef& D = kUpgrades[kUSpikes];
        const float wz = 7.0f;
        int chewing = 0;
        for (int j = 0; j < e.n; ++j) {
            if (e.hp[j] <= 0 || enemyAir(j) || e.state[j] == kEsBurrowed) continue;
            const float r = enemyRadius(j);
            if (e.z[j] < wz + r && e.zp[j] >= wz + r - 0.05f) {
                e.z[j] = wz + r;
                ++chewing;
                if (tickCount % 10 == 0) damageEnemy(j, maxv<i64>(1, mulF(U1base, D.power[maxv(0, ri)] * over(kUSpikes) / 6.0f)), kUSpikes, true);
                if (e.kind[j] == kEPistonRam) spikeHp = 0;
            }
        }
        spikeHp -= 0.3f * float(chewing) * dt;
        if (ri >= 2) spikeHp = minv(spikeHpMax, spikeHp + D.rate[2] * dt);
        if (chewing && tickCount % 20 == 0) addEvent(kEvSpikeHit, 0, wz, int(spikeHp));
        if (spikeHp <= 0) {
            spikeHp = 0;
            addEvent(kEvBarrierBreak, 0, wz, -1);
        }
    }
}

// ---- allies ------------------------------------------------------------------------------------------------------
void World::alliesTick(float dt) {
    // ceiling: one unit for every ally, grown by the strongest's rank past III (per ally if ENDLESS builds diverge)
    const float ov = maxv(maxv(over(kUGolem), over(kUKnights)), maxv(over(kUDrones), over(kUPhoenix)));
    const i64 U1 = maxv<i64>(1, i64(double(def.U) * double(ov)));
    // Guardian golems hold the front line.
    if (const int r = rank(kUGolem)) {
        const UpgradeDef& D = kUpgrades[kUGolem];
        const int ri = minv(2, r - 1);
        for (int g = 0; g < 2; ++g) {
            Ally& G = golems[g];
            if (!G.alive) {
                if (G.hpMax > 0) {
                    G.respawn -= dt;
                    if (G.respawn <= 0) G.alive = true, G.hp = G.hpMax, G.x = launcherX, G.z = 2.0f;
                }
                continue;
            }
            float front = m.faceZ * 0.6f;
            for (int j = 0; j < e.n; ++j)
                if (e.hp[j] > 0 && !enemyAir(j) && e.z[j] < front + 3.0f && std::fabs(e.x[j] - G.x) < 3.0f) front = minv(front, e.z[j] - 1.0f);
            front = maxv(3.0f, front);
            G.z += clampv(front - G.z, -D.speed * dt, D.speed * dt);
            const float wantX = g == 0 ? launcherX * 0.6f : -launcherX * 0.6f;
            G.x += clampv(wantX - G.x, -1.5f * dt, 1.5f * dt);
            int touching = 0;
            for (int j = 0; j < e.n; ++j) {
                if (e.hp[j] <= 0 || enemyAir(j)) continue;
                const float dx = e.x[j] - G.x, dz = e.z[j] - G.z;
                if (dx * dx + dz * dz < 1.4f * 1.4f) {
                    ++touching;
                    if (e.z[j] < G.z + 1.2f && !(kEnemies[e.kind[j]].traits & kTNoKnock)) e.z[j] = G.z + 1.2f;
                }
            }
            G.hp -= 0.6f * float(touching) * dt;
            G.cool -= dt;
            if (G.cool <= 0 && touching) {
                G.cool = 1.0f;
                for (int j = 0; j < e.n; ++j) {
                    if (e.hp[j] <= 0 || enemyAir(j)) continue;
                    const float dx = e.x[j] - G.x, dz = e.z[j] - G.z;
                    if (dx * dx + dz * dz < D.radius * D.radius) damageEnemy(j, mulF(U1, D.power[ri]), kUGolem, false);
                }
                addEvent(kEvAlly, G.x, G.z, kUGolem, 0);
            }
            if (G.hp <= 0) {
                G.alive = false;
                G.respawn = 10.0f;
                addEvent(kEvAlly, G.x, G.z, kUGolem, 5);
            }
        }
    }
    // Light knights: a charge of six every few seconds.
    if (const int r = rank(kUKnights)) {
        const UpgradeDef& D = kUpgrades[kUKnights];
        const int ri = minv(2, r - 1);
        upgradeT[kUKnights] -= dt;
        if (upgradeT[kUKnights] <= 0) {
            upgradeT[kUKnights] = D.rate[ri];
            int made = 0;
            for (int k = 0; k < kMaxKnights && made < int(D.extra[ri]); ++k) {
                if (knights[k].alive) continue;
                knights[k] = Ally{};
                knights[k].alive = true;
                knights[k].x = launcherX + (float(made) - 2.5f) * 0.6f;
                knights[k].z = 1.5f;
                knights[k].hp = knights[k].hpMax = 4;
                ++made;
            }
            addEvent(kEvAlly, launcherX, 1.5f, kUKnights, 1);
        }
        for (int k = 0; k < kMaxKnights; ++k) {
            Ally& K = knights[k];
            if (!K.alive) continue;
            // saboteurs first, else straight up
            float tx = K.x;
            for (int j = 0; j < e.n; ++j)
                if (e.hp[j] > 0 && kEnemies[e.kind[j]].verb == kVSabotage && e.z[j] > K.z) {
                    tx = e.x[j];
                    break;
                }
            K.x += clampv(tx - K.x, -2.5f * dt, 2.5f * dt);
            K.z += D.speed * dt;
            K.cool -= dt;
            for (int j = 0; j < e.n; ++j) {
                if (e.hp[j] <= 0 || enemyAir(j)) continue;
                const float dx = e.x[j] - K.x, dz = e.z[j] - K.z;
                if (dx * dx + dz * dz > 0.8f * 0.8f) continue;
                K.z -= D.speed * dt;  // it stops to fight
                if (K.cool <= 0) {
                    K.cool = 0.5f;
                    if (e.shield[j] > 0) e.shield[j] = maxv<i64>(0, e.shield[j] - 3 * mulF(U1, D.power[ri]));
                    else damageEnemy(j, mulF(U1, D.power[ri]), kUKnights, false);
                }
                K.hp -= 1.0f * dt;
                break;
            }
            if (K.hp <= 0) K.alive = false;
            if (K.z >= m.faceZ - 0.5f) {
                bool refl = false;
                if (def.hasMountain()) mountainTake(K.x, mulF(U1, D.power[ri]), kSfPierceArmor, kUKnights, &refl);
                K.alive = false;
            }
        }
    }
    // Drones round the lantern.
    if (const int r = rank(kUDrones)) {
        const UpgradeDef& D = kUpgrades[kUDrones];
        const int ri = minv(2, r - 1);
        const int n = minv(kMaxDrones, int(D.rate[ri]));
        droneAngle += 1.6f * dt;
        for (int d = 0; d < n; ++d) {
            droneCool[d] -= dt;
            if (droneCool[d] > 0) continue;
            droneCool[d] = 1.0f / D.extra[ri];
            const float a = droneAngle + 6.2831853f * float(d) / float(n);
            const float dx0 = launcherX + 1.6f * dcos(a), dz0 = 2.2f + 1.2f * dsin(a);
            // intercept a projectile near the lantern first
            bool done = false;
            if ((tickCount + d * 17) % 120 == 0)
                for (int p = 0; p < kMaxProjectiles && !done; ++p) {
                    Projectile& P = proj[p];
                    if (!P.alive) continue;
                    const float px = P.x - dx0, pz = P.z - dz0;
                    if (px * px + pz * pz < 9.0f) P.alive = false, done = true, addEvent(kEvAlly, dx0, dz0, kUDrones, 2, 0);
                }
            if (done) continue;
            const int j = nearestEnemy(dx0, dz0, D.radius, true);
            if (j >= 0) {
                damageEnemy(j, mulF(U1, D.power[ri]), kUDrones, false);
                if ((tickCount + d) % 3 == 0) addEvent(kEvTowerFire, dx0, dz0, -1, 4, 0, e.x[j], e.z[j]);
            }
        }
    }
    // The phoenix's pass: up the left edge, a dive into the mountain, down the right edge.
    if (const int r = rank(kUPhoenix)) {
        const UpgradeDef& D = kUpgrades[kUPhoenix];
        const int ri = minv(2, r - 1);
        if (phoenixT < 0) {
            upgradeT[kUPhoenix] -= dt;
            if (upgradeT[kUPhoenix] <= 0) {
                upgradeT[kUPhoenix] = D.rate[ri];
                phoenixT = 0;
                addEvent(kEvAlly, -4.2f, 1.0f, kUPhoenix, 3);
            }
        } else {
            const float len = m.faceZ;
            const float dur = 2.0f * len / D.speed;
            const float before = phoenixT;
            phoenixT += dt / dur;
            float px, pz;
            if (phoenixT < 0.5f) px = -4.2f, pz = 1.0f + (len - 1.5f) * (phoenixT / 0.5f);
            else px = 4.2f, pz = len - 0.5f - (len - 1.5f) * ((phoenixT - 0.5f) / 0.5f);
            if (before < 0.5f && phoenixT >= 0.5f && def.hasMountain()) {
                bool refl = false;
                const i64 d = mountainTake(m.driftX, mulF(U1, D.extra[ri]), kSfPierceArmor | kSfBeam, kUPhoenix, &refl);
                if (d > 0) addEvent(kEvMountainHit, m.driftX, len, 0, 0, d);
                addEvent(kEvAlly, 0, len, kUPhoenix, 4);
            }
            if (tickCount % 6 == 0)
                for (int j = 0; j < e.n; ++j) {
                    if (e.hp[j] <= 0) continue;
                    const float dx = e.x[j] - px, dz = e.z[j] - pz;
                    if (dx * dx + dz * dz > D.radius * D.radius * 4.0f) continue;
                    damageEnemy(j, mulF(U1, D.power[ri] / 10.0f), kUPhoenix, true);
                    if (!(kEnemies[e.kind[j]].traits & kTNoBurn)) e.burn[j] = maxv(e.burn[j], mulF(U1, 1.0f)), e.burnT[j] = 3.0f;
                }
            if (phoenixT >= 1.0f) phoenixT = -1;
        }
    }
}

// ---- powers (their own timers) -----------------------------------------------------------------------------------
void World::powersTick(float dt) {
    const i64 U1 = maxv<i64>(1, def.U);
    const float t = time();
    if (pw(kPwNova)) {  // NOVA: a ring of light round the lantern each second
        novaT -= dt;
        if (novaT <= 0) {
            novaT = 1.0f;
            for (int j = 0; j < e.n; ++j) {
                if (e.hp[j] <= 0) continue;
                const float dx = e.x[j] - launcherX, dz = e.z[j] - 1.5f;
                if (dx * dx + dz * dz < 16.0f) damageEnemy(j, U1 * 3, 0, true);
            }
            addEvent(kEvNova, launcherX, 1.5f);
        }
    }
    if (const int r = rank(kUOverdrive)) {
        upgradeT[kUOverdrive] -= dt;
        if (upgradeT[kUOverdrive] <= 0) {
            const UpgradeDef& D = kUpgrades[kUOverdrive];
            upgradeT[kUOverdrive] = D.rate[minv(2, r - 1)] / over(kUOverdrive);
            overdriveUntil = t + D.extra[0];
            addEvent(kEvPower, launcherX, kMuzzleZ, kUOverdrive);
        }
    }
    auto due = [&](int u) {
        const int r = rank(u);
        if (!r) return false;
        upgradeT[u] -= dt;
        if (upgradeT[u] > 0) return false;
        upgradeT[u] = kUpgrades[u].rate[minv(2, r - 1)] / over(u);
        return true;
    };
    if (due(kUGolden)) goldArmed = true;
    if (due(kUMeteor)) {
        float x = 0, z = 0;
        if (densestEnemy(0, &x, &z) >= 0) {
            const UpgradeDef& D = kUpgrades[kUMeteor];
            splash(x, z, D.radius, mulF(U1, D.power[0]), kSfPierceArmor, kUMeteor);
            addPool(x, z, D.radius * 0.8f, D.extra[0], kPoolCrater);
            addEvent(kEvPower, x, z, kUMeteor);
        } else {
            upgradeT[kUMeteor] = 0.5f;  // nothing to strike: try again soon
        }
    }
    if (due(kUAirstrike)) {
        // the 1 m column with the most enemies
        int counts[10] = {};
        for (int j = 0; j < e.n; ++j)
            if (e.hp[j] > 0) ++counts[clampv(int(e.x[j] + 5.0f), 0, 9)];
        int best = 0;
        for (int c = 1; c < 10; ++c)
            if (counts[c] > counts[best]) best = c;
        const float x = float(best) - 4.5f;
        const UpgradeDef& D = kUpgrades[kUAirstrike];
        for (int j = 0; j < e.n; ++j)
            if (e.hp[j] > 0 && std::fabs(e.x[j] - x) < D.radius + enemyRadius(j) && e.state[j] != kEsBurrowed)
                damageEnemy(j, mulF(U1, D.power[ri(kUAirstrike)]), kUAirstrike, true);
        addEvent(kEvPower, x, m.faceZ, kUAirstrike, 0, 0);
        addEvent(kEvBeam, x, m.faceZ, kUAirstrike, 0, 0, x, 0);
    }
    if (due(kUTidal)) {
        const UpgradeDef& D = kUpgrades[kUTidal];
        const int ri = minv(2, rank(kUTidal) - 1);
        for (int j = 0; j < e.n; ++j) {
            if (e.hp[j] <= 0 || enemyAir(j)) continue;
            if (!(kEnemies[e.kind[j]].traits & kTNoKnock)) e.push[j] += D.extra[ri];
            if (e.state[j] == kEsAtGate) e.state[j] = kEsWalk, e.target[j] = -1;
            damageEnemy(j, mulF(U1, D.power[0]), kUTidal, true);
        }
        for (int p = 0; p < kMaxPools; ++p)
            if (pools[p].alive && (pools[p].kind == kPoolLava || pools[p].kind == kPoolTrail || pools[p].kind == kPoolTimeMine)) pools[p].alive = false;
        addEvent(kEvPower, launcherX, 1.0f, kUTidal);
    }
    if (due(kUSingularity)) {
        float x = 0, z = 0;
        if (densestEnemy(0, &x, &z) >= 0) {
            singX = x;
            singZ = z;
            singUntil = tickCount + int(kUpgrades[kUSingularity].extra[0] * 60.0f);
            addEvent(kEvPower, x, z, kUSingularity);
        } else {
            upgradeT[kUSingularity] = 0.5f;
        }
    }
    if (tickCount < singUntil) {
        const UpgradeDef& D = kUpgrades[kUSingularity];
        for (int j = 0; j < e.n; ++j) {
            if (e.hp[j] <= 0) continue;
            const float dx = singX - e.x[j], dz = singZ - e.z[j], d2 = dx * dx + dz * dz;
            if (d2 > D.radius * D.radius) continue;
            const float d = maxv(0.1f, std::sqrt(d2));
            e.x[j] += dx / d * minv(d, 5.0f * dt);
            e.z[j] += dz / d * minv(d, 5.0f * dt);
            if (tickCount % 10 == 0) damageEnemy(j, maxv<i64>(1, mulF(U1, D.power[0] / 6.0f)), kUSingularity, true);
        }
    }
    if (due(kUTimeWarp)) {
        const int ri = minv(2, rank(kUTimeWarp) - 1);
        warpUntil = tickCount + int(kUpgrades[kUTimeWarp].extra[ri] * 60.0f);
        addEvent(kEvPower, 0, m.faceZ * 0.5f, kUTimeWarp);
    }
}

void World::onKill(int i, int upg) {
    (void)upg;
    if (const int r = rank(kUBlastCore)) {
        if (blastDepth < 3) {
            ++blastDepth;
            const UpgradeDef& D = kUpgrades[kUBlastCore];
            splash(e.x[i], e.z[i], D.radius, maxv<i64>(1, mulF(e.hpMax[i], D.power[minv(2, r - 1)])), kSfPierceArmor | kSfAir, kUBlastCore, i);
            addEvent(kEvSplash, e.x[i], e.z[i], kUBlastCore, int(D.radius * 100));
            --blastDepth;
        }
    }
    if (e.burnT[i] > 0 && rank(kUEmber)) {  // a burning enemy that dies lights its neighbours
        for (int j = 0; j < e.n; ++j) {
            if (j == i || e.hp[j] <= 0 || (kEnemies[e.kind[j]].traits & kTNoBurn)) continue;
            const float dx = e.x[j] - e.x[i], dz = e.z[j] - e.z[i];
            if (dx * dx + dz * dz < 1.0f) e.burn[j] = maxv(e.burn[j], e.burn[i]), e.burnT[j] = 3.0f;
        }
    }
}

}  // namespace g2::sim
