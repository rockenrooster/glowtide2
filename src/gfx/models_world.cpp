// The ten worlds' looks (LOOK_AND_SOUND 3) and the fifty mountains (CONTENT 4, LOOK_AND_SOUND 4.4): each mountain is a
// signed-distance model in its world's rock, broken in advance into chunks; its parts are meshes of their own placed on
// its face. Model space: the face at z = 0, the mountain rising behind it (+z), x across the lane, y up.

#include "gfx/models.h"

#include "sim/content.h"

namespace g2 {

namespace {

// name, sky top, horizon, glow, sun colour, sky ambient, ground ambient, fog, sun dir, sun strength, rim, fog density, cloud,
// stars, glow size, lane stone, lines, inlay, tile, inlay strength, flood, gloom, rock, rock2, crystal, accent, body, belly,
// exposure, saturation, contrast, bloom, vignette, shadow tint, highlight tint, weather
const WorldLook kLooks[sim::kWorlds] = {
    // Every world is lit from behind its mountain (a low sun past the peak): the mountain stands as a dark mass with a
    // rim of light, the causeway is dark stone, and the flood, the gates and the runes are what light the lane.
    {"DAWNREACH", {0.06f, 0.04f, 0.18f}, {1.0f, 0.42f, 0.3f}, {1.0f, 0.62f, 0.3f}, {1.0f, 0.72f, 0.48f}, {0.16f, 0.14f, 0.3f},
     {0.1f, 0.05f, 0.08f}, {0.42f, 0.2f, 0.3f}, {-0.3f, 0.32f, 0.9f}, 1.9f, 1.4f, 0.007f, 0.55f, 0.35f, 0.34f,
     {0.3f, 0.27f, 0.38f}, {0.95f, 0.7f, 0.45f}, {1.0f, 0.62f, 0.25f}, 1.25f, 0.9f, {1.0f, 0.78f, 0.38f}, {0.72f, 0.36f, 1.0f},
     0x3A2E4C, 0x221A32, 0xB08BFF, 0xD08BFF, 0x241834, 0x46305E, 1.25f, 1.18f, 1.12f, 0.7f, 0.32f, {0.85f, 0.85f, 1.1f}, {1.08f, 1.0f, 0.9f}, 1},
    {"EMBERDEEP", {0.05f, 0.01f, 0.01f}, {0.9f, 0.22f, 0.06f}, {1.0f, 0.4f, 0.08f}, {1.0f, 0.55f, 0.25f}, {0.18f, 0.08f, 0.06f},
     {0.25f, 0.07f, 0.02f}, {0.35f, 0.09f, 0.04f}, {0.3f, 0.35f, 0.9f}, 1.8f, 1.3f, 0.009f, 0.35f, 0.0f, 0.32f,
     {0.22f, 0.19f, 0.19f}, {0.95f, 0.42f, 0.15f}, {1.0f, 0.35f, 0.05f}, 1.1f, 1.0f, {1.0f, 0.82f, 0.45f}, {1.0f, 0.42f, 0.12f},
     0x2A2020, 0x140E0E, 0xFF6A1A, 0xFFA040, 0x24110C, 0x5A2414, 1.2f, 1.2f, 1.12f, 0.8f, 0.35f, {1.0f, 0.85f, 0.85f}, {1.08f, 0.98f, 0.88f}, 2},
    {"FROSTVEIL", {0.01f, 0.03f, 0.12f}, {0.3f, 0.55f, 0.85f}, {0.7f, 0.9f, 1.0f}, {0.85f, 0.92f, 1.0f}, {0.16f, 0.24f, 0.38f},
     {0.12f, 0.16f, 0.22f}, {0.2f, 0.32f, 0.5f}, {-0.25f, 0.3f, 0.92f}, 1.7f, 1.5f, 0.007f, 0.3f, 0.6f, 0.3f,
     {0.45f, 0.55f, 0.66f}, {0.8f, 0.94f, 1.0f}, {0.4f, 0.86f, 1.0f}, 1.4f, 0.85f, {1.0f, 0.82f, 0.5f}, {0.32f, 0.62f, 1.0f},
     0x6A88A8, 0x34506E, 0xA0E8FF, 0x80D8FF, 0x14223A, 0x2E4C70, 1.15f, 1.1f, 1.1f, 0.7f, 0.3f, {0.88f, 0.94f, 1.12f}, {1.0f, 1.02f, 1.05f}, 3},
    {"VERDANT HOLLOW", {0.01f, 0.05f, 0.04f}, {0.2f, 0.5f, 0.3f}, {0.7f, 1.0f, 0.5f}, {0.9f, 1.0f, 0.7f}, {0.1f, 0.2f, 0.14f},
     {0.06f, 0.12f, 0.06f}, {0.1f, 0.24f, 0.16f}, {0.25f, 0.38f, 0.9f}, 1.7f, 1.3f, 0.009f, 0.3f, 0.3f, 0.3f,
     {0.36f, 0.3f, 0.24f}, {0.55f, 0.92f, 0.42f}, {0.62f, 1.0f, 0.32f}, 1.0f, 0.9f, {1.0f, 0.82f, 0.42f}, {1.0f, 0.32f, 0.72f},
     0x2E4A26, 0x162C12, 0xC0FF60, 0xFF60C8, 0x22142A, 0x46264E, 1.25f, 1.2f, 1.1f, 0.7f, 0.33f, {0.88f, 1.0f, 0.92f}, {1.02f, 1.05f, 0.95f}, 4},
    {"STORMCROWN", {0.02f, 0.02f, 0.08f}, {0.3f, 0.3f, 0.55f}, {1.0f, 0.95f, 0.55f}, {0.95f, 0.92f, 1.0f}, {0.16f, 0.16f, 0.28f},
     {0.07f, 0.07f, 0.12f}, {0.18f, 0.18f, 0.32f}, {-0.3f, 0.4f, 0.88f}, 1.6f, 1.5f, 0.008f, 0.9f, 0.0f, 0.26f,
     {0.32f, 0.34f, 0.42f}, {1.0f, 0.9f, 0.35f}, {0.62f, 0.82f, 1.0f}, 1.3f, 0.9f, {1.0f, 0.8f, 0.42f}, {1.0f, 0.95f, 0.32f},
     0x3A3E50, 0x1E2232, 0xFFF060, 0xFFE040, 0x16162C, 0x32325A, 1.2f, 1.1f, 1.15f, 0.7f, 0.35f, {0.9f, 0.94f, 1.1f}, {1.04f, 1.02f, 0.94f}, 5},
    {"SUNKEN REEF", {0.0f, 0.06f, 0.12f}, {0.06f, 0.45f, 0.52f}, {0.6f, 1.0f, 0.92f}, {0.7f, 1.0f, 0.95f}, {0.08f, 0.22f, 0.24f},
     {0.04f, 0.14f, 0.16f}, {0.04f, 0.24f, 0.28f}, {0.2f, 0.55f, 0.8f}, 1.6f, 1.2f, 0.011f, 0.2f, 0.0f, 0.34f,
     {0.55f, 0.48f, 0.4f}, {1.0f, 0.56f, 0.46f}, {0.32f, 1.0f, 0.9f}, 1.2f, 0.9f, {1.0f, 0.85f, 0.5f}, {1.0f, 0.46f, 0.42f},
     0x225A60, 0x10343A, 0xFF8A70, 0xFF9A80, 0x0C2830, 0x1A4E56, 1.2f, 1.15f, 1.06f, 0.7f, 0.34f, {0.85f, 1.0f, 1.06f}, {1.0f, 1.05f, 1.0f}, 6},
    {"PRISM DUNES", {0.12f, 0.22f, 0.48f}, {1.0f, 0.7f, 0.42f}, {1.0f, 0.88f, 0.55f}, {1.0f, 0.88f, 0.68f}, {0.26f, 0.24f, 0.26f},
     {0.3f, 0.22f, 0.12f}, {0.7f, 0.52f, 0.36f}, {-0.35f, 0.45f, 0.85f}, 2.0f, 1.1f, 0.006f, 0.2f, 0.0f, 0.26f,
     {0.7f, 0.56f, 0.38f}, {1.0f, 0.94f, 0.8f}, {1.0f, 0.5f, 1.0f}, 1.6f, 0.8f, {1.0f, 0.86f, 0.5f}, {0.62f, 0.32f, 1.0f},
     0xB08A5A, 0x6E5232, 0xFF80F0, 0x80F0FF, 0x2E1A34, 0x5E3A66, 1.0f, 1.18f, 1.08f, 0.55f, 0.25f, {0.95f, 0.92f, 1.04f}, {1.03f, 1.0f, 0.94f}, 7},
    {"BRASSWORKS", {0.05f, 0.04f, 0.03f}, {0.55f, 0.35f, 0.18f}, {1.0f, 0.7f, 0.38f}, {1.0f, 0.82f, 0.55f}, {0.18f, 0.15f, 0.12f},
     {0.14f, 0.09f, 0.05f}, {0.28f, 0.19f, 0.12f}, {0.3f, 0.35f, 0.9f}, 1.8f, 1.3f, 0.008f, 0.5f, 0.0f, 0.3f,
     {0.46f, 0.36f, 0.22f}, {0.32f, 0.92f, 0.82f}, {0.32f, 1.0f, 0.86f}, 1.0f, 0.85f, {1.0f, 0.8f, 0.42f}, {0.32f, 1.0f, 0.86f},
     0x5A4428, 0x2E2214, 0x40FFD8, 0xFFC060, 0x241A14, 0x4E3622, 1.2f, 1.1f, 1.12f, 0.7f, 0.34f, {0.94f, 0.9f, 0.86f}, {1.06f, 1.0f, 0.9f}, 8},
    {"VOIDMARCH", {0.0f, 0.0f, 0.02f}, {0.12f, 0.05f, 0.25f}, {0.62f, 0.32f, 1.0f}, {0.72f, 0.62f, 1.0f}, {0.1f, 0.08f, 0.2f},
     {0.05f, 0.03f, 0.1f}, {0.06f, 0.03f, 0.12f}, {-0.3f, 0.35f, 0.9f}, 1.5f, 1.6f, 0.007f, 0.0f, 1.0f, 0.34f,
     {0.24f, 0.22f, 0.36f}, {0.42f, 0.92f, 1.0f}, {0.62f, 0.42f, 1.0f}, 1.5f, 1.0f, {1.0f, 0.8f, 0.48f}, {0.72f, 0.32f, 1.0f},
     0x241C40, 0x100A22, 0xB080FF, 0x60E0FF, 0x0A0616, 0x241640, 1.3f, 1.15f, 1.12f, 0.8f, 0.38f, {0.9f, 0.86f, 1.12f}, {1.0f, 1.0f, 1.06f}, 9},
    {"GLOOMHEART", {0.02f, 0.0f, 0.01f}, {0.42f, 0.03f, 0.05f}, {1.0f, 0.18f, 0.1f}, {1.0f, 0.45f, 0.32f}, {0.14f, 0.04f, 0.05f},
     {0.1f, 0.01f, 0.02f}, {0.18f, 0.02f, 0.03f}, {0.25f, 0.35f, 0.9f}, 1.7f, 1.5f, 0.009f, 0.5f, 0.3f, 0.34f,
     {0.2f, 0.16f, 0.18f}, {1.0f, 0.22f, 0.16f}, {1.0f, 0.62f, 0.22f}, 1.3f, 0.95f, {1.0f, 0.84f, 0.5f}, {1.0f, 0.16f, 0.22f},
     0x180A0E, 0x0A0406, 0xFF2030, 0xFFB040, 0x120608, 0x380E16, 1.25f, 1.15f, 1.15f, 0.8f, 0.4f, {1.0f, 0.85f, 0.9f}, {1.05f, 0.98f, 0.92f}, 2},
};

inline u32 lerpCol(u32 a, u32 b, float t) {
    auto ch = [&](int s) { return u32(float((a >> s) & 255) * (1 - t) + float((b >> s) & 255) * t) & 255u; };
    return (ch(16) << 16) | (ch(8) << 8) | ch(0);
}

struct Rnd {
    u32 s;
    float f() {
        s ^= s << 13;
        s ^= s >> 17;
        s ^= s << 5;
        return float(s & 0xFFFFFF) / float(0xFFFFFF);
    }
    float r(float a, float b) { return a + (b - a) * f(); }
};

// A peak: stacked round cones that taper, a little crooked.
void peak(SdfModel& m, V3 base, float r, float h, u32 col, Rnd& rnd, float blend = 1.2f) {
    V3 p = base;
    float rr = r;
    const int steps = 3;
    for (int k = 0; k < steps; ++k) {
        const V3 q{p.x + rnd.r(-0.12f, 0.12f) * r, p.y + h / float(steps), p.z + rnd.r(-0.1f, 0.1f) * r};
        m.capsule(p, q, rr, rr * 0.62f, col, blend);
        p = q;
        rr *= 0.62f;
    }
}

void crystals(SdfModel& m, V3 at, int n, float size, u32 col, Rnd& rnd, u8 glow = 200) {
    for (int k = 0; k < n; ++k) {
        SdfPrim& c = m.box({at.x + rnd.r(-1, 1) * size, at.y + rnd.r(0, 0.6f) * size, at.z + rnd.r(-0.6f, 0.6f) * size},
                           {size * 0.18f, size * rnd.r(0.5f, 1.0f), size * 0.18f}, 0.02f, col, 0.05f);
        c.roll = rnd.r(-0.6f, 0.6f);
        c.pitch = rnd.r(-0.4f, 0.4f);
        c.yaw = rnd.r(0, 3.1f);
        c.emissive = glow;
        c.gloss = 255;
    }
}

// A cave mouth on the face: a dark hollow with a glow deep inside.
void cave(SdfModel& m, V3 at, float r, u32 glow) {
    SdfPrim& h = m.sphere(at, r, 0x000000, 0.3f);
    h.op = kOpSubtract;
    m.sphere({at.x, at.y, at.z + r * 0.9f}, r * 0.55f, glow, 0.2f).emissive = 255;
}

// The mass every mountain starts from: a broad base, a main peak and shoulders.
void massif(SdfModel& m, const WorldLook& L, Rnd& rnd, float width, float height, int shoulders) {
    m.ellipsoid({0, 1.0f, 6.0f}, {width * 0.55f, 3.5f, 6.5f}, L.rock2, 1.5f);
    peak(m, {0, 0, 6.5f}, width * 0.3f, height, L.rock, rnd);
    for (int s = 0; s < shoulders; ++s) {
        const float side = (s & 1) ? 1.0f : -1.0f;
        peak(m, {side * rnd.r(0.25f, 0.42f) * width, 0, rnd.r(3.5f, 8.0f)}, width * rnd.r(0.15f, 0.22f), height * rnd.r(0.4f, 0.65f),
             lerpCol(L.rock, L.rock2, rnd.f() * 0.5f), rnd);
    }
}

}  // namespace

const WorldLook& worldLook(int world) { return kLooks[clampv(world, 0, sim::kWorlds - 1)]; }

MeshCpu buildMountain(int form, int world) {
    const WorldLook& L = worldLook(world);
    SdfModel m;
    Rnd rnd{u32(form * 7919 + 13)};
    const u32 glow = L.crystal;
    m.noiseAmp = 0.35f;
    m.noiseFreq = 0.42f;
    m.noiseSeed = u32(form);
    m.chunks = 40;
    m.chunkSeed = u32(form * 31 + 5);
    // the broken faces: the rock darker within, veined with the world's crystal light
    m.innerColor = 0;
    for (int sh = 0; sh <= 16; sh += 8) m.innerColor |= u32(float((L.rock2 >> sh) & 255) * 0.6f) << sh;
    m.innerVein = L.crystal;
    m.innerGlow = 150;
    const bool titan = sim::kMountains[form].titan;
    switch (form) {
        case 1:  // the old spire: one tall peak, a cave
            massif(m, L, rnd, 12, 20, 2);
            cave(m, {0, 3.0f, 0.6f}, 1.6f, glow);
            crystals(m, {0, 16, 6.5f}, 4, 2.2f, glow, rnd);
            break;
        case 2:  // twin peaks
            m.ellipsoid({0, 1.0f, 6.0f}, {7.0f, 3.0f, 6.0f}, L.rock2, 1.5f);
            peak(m, {-3.2f, 0, 6}, 3.6f, 19, L.rock, rnd);
            peak(m, {3.2f, 0, 6}, 3.6f, 19, L.rock, rnd);
            cave(m, {-3.2f, 3.0f, 1.6f}, 1.3f, glow);
            cave(m, {3.2f, 3.0f, 1.6f}, 1.3f, glow);
            break;
        case 3:  // the hive: a dome riddled with glowing cells
            m.ellipsoid({0, 5.0f, 6}, {6.5f, 9.0f, 6.0f}, L.rock, 1.0f);
            for (int k = 0; k < 9; ++k) cave(m, {rnd.r(-4.5f, 4.5f), rnd.r(3, 12), 0.8f + rnd.r(0, 1.5f)}, rnd.r(0.6f, 1.1f), glow);
            break;
        case 4:  // the bastion: a peak behind battlements
            massif(m, L, rnd, 11, 17, 2);
            m.box({0, 2.4f, 1.0f}, {6.0f, 2.4f, 1.0f}, 0.2f, L.rock2, 0.3f);
            for (int k = 0; k < 7; ++k) m.box({-5.4f + 1.8f * float(k), 5.2f, 1.0f}, {0.55f, 0.5f, 0.95f}, 0.1f, L.rock2, 0.1f);
            break;
        case 5:  // TITAN DUSKMAW: a mountain with a maw
        case 48: // THE MAW
            massif(m, L, rnd, 13, 22, 2);
            m.ellipsoid({0, 5.0f, 0.4f}, {3.2f, 2.2f, 2.0f}, 0x000000, 0.6f).op = kOpSubtract;
            m.ellipsoid({0, 4.6f, 1.6f}, {2.4f, 1.4f, 1.0f}, form == 5 ? 0xFF4060 : 0xFF2030, 0.4f).emissive = 255;
            for (int k = 0; k < 8; ++k) {
                const float x = -2.6f + 0.75f * float(k);
                m.capsule({x, 6.8f, 0.6f}, {x, 5.6f, 0.2f}, 0.32f, 0.04f, 0xF0E8E0, 0.15f).gloss = 220;
                m.capsule({x + 0.35f, 3.0f, 0.6f}, {x + 0.35f, 4.0f, 0.3f}, 0.28f, 0.04f, 0xF0E8E0, 0.15f).gloss = 220;
            }
            for (int s = -1; s <= 1; s += 2) m.sphere({float(s) * 2.6f, 10.0f, 1.0f}, 0.7f, 0xFFD060, 0.2f).emissive = 255;
            break;
        case 6:  // the caldera: a volcano with a glowing crater
        case 10: // TITAN CINDERKING
            m.capsule({0, 0, 6}, {0, 15, 6}, 9.5f, 3.6f, L.rock, 1.5f);
            m.capsule({0, 14, 6}, {0, 18, 6}, 3.2f, 3.2f, 0x000000, 0.8f).op = kOpSubtract;
            m.sphere({0, 13.6f, 6}, 2.8f, 0xFF6010, 0.5f).emissive = 255;
            for (int k = 0; k < 5; ++k) {
                const float a = rnd.r(-1.2f, 1.2f);
                SdfPrim& r = m.capsule({0, 14, 6}, {6.0f * dsinf(a), 1.0f, 6.0f - 6.0f * dcosf(a) * 0.6f}, 0.35f, 0.5f, 0xFF7020, 0.3f);
                r.emissive = 255;
            }
            if (form == 10) {
                for (int k = 0; k < 5; ++k) m.capsule({-3.0f + 1.5f * float(k), 17.0f, 6}, {-3.4f + 1.7f * float(k), 22.5f, 6}, 0.6f, 0.05f, 0xFFB030, 0.3f).emissive = 255;
            }
            break;
        case 7:  // forge gate: an arch with an anvil-mountain behind
            massif(m, L, rnd, 11, 16, 2);
            m.box({0, 3.5f, 0.8f}, {5.2f, 3.5f, 0.9f}, 0.3f, L.rock2, 0.3f);
            m.ellipsoid({0, 3.2f, 0.3f}, {3.0f, 3.0f, 1.5f}, 0x000000, 0.2f).op = kOpSubtract;
            m.torus({0, 3.2f, 0.4f}, 3.0f, 0.25f, 0xFF7A20, 0.1f).pitch = 1.5708f;
            m.prims.back().emissive = 255;
            break;
        case 8:  // ash crag: jagged spires and vents smoking
            massif(m, L, rnd, 12, 15, 4);
            for (int k = 0; k < 5; ++k) peak(m, {rnd.r(-5, 5), 0, rnd.r(2, 9)}, rnd.r(0.8f, 1.5f), rnd.r(8, 16), L.rock2, rnd, 0.6f);
            break;
        case 9:  // ember colossus: a mountain on legs
            m.ellipsoid({0, 9.0f, 5}, {6.0f, 6.0f, 5.0f}, L.rock, 1.5f);
            peak(m, {0, 10, 5}, 3.0f, 12, L.rock, rnd);
            for (int s = -1; s <= 1; s += 2) m.capsule({float(s) * 3.6f, 6.0f, 4.5f}, {float(s) * 4.4f, 0.0f, 3.5f}, 1.8f, 1.4f, L.rock2, 0.8f);
            for (int s = -1; s <= 1; s += 2) m.sphere({float(s) * 1.6f, 11.0f, 0.4f}, 0.8f, 0xFFB030, 0.3f).emissive = 255;
            break;
        case 11:  // the glacier: an ice wall with crevasses
        case 15:  // TITAN HOARFATHER
            m.box({0, 4.5f, 5}, {6.5f, 4.5f, 5.0f}, 0.8f, 0xC8E8FF, 1.0f).gloss = 255;
            peak(m, {0, 6, 7}, 4.5f, 17, 0xD8F0FF, rnd);
            for (int k = 0; k < 6; ++k) {
                SdfPrim& c = m.box({rnd.r(-5, 5), rnd.r(2, 8), 0.2f}, {0.2f, rnd.r(1.5f, 3.5f), 0.8f}, 0.05f, 0x000000, 0.2f);
                c.op = kOpSubtract;
                c.roll = rnd.r(-0.3f, 0.3f);
            }
            crystals(m, {0, 18, 7}, 6, 2.5f, 0xA0F0FF, rnd);
            if (form == 15) for (int s = -1; s <= 1; s += 2) m.capsule({float(s) * 4.5f, 16, 5}, {float(s) * 7.5f, 22, 4}, 1.0f, 0.1f, 0xE8F8FF, 0.5f).gloss = 255;
            break;
        case 12:  // the citadel: a keep inside a turning ring (the ring is drawn by the view)
            massif(m, L, rnd, 9, 18, 0);
            m.cylinder({0, 4.0f, 5.0f}, 4.0f, 5.0f, L.rock2, 0.4f);
            for (int k = 0; k < 4; ++k) m.cylinder({-4.0f + 2.7f * float(k), 9.5f, 2.5f}, 1.6f, 0.9f, L.rock2, 0.3f);
            break;
        case 13:  // avalanche peak: a snow-capped spike
            massif(m, L, rnd, 12, 21, 2);
            m.capsule({0, 12, 6.5f}, {0, 21.5f, 6.5f}, 3.0f, 0.3f, 0xF4FAFF, 0.8f).gloss = 80;
            break;
        case 14:  // regrowth crystal: one huge crystal in a ring of spurs
            m.ellipsoid({0, 1.5f, 6}, {7, 3, 6}, L.rock2, 1.2f);
            {
                SdfPrim& c = m.box({0, 10, 6}, {2.4f, 9.0f, 2.4f}, 0.2f, glow, 0.6f);
                c.yaw = 0.78f;
                c.emissive = 160;
                c.gloss = 255;
            }
            crystals(m, {0, 3, 3}, 9, 3.0f, glow, rnd, 180);
            break;
        case 16:  // bramble keep: a hill wrapped in thorns
        case 20:  // TITAN ELDERWOOD
            massif(m, L, rnd, 12, form == 20 ? 14 : 16, 2);
            for (int k = 0; k < 14; ++k) {
                const V3 a{rnd.r(-5, 5), rnd.r(1, 12), rnd.r(0.5f, 6)};
                m.capsule(a, a + V3{rnd.r(-3, 3), rnd.r(-1, 3), rnd.r(-1.5f, 1.0f)}, 0.35f, 0.08f, 0x3A2A18, 0.2f);
            }
            if (form == 20) {  // the old tree's crown
                m.capsule({0, 8, 6}, {0, 22, 6}, 2.6f, 1.4f, 0x4A3220, 0.8f);
                m.ellipsoid({0, 24, 6}, {9, 5, 7}, 0x2A6A30, 1.5f);
                for (int k = 0; k < 12; ++k) m.sphere({rnd.r(-7, 7), rnd.r(21, 27), rnd.r(2, 10)}, 0.5f, 0xFF60C8, 0.2f).emissive = 255;
            }
            break;
        case 17:  // spore hive: mushroom caps
            m.ellipsoid({0, 1.5f, 6}, {7, 3, 6}, L.rock2, 1.2f);
            for (int k = 0; k < 5; ++k) {
                const V3 b{rnd.r(-4, 4), 0, rnd.r(2, 9)};
                const float h = rnd.r(8, 18);
                m.capsule(b, b + V3{0, h, 0}, 1.0f, 0.7f, 0xE0D8C0, 0.6f);
                m.ellipsoid(b + V3{0, h, 0}, {rnd.r(2.5f, 4.0f), 1.4f, rnd.r(2.5f, 4.0f)}, lerpCol(0xA040C0, 0x60FF60, rnd.f()), 0.5f).gloss = 160;
                for (int q = 0; q < 4; ++q) m.sphere(b + V3{rnd.r(-2, 2), h + 1.2f, rnd.r(-2, 2)}, 0.3f, 0xC0FF60, 0.1f).emissive = 255;
            }
            break;
        case 18:  // roothold: a mountain gripped by roots
            massif(m, L, rnd, 12, 17, 2);
            for (int k = 0; k < 8; ++k) {
                const float x = rnd.r(-6, 6);
                m.capsule({x * 0.4f, 9, 4}, {x, 0, rnd.r(-0.5f, 2)}, 0.7f, 0.3f, 0x5A3A22, 0.4f);
            }
            break;
        case 19:  // totem grove: a hill with standing stones
            massif(m, L, rnd, 12, 13, 2);
            for (int k = 0; k < 5; ++k) m.box({-5.0f + 2.5f * float(k), 6.0f, 3.5f}, {0.6f, 2.5f, 0.6f}, 0.2f, L.rock2, 0.3f);
            break;
        case 21:  // floating isle: an upside-down mountain hanging in the air
        case 25:  // TITAN THUNDERHEAD
            m.capsule({0, 14, 6}, {0, 3, 6}, 7.0f, 1.0f, L.rock2, 1.5f);
            peak(m, {0, 13, 6}, 4.0f, 9, L.rock, rnd);
            crystals(m, {0, 3.5f, 6}, 5, 1.6f, glow, rnd);
            if (form == 25) {
                m.ellipsoid({0, 26, 6}, {11, 4, 7}, 0x3A3E58, 2.0f);
                for (int k = 0; k < 6; ++k) m.capsule({rnd.r(-6, 6), 24, rnd.r(3, 9)}, {rnd.r(-7, 7), 17, rnd.r(3, 9)}, 0.15f, 0.08f, 0xFFF060, 0.1f).emissive = 255;
            }
            break;
        case 22:  // storm spire: a needle with rods
            massif(m, L, rnd, 10, 12, 2);
            m.capsule({0, 8, 6}, {0, 28, 6}, 2.0f, 0.2f, L.rock2, 0.6f);
            for (int k = 0; k < 4; ++k) m.torus({0, 12.0f + 4.0f * float(k), 6}, 2.2f - 0.4f * float(k), 0.12f, 0xFFF060, 0.1f).emissive = 220;
            break;
        case 23:  // sky harbor: docks on a floating rock
            m.capsule({0, 14, 6}, {0, 3, 6}, 7.0f, 1.2f, L.rock2, 1.5f);
            m.box({0, 13.0f, 1.5f}, {6.5f, 0.4f, 2.0f}, 0.1f, 0x6A4A30, 0.2f);
            for (int s = -1; s <= 1; s += 2) m.cylinder({float(s) * 5.5f, 16, 2}, 3.0f, 0.4f, 0x6A4A30, 0.2f);
            peak(m, {0, 13, 7}, 3.0f, 8, L.rock, rnd);
            break;
        case 24:  // wind temple: pillars and an open roof
            massif(m, L, rnd, 12, 10, 2);
            for (int k = 0; k < 6; ++k) m.cylinder({-5.0f + 2.0f * float(k), 12, 3.0f}, 4.0f, 0.55f, 0xD0D4E0, 0.2f).gloss = 200;
            m.box({0, 16.4f, 3.0f}, {6.2f, 0.4f, 1.4f}, 0.2f, 0xD0D4E0, 0.2f);
            break;
        case 26:  // tide mountain: a shell-like swirl
        case 30:  // TITAN LEVIATHAN SHELL
            for (int k = 0; k < 6; ++k) {
                const float a = float(k) * 1.1f;
                m.torus({0, 2.0f + 2.4f * float(k), 6}, 6.5f - 0.9f * float(k), 1.3f - 0.1f * float(k), lerpCol(0xF0D0C0, 0xE08070, float(k) / 6.0f), 0.8f).yaw = a;
            }
            m.prims.back().gloss = 230;
            if (form == 30) for (int s = -1; s <= 1; s += 2) m.sphere({float(s) * 2.0f, 9, 0.5f}, 0.9f, 0x80FFF0, 0.2f).emissive = 255;
            break;
        case 27:  // coral warren: branching coral full of caves
            m.ellipsoid({0, 3.0f, 6}, {7, 5, 6}, L.rock, 1.2f);
            for (int k = 0; k < 10; ++k) {
                const V3 b{rnd.r(-6, 6), rnd.r(2, 6), rnd.r(2, 9)};
                m.capsule(b, b + V3{rnd.r(-2, 2), rnd.r(4, 9), rnd.r(-1, 1)}, 0.8f, 0.3f, lerpCol(0xFF7A70, 0xFFB0A0, rnd.f()), 0.4f);
            }
            for (int k = 0; k < 6; ++k) cave(m, {-4.5f + 1.8f * float(k), 2.4f, 1.0f}, 0.8f, glow);
            break;
        case 28:  // pearl fortress: a dome
            m.ellipsoid({0, 4, 6}, {7, 8, 6}, 0xE8E0F0, 1.0f).gloss = 240;
            m.sphere({0, 13, 6}, 2.6f, 0xFFFFFF, 0.6f).emissive = 120;
            break;
        case 29:  // whirlpool atoll: a ring of rock round a vortex
            m.torus({0, 2.5f, 6}, 6.0f, 2.4f, L.rock, 1.0f);
            peak(m, {-4, 2, 8}, 2.4f, 12, L.rock, rnd);
            peak(m, {4, 2, 8}, 2.4f, 10, L.rock, rnd);
            break;
        case 31:  // mirror spire: a faceted obelisk
            m.ellipsoid({0, 1.5f, 6}, {7, 3, 6}, L.rock2, 1.2f);
            {
                SdfPrim& o = m.box({0, 11, 5}, {3.2f, 10.0f, 3.2f}, 0.05f, 0xF0F4FF, 0.4f);
                o.yaw = 0.78f;
                o.gloss = 255;
                o.emissive = 40;
            }
            break;
        case 32:  // sandglass: an hourglass
            m.ellipsoid({0, 1.5f, 6}, {7, 3, 6}, L.rock2, 1.2f);
            m.capsule({0, 3, 6}, {0, 9, 6}, 4.5f, 0.6f, 0xE0F0FF, 0.6f).gloss = 255;
            m.capsule({0, 15, 6}, {0, 9, 6}, 4.5f, 0.6f, 0xE0F0FF, 0.6f).gloss = 255;
            m.sphere({0, 5, 6}, 2.4f, 0xFFD080, 0.6f).emissive = 120;
            m.cylinder({0, 15.5f, 6}, 0.6f, 5.0f, 0x8A6A40, 0.2f);
            break;
        case 33:  // prism array: five prisms
        case 35:  // TITAN SUNGLASS SPHINX
            m.ellipsoid({0, 1.5f, 6}, {7, 3, 6}, L.rock2, 1.2f);
            if (form == 35) {
                m.ellipsoid({0, 7, 7}, {5, 5, 6}, 0xC8A070, 1.0f);
                m.ellipsoid({0, 13, 4}, {3, 3.6f, 3}, 0xD8B080, 0.8f);
                for (int s = -1; s <= 1; s += 2) m.sphere({float(s) * 1.1f, 13.6f, 1.2f}, 0.5f, 0x80F0FF, 0.1f).emissive = 255;
            }
            for (int k = 0; k < 5; ++k) {
                SdfPrim& p = m.box({-4.8f + 2.4f * float(k), 6.0f + float(k % 2) * 2.0f, 2.0f}, {0.8f, 5.0f, 0.8f}, 0.05f,
                                   k == 2 ? 0xFF80F0 : 0x80F0FF, 0.2f);
                p.yaw = 0.78f;
                p.gloss = 255;
                p.emissive = 90;
            }
            break;
        case 34:  // dune fortress: a sandstone citadel
            m.box({0, 3.5f, 6}, {6.5f, 3.5f, 5}, 0.5f, 0xC8A070, 0.6f);
            for (int k = 0; k < 3; ++k) m.cylinder({-4.0f + 4.0f * float(k), 9, 4}, 3.5f, 1.4f, 0xD8B080, 0.3f);
            for (int k = 0; k < 3; ++k) m.sphere({-4.0f + 4.0f * float(k), 13, 4}, 1.5f, 0xE0C090, 0.3f);
            break;
        case 36:  // clock tower
            massif(m, L, rnd, 10, 10, 2);
            m.box({0, 11, 4}, {2.6f, 11, 2.6f}, 0.3f, 0x8A6A40, 0.5f);
            m.cylinder({0, 16, 1.3f}, 0.25f, 2.3f, 0xF8E8C0, 0.1f).pitch = 1.5708f;
            m.prims.back().emissive = 140;
            m.capsule({0, 22, 4}, {0, 26, 4}, 2.6f, 0.2f, 0x5A3A20, 0.4f);
            break;
        case 37:  // the armory: furnaces and chimneys
            m.box({0, 4, 6}, {6.5f, 4, 5}, 0.6f, L.rock, 0.6f);
            for (int k = 0; k < 4; ++k) m.cylinder({-4.5f + 3.0f * float(k), 11, 6}, 5.0f, 0.8f, 0x4A3A2A, 0.2f);
            for (int k = 0; k < 3; ++k) m.box({-3.0f + 3.0f * float(k), 2.5f, 1.0f}, {0.8f, 0.8f, 0.3f}, 0.1f, 0xFF8030, 0.1f).emissive = 255;
            break;
        case 38:  // layered keep: concentric walls
            m.cylinder({0, 2.5f, 7}, 2.5f, 7.0f, L.rock2, 0.4f);
            m.cylinder({0, 6.0f, 7}, 3.5f, 4.8f, L.rock, 0.4f);
            m.cylinder({0, 10.0f, 7}, 4.0f, 2.6f, lerpCol(L.rock, 0xFFFFFF, 0.2f), 0.4f);
            m.capsule({0, 14, 7}, {0, 18, 7}, 2.6f, 0.2f, 0x6A4030, 0.4f);
            break;
        case 39:  // steam cannon: a mountain with a giant barrel
        case 40:  // TITAN GRAND ENGINE
            massif(m, L, rnd, 12, form == 40 ? 18 : 14, 2);
            m.capsule({0, 7, 5}, {0, 6, 0.2f}, 1.6f, 1.4f, 0x5A4A30, 0.3f).gloss = 230;
            m.sphere({0, 6, 0.0f}, 0.9f, 0x000000, 0.1f).op = kOpSubtract;
            if (form == 40)
                for (int k = 0; k < 3; ++k) {
                    SdfPrim& g = m.torus({-5.0f + 5.0f * float(k), 13.0f, 1.5f}, 2.0f, 0.4f, 0xC8A050, 0.2f);
                    g.pitch = 1.5708f;
                    g.gloss = 240;
                }
            break;
        case 41:  // gravity peak: rocks floating round a core
            m.ellipsoid({0, 1.5f, 6}, {7, 3, 6}, L.rock2, 1.2f);
            m.sphere({0, 11, 6}, 4.0f, L.rock, 0.8f);
            for (int k = 0; k < 10; ++k) m.sphere({rnd.r(-7, 7), rnd.r(6, 20), rnd.r(2, 10)}, rnd.r(0.6f, 1.4f), L.rock, 0.2f);
            m.sphere({0, 11, 2.2f}, 1.2f, glow, 0.3f).emissive = 255;
            break;
        case 42:  // rift gate: an arch over a rift
            massif(m, L, rnd, 12, 14, 2);
            m.torus({0, 7, 1.5f}, 5.0f, 0.9f, L.rock2, 0.4f).pitch = 1.5708f;
            m.ellipsoid({0, 7, 1.6f}, {4.0f, 4.0f, 0.2f}, 0xFF40FF, 0.2f).emissive = 255;
            break;
        case 43:  // null monolith: a black slab
            m.ellipsoid({0, 1.5f, 6}, {7, 3, 6}, L.rock2, 1.2f);
            m.box({0, 11, 5}, {3.5f, 11, 1.0f}, 0.05f, 0x050308, 0.2f).gloss = 255;
            m.box({0, 11, 3.9f}, {3.6f, 11.1f, 0.05f}, 0.02f, 0x9A50FF, 0.1f).emissive = 120;
            break;
        case 44:  // shadow twin: two spires, one dark
            m.ellipsoid({0, 1.0f, 6.0f}, {7.0f, 3.0f, 6.0f}, L.rock2, 1.5f);
            peak(m, {-3.2f, 0, 6}, 3.4f, 18, L.rock, rnd);
            peak(m, {3.2f, 0, 6}, 3.4f, 18, 0x050308, rnd);
            break;
        case 45:  // TITAN STARLESS CROWN: a crown of black spires
            m.cylinder({0, 4, 6}, 4.0f, 6.5f, L.rock2, 0.6f);
            for (int k = 0; k < 7; ++k) {
                const float a = float(k) * 0.9f;
                m.capsule({5.0f * dsinf(a), 6, 6.0f + 4.0f * dcosf(a)}, {6.0f * dsinf(a), 20.0f + 3.0f * float(k & 1), 6.0f + 5.0f * dcosf(a)}, 1.0f, 0.1f, 0x1A1030, 0.4f).gloss = 240;
            }
            m.sphere({0, 12, 6}, 3.0f, 0xB080FF, 0.6f).emissive = 255;
            break;
        case 46:  // heart of gloom
        case 50:  // TITAN GLOOMHEART
            massif(m, L, rnd, 13, form == 50 ? 22 : 16, 2);
            m.ellipsoid({0, 7, 1.0f}, {3.4f, 3.8f, 2.4f}, 0x8A0A18, 0.8f).gloss = 200;
            for (int k = 0; k < 8; ++k) {
                const float a = float(k) * 0.78f;
                m.capsule({0, 7, 1.0f}, {5.0f * dcosf(a), 7.0f + 5.0f * dsinf(a), 2.0f}, 0.3f, 0.12f, 0xFF2030, 0.3f).emissive = 255;
            }
            if (form == 50) {
                crystals(m, {0, 20, 6}, 8, 3.0f, 0xFF2030, rnd, 255);
                for (int s = -1; s <= 1; s += 2) m.capsule({float(s) * 4, 14, 3}, {float(s) * 9, 24, 2}, 1.2f, 0.1f, 0x1A0A10, 0.5f);
            }
            break;
        case 47:  // corrupted citadel
            massif(m, L, rnd, 12, 14, 2);
            for (int k = 0; k < 5; ++k) peak(m, {-5.0f + 2.5f * float(k), 4, 3.5f}, 0.9f, rnd.r(10, 17), 0x2A0A14, rnd, 0.4f);
            for (int k = 0; k < 6; ++k) m.capsule({rnd.r(-5, 5), rnd.r(2, 10), 1.0f}, {rnd.r(-5, 5), rnd.r(2, 10), 1.2f}, 0.15f, 0.15f, 0xFF1030, 0.2f).emissive = 255;
            break;
        case 49:  // throne of ash
            m.box({0, 3, 6}, {6.5f, 3, 5}, 0.5f, L.rock2, 0.6f);
            m.box({0, 10, 9}, {5, 8, 1.5f}, 0.5f, L.rock, 0.5f);
            for (int s = -1; s <= 1; s += 2) m.box({float(s) * 5.0f, 7.5f, 6}, {1.0f, 2.5f, 3}, 0.4f, L.rock, 0.4f);
            for (int k = 0; k < 5; ++k) m.capsule({-4.0f + 2.0f * float(k), 17, 9}, {-4.5f + 2.25f * float(k), 22, 9}, 0.6f, 0.05f, 0xFFB040, 0.2f).emissive = 220;
            break;
        default:
            massif(m, L, rnd, 12, 18, 2);
            break;
    }
    if (titan && form != 50) {  // a Titan wears a crown of light
        for (int k = 0; k < 5; ++k) m.sphere({-3.0f + 1.5f * float(k), 20.0f + 1.2f * float(k == 2), 6.0f}, 0.45f, L.accent, 0.1f).emissive = 255;
    }
    m.finalize();
    return sdfMesh(m, 60);
}

MeshCpu buildPart(int partType, int world) {
    const WorldLook& L = worldLook(world);
    SdfModel m;
    switch (partType) {
        case sim::kPartCave:  // a glowing den in an arch of rock
            m.torus({0, 1.0f, 0}, 1.0f, 0.35f, L.rock2, 0.15f).pitch = 1.5708f;
            m.sphere({0, 1.0f, 0.2f}, 0.7f, L.crystal, 0.2f).emissive = 255;
            break;
        case sim::kPartNest:
        case sim::kPartArm:
        case sim::kPartBarrel:  // a turret: a squat tower with a barrel
            m.cylinder({0, 0.8f, 0}, 0.8f, 0.9f, L.rock2, 0.15f);
            m.sphere({0, 1.7f, 0}, 0.7f, L.rock, 0.15f);
            m.capsule({0, 1.7f, -0.3f}, {0, 1.6f, -1.6f}, 0.25f, 0.22f, 0x2A2028, 0.1f).gloss = 220;
            m.sphere({0, 1.75f, -0.7f}, 0.22f, L.crystal, 0.05f).emissive = 255;
            break;
        case sim::kPartVent:
        case sim::kPartBrazier:  // a vent or brazier: a bowl of fire
            m.cylinder({0, 0.6f, 0}, 0.6f, 0.9f, L.rock2, 0.2f);
            m.sphere({0, 1.2f, 0}, 0.7f, 0x000000, 0.2f).op = kOpSubtract;
            m.sphere({0, 1.05f, 0}, 0.55f, 0xFF7A20, 0.1f).emissive = 255;
            break;
        case sim::kPartPylon:
        case sim::kPartRod:
        case sim::kPartEmitter:
        case sim::kPartAnchor:
        case sim::kPartSpire:  // a pylon with a glowing tip
            m.capsule({0, 0, 0}, {0, 3.2f, 0}, 0.5f, 0.15f, L.rock2, 0.15f);
            m.sphere({0, 3.3f, 0}, 0.35f, L.crystal, 0.1f).emissive = 255;
            break;
        case sim::kPartTotem:
            m.box({0, 1.6f, 0}, {0.5f, 1.6f, 0.5f}, 0.15f, L.rock, 0.1f);
            for (int s = -1; s <= 1; s += 2) m.sphere({float(s) * 0.2f, 2.4f, -0.5f}, 0.14f, L.accent, 0.02f).emissive = 255;
            m.box({0, 3.3f, 0}, {0.8f, 0.15f, 0.3f}, 0.05f, L.rock2, 0.05f);
            break;
        case sim::kPartDock:
            m.box({0, 1.0f, 0}, {1.0f, 0.2f, 1.0f}, 0.05f, 0x6A4A30, 0.05f);
            m.torus({0, 1.6f, 0}, 0.8f, 0.12f, 0xFFE060, 0.05f).emissive = 220;
            break;
        case sim::kPartBell:
            m.capsule({0, 2.2f, 0}, {0, 1.0f, 0}, 0.25f, 0.8f, 0xD8C060, 0.15f).gloss = 240;
            break;
        case sim::kPartForge:
            m.box({0, 0.7f, 0}, {0.9f, 0.7f, 0.6f}, 0.1f, 0x3A3030, 0.1f);
            m.box({0, 0.7f, -0.6f}, {0.6f, 0.4f, 0.05f}, 0.02f, 0xFF7A20, 0.02f).emissive = 255;
            break;
        case sim::kPartGear:
        case sim::kPartDisc: {
            SdfPrim& g = m.cylinder({0, 1.3f, 0}, 0.2f, 1.2f, partType == sim::kPartGear ? 0xC8A050 : 0xFFE080, 0.05f);
            g.pitch = 1.5708f;
            g.gloss = 240;
            if (partType == sim::kPartDisc) g.emissive = 160;
            break;
        }
        case sim::kPartBulb:
            m.sphere({0, 1.2f, 0}, 1.0f, 0xE0F0FF, 0.1f).gloss = 255;
            m.sphere({0, 1.0f, 0}, 0.55f, 0xFFD080, 0.1f).emissive = 200;
            break;
        case sim::kPartSpur:
            m.box({0, 1.5f, 0}, {0.4f, 1.5f, 0.4f}, 0.05f, L.crystal, 0.1f).emissive = 140;
            break;
        case sim::kPartPod:
            m.ellipsoid({0, 1.0f, 0}, {0.8f, 1.0f, 0.8f}, 0x7A3A8A, 0.1f);
            m.sphere({0, 1.6f, -0.4f}, 0.3f, 0xC0FF60, 0.05f).emissive = 255;
            break;
        case sim::kPartRoot:
            m.capsule({-0.8f, 0, 0}, {0, 2.0f, 0.2f}, 0.3f, 0.5f, 0x5A3A22, 0.2f);
            m.capsule({0.8f, 0, 0}, {0, 2.0f, 0.2f}, 0.3f, 0.5f, 0x5A3A22, 0.2f);
            m.sphere({0, 2.2f, 0}, 0.5f, 0x9CFF60, 0.1f).emissive = 200;
            break;
        case sim::kPartHinge:
        case sim::kPartHorn:
            m.capsule({0, 0, 0}, {0.3f, 2.4f, 0.3f}, 0.6f, 0.1f, partType == sim::kPartHorn ? 0xE8F8FF : 0xF0D8C8, 0.1f).gloss = 220;
            break;
        default:
            m.sphere({0, 1, 0}, 0.8f, L.rock, 0.1f);
            break;
    }
    m.finalize();
    return sdfMesh(m, 20);
}

MeshCpu buildProp(int world, int k) {
    const WorldLook& L = worldLook(world);
    SdfModel m;
    Rnd rnd{u32(world * 97 + k * 13 + 1)};
    switch (k) {
        case 0: {  // a floating island: an upside-down cone of rock with something on top
            m.capsule({0, 0.5f, 0}, {0, -3.5f, 0}, 2.6f, 0.3f, L.rock2, 0.8f);
            m.ellipsoid({0, 0.6f, 0}, {2.8f, 0.6f, 2.6f}, L.rock, 0.5f);
            if (world == 3) m.ellipsoid({0, 2.0f, 0}, {2.0f, 1.2f, 2.0f}, 0x2A6A30, 0.5f);
            crystals(m, {0.3f, 1.0f, 0}, 3, 0.8f, L.crystal, rnd);
            break;
        }
        case 1: {  // a lantern tower ruin (world 1), a crystal spire, a gear, a coral, a monolith
            m.cylinder({0, 3.0f, 0}, 3.0f, 0.7f, L.rock, 0.2f);
            m.sphere({0, 6.4f, 0}, 0.7f, L.accent, 0.2f).emissive = 220;
            m.box({0, 6.0f, 0}, {1.0f, 0.15f, 1.0f}, 0.05f, L.rock2, 0.05f);
            break;
        }
        default: {  // a cluster of crystals on a rock
            m.ellipsoid({0, 0.3f, 0}, {1.6f, 0.8f, 1.4f}, L.rock2, 0.4f);
            crystals(m, {0, 0.8f, 0}, 6, 1.2f, L.crystal, rnd);
            break;
        }
    }
    m.finalize();
    return sdfMesh(m, 24);
}

}  // namespace g2
