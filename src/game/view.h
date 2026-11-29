#pragma once
// The view (TECH_SPEC 6): turns the simulation into what is seen. It builds the models a level needs, places every
// instance (interpolated between ticks), turns events into particles, beams, flashes, numbers and camera moves, breaks
// the mountain apart chunk by chunk, and writes the world's labels. It owns nothing the rules read.

#include "game/hud.h"
#include "gfx/camera.h"
#include "gfx/renderer.h"
#include "sim/world.h"

namespace g2 {

class View {
public:
    // Models every level shares (the lantern, barrels, towers, allies, gates, geodes, lane objects).
    bool initGraphics(Renderer& r);
    // A level's models: its world's (when the world changed), its creatures, its mountain and parts.
    void loadLevel(Renderer& r, const sim::LevelDef& d);
    void lostGraphics() { ready_ = false; }
    void reset(const sim::World& w, const Layout& L, int tier);
    void resize(const Layout& L);
    void onTick(const sim::World& w);                       // after each simulation tick: events into effects
    void update(const sim::World& w, float dt, bool paused);  // the view's clock, camera, chunks
    void build(const sim::World& w, float alpha, FrameDraw& fd, UiBatch& labels, const Layout& L, bool labelsOn);
    // HUD-facing: the trauma that shakes the camera, the time scale the game should run at (slow motion), numbers.
    float timeScale() const { return timeScale_; }
    float now() const { return t_; }
    int particlesAlive() const;
    void kick(float trauma) { trauma_ = minv(1.0f, trauma_ + trauma); }
    void slowMotion(float scale, float seconds) {
        slowScale_ = scale;
        slowLeft_ = seconds;
    }
    // The flood dissolving into motes when a level ends (the world stops ticking at its result).
    void dissolve(const sim::World& w);
    // The Armory's turning model in front of the camera (kind 1 enemy, 2 upgrade, 3 mountain; 0 none).
    void showcase(Renderer& r, int kind, int id);
    Camera cam;
    float lift = 0;          // HOME's raised shot (1) to the play shot (0)
    float dawn = 0;          // the fall's dawn, 0..1
    float sceneFlash = 0;    // a white flash over everything (reduce flashing halves it)
    bool reduceFlashing = false;
    bool damageNumbers = true;
    int world = -1;

private:
    struct Number {
        float x, y, z, t;
        long long v;
        u32 color;
        float size;
    };
    struct Chunk {
        V3 off, vel, axis;
        float angle = 0, spin = 0, scale = 1;
        int stage = 0;   // the threshold that breaks it (1-3), 4 the fall
        bool broken = false;
    };
    void spawn(V3 p, V3 v, V3 col, float a, float size, int kind, float life, float grow = 0, float drag = 0);
    void burst(V3 p, int n, V3 col, float speed, float size, int kind, float life, float up = 0.5f);
    void number(V3 p, long long v, u32 color, float size);
    void breakChunks(int stage);
    int creatureMesh(int kind, int lod) const { return creature_[kind][lod]; }
    void ensureCreature(Renderer& r, int kind);

    bool ready_ = false;
    float t_ = 0;
    float timeScale_ = 1, slowScale_ = 1, slowLeft_ = 0;
    float trauma_ = 0;
    V3 shake_;
    float follow_ = 0;
    int tier_ = 1;
    // models
    int lamp_ = -1;
    int armMain_[2] = {-1, -1}, armPod_[2] = {-1, -1};  // twin lanterns' arms: [0] left, [1] right
    int lantern_ = -1, pod_ = -1, pip_ = -1, lintel_ = -1, barrier_ = -1, snuffer_ = -1, ring_ = -1, mine_ = -1, spikes_ = -1, bumper_ = -1;
    int barrel_[sim::kUCount] = {}, tower_[sim::kUCount] = {}, ally_[sim::kUCount] = {}, ammo_[sim::kUCount] = {};
    int post_[sim::kGateKinds] = {}, geode_[7] = {};
    Rig allyRig_[sim::kUCount];
    int globalMeshes_ = 0;
    int creature_[sim::kEKindsTotal][2];
    Rig rig_[sim::kEKindsTotal];
    int part_[sim::kPartCount] = {};
    int mountain_[51] = {};
    int prop_[3] = {};
    int levelMountain_ = -1;
    int show_ = -1, showRig_ = -1;
    u8 showProg_ = kProgStatic;
    float showScale_ = 1;
    // the mountain's break
    Chunk chunk_[48];
    V4 chunkOff_[48], chunkAxis_[48], chunkC_[48];
    std::vector<V3> chunkCentre_[51];
    int stageShown_ = 0;
    float crackGlow_ = 0;
    float fallT_ = -1;
    float faceFlash_ = 0;
    // effects
    static constexpr int kFx = Renderer::kMaxFx;
    FxInst fx_[kFx];
    int fxHead_ = 0;
    bool fxDirty_ = true;
    float weatherAcc_ = 0;
    Number nums_[48];
    int numHead_ = 0;
    struct Beam {
        V3 a, b;
        V3 col;
        float width, jitter, t, life;
        int kind;
    };
    Beam beams_[96];
    int beamHead_ = 0;
    float gateFlash_[sim::kMaxGates] = {};
    float gatePopT_[sim::kMaxGates] = {};  // when a calculator gate last showed a shot's new power
    float gateRippleT_[sim::kMaxGates] = {};  // when a gate last rippled with a pass
    float formulaPopT_[sim::kMaxFormulas] = {};  // when a formula row last flared
    float enemyFlash_[sim::kMaxEnemies] = {};
    float towerRise_[sim::kMaxTowers] = {};
    float upgradePunch_ = 0;
    // per-frame scratch (no allocation in the frame)
    static constexpr int kInst = Renderer::kMaxInst;
    MeshInst inst_[kInst];
    MeshInst sorted_[kInst];
    int instMesh_[kInst];
    u8 instProg_[kInst];
    MeshDraw draws_[Renderer::kMaxMeshes * 2];
    ShotInst shots_[Renderer::kMaxShots];
    DecalInst decals_[Renderer::kMaxDecals];
    RibbonInst ribbons_[Renderer::kMaxRibbons];
    GlassInst glass_[Renderer::kMaxGlass];
};

}  // namespace g2
