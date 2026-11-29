#include "game/view.h"

#include <cmath>
#include <cstdio>
#include <cstring>

#include "core/clock.h"
#include "core/log.h"
#include "core/tuning.h"

namespace g2 {

using namespace sim;

namespace {

inline V3 rgb(u32 c) { return {float((c >> 16) & 255) / 255.0f, float((c >> 8) & 255) / 255.0f, float(c & 255) / 255.0f}; }
inline V3 lin(V3 c) { return {c.x * c.x, c.y * c.y, c.z * c.z}; }
inline float frand(u32& s) {
    s = s * 1664525u + 1013904223u;
    return float(s >> 8) / 16777216.0f;
}
u32 g_seed = 0x2545F491u;
inline float rr(float a, float b) { return a + (b - a) * frand(g_seed); }

// A shot's look by its kind (LOOK_AND_SOUND 4.3): colour (linear, past one glows), size, the shader's kind.
void shotLook(int kind, V3 flood, V3& col, float& size, float& shape) {
    shape = 0;
    switch (kind) {
        case kUCannon: col = {2.0f, 0.9f, 0.3f}, size = 0.42f, shape = 1; break;
        case kUTungsten: col = {0.5f, 0.53f, 0.6f}, size = 0.36f, shape = 6; break;  // steel, not light (shot.frag)
        case kUFrostLance: col = {0.6f, 1.6f, 2.4f}, size = 0.24f, shape = 2; break;
        case kUScatter: col = {2.0f, 1.6f, 0.6f}, size = 0.14f, shape = 4; break;
        case kUAcid: col = {0.8f, 2.2f, 0.4f}, size = 0.26f, shape = 1; break;
        case kUGlaive: col = {1.8f, 1.9f, 2.2f}, size = 0.36f, shape = 1; break;
        case kUArc: col = {0.8f, 1.6f, 3.0f}, size = 0.28f, shape = 4; break;
        case kURocket: col = {2.4f, 1.1f, 0.4f}, size = 0.26f, shape = 2; break;
        case kUSaw: col = {1.6f, 1.7f, 1.9f}, size = 0.4f, shape = 1; break;
        case kUMortar: col = {2.0f, 0.8f, 0.3f}, size = 0.3f, shape = 1; break;
        case kUPlasma: col = {1.6f, 0.6f, 2.6f}, size = 0.7f, shape = 1; break;
        case kUPrism: col = {1.5f, 1.0f, 2.2f}, size = 0.22f, shape = 4; break;
        default: col = flood * 1.6f, size = 0.195f; break;  // a wisp (0.26 until the owner's 0.75x, 2026-11-28)
    }
}

void formatShort(long long v, char* buf, int n) {
    const double a = double(v < 0 ? -v : v);
    const char* sign = v < 0 ? "-" : "";
    if (a < 10000) std::snprintf(buf, size_t(n), "%s%lld", sign, (long long)a);
    else if (a < 1e6) std::snprintf(buf, size_t(n), "%s%.3gK", sign, a / 1e3);
    else if (a < 1e9) std::snprintf(buf, size_t(n), "%s%.3gM", sign, a / 1e6);
    else if (a < 1e12) std::snprintf(buf, size_t(n), "%s%.3gB", sign, a / 1e9);
    else std::snprintf(buf, size_t(n), "%s%.3gT", sign, a / 1e12);
}

u32 gateColor(int kind) {
    switch (kind) {
        case kGDiv: return 0xFF5A80;
        case kGHeavy: return 0xFFC840;
        case kGReservoir: return 0x70FF90;
        case kGMystery: return 0xC080FF;
        case kGAdd: return 0xA8FF50;
        case kGSub: return 0xFF7040;
        case kGPow: return 0x5A8CFF;
        case kGRoot: return 0xFF4A4A;
        case kGLog: return 0xFF8A60;
        case kGPi: return 0x70FFE0;
        case kGFact: return 0xF0F0FF;
        case kGEquation: return 0x9AA4FF;
        default: return 0x60F0FF;
    }
}

// A temporary gate between its visits is not on the lane.
bool gateHidden(const World& w, int g) { return !gatePresent(w.def.gates[g], w.time()); }

}  // namespace

void formatShortExt(long long v, char* buf, int n) { formatShort(v, buf, n); }

// ---- models ------------------------------------------------------------------------------------------------------
bool View::initGraphics(Renderer& r) {
    const double t0 = 0;
    (void)t0;
    lantern_ = r.addMesh(buildLantern());
    pod_ = r.addMesh(buildLanternPod());
    for (int s = 0; s < 2; ++s) {
        armMain_[s] = r.addMesh(buildLanternArm(s ? 1 : -1, false, tune.lanternGap));
        armPod_[s] = r.addMesh(buildLanternArm(s ? 1 : -1, true, tune.lanternGap));
    }
    pip_ = r.addMesh(buildPip());
    lintel_ = r.addMesh(buildGateFrame(0, -1));
    barrier_ = r.addMesh(buildBarrier());
    snuffer_ = r.addMesh(buildSnuffer());
    ring_ = r.addMesh(buildRing());
    mine_ = r.addMesh(buildMine());
    spikes_ = r.addMesh(buildSpikes());
    lamp_ = r.addMesh(buildLamp());
    for (int k = 0; k < kGateKinds; ++k) post_[k] = r.addMesh(buildGateFrame(k, 1.0f));
    for (int k = 0; k < 7; ++k) geode_[k] = r.addMesh(buildGeode(k));
    for (int u = 0; u < kUCount; ++u) {
        barrel_[u] = tower_[u] = ally_[u] = ammo_[u] = -1;
        const int fam = kUpgrades[u].family;
        if (u == 0) continue;
        if (fam == kFamBarrel) barrel_[u] = r.addMesh(buildBarrel(u));
        if (fam == kFamTower && u != kUMinefield && u != kUSpikes) tower_[u] = r.addMesh(buildTower(u));
        if (fam == kFamAlly) ally_[u] = r.addMesh(buildAlly(u, allyRig_[u]));
        if (u == kUCannon || u == kUSaw || u == kUGlaive || u == kURocket || u == kUMortar || u == kUPlasma) ammo_[u] = r.addMesh(buildAmmo(u));
    }
    globalMeshes_ = r.meshCount();
    for (auto& c : creature_) c[0] = c[1] = -1;
    for (int& p : part_) p = -1;
    for (int& m : mountain_) m = -1;
    world = -1;
    ready_ = true;
    G2_LOG("view: %d shared models", globalMeshes_);
    return lantern_ >= 0;
}

void View::ensureCreature(Renderer& r, int kind) {
    if (kind <= 0 || kind >= kEKindsTotal || creature_[kind][0] >= 0) return;
    Rig rig;
    creature_[kind][0] = r.addMesh(buildCreature(kind, maxv(0, world), 0, rig));
    rig_[kind] = rig;
    Rig rig2;
    creature_[kind][1] = r.addMesh(buildCreature(kind, maxv(0, world), 1, rig2));
}

void View::loadLevel(Renderer& r, const LevelDef& d) {
    if (!ready_) initGraphics(r);
    if (d.world != world) {
        r.truncateMeshes(globalMeshes_);
        for (auto& c : creature_) c[0] = c[1] = -1;
        for (int& p : part_) p = -1;
        for (int& m : mountain_) m = -1;
        world = d.world;
        bumper_ = r.addMesh(buildBumper(world));
        for (int k = 0; k < 3; ++k) prop_[k] = r.addMesh(buildProp(world, k));
        for (int k = 0; k < 5; ++k) {
            const int pt = kMountains[kWorldDefs[world].mountains[k]].partType;
            if (pt && part_[pt] < 0) part_[pt] = r.addMesh(buildPart(pt, world));
        }
        for (int k = 0; k < 5; ++k) ensureCreature(r, kWorldDefs[world].enemies[k]);
    }
    ensureCreature(r, kEGloom);
    ensureCreature(r, kEReflected);
    for (int w = 0; w < d.waveCount; ++w) {
        const int k = d.waves[w].kind;
        ensureCreature(r, k);
        if (k == kESnowball) ensureCreature(r, kEMite);
        if (k == kESporeMother) ensureCreature(r, kESporeling);
        if (k == kEGlassGolem) ensureCreature(r, kEShard);
        if (k == kEMirageCaster) ensureCreature(r, kEIllusion);
        if (k == kEJelly) ensureCreature(r, kEJelly);
    }
    for (int k = 0; k < 4; ++k) {  // kinds the mountain sends of its own
        const MountainDef& M = kMountains[d.mountain];
        for (int q = 0; q < 3; ++q)
            if (M.moves[q].type == kMvSwarm || M.moves[q].type == kMvDocks) ensureCreature(r, M.moves[q].type == kMvDocks ? kEStormBat : int(M.moves[q].p[0]));
        for (int q = 0; q < 2; ++q) {
            const MoveDef& a = M.adds[k][q];
            if (a.type == kMvSwarm) ensureCreature(r, int(a.p[0]));
            if (a.type == kMvDocks) ensureCreature(r, kEStormBat), ensureCreature(r, kESkyBarge);
        }
        if (M.moves[0].type == kMvDocks) ensureCreature(r, kESkyBarge);
    }
    for (int k = 0; k < d.poolCount; ++k) (void)k;
    if (d.mountain >= 1 && d.mountain <= 50 && mountain_[d.mountain] < 0) {
        const double t0 = nowSeconds();
        const MeshCpu m = buildMountain(d.mountain, world);
        G2_LOG("mountain %d: %d vertices, %d triangles, built in %.0f ms", d.mountain, int(m.v.size()), int(m.idx.size() / 3),
               (nowSeconds() - t0) * 1000.0);
        mountain_[d.mountain] = r.addMesh(m);
        chunkCentre_[d.mountain] = m.chunkCentre;
        const int pt = kMountains[d.mountain].partType;
        if (pt && part_[pt] < 0) part_[pt] = r.addMesh(buildPart(pt, world));
    }
    levelMountain_ = d.mountain;
    r.setLane(d.len);
}

// ---- state -------------------------------------------------------------------------------------------------------
void View::reset(const World& w, const Layout& L, int tier) {
    tier_ = tier;
    cam.fit(w.def.len, L.w, L.h, L.safe, L.dp);
    for (FxInst& f : fx_) f = FxInst{}, f.vel[3] = 0.0001f, f.origin[3] = -1000;
    fxHead_ = 0;
    fxDirty_ = true;
    for (Number& n : nums_) n.t = 99;
    for (Beam& b : beams_) b.t = 99, b.life = 0;
    for (float& f : gateFlash_) f = 0;
    for (float& f : enemyFlash_) f = 0;
    for (float& f : towerRise_) f = 0;
    for (int c = 0; c < 48; ++c) chunk_[c] = Chunk{};
    // which threshold breaks which chunk: the outermost and highest first
    const std::vector<V3>& cc = chunkCentre_[clampv(int(w.def.mountain), 0, 50)];
    int order[48];
    float score[48];
    const int n = minv(48, int(cc.size()));
    for (int c = 0; c < n; ++c) {
        order[c] = c;
        score[c] = cc[c].y * 0.6f + std::fabs(cc[c].x) * 0.8f - cc[c].z * 0.3f;
    }
    for (int a = 1; a < n; ++a)
        for (int b = a; b > 0 && score[order[b]] > score[order[b - 1]]; --b) {
            const int t = order[b];
            order[b] = order[b - 1];
            order[b - 1] = t;
        }
    for (int k = 0; k < n; ++k) chunk_[order[k]].stage = k < 6 ? 1 : k < 12 ? 2 : k < 18 ? 3 : 4;
    stageShown_ = 0;
    crackGlow_ = 0;
    fallT_ = -1;
    dawn = 0;
    sceneFlash = 0;
    trauma_ = 0;
    timeScale_ = 1;
    slowLeft_ = 0;
    follow_ = 0;
    upgradePunch_ = 0;
    for (float& p : gatePopT_) p = -1.0f;
    for (float& p : gateRippleT_) p = -1.0f;
    for (float& p : formulaPopT_) p = -1.0f;
}

void View::resize(const Layout& L) { cam.fit(cam.len, L.w, L.h, L.safe, L.dp); }

void View::dissolve(const World& w) {
    const WorldLook& L = worldLook(clampv(w.def.world, 0, kWorlds - 1));
    const V3 c = lin(L.flood) * 1.8f;
    const int step = maxv(1, w.s.n / 400);
    for (int i = 0; i < w.s.n; i += step)
        spawn({w.s.x[i], 0.6f, w.s.z[i]}, {rr(-0.4f, 0.4f), rr(1.0f, 2.8f), rr(-0.4f, 0.4f)}, c, 1, rr(0.08f, 0.16f), 0, rr(0.6f, 1.4f), 0, 1.0f);
}

void View::showcase(Renderer& r, int kind, int id) {
    show_ = -1;
    showRig_ = -1;
    showProg_ = kProgStatic;
    showScale_ = 1;
    if (kind == 1 && id > 0 && id < kEKindsTotal) {
        ensureCreature(r, id);
        show_ = creature_[id][0];
        showProg_ = kProgCreature;
        showRig_ = id;
        showScale_ = 1.8f / maxv(0.4f, creatureHeight(id));
    } else if (kind == 2 && id > 0 && id < kUCount) {
        const int fam = kUpgrades[id].family;
        show_ = fam == kFamBarrel ? barrel_[id] : fam == kFamTower ? tower_[id] : fam == kFamAlly ? ally_[id] : -1;
        if (fam == kFamTower && show_ < 0) show_ = id == kUMinefield ? mine_ : spikes_;
        if (fam == kFamAlly) showProg_ = kProgCreature;
        if (fam == kFamLantern) show_ = lantern_;
        if (show_ < 0) show_ = geode_[id % 6];
        showScale_ = fam == kFamBarrel ? 1.6f : 1.2f;
    } else if (kind == 3 && id >= 1 && id <= 50) {
        if (mountain_[id] < 0) {
            const MeshCpu m = buildMountain(id, maxv(0, int(kMountains[id].world) - 1));
            mountain_[id] = r.addMesh(m);
            chunkCentre_[id] = m.chunkCentre;
        }
        show_ = mountain_[id];
        showProg_ = kProgMountain;
        showScale_ = 0.16f;
    }
}

int View::particlesAlive() const {
    int n = 0;
    for (const FxInst& f : fx_) n += (t_ - f.origin[3] < f.vel[3]) ? 1 : 0;
    return n;
}

void View::spawn(V3 p, V3 v, V3 col, float a, float size, int kind, float life, float grow, float drag) {
    FxInst& f = fx_[fxHead_];
    fxHead_ = (fxHead_ + 1) % kFx;
    f.origin[0] = p.x, f.origin[1] = p.y, f.origin[2] = p.z, f.origin[3] = std::fmod(t_, 1000.0f);
    f.vel[0] = v.x, f.vel[1] = v.y, f.vel[2] = v.z, f.vel[3] = life;
    f.col[0] = col.x, f.col[1] = col.y, f.col[2] = col.z, f.col[3] = a;
    f.shape[0] = size, f.shape[1] = float(kind), f.shape[2] = grow, f.shape[3] = drag;
    fxDirty_ = true;
}

void View::burst(V3 p, int n, V3 col, float speed, float size, int kind, float life, float up) {
    if (tier_ == 0) n = (n + 1) / 2;
    for (int i = 0; i < n; ++i) {
        const float a = rr(0, 6.2831853f), e = rr(-0.3f, 1.0f);
        const float sp = speed * rr(0.4f, 1.0f);
        const V3 v{std::cos(a) * sp, (up + e * 0.6f) * sp, std::sin(a) * sp};
        spawn(p, v, col, 1.0f, size * rr(0.6f, 1.2f), kind, life * rr(0.6f, 1.2f), 0, 2.5f);
    }
}

void View::number(V3 p, long long v, u32 color, float size) {
    Number& n = nums_[numHead_];
    numHead_ = (numHead_ + 1) % 48;
    n = Number{p.x, p.y, p.z, 0, v, color, size};
}

void View::breakChunks(int stage) {
    for (int c = 0; c < 48; ++c) {
        Chunk& k = chunk_[c];
        if (k.broken || k.stage > stage || k.stage == 0) continue;
        k.broken = true;
        const float out = rr(-1, 1);
        k.vel = {out * 5.0f, rr(2, 7), rr(-7, -2)};
        k.axis = normalize(V3{rr(-1, 1), rr(-1, 1), rr(-1, 1)});
        k.spin = rr(1.5f, 4.0f) * (out > 0 ? 1.0f : -1.0f);
    }
}

void View::onTick(const World& w) {
    const WorldLook& L = worldLook(clampv(w.def.world, 0, kWorlds - 1));
    const V3 flood = L.flood;
    const V3 gloom = L.gloom;
    const float face = w.m.faceZ;
    // Shots that died on a wall, a snuffer, lava, a strike, a trap gate, a geode… (World::fizzle*): a puff of their
    // own light where each one went out, with a flash (the owner: "missing VFX for bullet destruction")
    for (int k = 0; k < w.fizzleCount; ++k) {
        V3 col;
        float size, shape;
        shotLook(w.fizzleKind[k], lin(flood), col, size, shape);
        const V3 p{w.fizzleX[k], 0.5f, w.fizzleZ[k]};
        burst(p, 5, col * 1.6f, 3.2f, 0.11f, 1, 0.38f, 1.0f);                                     // sparks
        spawn(p, {0, 0.3f, 0}, col * 1.5f, 1.0f, 0.6f, 0, 0.18f, 1.8f);                          // a flash
        spawn({p.x, 0.06f, p.z}, {0, 0, 0}, col * 1.2f, 0.9f, 0.22f, 4, 0.28f, 3.2f);            // a ring on the lane
    }
    for (int i = 0; i < w.eventCount; ++i) {
        const Event& e = w.events[i];
        const V3 at{e.x, 0.6f, e.z};
        switch (e.type) {
            case kEvBarrelFire:
                spawn({w.launcherX, 1.4f, 1.0f}, {0, 1.0f, 3.0f}, flood * 2.0f, 1, 0.45f, 0, 0.12f);
                if (e.a == kUCannon || e.a == kUMortar) spawn({w.launcherX, 1.5f, 1.2f}, {rr(-0.4f, 0.4f), 1.2f, 1.0f}, {0.5f, 0.45f, 0.45f}, 0.6f, 0.35f, 2, 0.9f, 1.8f, 1.5f);
                break;
            case kEvGatePass: {
                // Every pass shows (the owner, 2026-11-28: "need more visual feedback on bullets pass through gates"): the
                // glass flashes, a ripple of the gate's colour spreads from where the stream crosses and its sparks fly up
                // the lane; a flood through it rings the lane as well.
                if (e.a < 0 || e.a >= w.def.gateCount) break;
                gateFlash_[e.a] = minv(1.0f, gateFlash_[e.a] + 0.1f + 0.03f * float(e.b));
                const V3 gc = lin(rgb(gateColor(w.gateKindNow(e.a)))) * 2.2f;
                const bool big = e.v >= 20;
                if (t_ - gateRippleT_[e.a] > 0.12f) {
                    gateRippleT_[e.a] = t_;
                    spawn({e.x, 0.95f, e.z}, {0, 0, 0}, gc, 1, 0.45f, 7, 0.35f, 2.4f);
                    burst({e.x, 0.95f, e.z + 0.1f}, big ? 12 : 5, gc, big ? 6.0f : 3.5f, 0.16f, 1, 0.45f, 0.4f);
                }
                if (big && (w.tickCount % 12) == 0) {
                    spawn({e.x, 0.05f, e.z}, {0, 0, 0}, gc, 1, 2.6f, 4, 0.45f, 0.8f);
                    kick(0.05f);
                }
                break;
            }
            case kEvGateDiv:
                if (e.b > 0) burst({e.x, 0.8f, e.z}, 3, {0.6f, 0.15f, 0.25f}, 2.0f, 0.12f, 6, 0.6f);
                if (e.a >= 0 && e.a < kMaxGates) gateFlash_[e.a] = minv(1.0f, gateFlash_[e.a] + 0.2f);
                break;
            case kEvGateMath:  // the calculator shows its answer, f of its buffer, a few times a second
                // a shot it takes without passing drops into its tank as sparks
                if (e.b && e.a >= 0 && e.a < w.def.gateCount)
                    burst({e.x, 1.6f, e.z}, 2, lin(rgb(gateColor(w.def.gates[e.a].kind))) * 1.6f, 1.2f, 0.08f, 1, 0.35f);
                if (e.a >= 0 && e.a < w.def.gateCount && t_ - gatePopT_[e.a] > 0.4f) {
                    gatePopT_[e.a] = t_;
                    const u32 c = e.b ? 0xFF8A80 : (gateColor(w.def.gates[e.a].kind) >> 1 & 0x7F7F7F) + 0x808080;
                    number({e.x, 1.9f, e.z + 0.4f}, (long long)e.v, c, 1.15f);
                    if (!e.b) burst({e.x, 1.0f, e.z}, 4, lin(rgb(gateColor(w.def.gates[e.a].kind))) * 2.0f, 2.5f, 0.12f, 0, 0.4f);
                }
                break;
            case kEvGateReveal:
            case kEvGateChange: {
                // a temporary good gate arrives in its own colour; a bad one, gone gates and the rest in rose
                const bool good = e.type == kEvGateChange && e.b == 8 && e.a >= 0 && e.a < w.def.gateCount &&
                                  !gateHurts(w.def.gates[e.a].kind);
                const V3 c = e.type == kEvGateReveal ? V3{1.4f, 0.8f, 2.2f}
                             : e.b == 6             ? V3{2.2f, 1.6f, 0.4f}
                             : good                 ? lin(rgb(gateColor(w.def.gates[e.a].kind))) * 2.2f
                                                    : V3{1.8f, 0.4f, 0.6f};
                burst({e.x, 1.2f, e.z}, 16, c, 4.0f, 0.2f, 0, 0.6f);
                if (e.a >= 0 && e.a < kMaxGates) gateFlash_[e.a] = 1;
                break;
            }
            case kEvReservoir:
                if ((w.tickCount % 2) == 0) spawn({e.x + rr(-0.6f, 0.6f), 0.8f, e.z}, {0, 2.0f, 3.0f}, {0.4f, 2.0f, 0.6f}, 1, 0.2f, 0, 0.5f);
                break;
            case kEvHit: {
                V3 c = gloom * 1.5f;
                int n = 2;
                if (e.b == 1) c = {2.0f, 2.0f, 2.4f}, n = 4;           // armour pings
                else if (e.b == 2) c = {0.6f, 1.6f, 2.2f}, n = 3;      // shield
                else if (e.b == 3) c = {1.2f, 0.3f, 2.4f};             // null
                else if (e.b == 4) c = {0.4f, 2.0f, 0.5f};             // absorbed
                else if (e.b == 5) c = {2.2f, 2.2f, 2.4f}, n = 3;      // reflected
                else if (e.b == 6) c = {2.0f, 1.8f, 2.2f};             // bubble
                burst({e.x, 0.7f, e.z}, n, c, 3.5f, 0.1f, 1, 0.35f, 0.4f);
                break;
            }
            case kEvKill: {
                const EnemyDef& D = kEnemies[clampv(e.a, 0, kEKindsTotal - 1)];
                const bool big = (D.traits & kTBig) != 0;
                burst({e.x, 0.7f, e.z}, big ? 26 : 6, gloom * 1.8f, big ? 5.0f : 3.0f, big ? 0.3f : 0.18f, 0, big ? 0.9f : 0.5f);
                burst({e.x, 0.6f, e.z}, big ? 10 : 2, {0.18f, 0.12f, 0.22f}, 2.0f, big ? 0.6f : 0.3f, 2, 1.2f, 0.6f);
                if (big) {
                    spawn({e.x, 0.05f, e.z}, {0, 0, 0}, gloom * 2.0f, 1, 3.0f, 4, 0.5f, 0.6f);
                    kick(0.25f);
                    number({e.x, 2.2f, e.z}, e.v, 0xFFE070, 1.0f);
                }
                break;
            }
            case kEvSplash: {
                const float r = float(e.b) / 100.0f;
                V3 c{2.4f, 1.0f, 0.3f};
                if (e.a == kUAcid) c = {0.6f, 2.2f, 0.4f};
                if (e.a == kUBlastCore) c = gloom * 2.0f + V3{0.5f, 0.5f, 0.2f};
                if (e.a == kUPlasma) c = {1.6f, 0.5f, 2.6f};
                spawn({e.x, 0.05f, e.z}, {0, 0, 0}, c, 1, r * 1.1f, 4, 0.35f, 0.5f);
                burst({e.x, 0.6f, e.z}, 8, c, 3.0f + r * 2.0f, 0.22f, 0, 0.45f);
                burst({e.x, 0.5f, e.z}, 3, {0.25f, 0.22f, 0.25f}, 1.5f, 0.5f, 2, 1.0f, 0.5f);
                break;
            }
            case kEvChain:
            case kEvBeam: {
                Beam& b = beams_[beamHead_];
                beamHead_ = (beamHead_ + 1) % 96;
                const float y0 = e.a == kUTesla || e.a == kULighthouse ? 1.6f : (e.a == kUAirstrike ? 6.0f : 1.1f);
                b.a = {e.x, y0, e.z};
                b.b = {e.x2, e.a == kUAirstrike ? 0.5f : 0.8f, e.z2};
                b.t = 0;
                b.kind = e.type == kEvChain ? 1 : 0;
                b.jitter = e.type == kEvChain ? 0.35f : 0.0f;
                switch (e.a) {
                    case kURailgun: b.col = {0.6f, 1.8f, 2.6f}, b.width = 0.18f, b.life = 0.25f; break;
                    case kULaser: b.col = {2.6f, 0.4f, 0.6f}, b.width = 0.09f, b.life = 0.06f; break;
                    case kULighthouse: b.col = {2.0f, 1.8f, 1.2f}, b.width = 0.6f, b.life = 0.4f; break;
                    case kUAirstrike: b.col = {2.4f, 1.4f, 0.6f}, b.width = 0.3f, b.life = 0.5f; break;
                    case kUTesla: b.col = {0.8f, 1.8f, 3.0f}, b.width = 0.07f, b.life = 0.15f; break;
                    case kUStatic: b.col = {1.6f, 1.6f, 3.0f}, b.width = 0.05f, b.life = 0.15f; break;
                    default: b.col = {0.8f, 1.6f, 3.0f}, b.width = 0.07f, b.life = 0.18f; break;
                }
                if (e.a == kURailgun) burst({e.x2, 0.8f, e.z2}, 6, b.col, 4.0f, 0.2f, 1, 0.4f);
                if (e.a == kUAirstrike) {
                    for (int k = 0; k < 8; ++k) {
                        const float z = face * float(k) / 8.0f;
                        burst({e.x, 0.6f, z}, 4, {2.4f, 1.0f, 0.3f}, 3.0f, 0.3f, 0, 0.5f);
                    }
                    kick(0.3f);
                }
                break;
            }
            case kEvSpawn:
                burst({e.x, 0.8f, e.z}, 8, gloom * 1.2f, 2.0f, 0.25f, 0, 0.5f);
                break;
            case kEvEnemyAct:
                switch (e.b) {
                    case 0: case 1: burst({e.x, 0.2f, e.z}, 6, {0.4f, 0.35f, 0.3f}, 2.0f, 0.3f, 2, 0.7f, 0.3f); break;
                    case 2: burst({e.x, 0.8f, e.z}, 12, {1.6f, 0.4f, 2.4f}, 3.0f, 0.2f, 0, 0.4f); break;
                    case 5: case 6: burst({e.x, 0.3f, e.z}, 12, {0.5f, 0.4f, 0.3f}, 4.0f, 0.25f, 6, 0.8f); break;
                    case 7: {
                        Beam& b = beams_[beamHead_];
                        beamHead_ = (beamHead_ + 1) % 96;
                        b = Beam{{e.x, 3.0f, e.z}, {e.x, 0.1f, e.z}, {2.4f, 2.2f, 1.0f}, 0.12f, 0.4f, 0, 0.25f, 1};
                        burst({e.x, 0.3f, e.z}, 10, {2.4f, 2.2f, 1.0f}, 3.0f, 0.15f, 1, 0.4f);
                        break;
                    }
                    case 9: burst({e.x, 0.8f, e.z}, 14, gloom * 1.5f, 3.0f, 0.2f, 3, 0.6f); break;
                    case 10: burst({e.x, 1.0f, e.z}, 4, {0.5f, 2.0f, 0.6f}, 1.0f, 0.2f, 5, 0.8f, 1.0f); break;
                    case 11: burst({e.x, 2.0f, e.z}, 4, {2.0f, 1.6f, 0.5f}, 2.0f, 0.12f, 1, 0.4f); break;
                    default: burst({e.x, 0.8f, e.z}, 5, gloom * 1.4f, 2.0f, 0.2f, 0, 0.4f); break;
                }
                break;
            case kEvStrike: {
                const float r = float(e.b) / 100.0f;
                V3 c{2.4f, 0.8f, 0.2f};
                if (e.a == kStLightning) {
                    c = {2.4f, 2.4f, 1.2f};
                    Beam& b = beams_[beamHead_];
                    beamHead_ = (beamHead_ + 1) % 96;
                    b = Beam{{e.x + rr(-1, 1), 14.0f, e.z + 4.0f}, {e.x, 0.1f, e.z}, c, 0.18f, 0.8f, 0, 0.3f, 1};
                    sceneFlash = maxv(sceneFlash, reduceFlashing ? 0.08f : 0.18f);
                }
                if (e.a == kStAvalanche) c = {2.0f, 2.2f, 2.4f};
                if (e.a == kStIcicle) c = {0.8f, 1.8f, 2.6f};
                spawn({e.x, 0.05f, e.z}, {0, 0, 0}, c, 1, r * 1.3f, 4, 0.5f, 0.6f);
                burst({e.x, 0.6f, e.z}, 18, c, 5.0f, 0.3f, 0, 0.6f);
                burst({e.x, 0.6f, e.z}, 6, {0.3f, 0.25f, 0.25f}, 2.0f, 0.7f, 2, 1.4f, 0.6f);
                kick(0.2f);
                break;
            }
            case kEvMountainHit: {
                faceFlash_ = minv(1.0f, faceFlash_ + 0.05f);
                crackGlow_ = minv(1.0f, crackGlow_ + 0.002f);
                if ((w.tickCount % 2) == 0) {
                    burst({e.x + rr(-0.5f, 0.5f), rr(0.5f, 3.0f), face - 0.2f}, 3, flood * 2.0f, 4.0f, 0.14f, 1, 0.35f, 0.5f);
                    if ((w.tickCount % 8) == 0) spawn({e.x, rr(1, 3), face}, {rr(-1, 1), rr(0.5f, 1.5f), -0.5f}, {0.35f, 0.3f, 0.32f}, 0.5f, 0.7f, 2, 1.4f, 1.5f, 1.0f);
                }
                break;
            }
            case kEvMountainStage:
                breakChunks(e.a);
                stageShown_ = e.a;
                kick(0.6f);
                slowMotion(0.05f, 0.06f);
                for (int k = 0; k < 4; ++k) burst({rr(-4, 4), rr(2, 10), face + rr(0, 2)}, 10, {0.45f, 0.4f, 0.4f}, 4.0f, 0.9f, 2, 1.8f, 0.4f);
                burst({0, 6, face}, 24, gloom * 2.0f, 8.0f, 0.3f, 3, 1.0f);
                break;
            case kEvMountainPhase:
                kick(0.8f);
                sceneFlash = maxv(sceneFlash, reduceFlashing ? 0.1f : 0.25f);
                burst({0, 8, face}, 40, gloom * 2.4f, 9.0f, 0.3f, 0, 1.0f);
                break;
            case kEvPartHit:
                if ((w.tickCount % 3) == 0) burst({e.x, 2.5f, face - 0.3f}, 3, {2.0f, 1.6f, 1.0f}, 3.0f, 0.12f, 1, 0.3f);
                break;
            case kEvPartDown:
                burst({e.x, 2.5f, face - 0.3f}, 30, {2.4f, 1.0f, 0.3f}, 6.0f, 0.3f, 0, 0.7f);
                burst({e.x, 2.5f, face - 0.3f}, 10, {0.3f, 0.25f, 0.25f}, 3.0f, 0.8f, 2, 1.5f, 0.5f);
                kick(0.35f);
                break;
            case kEvCoreHit:
                sceneFlash = maxv(sceneFlash, reduceFlashing ? 0.06f : 0.12f);
                kick(0.45f);
                burst({w.launcherX, 1.0f, 0.6f}, 16, {2.4f, 0.3f, 0.3f}, 4.0f, 0.2f, 1, 0.5f);
                break;
            case kEvWin: {
                breakChunks(4);
                fallT_ = 0;
                kick(1.0f);
                slowMotion(0.3f, 0.7f);
                for (int k = 0; k < w.e.n; ++k) burst({w.e.x[k], 0.7f, w.e.z[k]}, 4, gloom * 1.8f, 3.0f, 0.2f, 0, 0.6f);
                for (int k = 0; k < 6; ++k) burst({rr(-5, 5), rr(2, 14), face + rr(0, 4)}, 14, {0.5f, 0.45f, 0.45f}, 5.0f, 1.2f, 2, 2.4f, 0.3f);
                burst({0, 8, face}, 60, flood * 2.4f, 12.0f, 0.3f, 0, 1.4f);
                spawn({0, 0.05f, face - 2}, {0, 0, 0}, flood * 2.0f, 1, 14.0f, 4, 1.2f, 0.4f);
                break;
            }
            case kEvLose:
                burst({w.launcherX, 1.2f, 0.5f}, 40, {0.2f, 0.1f, 0.3f}, 5.0f, 0.4f, 2, 1.4f);
                kick(0.8f);
                break;
            case kEvGeodeAppear:
                burst({e.x, 1.2f, e.z}, 10, {1.6f, 1.8f, 2.2f}, 2.0f, 0.18f, 0, 0.6f);
                break;
            case kEvGeodeHit:
            case kEvPlateHit:
                if ((w.tickCount % 3) == 0) burst({e.x, 1.0f, e.z}, 2, {1.4f, 2.0f, 2.4f}, 3.0f, 0.12f, 3, 0.4f);
                break;
            case kEvPlateBreak:
                burst({e.x, 0.8f, e.z}, 16, {1.0f, 1.4f, 2.0f}, 4.0f, 0.18f, 3, 0.6f);
                break;
            case kEvGeodeOpen:
            case kEvRingOpen:
                burst({e.x, 1.2f, e.z}, 40, {2.0f, 1.8f, 1.0f}, 7.0f, 0.22f, 3, 0.8f);
                spawn({e.x, 0.05f, e.z}, {0, 0, 0}, {2.4f, 2.0f, 0.8f}, 1, 3.0f, 4, 0.5f, 0.5f);
                kick(0.2f);
                break;
            case kEvGeodeLost:
                burst({e.x, 1.0f, e.z}, 8, {0.5f, 0.5f, 0.6f}, 1.5f, 0.3f, 2, 0.8f);
                break;
            case kEvRingCharge:
                if ((w.tickCount % 4) == 0) burst({e.x, 1.3f, e.z}, 2, {2.4f, 2.0f, 0.6f}, 2.0f, 0.15f, 0, 0.4f);
                break;
            case kEvUpgrade:
                upgradePunch_ = 1;
                spawn({w.launcherX, 0.05f, 0.3f}, {0, 0, 0}, {2.4f, 2.0f, 0.7f}, 1, 3.5f, 4, 0.6f, 0.4f);
                burst({w.launcherX, 1.3f, 0.3f}, 24, {2.4f, 2.0f, 0.8f}, 4.0f, 0.15f, 0, 0.7f, 1.0f);
                break;
            case kEvPowerUp: {  // a power-up taken: its colour bursts from the lantern
                const V3 c = lin(rgb(kPowerUpDefs[clampv(e.a, 1, kPowerUps - 1)].color)) * 2.2f;
                upgradePunch_ = 1;
                spawn({w.launcherX, 0.05f, 0.3f}, {0, 0, 0}, c, 1, 3.0f, 4, 0.5f, 0.5f);
                burst({w.launcherX, 1.3f, 0.4f}, 36, c, 6.0f, 0.18f, 0, 0.7f, 1.0f);
                kick(0.25f);
                break;
            }
            case kEvNova:  // NOVA's ring round the lantern
                spawn({e.x, 0.06f, e.z}, {0, 0, 0}, {2.4f, 2.3f, 2.0f}, 1, 1.0f, 4, 0.45f, 8.0f);
                burst({e.x, 0.8f, e.z}, 20, {2.4f, 2.2f, 1.8f}, 7.0f, 0.15f, 0, 0.4f);
                break;
            case kEvPulse:  // PULSE: a wave of light rolling up the low lane
                spawn({e.x, 0.06f, e.z}, {0, 0, 0}, {2.6f, 2.4f, 1.6f}, 1, 1.2f, 4, 0.7f, 16.0f);
                spawn({e.x, 0.08f, e.z}, {0, 0, 0}, {1.6f, 2.2f, 2.6f}, 1, 0.8f, 4, 0.55f, 11.0f);
                burst({e.x, 0.8f, e.z + 1.0f}, 40, {2.6f, 2.4f, 1.6f}, 9.0f, 0.18f, 0, 0.5f, 0.3f);
                kick(0.35f);
                break;
            case kEvBank:  // OVERCHARGE banking: a gold ring tightening round the lantern, brighter as it fills
                spawn({e.x, 0.07f, 0.4f}, {0, 0, 0}, V3{2.6f, 2.0f, 0.8f} * (0.5f + float(e.v) / 100.0f), 1, 1.4f, 4, 0.25f, -3.0f);
                burst({e.x, 1.2f, 0.4f}, 3 + int(e.v / 25), {2.6f, 2.1f, 0.9f}, 1.5f, 0.1f, 0, 0.3f, 1.5f);
                break;
            case kEvComet:  // OVERCHARGE loosed: the comet leaves with a flash
                spawn({e.x, 1.2f, 1.2f}, {0, 0, 4.0f}, {2.8f, 2.4f, 1.6f}, 1, 1.4f, 0, 0.25f, 2.0f);
                burst({e.x, 1.2f, 1.2f}, 30, {2.8f, 2.3f, 1.2f}, 7.0f, 0.16f, 0, 0.45f, 0.6f);
                kick(0.3f);
                break;
            case kEvCombo:  // the combo climbs a step: gold from the lantern, more each step
                burst({w.launcherX, 1.3f, 0.6f}, 8 + 2 * e.a, {2.6f, 2.1f, 0.8f}, 4.0f + 0.3f * float(e.a), 0.14f, 0, 0.5f, 1.2f);
                break;
            case kEvComboBreak:
                burst({w.launcherX, 1.0f, 0.6f}, 14, {0.7f, 0.6f, 0.8f}, 3.0f, 0.2f, 2, 0.6f, 0.4f);
                break;
            case kEvFormula:  // a formula row completed: gold at its last gate
                if (e.a >= 0 && e.a < w.def.formulaCount && t_ - formulaPopT_[e.a] > 0.35f) {
                    formulaPopT_[e.a] = t_;
                    burst({e.x, 1.4f, e.z}, 18, {2.6f, 2.1f, 0.7f}, 5.0f, 0.15f, 0, 0.5f, 1.0f);
                    spawn({e.x, 0.06f, e.z}, {0, 0, 0}, {2.6f, 2.1f, 0.7f}, 1, 0.6f, 4, 0.4f, 6.0f);
                }
                break;
            case kEvTowerFire: {
                Beam& b = beams_[beamHead_];
                beamHead_ = (beamHead_ + 1) % 96;
                V3 c{2.4f, 2.0f, 0.8f};
                if (e.b == 1 || e.b == 2) c = {2.4f, 1.2f, 0.5f};
                if (e.b == 3) c = {1.8f, 1.0f, 2.4f};
                if (e.b == 4) c = {0.6f, 1.8f, 2.6f};
                b = Beam{{e.x, e.b == 4 ? 1.5f : 1.1f, e.z}, {e.x2, 0.7f, e.z2}, c, 0.04f, 0, 0, 0.08f, 0};
                if (e.b == 2) burst({e.x2, 2.0f, e.z2}, 8, c, 3.0f, 0.2f, 0, 0.4f);
                break;
            }
            case kEvTowerHit: burst({e.x, 1.0f, e.z}, 6, {2.0f, 1.2f, 0.4f}, 3.0f, 0.12f, 1, 0.3f); break;
            case kEvTowerDown:
                burst({e.x, 0.8f, e.z}, 24, {2.4f, 0.9f, 0.3f}, 5.0f, 0.25f, 0, 0.6f);
                burst({e.x, 0.8f, e.z}, 8, {0.3f, 0.28f, 0.3f}, 2.0f, 0.6f, 2, 1.4f, 0.4f);
                kick(0.3f);
                break;
            case kEvTowerUp:
                if (e.a >= 0 && e.a < kMaxTowers) towerRise_[e.a] = 0.0f;
                burst({e.x, 0.3f, e.z}, 16, flood * 2.0f, 3.0f, 0.2f, 0, 0.6f, 1.0f);
                break;
            case kEvAlly:
                if (e.b == 0) {
                    spawn({e.x, 0.05f, e.z}, {0, 0, 0}, {2.0f, 1.6f, 0.8f}, 1, 2.2f, 4, 0.4f, 0.5f);
                    burst({e.x, 0.4f, e.z}, 8, {0.5f, 0.45f, 0.4f}, 3.0f, 0.4f, 2, 0.9f, 0.4f);
                    kick(0.1f);
                } else if (e.b == 4) {
                    burst({0, 4, face}, 40, {2.6f, 1.2f, 0.3f}, 8.0f, 0.35f, 0, 0.8f);
                    kick(0.5f);
                } else if (e.b == 5) {
                    burst({e.x, 1.2f, e.z}, 20, {0.6f, 0.55f, 0.6f}, 3.0f, 0.4f, 6, 1.0f);
                }
                break;
            case kEvPower:
                if (e.a == kUMeteor) {
                    Beam& b = beams_[beamHead_];
                    beamHead_ = (beamHead_ + 1) % 96;
                    b = Beam{{e.x + 3.0f, 18.0f, e.z + 6.0f}, {e.x, 0.3f, e.z}, {2.6f, 1.2f, 0.3f}, 0.4f, 0, 0, 0.25f, 0};
                    spawn({e.x, 0.05f, e.z}, {0, 0, 0}, {2.6f, 1.0f, 0.2f}, 1, 3.5f, 4, 0.6f, 0.6f);
                    burst({e.x, 0.8f, e.z}, 40, {2.6f, 1.2f, 0.3f}, 7.0f, 0.3f, 0, 0.8f);
                    burst({e.x, 0.8f, e.z}, 12, {0.35f, 0.3f, 0.3f}, 3.0f, 0.9f, 2, 1.8f, 0.4f);
                    kick(0.5f);
                } else if (e.a == kUTidal) {
                    for (int k = 0; k < 9; ++k) spawn({-4.0f + float(k), 0.05f, 1.5f}, {0, 0, 10.0f}, {0.6f, 1.6f, 2.4f}, 1, 1.4f, 4, 1.2f, 1.0f);
                    kick(0.2f);
                } else if (e.a == kUSingularity) {
                    for (int k = 0; k < 30; ++k) {
                        const float a = rr(0, 6.28f);
                        spawn({e.x + std::cos(a) * 4.0f, 0.8f, e.z + std::sin(a) * 4.0f}, {-std::cos(a) * 4.0f, 0, -std::sin(a) * 4.0f}, {0.8f, 0.3f, 1.6f}, 1, 0.18f, 0, 1.0f);
                    }
                } else if (e.a == kUTimeWarp) {
                    sceneFlash = maxv(sceneFlash, 0.08f);
                } else if (e.a == kUOverdrive) {
                    burst({w.launcherX, 1.4f, 0.5f}, 20, {2.4f, 2.4f, 1.6f}, 3.0f, 0.15f, 0, 0.5f, 1.0f);
                }
                break;
            case kEvBlessing:
                spawn({w.launcherX, 0.05f, 0.5f}, {0, 0, 0}, {2.6f, 2.0f, 0.8f}, 1, e.a == kUWard ? 14.0f : 5.0f, 4, 0.8f, 0.4f);
                burst({w.launcherX, 1.4f, 0.5f}, 50, {2.6f, 2.2f, 1.0f}, 8.0f, 0.2f, 0, 0.9f, 0.8f);
                kick(0.4f);
                break;
            case kEvBarrierHit:
                if ((w.tickCount % 3) == 0) burst({e.x + rr(-0.8f, 0.8f), 0.9f, e.z}, 2, {0.8f, 0.7f, 0.8f}, 3.0f, 0.12f, 3, 0.4f);
                break;
            case kEvBarrierBreak:
                burst({e.x, 0.8f, e.z}, 30, {0.6f, 0.55f, 0.65f}, 5.0f, 0.25f, 6, 0.9f);
                kick(0.2f);
                break;
            case kEvBarrierRise: burst({e.x, 0.3f, e.z}, 14, {0.4f, 0.35f, 0.3f}, 3.0f, 0.4f, 2, 1.0f, 0.5f); break;
            case kEvMineBoom:
                burst({e.x, 0.4f, e.z}, 24, {2.4f, 1.0f, 0.3f}, 5.0f, 0.25f, 0, 0.5f);
                spawn({e.x, 0.05f, e.z}, {0, 0, 0}, {2.4f, 0.9f, 0.3f}, 1, 2.2f, 4, 0.4f, 0.6f);
                kick(0.15f);
                break;
            case kEvShotErased:  // the shots' own puffs show where (the fizzles above); this event's place is a guess
                break;
            case kEvConvert:
                burst({e.x, 0.8f, e.z}, 6, gloom * 1.4f, 2.0f, 0.25f, 0, 0.5f);
                break;
            default: break;
        }
        (void)at;
    }
    // Flashes of hits on enemies (by index; a compaction moves them, which only shifts a short flash).
    for (int i = 0; i < w.e.n && i < kMaxEnemies; ++i)
        if (w.e.lastHit[i] == w.tickCount - 1) enemyFlash_[i] = 0.6f;
}

void View::update(const World& w, float dt, bool paused) {
    if (slowLeft_ > 0) {
        slowLeft_ -= dt;
        timeScale_ = slowScale_;
        if (slowLeft_ <= 0) timeScale_ = 1;
    }
    const float sdt = paused ? 0 : dt;
    t_ += sdt;
    trauma_ = maxv(0.0f, trauma_ - dt * 1.6f);
    const float sh = trauma_ * trauma_ * tune.shakeMax * (reduceFlashing ? 0.5f : 1.0f);
    shake_ = {sh * (rr(-1, 1)), sh * rr(-1, 1) * 0.6f, 0};
    follow_ += (w.launcherX * 0.18f - follow_) * minv(1.0f, dt * 3.0f);
    sceneFlash = maxv(0.0f, sceneFlash - dt * 2.5f);
    faceFlash_ = maxv(0.0f, faceFlash_ - dt * 3.0f);
    upgradePunch_ = maxv(0.0f, upgradePunch_ - dt * 2.0f);
    for (float& f : gateFlash_) f = maxv(0.0f, f - dt * 4.0f);
    for (float& f : enemyFlash_) f = maxv(0.0f, f - dt * 4.0f);
    for (float& f : towerRise_) f = minv(1.0f, f + dt * 2.0f);
    for (Number& n : nums_) n.t += sdt;
    for (Beam& b : beams_) b.t += sdt;
    if (fallT_ >= 0) {
        fallT_ += sdt;
        dawn = minv(1.0f, fallT_ / 2.5f);
    }
    // broken chunks fall, bounce once, sink
    for (int c = 0; c < 48; ++c) {
        Chunk& k = chunk_[c];
        if (!k.broken || k.scale <= 0) continue;
        k.vel.y -= 14.0f * sdt;
        k.off = k.off + k.vel * sdt;
        k.angle += k.spin * sdt;
        if (k.off.y < -8.0f) k.scale = maxv(0.0f, k.scale - sdt * 1.5f);
    }
    // weather
    const WorldLook& L = worldLook(clampv(w.def.world, 0, kWorlds - 1));
    weatherAcc_ += sdt * (tier_ == 0 ? 10.0f : 22.0f);
    while (weatherAcc_ >= 1.0f) {
        weatherAcc_ -= 1.0f;
        const V3 p{rr(-9, 9), rr(0.5f, 12), rr(-2, w.def.len + 8)};
        switch (L.weather) {
            case 2: spawn(p, {rr(-0.3f, 0.3f), -0.8f, 0}, {0.5f, 0.25f, 0.15f}, 1, 0.06f, 5, 6.0f); break;
            case 3: spawn(p, {rr(-0.4f, 0.4f), -1.2f, rr(-0.2f, 0.2f)}, {1.4f, 1.5f, 1.7f}, 1, 0.06f, 5, 6.0f); break;
            case 4: spawn(p, {rr(-0.3f, 0.3f), 0.3f, 0}, {0.8f, 1.6f, 0.4f}, 1, 0.07f, 5, 6.0f); break;
            case 5: spawn({p.x, 12, p.z}, {0, -14, -1}, {0.6f, 0.7f, 0.9f}, 0.6f, 0.05f, 1, 1.0f); break;
            case 6: spawn({p.x, 0.2f, p.z}, {0, 1.2f, 0}, {0.6f, 1.4f, 1.4f}, 1, 0.07f, 5, 5.0f); break;
            case 7: spawn(p, {2.0f, 0.1f, 0}, {1.2f, 0.9f, 0.5f}, 0.7f, 0.05f, 5, 4.0f); break;
            case 8: spawn(p, {rr(-1, 1), 2.0f, 0}, {2.0f, 1.2f, 0.3f}, 1, 0.04f, 1, 1.2f); break;
            case 9: spawn(p, {0, 0.05f, -0.4f}, {1.2f, 1.1f, 1.6f}, 1, 0.05f, 5, 8.0f); break;
            default: spawn(p, {rr(-0.2f, 0.2f), 0.2f, 0}, L.flood * 1.2f, 1, 0.05f, 5, 6.0f); break;
        }
    }
}

// ---- the frame ---------------------------------------------------------------------------------------------------
void View::build(const World& w, float alpha, FrameDraw& fd, UiBatch& labels, const Layout& L, bool labelsOn) {
    const int wi = clampv(w.def.world, 0, kWorlds - 1);
    const WorldLook& look = worldLook(wi);
    const float a = alpha, len = w.def.len, face = w.m.faceZ;
    const float lf = lift * lift * (3.0f - 2.0f * lift);
    cam.place(follow_ * (1.0f - lf), shake_ + V3{0, 6.0f, -5.0f} * lf);
    // ---- frame uniforms
    FrameUniforms& fu = fd.fu;
    std::memcpy(fu.viewProj, cam.viewProj.m, sizeof fu.viewProj);
    fu.camPos = V4(cam.eyeNow, len);
    fu.camRight = V4(cam.right, tune.shotGlow);  // w: the shots' own light (halos, streaks), on top of the glow
    fu.camUp = V4(cam.up, 0);
    fu.time = V4(std::fmod(t_, 1000.0f), dawn, 1, float(tier_));
    // A low sun from the side and in front: the mountain's face takes a warm key light, the lane a grazing one; the glow
    // that burns behind the mountain is the sky's, not this light.
    const V3 sd = normalize(V3{look.sunDir.x * 1.8f, look.sunDir.y, -0.75f});
    const float dawnK = dawn * 0.55f;  // the dawn warms the world; it never washes it out
    fu.sunDir = V4(sd, look.sunStrength * (1.0f + dawnK * 0.6f));
    fu.sunColor = V4(lerp(look.sunColor, V3{1.0f, 0.92f, 0.75f}, dawnK), look.rim);
    fu.skyAmb = V4(lerp(look.skyAmb, V3{0.7f, 0.62f, 0.5f}, dawnK * 0.6f), 0);
    fu.groundAmb = V4(look.groundAmb, 0);
    fu.fog = V4(lerp(look.fog, V3{0.95f, 0.75f, 0.55f}, dawnK * 0.5f), look.fogDensity);
    fu.lane = V4(kHW, len, 1.3f * tune.glowStrength, face);
    fu.flood = V4(lin(look.flood) * 1.0f, 1.0f / (len + 4.0f));
    fu.gloomGlow = V4(look.gloom, 0);
    fu.skyTop = V4(lerp(look.skyTop, V3{0.35f, 0.45f, 0.75f}, dawnK * 0.6f), 0);
    fu.skyHorizon = V4(lerp(look.skyHorizon, V3{1.0f, 0.8f, 0.55f}, dawnK * 0.7f), 0);
    fu.skyGlow = V4(look.skyGlow * (1.0f + dawnK), look.glowSize);
    fu.world = V4(float(wi), float(look.weather), look.cloud, reduceFlashing ? 1.0f : 0.0f);
    fu.laneA = V4(look.laneA, look.tile);
    fu.laneB = V4(look.laneB, tune.glowStrength);  // w: the glow (the owner, 2026-11-28: all of it 30% down)
    fu.laneC = V4(look.laneC, look.inlay);
    fu.shake = V4(0, 0, 0, sceneFlash * (reduceFlashing ? 0.5f : 1.0f));
    fd.sun = V4(0.5f - 0.2f * sd.x, 0.86f, look.glowSize, look.stars);  // behind the mountain
    // ---- instances
    int n = 0;
    auto put = [&](int mesh, u8 prog, V3 p, float yaw, V3 scale, float flash, V3 tint, float glow, float phase = 0, float rate = 0) {
        if (mesh < 0 || n >= kInst) return;
        MeshInst& q = inst_[n];
        q.a[0] = p.x, q.a[1] = p.y, q.a[2] = p.z, q.a[3] = yaw;
        if (prog == kProgCreature) q.b[0] = scale.x, q.b[1] = phase, q.b[2] = rate, q.b[3] = flash;
        else q.b[0] = scale.x, q.b[1] = scale.y, q.b[2] = scale.z, q.b[3] = flash;
        q.c[0] = tint.x, q.c[1] = tint.y, q.c[2] = tint.z, q.c[3] = glow;
        instMesh_[n] = mesh;
        instProg_[n] = prog;
        ++n;
    };
    const V3 one{1, 1, 1};
    int nd = 0;  // decals: shadows first
    auto shadow = [&](float x, float z, float r, float alphaS) {
        if (nd >= Renderer::kMaxDecals) return;
        DecalInst& d = decals_[nd++];
        d.pos[0] = x, d.pos[1] = z, d.pos[2] = r, d.pos[3] = r * 0.8f;
        d.col[0] = d.col[1] = d.col[2] = 0, d.col[3] = alphaS;
        d.info[0] = 0, d.info[1] = 0, d.info[2] = 0, d.info[3] = 0;
    };
    // the lantern(s) and its barrels
    const float lx0 = w.launcherX;
    const float punch = 1.0f + upgradePunch_ * 0.15f;
    // The lantern stands at z 0.05 so its lens is the muzzle; twin lanterns are pods beside it; the core's pips light
    // its rim (GLOWTIDE's ring, the back half, toward the camera).
    const float lit = 1.0f + (w.firing ? 0.4f : 0.0f);
    for (int k = 0; k < w.lanternCount(); ++k) {
        const float lx = w.lanternX(k);
        if (k == 0) {
            put(lantern_, kProgStatic, {lx, 0, 0.05f}, 0, one * punch, 0, one, lit);
            shadow(lx, 0.05f - 0.5f * punch, 1.35f * punch, 0.6f);
        } else {
            put(pod_, kProgStatic, {lx, 0, 0.05f}, 0, one * punch, 0, one, lit);
            shadow(lx, -0.1f, 0.4f * punch, 0.5f);
            // its arm, from the lantern beside it toward the middle (the main for the first two, the pod inside after)
            const int side = (k & 1) ? 1 : 0;
            put(k >= 3 ? armPod_[side] : armMain_[side], kProgStatic, {w.lanternX(k >= 3 ? k - 2 : 0), 0, 0.05f}, 0, one, 0, one, lit);
        }
    }
    {
        const int n = clampv(w.coreMax, 1, 12), on = clampv(w.core, 0, n);
        for (int k = 0; k < n; ++k) {
            const float a = 3.14159f * (0.1f + 0.8f * float(k) / float(maxv(1, n - 1)));
            const V3 p{lx0 - std::cos(a) * 1.12f * punch, 0.06f, 0.05f - (0.5f + std::sin(a) * 1.12f) * punch};
            const bool full = k < on;
            put(pip_, kProgStatic, p, 0, one * punch, 0, full ? V3{1.0f, 0.82f, 0.45f} : V3{0.16f, 0.14f, 0.26f}, full ? 1.3f : 0.0f);
        }
    }
    static const V3 kSlot[4] = {{-0.58f, 1.0f, -0.75f}, {0.58f, 1.0f, -0.75f}, {-0.62f, 0.62f, -0.05f}, {0.62f, 0.62f, -0.05f}};
    for (int b = 0; b < w.barrelCount; ++b) {
        const int u = w.barrels[b];
        put(barrel_[u], kProgStatic, V3{lx0, 0, 0.05f} + kSlot[b] * punch, 0, one * (1.2f * punch), 0, one, 1.0f);
    }
    // towers, mines, the barricade
    for (int k = 0; k < kMaxTowers; ++k) {
        const Tower& T = w.towers[k];
        if (!T.kind) continue;
        const float rise = towerRise_[k];
        const bool down = T.pips <= 0;
        put(tower_[T.kind], kProgStatic, {T.x, -1.2f * (1.0f - rise) - (down ? 0.8f : 0.0f), T.z}, T.x > 0 ? -0.4f : 0.4f, one * 1.1f, 0,
            down ? V3{0.4f, 0.4f, 0.45f} : one, down ? 0.1f : 1.0f);
        shadow(T.x, T.z, 0.7f, 0.5f);
    }
    for (int k = 0; k < w.mineCount; ++k) put(mine_, kProgStatic, {w.mines[k].x, 0, w.mines[k].z}, 0, one, 0, one, w.mines[k].armIn > 0 ? 0.1f : 1.0f);
    if (w.spikeHp > 0)
        for (int k = 0; k < 10; ++k) put(spikes_, kProgStatic, {-4.5f + float(k), 0, 7.0f}, 0, {1, 0.7f + 0.3f * w.spikeHp / maxv(1.0f, w.spikeHpMax), 1}, 0, one, 0.2f);
    // allies
    if (w.rank(kUGolem))
        for (int g = 0; g < 2; ++g) {
            const Ally& G = w.golems[g];
            if (!G.alive) continue;
            put(ally_[kUGolem], kProgCreature, {G.x, 0, G.z}, 0, one * 0.85f, 0, one, 1.0f, t_, 1.0f);
            shadow(G.x, G.z, 1.0f, 0.6f);
        }
    for (int k = 0; k < kMaxKnights; ++k) {
        const Ally& K = w.knights[k];
        if (!K.alive) continue;
        put(ally_[kUKnights], kProgCreature, {K.x, 0, K.z}, 0, one, 0, one, 1.0f, t_ + float(k) * 0.13f, 2.0f);
    }
    if (const int r = w.rank(kUDrones)) {
        const int nd2 = minv(kMaxDrones, int(kUpgrades[kUDrones].rate[minv(2, r - 1)]));
        for (int d = 0; d < nd2; ++d) {
            const float an = w.droneAngle + 6.2831853f * float(d) / float(nd2);
            put(ally_[kUDrones], kProgStatic, {lx0 + 1.6f * std::cos(an), 1.6f + 0.1f * std::sin(t_ * 4 + float(d)), 2.2f + 1.2f * std::sin(an)}, an, one, 0, one, 1.2f);
        }
    }
    if (w.phoenixT >= 0) {
        float px, pz;
        if (w.phoenixT < 0.5f) px = -4.2f, pz = 1.0f + (face - 1.5f) * (w.phoenixT / 0.5f);
        else px = 4.2f, pz = face - 0.5f - (face - 1.5f) * ((w.phoenixT - 0.5f) / 0.5f);
        put(ally_[kUPhoenix], kProgCreature, {px, 2.2f, pz}, w.phoenixT < 0.5f ? 0.0f : 3.14159f, one * 1.4f, 0, one, 1.5f, t_, 1.0f);
        spawn({px, 2.2f, pz}, {rr(-0.5f, 0.5f), 0.5f, w.phoenixT < 0.5f ? -2.0f : 2.0f}, {2.6f, 1.0f, 0.3f}, 1, 0.35f, 0, 0.6f);
    }
    // gates: posts, lintel, glass
    int ng = 0;
    for (int g = 0; g < w.def.gateCount; ++g) {
        if (w.gateGone[g] || gateHidden(w, g)) continue;
        const Gate& G = w.def.gates[g];
        const int kind = w.gateKindNow(g);
        const float hw = w.gateHwNow(g);
        const float gx = w.gateX[g] + w.m.gearOffset;
        const float flash = gateFlash_[g];
        const bool off = !w.gateWorking(g);
        const int pk = clampv(kind, 0, kGateKinds - 1);
        put(post_[pk], kProgStatic, {gx - hw - 0.1f, 0, G.z}, 0, one, flash * 0.3f, off ? V3{0.4f, 0.4f, 0.5f} : one, off ? 0.2f : 1.0f + flash);
        put(post_[pk], kProgStatic, {gx + hw + 0.1f, 0, G.z}, 0, one, flash * 0.3f, off ? V3{0.4f, 0.4f, 0.5f} : one, off ? 0.2f : 1.0f + flash);
        put(lintel_, kProgStatic, {gx, 2.05f, G.z}, 0, {2.0f * hw + 0.4f, 1, 1}, 0, one, off ? 0.2f : 1.0f + flash);
        if (ng < Renderer::kMaxGlass) {
            GlassInst& q = glass_[ng++];
            const V3 c = lin(rgb(gateColor(kind)));
            const bool gold = w.tickCount < w.gateGoldUntil[g];
            const V3 cc = gold ? V3{1.4f, 1.0f, 0.3f} : c;
            q.a[0] = gx, q.a[1] = G.z, q.a[2] = hw, q.a[3] = 2.0f;
            q.col[0] = cc.x, q.col[1] = cc.y, q.col[2] = cc.z, q.col[3] = 1.0f;
            // a calculator gate's buffer fills its glass over its second (the owner: "a nice gate visual for the buffer")
            const int age = w.tickCount - w.gateBatchStart[g];
            const bool buffering = kind >= kGAdd && kind <= kGEquation && kind != kGPi && w.gateBatchN[g] > 0 && age < 60;
            q.info[0] = buffering ? 1.0f + float(age) / 60.0f : 0.0f;
            q.info[1] = flash, q.info[2] = 1.0f, q.info[3] = off ? 1.0f : 0.0f;
        }
    }
    // formula rows: a gold rail on the lane from gate to gate
    for (int f = 0; f < w.def.formulaCount; ++f) {
        const FormulaRow& F = w.def.formulas[f];
        for (int q = 0; q + 1 < F.n; ++q) {
            const int a = F.gates[q], b = F.gates[q + 1];
            if (w.gateGone[a] || w.gateGone[b]) continue;
            const float za = w.def.gates[a].z, zb = w.def.gates[b].z, xa = w.gateX[a], xb = w.gateX[b];
            const float yaw = std::atan2(zb - za, xb - xa), len = std::sqrt((zb - za) * (zb - za) + (xb - xa) * (xb - xa));
            put(lintel_, kProgStatic, {(xa + xb) * 0.5f, 0.12f, (za + zb) * 0.5f}, -yaw, {len, 0.6f, 0.6f}, 0, {1.6f, 1.2f, 0.4f}, 1.8f);
        }
    }
    // barriers (walls one metre a segment), bumpers, snuffers, rings, geodes
    for (int b = 0; b < w.def.barrierCount; ++b) {
        if (w.barrierHealth[b] <= 0) continue;
        const Barrier& B = w.def.barriers[b];
        const float x0 = B.x0 + w.barrierShift[b], x1 = B.x1 + w.barrierShift[b];
        put(barrier_, kProgStatic, {(x0 + x1) * 0.5f, 0, B.z}, 0, {x1 - x0, 1, 1}, 0, one, 1.0f);
    }
    for (int b = 0; b < w.def.bumperCount; ++b) {
        const Bumper& B = w.def.bumpers[b];
        put(bumper_, kProgStatic, {B.x, 0, B.z}, 0, one * (B.r / 0.9f), 0, one, 1.0f);
        shadow(B.x, B.z, B.r * 1.3f, 0.5f);
    }
    for (int k = 0; k < w.def.snufferCount; ++k) put(snuffer_, kProgStatic, {w.snufferX[k], 0.1f, w.def.snuffers[k].z}, t_ * 2.0f, one, 0, one, 1.0f);
    for (int r = 0; r < w.def.ringCount; ++r)
        if (w.ringState[r] == 1) put(ring_, kProgStatic, {w.def.rings[r].x, 0, w.def.rings[r].z}, 0, one, 0, one,
                                     1.0f + float(double(w.ringCharge[r]) / double(maxv<i64>(1, w.def.rings[r].charge))) * 2.0f);
    for (int g = 0; g < w.def.geodeCount; ++g) {
        if (w.geodeState[g] != 1) continue;
        const Geode& G = w.def.geodes[g];
        const float bob = 0.6f + 0.15f * std::sin(t_ * 2.0f + float(g));
        const bool orb = G.kind == kGeodeBoost && G.power;  // a power-up's orb glows its own colour, pulsing
        const V3 tint = orb ? lin(rgb(kPowerUpDefs[G.power].color)) * 1.4f : one;
        const float pulse = orb ? 1.6f + 0.5f * std::sin(t_ * 6.0f + float(g)) : 1.3f;
        put(geode_[clampv(int(G.kind), 0, 6)], kProgStatic, {w.geodeX[g], bob, w.geodeZ[g]}, t_ * 0.7f + float(g), one * (G.radius / 0.9f), 0, tint, pulse);
        if (w.geodeShield[g] > 0) put(barrier_, kProgStatic, {w.geodeX[g], 0, w.geodeZ[g] - tune.plateGap}, 0, {tune.plateWidth, 0.8f, 0.6f}, 0, {0.8f, 0.9f, 1.2f}, 1.5f);
        shadow(w.geodeX[g], w.geodeZ[g], 0.8f, 0.4f);
    }
    // enemies
    for (int i = 0; i < w.e.n; ++i) {
        if (w.e.hp[i] <= 0 && !(kEnemies[w.e.kind[i]].traits & kTHeads)) continue;
        const int kind = w.e.kind[i];
        const EnemyDef& D = kEnemies[kind];
        if (w.e.state[i] == kEsBurrowed) {
            if ((w.tickCount + i) % 6 == 0) spawn({w.e.x[i], 0.1f, w.e.z[i]}, {rr(-0.5f, 0.5f), 1.0f, 0}, {0.35f, 0.28f, 0.2f}, 0.7f, 0.25f, 6, 0.5f);
            continue;
        }
        const float x = w.e.xp[i] + (w.e.x[i] - w.e.xp[i]) * a;
        const float z = w.e.zp[i] + (w.e.z[i] - w.e.zp[i]) * a;
        const float h = w.e.height[i];
        const bool far = z > len * 0.62f || tier_ == 0;
        const int mesh = creature_[kind][far ? 1 : 0] >= 0 ? creature_[kind][far ? 1 : 0] : creature_[kEGloom][0];
        V3 tint = one;
        float glow = 1.0f;
        if (w.e.elite[i]) tint = {1.25f, 1.1f, 0.7f}, glow = 1.6f;
        if (w.e.frozen[i] > 0) tint = {0.6f, 0.9f, 1.4f};
        else if (w.e.chill[i] > 0) tint = tint * V3{0.8f, 0.95f, 1.2f};
        if (w.e.burnT[i] > 0) tint = tint * V3{1.4f, 0.9f, 0.6f}, glow += 0.5f;
        if (w.enemyPhased(i)) tint = tint * 0.35f, glow *= 0.5f;
        if (w.enemyHidden(i)) tint = tint * 0.15f, glow = 0.2f;
        const float scale = D.radius * 1.85f * (w.e.elite[i] ? 1.12f : 1.0f);
        const float yaw = (D.verb == kVSideways) ? 1.5708f : 0.0f;
        const float flash = (i < kMaxEnemies ? enemyFlash_[i] : 0.0f) * 0.6f;
        const float rate = D.speed * 0.9f / maxv(0.3f, D.radius * 1.55f);
        put(mesh, kProgCreature, {x, h, z}, yaw, one * scale, flash, tint, glow, t_ + float(w.e.seed[i]) * 0.07f, rate);
        if (nd < Renderer::kMaxDecals / 2) shadow(x, z, D.radius * 1.2f, h > 0.4f ? 0.25f : 0.45f);
    }
    // ammunition that reads as an object
    for (int i = 0; i < w.s.n; ++i) {
        const int k = w.s.kind[i];
        if (k == 0 || ammo_[k] < 0) continue;
        const float x = w.s.xp[i] + (w.s.x[i] - w.s.xp[i]) * a;
        const float z = w.s.zp[i] + (w.s.z[i] - w.s.zp[i]) * a;
        float y = 0.6f;
        if (k == kUMortar) {  // an arc to its landing point
            const float dz = maxv(0.1f, w.s.tz[i] - w.s.z0[i]);
            const float u = clampv((z - w.s.z0[i]) / dz, 0.0f, 1.0f);
            y = 1.2f + 8.0f * u * (1.0f - u);
        }
        put(ammo_[k], kProgStatic, {x, y, z}, t_ * (k == kUSaw || k == kUGlaive ? 14.0f : 0.0f), one, 0, one, 1.5f);
        if (n >= kInst - 64) break;
    }
    // the mountain and its parts
    if (levelMountain_ >= 1 && mountain_[levelMountain_] >= 0 && w.m.form > 0) {
        const std::vector<V3>& cc = chunkCentre_[levelMountain_];
        const float stageGlow = float(stageShown_) * 0.25f + crackGlow_;
        for (int c = 0; c < 48; ++c) {
            const Chunk& k = chunk_[c];
            const V3 centre = c < int(cc.size()) ? cc[c] : V3{0, 0, 0};
            chunkOff_[c] = V4(k.off, k.angle);
            chunkAxis_[c] = V4(k.axis.x + 1e-3f, k.axis.y, k.axis.z, k.broken ? 0.0f : stageGlow);
            chunkC_[c] = V4(centre, k.broken ? k.scale : 1.0f);
        }
        const float mtTint = 1.0f;
        put(mountain_[levelMountain_], kProgMountain, {w.m.driftX, 0, face}, 0, one, faceFlash_ * 0.015f, one * mtTint, 1.0f);
        // mirages: two ghostly copies
        for (int k = 0; k < w.m.moveCount; ++k)
            if (w.m.moves[k].def.type == kMvMirage)
                for (int s = -1; s <= 1; s += 2) put(mountain_[levelMountain_], kProgMountain, {w.m.driftX + float(s) * 7.0f, 0, face + 2.0f}, 0, one * 0.8f, 0, {0.5f, 0.45f, 0.6f}, 0.6f);
        const int pt = kMountains[w.m.form].partType;
        for (int p = 0; p < w.m.partCount; ++p) {
            const Part& P = w.m.parts[p];
            if (pt && part_[pt] >= 0) put(part_[pt], kProgStatic, {w.m.driftX + P.x, P.alive ? 1.2f : -1.5f, face - 0.4f}, 3.14159f, one * 1.2f, 0,
                                          P.alive ? one : V3{0.3f, 0.3f, 0.3f}, P.alive ? 1.2f : 0.0f);
        }
    }
    // lamp posts along both edges of the causeway (GLOWTIDE's), their globes in the world's own light
    for (float z = 3.0f; z < len - 1.0f; z += 6.5f)
        for (int side = -1; side <= 1; side += 2)
            put(lamp_, kProgStatic, {float(side) * (kHW + 0.32f), 0, z}, 0, one * 1.4f, 0, lin(look.flood) * 0.6f + V3{0.4f, 0.4f, 0.4f}, 1.3f);
    // the world's props in the distance
    for (int k = 0; k < 10; ++k) {
        const float side = (k & 1) ? 1.0f : -1.0f;
        const float z = 6.0f + float(k) * (len / 9.0f);
        const float x = side * (14.0f + 5.0f * float((k * 7) % 3));
        const float y = -5.0f + 2.0f * float((k * 5) % 4) + 0.4f * std::sin(t_ * 0.4f + float(k));
        put(prop_[k % 3], kProgStatic, {x, y, z}, float(k) * 1.3f + t_ * 0.03f, one * (0.7f + 0.2f * float(k % 3)), 0, one, 1.0f);
    }
    // the Armory's model, turning in the upper third of the frame
    if (show_ >= 0) {
        const float D = 10.0f;
        const V3 p = cam.eyeNow + cam.fwd * D + cam.up * (D * std::tan(cam.fovY * 0.5f) * 0.5f) - cam.up * 0.6f;
        put(show_, showProg_, p, t_ * 0.8f, one * showScale_, 0, one, 1.2f, t_, 1.0f);
    }
    // ---- group the instances by mesh into draws (a counting pass; no allocation)
    int counts[Renderer::kMaxMeshes] = {};
    for (int i = 0; i < n; ++i) ++counts[clampv(instMesh_[i], 0, Renderer::kMaxMeshes - 1)];
    int start[Renderer::kMaxMeshes];
    int acc = 0;
    for (int m = 0; m < Renderer::kMaxMeshes; ++m) start[m] = acc, acc += counts[m];
    int cursor[Renderer::kMaxMeshes];
    std::memcpy(cursor, start, sizeof cursor);
    u8 progOf[Renderer::kMaxMeshes] = {};
    for (int i = 0; i < n; ++i) {
        const int m = clampv(instMesh_[i], 0, Renderer::kMaxMeshes - 1);
        sorted_[cursor[m]++] = inst_[i];
        progOf[m] = instProg_[i];
    }
    int ndr = 0;
    for (int m = 0; m < Renderer::kMaxMeshes; ++m) {
        if (!counts[m]) continue;
        MeshDraw& d = draws_[ndr++];
        d.mesh = m;
        d.first = start[m];
        d.count = counts[m];
        d.prog = progOf[m];
        d.rig = nullptr;
        if (d.prog == kProgCreature) {
            for (int k = 0; k < kEKindsTotal; ++k)
                if (creature_[k][0] == m || creature_[k][1] == m) d.rig = &rig_[k];
            for (int u = 0; u < kUCount; ++u)
                if (ally_[u] == m) d.rig = &allyRig_[u];
            if (!d.rig && showRig_ > 0 && m == show_) d.rig = &rig_[showRig_];
        }
    }
    fd.inst = sorted_;
    fd.instCount = n;
    fd.draws = draws_;
    fd.drawCount = ndr;
    fd.chunkOff = chunkOff_;
    fd.chunkAxis = chunkAxis_;
    fd.chunkC = chunkC_;
    // ---- shots
    int ns = 0;
    const V3 flood = lin(look.flood);
    for (int i = 0; i < w.s.n && ns < Renderer::kMaxShots; ++i) {
        const float x = w.s.xp[i] + (w.s.x[i] - w.s.xp[i]) * a;
        const float z = w.s.zp[i] + (w.s.z[i] - w.s.zp[i]) * a;
        V3 col;
        float size, shape;
        shotLook(w.s.kind[i], flood, col, size, shape);
        const i64 rel = w.s.power[i] / maxv<i64>(1, w.def.P);
        const int tier = rel < 10 ? 0 : rel < 100 ? 1 : rel < 1000 ? 2 : rel < 10000 ? 3 : 4;
        if (w.s.kind[i] == 0) {
            // GLOWTIDE's wisp, grown up: it swells with every doubling of its power (a +3 or an x² shows) and heats,
            // gold to white-hot to electric blue-white
            size *= 1.0f + minv(1.2f, 0.14f * std::log2(float(maxv<i64>(1, rel))));
            static const V3 kHeat[5] = {{1.0f, 1.0f, 1.0f}, {1.15f, 1.1f, 1.0f}, {1.25f, 1.25f, 1.35f}, {1.15f, 1.3f, 1.8f}, {0.9f, 1.35f, 2.4f}};
            col = col * kHeat[tier];
        }
        float streak = 1.0f;
        if (const int qr = w.rank(kUQuickfire); qr > 0 && w.s.kind[i] == 0) {
            // QUICKFIRE: the stream runs mint-green (no other effect is that colour) with longer streaks, more each rank
            const float t = 0.55f + 0.15f * float(minv(qr, 3) - 1);
            const V3 mint = V3{0.22f, 1.0f, 0.5f} * ((col.x + col.y + col.z) * 0.55f);  // as bright, far greener
            col = col + (mint - col) * t;
            streak = 1.0f + 0.35f * float(minv(qr, 3));
        }
        if (w.s.state[i] & kSsTurbo) col = col * V3{1.5f, 1.4f, 0.55f};  // TURBO: electric yellow, a long streak
        if (w.s.state[i] & kSsDrift) col = col * V3{0.75f, 0.85f, 1.6f}, size *= 1.3f;  // DRIFT: big and soft blue
        if (w.rank(kUMomentum)) size *= std::sqrt(w.momentumK(i));  // MOMENTUM: it grows as it flies
        if (const int ch = minv(int(w.s.chain[i]), 10); ch > 0 && w.s.kind[i] == 0) {  // the combo: brighter, a touch bigger
            col = col * (1.0f + 0.06f * float(ch));
            size *= 1.0f + 0.02f * float(ch);
        }
        if (w.s.state[i] & kSsStar) col = {2.6f, 2.0f, 0.8f}, shape = 3, size *= 1.4f;
        if (w.s.state[i] & kSsComet) col = {0.95f, 0.66f, 0.26f}, size = 0.6f, shape = 7;  // a heavy gold shot, not a glare (the owner)
        if (w.s.state[i] & kSsBurn) col = col * V3{1.2f, 0.85f, 0.6f};
        if (w.s.state[i] & kSsGolden) col = col * V3{1.3f, 1.05f, 0.45f};
        float y = w.s.kind[i] == 0 ? size * 1.05f : 0.55f;  // a wisp runs on the lane
        // a wisp leaves the lantern's lens in an arc that lands a few metres on
        const float d0 = maxv(z - kMuzzleZ, 0.0f) / 4.5f;
        if (d0 < 1.0f && w.s.kind[i] == 0) y += 0.85f * (1.0f - d0 * d0);
        if (w.s.kind[i] == kUMortar) {
            const float dz = maxv(0.1f, w.s.tz[i] - w.s.z0[i]);
            const float u = clampv((z - w.s.z0[i]) / dz, 0.0f, 1.0f);
            y = 1.2f + 8.0f * u * (1.0f - u);
        }
        // pop: a clone at a gate pops 0.3 -> 1.15 -> 1 in 180 ms, a fired wisp grows 0.5 -> 1 in 90 ms (GLOWTIDE's)
        const float age = (float(w.tickCount - w.s.born[i]) + a) / 60.0f;
        const bool fired = w.s.z0[i] < kMuzzleZ + 0.6f;
        const float pop = fired ? (age < 0.09f ? 0.5f + 0.5f * age / 0.09f : 1.0f)
                                : (age < 0.09f ? 0.3f + 0.85f * age / 0.09f : age < 0.18f ? 1.15f - 0.15f * (age - 0.09f) / 0.09f : 1.0f);
        ShotInst& q = shots_[ns++];
        q.pos[0] = x, q.pos[1] = y, q.pos[2] = z, q.pos[3] = size;
        q.col[0] = col.x, q.col[1] = col.y, q.col[2] = col.z, q.col[3] = pop;
        q.vel[0] = (w.s.x[i] - w.s.xp[i]) * 60.0f * streak, q.vel[1] = float(w.s.seed[i]) / 255.0f,
        q.vel[2] = (w.s.z[i] - w.s.zp[i]) * 60.0f * streak;
        q.vel[3] = shape;
    }
    // the mountain's bubble and the pearl guards' bubbles as soft discs of light
    if (w.m.bubble > 0 && ns < Renderer::kMaxShots) {
        ShotInst& q = shots_[ns++];
        q.pos[0] = w.m.driftX, q.pos[1] = 6.0f, q.pos[2] = face + 1.0f, q.pos[3] = 9.0f;
        q.col[0] = 0.25f, q.col[1] = 0.25f, q.col[2] = 0.32f, q.col[3] = 1.0f;
        q.vel[0] = q.vel[1] = q.vel[2] = 0, q.vel[3] = 5;  // a bubble
    }
    for (int i = 0; i < w.e.n && ns < Renderer::kMaxShots; ++i) {
        if (!(kEnemies[w.e.kind[i]].traits & kTBubble) || w.e.shield[i] <= 0) continue;
        ShotInst& q = shots_[ns++];
        q.pos[0] = w.e.x[i], q.pos[1] = 0.9f, q.pos[2] = w.e.z[i], q.pos[3] = kEnemies[w.e.kind[i]].p[0];
        q.col[0] = 0.22f, q.col[1] = 0.24f, q.col[2] = 0.3f, q.col[3] = 1.0f;
        q.vel[0] = q.vel[1] = q.vel[2] = 0, q.vel[3] = 5;  // a bubble
    }
    // TIME WARP tints the enemy; SINGULARITY's hole
    if (w.tickCount < w.singUntil && ns < Renderer::kMaxShots) {
        ShotInst& q = shots_[ns++];
        q.pos[0] = w.singX, q.pos[1] = 0.8f, q.pos[2] = w.singZ, q.pos[3] = 2.2f;
        q.col[0] = 0.6f, q.col[1] = 0.2f, q.col[2] = 1.2f, q.col[3] = 1.0f;
        q.vel[0] = q.vel[1] = q.vel[2] = 0, q.vel[3] = 5;  // a bubble
    }
    fd.shots = shots_;
    fd.shotCount = ns;
    // ---- decals after the shadows: warnings, pools, mines
    fd.shadowDecals = nd;
    for (int k = 0; k < kMaxStrikes && nd < Renderer::kMaxDecals; ++k) {
        const Strike& S = w.strikes[k];
        if (!S.alive) continue;
        DecalInst& d = decals_[nd++];
        d.pos[0] = S.x, d.pos[1] = S.z, d.pos[2] = d.pos[3] = S.r;
        const V3 c = S.kind == kStLightning ? V3{2.0f, 2.0f, 0.6f} : S.kind == kStShell ? V3{2.0f, 0.6f, 0.2f} : V3{2.2f, 0.5f, 0.2f};
        d.col[0] = c.x, d.col[1] = c.y, d.col[2] = c.z, d.col[3] = 1;
        d.info[0] = 1, d.info[1] = clampv(1.0f - S.warn / 2.0f, 0.0f, 1.0f), d.info[2] = 0, d.info[3] = float(k);
    }
    for (int k = 0; k < kMaxPools && nd < Renderer::kMaxDecals; ++k) {
        const Pool& P = w.pools[k];
        if (!P.alive) continue;
        DecalInst& d = decals_[nd++];
        d.pos[0] = P.x, d.pos[1] = P.z, d.pos[2] = d.pos[3] = P.r;
        V3 c{2.4f, 0.6f, 0.1f};
        switch (P.kind) {
            case kPoolAcid: c = {0.4f, 1.6f, 0.3f}; break;
            case kPoolFrost: c = {0.5f, 1.0f, 1.6f}; break;
            case kPoolTimeMine: c = {0.3f, 1.4f, 1.3f}; break;
            case kPoolSpore: c = {0.8f, 1.4f, 0.3f}; break;
            case kPoolCrater: c = {1.8f, 0.6f, 0.15f}; break;
            case kPoolTrail: c = {1.6f, 0.5f, 0.1f}; break;
            default: break;
        }
        d.col[0] = c.x, d.col[1] = c.y, d.col[2] = c.z, d.col[3] = minv(1.0f, P.life);
        d.info[0] = 2, d.info[1] = 0, d.info[2] = 0, d.info[3] = float(k);
    }
    for (int k = 0; k < w.mineCount && nd < Renderer::kMaxDecals; ++k) {
        DecalInst& d = decals_[nd++];
        d.pos[0] = w.mines[k].x, d.pos[1] = w.mines[k].z, d.pos[2] = d.pos[3] = 0.6f;
        d.col[0] = 2.0f, d.col[1] = 0.3f, d.col[2] = 0.3f, d.col[3] = 1;
        d.info[0] = 3, d.info[1] = 0, d.info[2] = 0.05f, d.info[3] = float(k) * 0.37f;
    }
    // the lantern's glow on the lane
    if (nd < Renderer::kMaxDecals) {
        DecalInst& d = decals_[nd++];
        d.pos[0] = lx0, d.pos[1] = 0.6f, d.pos[2] = 2.2f, d.pos[3] = 2.0f;
        d.col[0] = flood.x * 0.5f, d.col[1] = flood.y * 0.5f, d.col[2] = flood.z * 0.5f, d.col[3] = 1;
        d.info[0] = 4, d.info[1] = 0, d.info[2] = 0.01f, d.info[3] = 0;
    }
    fd.decals = decals_;
    fd.decalCount = nd;
    // ---- ribbons
    int nr = 0;
    for (const Beam& b : beams_) {
        if (b.t >= b.life || nr >= Renderer::kMaxRibbons) continue;
        RibbonInst& q = ribbons_[nr++];
        q.a[0] = b.a.x, q.a[1] = b.a.y, q.a[2] = b.a.z, q.a[3] = b.width * (1.0f - 0.5f * b.t / maxv(0.01f, b.life));
        q.b[0] = b.b.x, q.b[1] = b.b.y, q.b[2] = b.b.z, q.b[3] = b.jitter;
        q.col[0] = b.col.x, q.col[1] = b.col.y, q.col[2] = b.col.z, q.col[3] = 1;
        q.info[0] = float(b.kind), q.info[1] = float(nr), q.info[2] = b.t / maxv(0.01f, b.life), q.info[3] = 0;
    }
    fd.ribbons = ribbons_;
    fd.ribbonCount = nr;
    // ---- mountain shields as glass: the citadel's ring, the prism's facets, the shell
    for (int k = 0; k < w.m.moveCount && ng < Renderer::kMaxGlass - 6; ++k) {
        const ActiveMove& A = w.m.moves[k];
        if (A.def.type == kMvRing) {
            // the ring's solid stretches between its gaps
            const int gaps = int(A.def.p[0]);
            for (int s = 0; s < 10; ++s) {
                const float x = -4.5f + float(s);
                bool gap = false;
                for (int q = 0; q < gaps; ++q) {
                    float c = std::fmod(w.m.ringPos + float(q) * 10.0f / A.def.p[0], 10.0f);
                    if (c < 0) c += 10.0f;
                    if (std::fabs(x - (c - 5.0f)) < A.s * 0.5f) gap = true;
                }
                if (gap) continue;
                GlassInst& q = glass_[ng++];
                q.a[0] = x + w.m.driftX, q.a[1] = face - 1.0f, q.a[2] = 0.5f, q.a[3] = 5.0f;
                q.col[0] = 0.5f, q.col[1] = 1.0f, q.col[2] = 1.6f, q.col[3] = 1.2f;
                q.info[0] = 0, q.info[1] = 0, q.info[2] = 2.0f, q.info[3] = 0;
                if (ng >= Renderer::kMaxGlass) break;
            }
        } else if (A.def.type == kMvPrism) {
            const int facets = int(A.def.p[0]);
            for (int f = 0; f < facets && ng < Renderer::kMaxGlass; ++f) {
                GlassInst& q = glass_[ng++];
                const float wF = 10.0f / float(facets);
                q.a[0] = -5.0f + wF * (float(f) + 0.5f) + w.m.driftX, q.a[1] = face - 0.6f, q.a[2] = wF * 0.45f, q.a[3] = 6.0f;
                const bool lit = f == w.m.prismLit;
                q.col[0] = lit ? 2.0f : 0.4f, q.col[1] = lit ? 1.2f : 0.4f, q.col[2] = lit ? 2.4f : 0.6f, q.col[3] = lit ? 1.4f : 0.6f;
                q.info[0] = 0, q.info[1] = lit ? 0.3f : 0.0f, q.info[2] = 1.0f, q.info[3] = 0;
            }
        } else if (A.def.type == kMvShell && !w.m.shellOpen && ng < Renderer::kMaxGlass) {
            GlassInst& q = glass_[ng++];
            q.a[0] = w.m.driftX, q.a[1] = face - 0.5f, q.a[2] = 5.0f, q.a[3] = 8.0f;
            q.col[0] = 0.6f, q.col[1] = 0.5f, q.col[2] = 0.5f, q.col[3] = 1.0f;
            q.info[0] = 0, q.info[1] = 0, q.info[2] = 0.5f, q.info[3] = 0;
        }
    }
    fd.glass = glass_;
    fd.glassCount = ng;
    fd.fx = fx_;
    fd.fxCapacity = kFx;
    fd.fxDirty = fxDirty_;
    fxDirty_ = false;
    // ---- the composite: the world's grade, the dawn
    CompositeParams& cp = fd.comp;
    cp.exposure = look.exposure * (1.0f + 0.1f * dawnK);
    cp.bloomStrength = look.bloom * tune.glowStrength;
    cp.saturation = look.saturation;
    cp.contrast = look.contrast;
    cp.shadowTint = look.shadowTint;
    cp.highlightTint = look.highlightTint;
    cp.vignette = look.vignette;
    cp.grain = tier_ == 0 ? 0.0f : 1.2f;
    cp.bloomLevels = tier_ == 0 ? 4 : tier_ == 1 ? 5 : 6;
    cp.fxaa = tier_ > 0;
    cp.aberrationPx = 0;
    for (auto& s : cp.shock) s[3] = 0;
    // ---- labels in the world: gates, geodes, walls, big enemies, parts, numbers
    if (!labelsOn) return;
    const float base = L.px(20.0f);
    char buf[32];
    auto label = [&](V3 p, const char* s, u32 color, float size) {
        float sx, sy;
        if (cam.project(p, sx, sy) <= 0) return;
        labels.text(s, sx, sy, size, rgba(color), rgba(0x0A0814), size * 0.12f, Align::Center, true, size * 0.15f);
    };
    for (int g = 0; g < w.def.gateCount; ++g) {
        if (w.gateGone[g] || gateHidden(w, g)) continue;
        const Gate& G = w.def.gates[g];
        const int kind = w.gateKindNow(g);
        const float f = w.gateFactorShown(g);
        switch (kind) {
            case kGMystery: std::snprintf(buf, sizeof buf, "?"); break;
            case kGAdd: std::snprintf(buf, sizeof buf, "+%d", G.k); break;
            case kGSub: std::snprintf(buf, sizeof buf, "-%d", G.k); break;
            case kGPow: std::snprintf(buf, sizeof buf, G.k >= 3 ? "x\xC2\xB3" : "x\xC2\xB2"); break;
            case kGRoot: std::snprintf(buf, sizeof buf, "\xE2\x88\x9Ax"); break;
            case kGLog: std::snprintf(buf, sizeof buf, "LOG"); break;
            case kGPi: std::snprintf(buf, sizeof buf, "\xC3\x97\xCF\x80"); break;
            case kGFact: std::snprintf(buf, sizeof buf, "x!"); break;
            case kGEquation: std::snprintf(buf, sizeof buf, "%s", kFormula[clampv(G.k, 0, kFormulas - 1)].label); break;
            case kGDiv: std::snprintf(buf, sizeof buf, "\xC3\xB7%d", int(f)); break;
            case kGHeavy: std::snprintf(buf, sizeof buf, "\xC3\x97%d", int(f)); break;
            case kGReservoir: {
                char s[16];
                formatShort((long long)f, s, sizeof s);
                std::snprintf(buf, sizeof buf, "+%s", s);
                break;
            }
            default: std::snprintf(buf, sizeof buf, "\xC3\x97%d", int(f)); break;
        }
        const float px = cam.pixelsPerMetre({w.gateX[g], 1.0f, G.z});
        // the owner (2026-11-28): every label fits its gate; algebra in a smaller hand
        float size = clampv(px * 1.05f, base * 1.1f, base * 3.0f) * (kind == kGEquation ? 0.72f : 1.0f);
        const float room = 1.7f * w.gateHwNow(g) * px, wide = UiBatch::textWidth(buf, size);
        if (wide > room) size = maxv(base * 0.6f, size * room / wide);
        size *= 1.0f + 0.25f * gateFlash_[g];
        label({w.gateX[g] + w.m.gearOffset, 1.15f, G.z}, buf, (gateColor(kind) >> 2 & 0x3F3F3F) + 0xC0C0C0, size);  // near-white, a hint of the kind
        if (kind == kGHeavy) label({w.gateX[g] + w.m.gearOffset, 0.5f, G.z}, "HEAVY", 0xFFD870, maxv(base * 0.8f, size * 0.42f));
        const bool calc = kind >= kGAdd && kind <= kGEquation && kind != kGPi;
        if (calc && w.gateBatchN[g] > 0 && w.tickCount - w.gateBatchStart[g] < 60) {
            std::snprintf(buf, sizeof buf, "x=%lld", (long long)w.gateBatchN[g]);  // the buffer: shots taken this second
            label({w.gateX[g] + w.m.gearOffset, 0.42f, G.z}, buf, 0xFFFFFF, maxv(base * 0.8f, size * 0.5f));
        }
        if (G.t1 > 0) {  // a temporary gate: how long this visit lasts (red on a bad one; an equation never tells)
            const float left = (G.t1 - G.t0) - gateVisitTime(G, w.time());
            std::snprintf(buf, sizeof buf, "%dS", maxv(1, int(left + 0.99f)));
            const u32 col = kind == kGEquation ? 0xE8E8FF : gateHurts(kind) ? 0xFF8080 : 0x80FFE0;
            label({w.gateX[g] + w.m.gearOffset, calc ? 2.6f : 0.5f, G.z}, buf, col, maxv(base * 0.8f, size * 0.42f));
        }
    }
    for (int f = 0; f < w.def.formulaCount; ++f) {  // each formula row's equation over its first gate, and its prize
        const FormulaRow& F = w.def.formulas[f];
        if (F.n < 2 || w.gateGone[F.gates[0]]) continue;
        std::snprintf(buf, sizeof buf, "%s  BONUS \xC3\x97" "3", F.label);
        label({w.gateX[F.gates[0]] + w.m.gearOffset, 3.0f, w.def.gates[F.gates[0]].z - 0.6f}, buf, 0xFFE070, base * 0.8f);
    }
    for (int g = 0; g < w.def.geodeCount; ++g) {
        if (w.geodeState[g] != 1) continue;
        formatShort(w.geodeShield[g] > 0 ? w.geodeShield[g] : w.geodeHp[g], buf, sizeof buf);
        label({w.geodeX[g], 1.9f, w.geodeZ[g]}, buf, w.geodeShield[g] > 0 ? 0xA0D8FF : 0xFFFFFF, base * 0.9f);
        if (w.def.geodes[g].kind == kGeodeBoost && w.def.geodes[g].power) {  // a power-up's orb: its name and seconds
            const PowerUpDef& P = kPowerUpDefs[w.def.geodes[g].power];
            if (P.seconds) std::snprintf(buf, sizeof buf, "%s %dS", P.name, int(P.seconds));
            else std::snprintf(buf, sizeof buf, "%s", P.name);
            label({w.geodeX[g], 2.6f, w.geodeZ[g]}, buf, (P.color >> 1 & 0x7F7F7F) + 0x808080, base * 0.7f);
        } else {
            label({w.geodeX[g], 2.6f, w.geodeZ[g]}, kUpgrades[w.def.geodes[g].upgrade].name, 0xFFE070, base * 0.65f);
        }
    }
    // the power-ups running: their names over the lantern, counting their seconds down
    for (int p = 1, row = 0; p < kPowerUps && row < 3; ++p) {
        const PowerUpDef& P = kPowerUpDefs[p];
        const i32 until = P.upgrade ? (w.ranks[P.upgrade] ? 0 : w.boostUntil[P.upgrade]) : w.pwUntil[p];
        if (!P.seconds || until <= w.tickCount) continue;
        std::snprintf(buf, sizeof buf, "%s %d", P.name, (until - w.tickCount + 59) / 60);
        label({w.launcherX, 2.5f + 0.6f * float(row++), 0.9f}, buf, (P.color >> 1 & 0x7F7F7F) + 0x808080, base * 0.75f);
    }
    if (w.def.overcharge && w.bankT > 0) {  // OVERCHARGE charging: how full, then what to do
        if (w.bankT >= 3.0f) std::snprintf(buf, sizeof buf, "FULL: LET GO");
        else std::snprintf(buf, sizeof buf, "CHARGING %d%%", int(w.bankT / 3.0f * 100.0f));
        label({w.launcherX, 1.9f, 0.9f}, buf, 0xFFE070, base * 0.7f);
    }
    for (int r = 0; r < w.def.ringCount; ++r) {
        if (w.ringState[r] != 1) continue;
        formatShort(maxv<i64>(0, w.def.rings[r].charge - w.ringCharge[r]), buf, sizeof buf);
        label({w.def.rings[r].x, 2.8f, w.def.rings[r].z}, buf, 0xFFE070, base * 0.85f);
        label({w.def.rings[r].x, 3.4f, w.def.rings[r].z}, kUpgrades[w.def.rings[r].upgrade].name, 0xFFE070, base * 0.6f);
    }
    for (int b = 0; b < w.def.barrierCount; ++b) {
        if (w.barrierHealth[b] <= 0) continue;
        const Barrier& B = w.def.barriers[b];
        formatShort(w.barrierHealth[b], buf, sizeof buf);
        label({(B.x0 + B.x1) * 0.5f + w.barrierShift[b], 1.9f, B.z}, buf, 0xFFFFFF, base * 0.85f);
    }
    for (int i = 0; i < w.e.n; ++i) {
        const EnemyDef& D = kEnemies[w.e.kind[i]];
        if (!(D.traits & kTBig) && !w.e.elite[i] && D.verb != kVCarry) continue;
        if (w.enemyHidden(i) || w.e.hp[i] <= 0) continue;
        formatShort(w.e.hp[i] + w.e.hp2[i] + w.e.hp3[i] + w.e.shield[i], buf, sizeof buf);
        label({w.e.x[i], w.e.height[i] + creatureHeight(w.e.kind[i]) * D.radius * 1.4f + 0.4f, w.e.z[i]}, buf, w.e.elite[i] ? 0xFFD060 : 0xFFFFFF, base * 0.75f);
    }
    for (int p = 0; p < w.m.partCount; ++p) {
        const Part& P = w.m.parts[p];
        if (!P.alive) continue;
        formatShort(P.hp, buf, sizeof buf);
        label({w.m.driftX + P.x, 4.2f, face - 0.4f}, buf, 0xFFB0A0, base * 0.8f);
    }
    for (const Number& nm : nums_) {
        if (nm.t > 1.0f || !damageNumbers) continue;
        formatShort(nm.v, buf, sizeof buf);
        label({nm.x, nm.y + nm.t * 1.5f, nm.z}, buf, nm.color, base * nm.size * (1.0f - nm.t * 0.3f));
    }
}

}  // namespace g2
