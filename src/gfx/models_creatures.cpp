// The fifty enemies and their summons (CONTENT 3, LOOK_AND_SOUND 4.2) as signed-distance creatures. Built at unit size
// (about a metre across) facing -z; the view scales each to its kind's radius. Parts: 0 body, 1-6 limbs, wings, tails,
// 7 the head; each part's motion is a row of the rig.

#include "gfx/models.h"

#include "sim/content.h"

namespace g2 {

namespace {

using sim::EnemyId;

struct CB {
    SdfModel m;
    Rig* rig;
    int next = 1;
    u32 body, belly, eye;
    // A part: its pivot, motion, amplitude (radians or metres), cycles per walk cycle, phase offset (turns).
    u8 part(V3 pivot, int motion, float amp, float freq, float phase) {
        if (next >= 7) return 6;
        const int p = next++;
        rig->pivot[p] = V4(pivot, float(motion));
        rig->anim[p] = V4(amp, freq, phase, 0);
        return u8(p);
    }
    u8 head(V3 pivot, float amp, float freq) {
        rig->pivot[7] = V4(pivot, 4.0f);
        rig->anim[7] = V4(amp, freq, 0.1f, 0);
        return 7;
    }
};

void eyes(SdfModel& m, V3 c, float spacing, float r, u32 glow, u8 part = 0, int count = 2) {
    for (int i = 0; i < count; ++i) {
        const float x = count == 1 ? 0.0f : (float(i) / float(count - 1) - 0.5f) * spacing;
        SdfPrim& e = m.sphere({c.x + x, c.y, c.z}, r, glow, 0.02f, part);
        e.emissive = 230;
        e.gloss = 255;
    }
}

// n pairs of legs along the body from front (z0) to back (z1), hips at hipY and +-spread; alternate pairs swing apart.
void legs(CB& b, int pairs, float z0, float z1, float hipY, float spread, float r, u32 col, float swing = 0.6f, float freq = 1.0f) {
    for (int k = 0; k < pairs; ++k) {
        const float z = pairs == 1 ? (z0 + z1) * 0.5f : z0 + (z1 - z0) * float(k) / float(pairs - 1);
        for (int s = -1; s <= 1; s += 2) {
            const float ph = (k & 1) ? (s < 0 ? 0.5f : 0.0f) : (s < 0 ? 0.0f : 0.5f);
            const u8 p = b.part({float(s) * spread, hipY, z}, 1, swing, freq, ph);
            b.m.capsule({float(s) * spread, hipY, z}, {float(s) * spread * 1.25f, 0.06f, z - 0.05f}, r, r * 0.7f, col, 0.06f, p);
        }
    }
}

void arms(CB& b, float y, float spread, float len, float r, u32 col, float swing = 0.5f) {
    for (int s = -1; s <= 1; s += 2) {
        const u8 p = b.part({float(s) * spread, y, 0}, 1, swing, 1.0f, s < 0 ? 0.0f : 0.5f);
        b.m.capsule({float(s) * spread, y, 0}, {float(s) * (spread + 0.12f), y - len, -0.1f}, r, r * 1.15f, col, 0.08f, p);
    }
}

void wings(CB& b, float y, float span, float chord, u32 col, float amp = 0.7f, float freq = 2.5f) {
    for (int s = -1; s <= 1; s += 2) {
        const u8 p = b.part({float(s) * 0.25f, y, 0}, 2, amp, freq, 0.0f);
        b.m.ellipsoid({float(s) * (0.25f + span * 0.5f), y, 0.05f}, {span * 0.5f, 0.05f, chord}, col, 0.06f, p);
        b.m.capsule({float(s) * 0.25f, y + 0.02f, -chord * 0.6f}, {float(s) * (0.25f + span), y + 0.1f, -chord * 0.2f}, 0.05f, 0.02f, col, 0.04f, p);
    }
}

void horns(SdfModel& m, V3 c, float spread, float len, u32 col, u8 part = 0, float tilt = 0.6f) {
    for (int s = -1; s <= 1; s += 2)
        m.capsule({c.x + float(s) * spread, c.y, c.z}, {c.x + float(s) * (spread + len * 0.5f), c.y + len * tilt, c.z + len * 0.4f}, 0.07f, 0.015f,
                  col, 0.05f, part).gloss = 200;
}

void spikes(SdfModel& m, V3 from, V3 to, int n, float len, u32 col, u8 part = 0) {
    for (int k = 0; k < n; ++k) {
        const float t = n == 1 ? 0.5f : float(k) / float(n - 1);
        const V3 p = from + (to - from) * t;
        m.capsule(p, {p.x, p.y + len, p.z + len * 0.3f}, 0.06f, 0.01f, col, 0.04f, part).gloss = 180;
    }
}

u32 mix(u32 a, u32 b, float t) {
    auto ch = [&](int s) { return u32(float((a >> s) & 255) * (1 - t) + float((b >> s) & 255) * t) & 255u; };
    return (ch(16) << 16) | (ch(8) << 8) | ch(0);
}

void build(CB& b, int kind, int world) {
    SdfModel& m = b.m;
    const WorldLook& L = worldLook(world);
    const u32 body = b.body, belly = b.belly, eye = b.eye, acc = L.accent;
    switch (kind) {
        case sim::kEGloom:
        case sim::kEIllusion:
        case sim::kEReflected: {
            m.ellipsoid({0, 0.55f, 0}, {0.55f, 0.5f, 0.5f}, body, 0.1f);
            m.ellipsoid({0, 0.42f, -0.22f}, {0.4f, 0.3f, 0.3f}, belly, 0.18f);
            eyes(m, {0, 0.72f, -0.42f}, 0.3f, 0.09f, eye);
            horns(m, {0, 0.92f, 0.0f}, 0.2f, 0.3f, mix(body, 0x000000, 0.3f));
            legs(b, 1, -0.05f, -0.05f, 0.2f, 0.22f, 0.1f, body, 0.7f, 1.0f);
            b.rig->pivot[0] = V4(0, 0, 0, 5);
            b.rig->anim[0] = V4(0.08f, 2.0f, 0, 0.06f);
            break;
        }
        case sim::kEMite: {
            m.sphere({0, 0.4f, 0}, 0.4f, body, 0.1f);
            eyes(m, {0, 0.5f, -0.33f}, 0.24f, 0.08f, eye);
            legs(b, 1, 0, 0, 0.18f, 0.2f, 0.07f, body, 0.9f, 1.5f);
            b.rig->anim[0] = V4(0, 3.0f, 0, 0.08f);
            break;
        }
        case sim::kESkitter: {
            m.ellipsoid({0, 0.35f, 0}, {0.35f, 0.22f, 0.6f}, body, 0.1f);
            m.ellipsoid({0, 0.4f, -0.5f}, {0.22f, 0.18f, 0.22f}, belly, 0.1f, b.head({0, 0.4f, -0.35f}, 0.2f, 2.0f));
            eyes(m, {0, 0.46f, -0.68f}, 0.18f, 0.06f, eye, 7);
            legs(b, 3, -0.35f, 0.4f, 0.32f, 0.28f, 0.05f, body, 0.8f, 1.0f);
            for (int s = -1; s <= 1; s += 2) m.capsule({float(s) * 0.08f, 0.52f, -0.62f}, {float(s) * 0.3f, 0.9f, -0.95f}, 0.025f, 0.01f, belly, 0.03f, 7);
            break;
        }
        case sim::kEBrute: {
            m.ellipsoid({0, 1.05f, 0.05f}, {0.75f, 0.7f, 0.6f}, body, 0.2f);
            m.ellipsoid({0, 0.95f, -0.3f}, {0.55f, 0.45f, 0.35f}, belly, 0.25f);
            m.sphere({0, 1.55f, -0.35f}, 0.28f, body, 0.15f, b.head({0, 1.4f, -0.2f}, 0.15f, 1.0f));
            eyes(m, {0, 1.6f, -0.6f}, 0.0f, 0.1f, eye, 1);
            horns(m, {0, 1.7f, -0.3f}, 0.18f, 0.5f, 0x302020, 7);
            arms(b, 1.35f, 0.75f, 0.95f, 0.22f, body);
            legs(b, 1, 0.05f, 0.05f, 0.5f, 0.35f, 0.2f, body, 0.45f, 1.0f);
            spikes(m, {0, 1.6f, 0.2f}, {0, 1.2f, 0.55f}, 3, 0.25f, acc);
            break;
        }
        case sim::kEShieldbearer: {
            m.ellipsoid({0, 0.7f, 0.1f}, {0.42f, 0.55f, 0.38f}, body, 0.12f);
            m.sphere({0, 1.25f, 0.05f}, 0.26f, body, 0.1f, b.head({0, 1.1f, 0}, 0.12f, 1.0f));
            eyes(m, {0, 1.3f, -0.18f}, 0.18f, 0.06f, eye, 2);
            SdfPrim& sh = m.box({0, 0.75f, -0.45f}, {0.55f, 0.65f, 0.06f}, 0.05f, mix(acc, 0x404050, 0.6f), 0.04f);
            sh.gloss = 220;
            m.torus({0, 0.75f, -0.5f}, 0.38f, 0.035f, acc, 0.02f).emissive = 160;
            legs(b, 1, 0.1f, 0.1f, 0.3f, 0.2f, 0.11f, body, 0.6f, 1.0f);
            break;
        }
        case sim::kECarrier: {
            m.ellipsoid({0, 0.45f, 0}, {0.6f, 0.35f, 0.55f}, body, 0.12f);
            eyes(m, {0, 0.55f, -0.5f}, 0.3f, 0.07f, eye);
            legs(b, 2, -0.3f, 0.3f, 0.35f, 0.45f, 0.08f, body, 0.6f, 1.0f);
            for (int k = 0; k < 4; ++k) {
                SdfPrim& c = m.ellipsoid({-0.15f + 0.1f * float(k), 1.0f + 0.05f * float(k & 1), 0.05f * float(k - 2)}, {0.12f, 0.35f, 0.12f},
                                         0x80FFE8, 0.04f);
                c.roll = -0.4f + 0.27f * float(k);
                c.emissive = 200;
                c.gloss = 255;
            }
            break;
        }
        case sim::kECinderImp: {
            m.ellipsoid({0, 0.55f, 0}, {0.35f, 0.42f, 0.32f}, body, 0.1f);
            m.sphere({0, 0.98f, -0.05f}, 0.26f, body, 0.1f);
            eyes(m, {0, 1.0f, -0.27f}, 0.2f, 0.07f, eye);
            horns(m, {0, 1.12f, 0}, 0.15f, 0.35f, 0xFF7A1A);
            m.prims.back().emissive = 220;
            m.prims[m.prims.size() - 2].emissive = 220;
            wings(b, 0.8f, 0.4f, 0.22f, mix(body, 0x601010, 0.5f), 0.6f, 3.0f);
            legs(b, 1, 0, 0, 0.25f, 0.18f, 0.08f, body, 0.7f, 1.0f);
            m.capsule({0, 0.45f, 0.3f}, {0, 0.3f, 0.75f}, 0.06f, 0.02f, body, 0.05f, b.part({0, 0.45f, 0.3f}, 4, 0.5f, 2.0f, 0));
            break;
        }
        case sim::kEShellback: {
            SdfPrim& shell = m.ellipsoid({0, 0.5f, 0.05f}, {0.62f, 0.42f, 0.7f}, mix(acc, 0x202020, 0.55f), 0.06f);
            shell.gloss = 240;
            for (int k = 0; k < 3; ++k) m.torus({0, 0.55f, -0.35f + 0.35f * float(k)}, 0.52f, 0.04f, mix(acc, 0x000000, 0.3f), 0.06f).pitch = 1.5708f;
            m.ellipsoid({0, 0.38f, -0.55f}, {0.3f, 0.2f, 0.2f}, body, 0.08f, b.head({0, 0.4f, -0.45f}, 0.15f, 1.0f));
            eyes(m, {0, 0.45f, -0.72f}, 0.22f, 0.06f, eye);
            for (int s = -1; s <= 1; s += 2) m.capsule({float(s) * 0.12f, 0.35f, -0.7f}, {float(s) * 0.05f, 0.28f, -0.95f}, 0.05f, 0.02f, 0x201010, 0.03f, 7);
            legs(b, 3, -0.4f, 0.4f, 0.3f, 0.45f, 0.06f, body, 0.55f, 1.0f);
            break;
        }
        case sim::kEMagmaBloater: {
            SdfPrim& s = m.sphere({0, 0.75f, 0}, 0.7f, 0x3A1A12, 0.1f);
            s.gloss = 120;
            for (int k = 0; k < 6; ++k) {
                SdfPrim& v = m.capsule({0, 0.75f, 0}, {0.72f * dcosf(float(k)), 0.75f + 0.5f * dsinf(float(k * 2)), 0.72f * dsinf(float(k))}, 0.06f, 0.04f,
                                       0xFF5010, 0.02f);
                v.emissive = 255;
            }
            eyes(m, {0, 0.95f, -0.62f}, 0.25f, 0.08f, 0xFFD060);
            legs(b, 2, -0.3f, 0.3f, 0.25f, 0.45f, 0.1f, 0x3A1A12, 0.4f, 1.0f);
            b.rig->pivot[0] = V4(0, 0, 0, 5);
            b.rig->anim[0] = V4(0.06f, 1.0f, 0, 0.02f);
            break;
        }
        case sim::kEFireWeaver: {
            m.capsule({0, 0.1f, 0}, {0, 1.0f, 0}, 0.45f, 0.18f, mix(body, 0x501008, 0.4f), 0.15f);
            m.sphere({0, 1.25f, -0.05f}, 0.22f, body, 0.1f, b.head({0, 1.15f, 0}, 0.2f, 0.7f));
            eyes(m, {0, 1.28f, -0.24f}, 0.14f, 0.05f, eye);
            arms(b, 1.0f, 0.3f, 0.5f, 0.08f, body, 0.35f);
            for (int s = -1; s <= 1; s += 2) m.sphere({float(s) * 0.55f, 0.75f, -0.3f}, 0.13f, 0xFF8030, 0.02f, 7).emissive = 255;
            break;
        }
        case sim::kEEmberRunner: {
            m.ellipsoid({0, 0.6f, 0}, {0.28f, 0.28f, 0.65f}, body, 0.12f);
            m.ellipsoid({0, 0.78f, -0.6f}, {0.2f, 0.2f, 0.28f}, body, 0.1f, b.head({0, 0.75f, -0.45f}, 0.15f, 2.0f));
            eyes(m, {0, 0.85f, -0.82f}, 0.16f, 0.05f, 0xFFE070);
            for (int k = 0; k < 5; ++k) m.capsule({0, 0.8f, -0.4f + 0.2f * float(k)}, {0, 1.15f, -0.2f + 0.2f * float(k)}, 0.07f, 0.02f, 0xFF6A10, 0.05f).emissive = 255;
            legs(b, 2, -0.4f, 0.4f, 0.5f, 0.22f, 0.07f, body, 0.9f, 1.0f);
            break;
        }
        case sim::kEFrostWraith: {
            m.capsule({0, 0.15f, 0.1f}, {0, 1.05f, 0}, 0.12f, 0.36f, 0xBFE8FF, 0.2f);
            m.sphere({0, 1.3f, 0}, 0.3f, 0xD8F4FF, 0.15f, b.head({0, 1.2f, 0}, 0.2f, 0.5f));
            m.prims.back().gloss = 220;
            eyes(m, {0, 1.32f, -0.26f}, 0.16f, 0.06f, 0x60F0FF);
            arms(b, 1.05f, 0.3f, 0.55f, 0.07f, 0xBFE8FF, 0.4f);
            for (auto& p : m.prims) p.emissive = maxv(p.emissive, u8(60));
            b.rig->anim[0] = V4(0, 0.5f, 0, 0.1f);
            break;
        }
        case sim::kEIceGolem: {
            for (int k = 0; k < 5; ++k) {
                SdfPrim& c = m.box({0.25f * float((k % 3) - 1), 0.6f + 0.3f * float(k / 3), 0.1f * float(k & 1)}, {0.35f, 0.45f, 0.35f}, 0.05f, 0xA8E0FF,
                                   0.12f);
                c.yaw = 0.5f * float(k);
                c.roll = 0.2f * float(k - 2);
                c.gloss = 250;
            }
            m.box({0, 1.5f, -0.1f}, {0.25f, 0.22f, 0.22f}, 0.05f, 0xC8F0FF, 0.1f, b.head({0, 1.35f, 0}, 0.1f, 1.0f));
            eyes(m, {0, 1.52f, -0.33f}, 0.2f, 0.06f, 0x40C8FF);
            arms(b, 1.3f, 0.65f, 0.85f, 0.2f, 0x9AD4F8, 0.35f);
            legs(b, 1, 0, 0, 0.45f, 0.3f, 0.2f, 0x9AD4F8, 0.35f, 1.0f);
            spikes(m, {-0.3f, 1.4f, 0.2f}, {0.3f, 1.4f, 0.2f}, 4, 0.35f, 0xE8FFFF);
            break;
        }
        case sim::kEYetiCharger: {
            m.ellipsoid({0, 0.85f, 0.1f}, {0.6f, 0.6f, 0.7f}, 0xEAF2FF, 0.2f);
            m.sphere({0, 1.05f, -0.55f}, 0.3f, 0xDDE8F5, 0.15f, b.head({0, 1.0f, -0.35f}, 0.2f, 1.0f));
            eyes(m, {0, 1.1f, -0.8f}, 0.2f, 0.06f, 0x40B0FF);
            horns(m, {0, 1.25f, -0.5f}, 0.25f, 0.45f, 0x8090A0, 7, 0.3f);
            arms(b, 1.1f, 0.62f, 0.8f, 0.18f, 0xEAF2FF, 0.6f);
            legs(b, 1, 0.2f, 0.2f, 0.5f, 0.35f, 0.17f, 0xEAF2FF, 0.6f, 1.0f);
            break;
        }
        case sim::kEFrostSpitter: {
            m.ellipsoid({0, 0.5f, 0}, {0.55f, 0.42f, 0.55f}, mix(body, 0x205060, 0.5f), 0.12f);
            m.sphere({0, 0.55f, -0.45f}, 0.3f, 0x80D8FF, 0.12f, b.part({0, 0.5f, -0.3f}, 5, 0.25f, 1.5f, 0)).emissive = 90;
            eyes(m, {0, 0.85f, -0.3f}, 0.4f, 0.09f, 0x60E8FF);
            spikes(m, {-0.3f, 0.85f, 0.2f}, {0.3f, 0.85f, 0.2f}, 5, 0.3f, 0xC8F4FF);
            legs(b, 2, -0.2f, 0.25f, 0.3f, 0.45f, 0.09f, body, 0.5f, 1.0f);
            break;
        }
        case sim::kESnowball: {
            SdfPrim& s = m.sphere({0, 0.95f, 0}, 0.95f, 0xF4FAFF, 0.1f);
            s.gloss = 60;
            for (int k = 0; k < 7; ++k) eyes(m, {0.7f * dcosf(float(k) * 0.9f), 0.95f + 0.6f * dsinf(float(k) * 1.3f), -0.65f}, 0.12f, 0.05f, eye);
            break;
        }
        case sim::kESporeMother:
        case sim::kESporeling: {
            const float sc = kind == sim::kESporeling ? 0.6f : 1.0f;
            m.capsule({0, 0.1f, 0}, {0, 0.7f * sc, 0}, 0.3f * sc, 0.22f * sc, 0xE8E0C8, 0.1f);
            SdfPrim& cap = m.ellipsoid({0, 0.95f * sc, 0}, {0.75f * sc, 0.4f * sc, 0.75f * sc}, mix(acc, 0x602080, 0.4f), 0.1f);
            cap.gloss = 160;
            for (int k = 0; k < 8; ++k) m.sphere({0.55f * sc * dcosf(float(k) * 0.8f), 1.12f * sc, 0.55f * sc * dsinf(float(k) * 0.8f)}, 0.09f * sc, 0x9CFF70, 0.02f).emissive = 255;
            eyes(m, {0, 0.6f * sc, -0.3f * sc}, 0.2f * sc, 0.06f * sc, eye);
            legs(b, 2, -0.15f, 0.15f, 0.25f * sc, 0.3f * sc, 0.07f * sc, 0xE8E0C8, 0.5f, 1.0f);
            b.rig->pivot[0] = V4(0, 0, 0, 5);
            b.rig->anim[0] = V4(0.05f, 1.0f, 0, 0.02f);
            break;
        }
        case sim::kEVineCreeper: {
            m.sphere({0, 0.6f, 0}, 0.4f, 0x2A6B2A, 0.12f);
            SdfPrim& flower = m.ellipsoid({0, 1.0f, -0.05f}, {0.3f, 0.15f, 0.3f}, 0xFF4FA0, 0.08f, b.head({0, 0.9f, 0}, 0.3f, 1.0f));
            flower.emissive = 120;
            eyes(m, {0, 0.7f, -0.37f}, 0.2f, 0.06f, 0xC8FF60);
            for (int k = 0; k < 4; ++k) {
                const float a = float(k) * 1.5708f + 0.78f;
                const u8 p = b.part({0.3f * dcosf(a), 0.4f, 0.3f * dsinf(a)}, 1, 0.5f, 1.0f, 0.25f * float(k));
                m.capsule({0.3f * dcosf(a), 0.4f, 0.3f * dsinf(a)}, {0.75f * dcosf(a), 0.03f, 0.75f * dsinf(a)}, 0.08f, 0.04f, 0x3C8A30, 0.08f, p);
            }
            break;
        }
        case sim::kEThornback: {
            m.ellipsoid({0, 0.55f, 0}, {0.55f, 0.45f, 0.6f}, 0x4A5A20, 0.12f);
            for (int k = 0; k < 12; ++k) {
                const float a = float(k) * 0.52f;
                const V3 base{0.45f * dcosf(a) * 0.9f, 0.75f + 0.1f * dsinf(float(k)), 0.4f * dsinf(a)};
                m.capsule(base, base + V3{0.3f * dcosf(a), 0.35f, 0.3f * dsinf(a)}, 0.06f, 0.01f, 0xC8E078, 0.04f).gloss = 200;
            }
            eyes(m, {0, 0.6f, -0.55f}, 0.22f, 0.07f, eye);
            legs(b, 2, -0.3f, 0.3f, 0.3f, 0.4f, 0.09f, 0x4A5A20, 0.5f, 1.0f);
            break;
        }
        case sim::kERootBurrower: {
            m.ellipsoid({0, 0.5f, 0.05f}, {0.45f, 0.4f, 0.6f}, 0x5A3A28, 0.12f);
            SdfPrim& drill = m.capsule({0, 0.5f, -0.5f}, {0, 0.45f, -1.05f}, 0.28f, 0.02f, 0xC0A060, 0.06f, b.part({0, 0.5f, -0.5f}, 4, 0.8f, 4.0f, 0));
            drill.gloss = 240;
            eyes(m, {0, 0.7f, -0.42f}, 0.26f, 0.05f, eye);
            arms(b, 0.45f, 0.42f, 0.35f, 0.1f, 0x5A3A28, 0.8f);
            break;
        }
        case sim::kELeechBloom: {
            m.capsule({0, 0.05f, 0}, {0, 0.6f, 0}, 0.4f, 0.3f, 0x3A6A30, 0.15f);
            for (int k = 0; k < 6; ++k) {
                const float a = float(k) * 1.047f;
                SdfPrim& p = m.ellipsoid({0.45f * dcosf(a), 0.95f, 0.45f * dsinf(a)}, {0.35f, 0.06f, 0.18f}, 0xE04080, 0.06f, b.part({0, 0.8f, 0}, 5, 0.2f, 0.7f, 0));
                p.yaw = -a;
                p.roll = 0.4f;
            }
            m.sphere({0, 0.9f, 0}, 0.25f, 0xFFD040, 0.06f).emissive = 220;
            eyes(m, {0, 0.55f, -0.38f}, 0.2f, 0.06f, eye);
            break;
        }
        case sim::kEStormBat: {
            m.ellipsoid({0, 0.5f, 0}, {0.25f, 0.25f, 0.35f}, body, 0.1f);
            eyes(m, {0, 0.58f, -0.28f}, 0.14f, 0.05f, 0xFFF060);
            for (int s = -1; s <= 1; s += 2) m.capsule({float(s) * 0.1f, 0.7f, -0.1f}, {float(s) * 0.18f, 0.95f, -0.05f}, 0.05f, 0.01f, body, 0.04f);
            wings(b, 0.55f, 0.75f, 0.32f, mix(body, 0x302060, 0.4f), 0.8f, 3.0f);
            break;
        }
        case sim::kEThunderbird: {
            m.ellipsoid({0, 0.6f, 0}, {0.35f, 0.32f, 0.6f}, 0x2A2A50, 0.12f);
            m.sphere({0, 0.8f, -0.55f}, 0.22f, 0x2A2A50, 0.1f, b.head({0, 0.75f, -0.4f}, 0.2f, 0.7f));
            m.capsule({0, 0.78f, -0.72f}, {0, 0.7f, -0.98f}, 0.08f, 0.01f, 0xF0C040, 0.03f, 7);
            eyes(m, {0, 0.88f, -0.68f}, 0.18f, 0.05f, 0xFFF060);
            spikes(m, {0, 0.98f, -0.55f}, {0, 0.95f, -0.3f}, 3, 0.3f, 0xFFE040, 7);
            for (size_t q = m.prims.size() - 3; q < m.prims.size(); ++q) m.prims[q].emissive = 230;
            wings(b, 0.7f, 1.2f, 0.45f, 0x3A3A70, 0.6f, 1.5f);
            break;
        }
        case sim::kEGaleShaman: {
            m.capsule({0, 0.1f, 0}, {0, 1.0f, 0}, 0.4f, 0.2f, 0x5A70A0, 0.15f);
            m.sphere({0, 1.25f, 0}, 0.22f, 0x7A90C0, 0.1f, b.head({0, 1.15f, 0}, 0.2f, 0.7f));
            for (int k = 0; k < 5; ++k) m.capsule({-0.2f + 0.1f * float(k), 1.4f, 0.05f}, {-0.35f + 0.17f * float(k), 1.85f, 0.15f}, 0.04f, 0.01f, 0xFFFFFF, 0.04f, 7);
            eyes(m, {0, 1.27f, -0.2f}, 0.14f, 0.05f, 0xE0F8FF);
            arms(b, 1.0f, 0.3f, 0.5f, 0.07f, 0x5A70A0, 0.6f);
            m.capsule({0.5f, 0.0f, -0.2f}, {0.5f, 1.6f, -0.2f}, 0.04f, 0.04f, 0x806040, 0.02f, 1);
            m.sphere({0.5f, 1.65f, -0.2f}, 0.12f, 0x80FFFF, 0.02f, 1).emissive = 255;
            break;
        }
        case sim::kESkyBarge: {
            SdfPrim& hull = m.ellipsoid({0, 0.4f, 0}, {0.65f, 0.3f, 1.0f}, 0x6A4A30, 0.1f);
            hull.gloss = 90;
            m.box({0, 0.62f, 0}, {0.55f, 0.06f, 0.85f}, 0.03f, 0x8A6A40, 0.03f);
            m.ellipsoid({0, 1.5f, 0}, {0.6f, 0.45f, 0.9f}, 0x9A4050, 0.1f, b.part({0, 1.0f, 0}, 3, 0.15f, 0.5f, 0));
            for (int s = -1; s <= 1; s += 2) m.capsule({float(s) * 0.4f, 0.62f, 0}, {float(s) * 0.35f, 1.2f, 0}, 0.02f, 0.02f, 0x403020, 0.02f);
            for (int k = 0; k < 4; ++k) m.sphere({-0.45f + 0.3f * float(k), 0.55f, -0.85f}, 0.07f, 0xFFC060, 0.02f).emissive = 255;
            break;
        }
        case sim::kESparkDrone: {
            m.sphere({0, 0.5f, 0}, 0.35f, 0x404858, 0.06f).gloss = 240;
            m.sphere({0, 0.5f, -0.18f}, 0.2f, 0x80E8FF, 0.03f).emissive = 255;
            for (int k = 0; k < 6; ++k) {
                const float a = float(k) * 1.047f;
                m.capsule({0.3f * dcosf(a), 0.5f + 0.3f * dsinf(a), 0.05f}, {0.55f * dcosf(a), 0.5f + 0.55f * dsinf(a), 0.05f}, 0.05f, 0.01f, 0xC0D8FF, 0.03f);
            }
            m.torus({0, 0.92f, 0}, 0.35f, 0.04f, 0x707888, 0.03f, b.part({0, 0.92f, 0}, 4, 6.0f, 2.0f, 0));
            break;
        }
        case sim::kEShellCrab: {
            SdfPrim& shell = m.ellipsoid({0, 0.45f, 0.05f}, {0.7f, 0.35f, 0.5f}, 0xD06040, 0.08f);
            shell.gloss = 220;
            m.box({0, 0.45f, -0.45f}, {0.6f, 0.3f, 0.08f}, 0.08f, 0xF08050, 0.06f).gloss = 240;
            eyes(m, {0, 0.85f, -0.35f}, 0.3f, 0.07f, eye);
            for (int s = -1; s <= 1; s += 2) m.capsule({float(s) * 0.15f, 0.62f, -0.35f}, {float(s) * 0.15f, 0.85f, -0.35f}, 0.03f, 0.03f, 0xD06040, 0.02f);
            for (int s = -1; s <= 1; s += 2) {
                const u8 p = b.part({float(s) * 0.55f, 0.45f, -0.3f}, 4, 0.4f, 1.0f, s < 0 ? 0.0f : 0.5f);
                m.capsule({float(s) * 0.55f, 0.45f, -0.3f}, {float(s) * 0.75f, 0.5f, -0.75f}, 0.1f, 0.16f, 0xE07050, 0.05f, p);
            }
            legs(b, 2, -0.15f, 0.3f, 0.3f, 0.6f, 0.06f, 0xC05030, 0.7f, 1.0f);
            break;
        }
        case sim::kEJelly: {
            SdfPrim& dome = m.ellipsoid({0, 0.85f, 0}, {0.6f, 0.45f, 0.6f}, 0x70D0FF, 0.1f);
            dome.emissive = 110;
            dome.gloss = 255;
            m.sphere({0, 0.85f, 0}, 0.25f, 0xFFA0F0, 0.05f).emissive = 200;
            for (int k = 0; k < 6; ++k) {
                const float a = float(k) * 1.047f;
                const u8 p = b.part({0.35f * dcosf(a), 0.5f, 0.35f * dsinf(a)}, 1, 0.4f, 1.0f, float(k) / 6.0f);
                m.capsule({0.35f * dcosf(a), 0.5f, 0.35f * dsinf(a)}, {0.42f * dcosf(a), 0.02f, 0.42f * dsinf(a)}, 0.05f, 0.02f, 0x90E0FF, 0.05f, p).emissive = 80;
            }
            eyes(m, {0, 0.9f, -0.55f}, 0.2f, 0.05f, 0xFFFFFF);
            b.rig->pivot[0] = V4(0, 0, 0, 5);
            b.rig->anim[0] = V4(0.1f, 1.0f, 0, 0.08f);
            break;
        }
        case sim::kETidecaller: {
            m.capsule({0, 0.1f, 0}, {0, 0.95f, 0}, 0.38f, 0.22f, 0x307080, 0.15f);
            m.sphere({0, 1.2f, -0.02f}, 0.24f, 0x40909A, 0.1f, b.head({0, 1.1f, 0}, 0.2f, 0.7f));
            for (int s = -1; s <= 1; s += 2) m.ellipsoid({float(s) * 0.26f, 1.2f, 0.05f}, {0.03f, 0.18f, 0.14f}, 0x60C0C8, 0.04f, 7);
            eyes(m, {0, 1.25f, -0.22f}, 0.16f, 0.06f, 0xC0FFF0);
            arms(b, 0.95f, 0.3f, 0.5f, 0.08f, 0x307080, 0.5f);
            SdfPrim& conch = m.capsule({0.4f, 0.65f, -0.35f}, {0.65f, 0.85f, -0.5f}, 0.06f, 0.16f, 0xF8E0C8, 0.04f, 1);
            conch.gloss = 230;
            break;
        }
        case sim::kEPearlGuard: {
            SdfPrim& lo = m.ellipsoid({0, 0.35f, 0}, {0.65f, 0.25f, 0.55f}, 0xE8D8F0, 0.05f);
            lo.gloss = 240;
            SdfPrim& hi = m.ellipsoid({0, 0.72f, 0.12f}, {0.65f, 0.25f, 0.5f}, 0xE0D0E8, 0.05f, b.part({0, 0.5f, 0.4f}, 1, 0.2f, 0.6f, 0));
            hi.pitch = -0.35f;
            hi.gloss = 240;
            m.sphere({0, 0.6f, -0.05f}, 0.24f, 0xFFFFFF, 0.03f).emissive = 220;
            eyes(m, {0, 0.52f, -0.48f}, 0.25f, 0.05f, 0x90FFFF);
            legs(b, 1, 0, 0, 0.2f, 0.4f, 0.07f, 0xC8B8D8, 0.6f, 1.0f);
            break;
        }
        case sim::kEAngler: {
            m.ellipsoid({0, 0.6f, 0.1f}, {0.45f, 0.45f, 0.65f}, 0x2A3A50, 0.12f);
            m.ellipsoid({0, 0.45f, -0.45f}, {0.42f, 0.2f, 0.28f}, 0x1A2030, 0.08f, b.part({0, 0.5f, -0.25f}, 1, 0.25f, 1.0f, 0));
            for (int k = 0; k < 6; ++k) m.capsule({-0.3f + 0.12f * float(k), 0.55f, -0.62f}, {-0.3f + 0.12f * float(k), 0.4f, -0.66f}, 0.025f, 0.005f, 0xF0F0E0, 0.01f, 1);
            const u8 lure = b.part({0, 1.0f, -0.1f}, 4, 0.4f, 0.8f, 0);
            m.capsule({0, 1.0f, -0.1f}, {0, 1.45f, -0.6f}, 0.03f, 0.02f, 0x2A3A50, 0.03f, lure);
            m.sphere({0, 1.4f, -0.7f}, 0.12f, 0xB0FF60, 0.02f, lure).emissive = 255;
            eyes(m, {0, 0.85f, -0.4f}, 0.36f, 0.07f, 0xFFF0A0);
            m.ellipsoid({0, 0.7f, 0.75f}, {0.05f, 0.25f, 0.2f}, 0x3A4A60, 0.04f, b.part({0, 0.6f, 0.6f}, 4, 0.5f, 1.5f, 0));
            break;
        }
        case sim::kEMirrorKnight:
        case sim::kEGloomKnight: {
            const bool gk = kind == sim::kEGloomKnight;
            const u32 armor = gk ? 0x2A1A24 : 0xD8E0F0;
            m.ellipsoid({0, 0.95f, 0.05f}, {0.42f, 0.55f, 0.35f}, armor, 0.1f).gloss = 250;
            m.box({0, 1.6f, 0}, {0.22f, 0.25f, 0.22f}, 0.08f, armor, 0.06f, b.head({0, 1.45f, 0}, 0.1f, 1.0f)).gloss = 250;
            m.box({0, 1.62f, -0.2f}, {0.16f, 0.03f, 0.03f}, 0.01f, gk ? 0xFF2040 : 0x80E8FF, 0.01f, 7).emissive = 255;
            if (gk) horns(m, {0, 1.8f, 0}, 0.18f, 0.5f, 0x501020, 7);
            SdfPrim& sh = m.box({-0.35f, 0.95f, -0.45f}, {0.42f, 0.6f, 0.05f}, 0.08f, gk ? 0x401828 : 0xF8FCFF, 0.03f);
            sh.gloss = 255;
            sh.yaw = 0.25f;
            if (!gk) sh.emissive = 60;
            m.torus({-0.35f, 0.95f, -0.5f}, 0.32f, 0.03f, gk ? 0xFF2040 : 0x80E8FF, 0.02f).emissive = 200;
            arms(b, 1.25f, 0.45f, 0.6f, 0.11f, armor, 0.35f);
            m.capsule({0.55f, 0.75f, -0.2f}, {0.55f, 1.9f, -0.35f}, 0.05f, 0.02f, gk ? 0x803040 : 0xE0E8FF, 0.02f, 2).gloss = 255;
            legs(b, 1, 0.05f, 0.05f, 0.45f, 0.22f, 0.13f, armor, 0.45f, 1.0f);
            break;
        }
        case sim::kESandWorm: {
            for (int k = 0; k < 6; ++k) {
                const u8 p = k == 0 ? b.head({0, 0.6f, -0.8f}, 0.25f, 0.8f) : b.part({0, 0.55f, -0.6f + 0.3f * float(k)}, 4, 0.25f, 0.8f, float(k) * 0.12f);
                m.sphere({0, 0.55f + (k == 0 ? 0.1f : 0.0f), -0.9f + 0.32f * float(k)}, 0.42f - 0.035f * float(k), mix(0xC8A060, 0x8A6A3A, float(k) * 0.15f), 0.12f, p);
            }
            m.sphere({0, 0.65f, -1.15f}, 0.25f, 0x401010, 0.05f, 7);
            for (int k = 0; k < 8; ++k) m.capsule({0.25f * dcosf(float(k) * 0.78f), 0.65f + 0.25f * dsinf(float(k) * 0.78f), -1.2f},
                                                  {0.12f * dcosf(float(k) * 0.78f), 0.65f + 0.12f * dsinf(float(k) * 0.78f), -1.3f}, 0.03f, 0.005f, 0xFFF0D0, 0.01f, 7);
            break;
        }
        case sim::kEDuneStalker: {
            m.ellipsoid({0, 0.6f, 0.05f}, {0.28f, 0.3f, 0.65f}, 0xC8A070, 0.12f);
            m.ellipsoid({0, 0.75f, -0.62f}, {0.2f, 0.2f, 0.26f}, 0xC8A070, 0.1f, b.head({0, 0.7f, -0.45f}, 0.2f, 1.0f));
            for (int s = -1; s <= 1; s += 2) m.capsule({float(s) * 0.12f, 0.9f, -0.6f}, {float(s) * 0.17f, 1.12f, -0.55f}, 0.04f, 0.01f, 0xB08858, 0.03f, 7);
            eyes(m, {0, 0.8f, -0.84f}, 0.16f, 0.05f, 0xFFE040);
            legs(b, 2, -0.4f, 0.4f, 0.5f, 0.22f, 0.07f, 0xB08858, 0.9f, 1.0f);
            m.capsule({0, 0.65f, 0.6f}, {0, 0.9f, 1.15f}, 0.05f, 0.02f, 0xB08858, 0.04f, b.part({0, 0.65f, 0.6f}, 4, 0.5f, 1.5f, 0));
            break;
        }
        case sim::kEGlassGolem:
        case sim::kEShard: {
            const float sc = kind == sim::kEShard ? 0.5f : 1.0f;
            const u32 cols[4] = {0x80F0FF, 0xFF90E0, 0xFFF080, 0xA0FFA0};
            for (int k = 0; k < (kind == sim::kEShard ? 2 : 6); ++k) {
                SdfPrim& c = m.box({0.2f * sc * float((k % 3) - 1), 0.55f * sc + 0.32f * sc * float(k / 3), 0.08f * float(k & 1)}, {0.22f * sc, 0.42f * sc, 0.22f * sc},
                                   0.01f, cols[k & 3], 0.06f);
                c.yaw = 0.7f * float(k);
                c.pitch = 0.3f * float(k - 2);
                c.gloss = 255;
                c.emissive = 70;
            }
            eyes(m, {0, 1.1f * sc, -0.3f * sc}, 0.18f * sc, 0.05f * sc, 0xFFFFFF);
            if (kind == sim::kEGlassGolem) arms(b, 1.05f, 0.55f, 0.7f, 0.15f, 0x9AE8FF, 0.35f);
            legs(b, 1, 0, 0, 0.35f * sc, 0.25f * sc, 0.13f * sc, 0x9AE8FF, 0.5f, 1.0f);
            break;
        }
        case sim::kEMirageCaster: {
            m.capsule({0, 0.3f, 0}, {0, 1.05f, 0}, 0.35f, 0.18f, 0xE0B070, 0.15f);
            m.sphere({0, 1.28f, 0}, 0.22f, 0xF0C890, 0.1f, b.head({0, 1.15f, 0}, 0.2f, 0.6f));
            eyes(m, {0, 1.3f, -0.2f}, 0.14f, 0.05f, 0xFF80FF);
            const u8 halo = b.part({0, 1.3f, 0.1f}, 4, 3.14f, 0.3f, 0);
            for (int k = 0; k < 6; ++k) {
                SdfPrim& p = m.box({0.45f * dcosf(float(k) * 1.047f), 1.3f + 0.45f * dsinf(float(k) * 1.047f), 0.15f}, {0.06f, 0.1f, 0.03f}, 0.01f,
                                   k & 1 ? 0xFF80F0 : 0x80F8FF, 0.01f, halo);
                p.emissive = 240;
                p.roll = float(k) * 1.047f;
            }
            b.rig->anim[0] = V4(0, 0.5f, 0, 0.12f);
            break;
        }
        case sim::kECogPhalanx: {
            m.ellipsoid({0, 0.85f, 0.05f}, {0.36f, 0.5f, 0.3f}, 0xB08040, 0.1f).gloss = 230;
            m.sphere({0, 1.38f, 0}, 0.22f, 0xC09050, 0.08f, b.head({0, 1.25f, 0}, 0.08f, 1.0f)).gloss = 230;
            eyes(m, {0, 1.4f, -0.2f}, 0.12f, 0.04f, 0x60FFE0);
            SdfPrim& g = m.cylinder({0, 0.9f, -0.42f}, 0.06f, 0.55f, 0xC8A050, 0.03f);
            g.pitch = 1.5708f;
            g.gloss = 240;
            for (int k = 0; k < 10; ++k) {
                SdfPrim& t = m.box({0.6f * dcosf(float(k) * 0.628f), 0.9f + 0.6f * dsinf(float(k) * 0.628f), -0.42f}, {0.08f, 0.08f, 0.06f}, 0.01f, 0xC8A050, 0.03f);
                t.roll = float(k) * 0.628f;
            }
            m.sphere({0, 0.9f, -0.5f}, 0.12f, 0x60FFE0, 0.02f).emissive = 220;
            legs(b, 1, 0.05f, 0.05f, 0.42f, 0.2f, 0.11f, 0x907030, 0.4f, 1.0f);
            break;
        }
        case sim::kESteamTank: {
            m.box({0, 0.65f, 0}, {0.7f, 0.35f, 0.85f}, 0.12f, 0x8A6A3A, 0.06f).gloss = 200;
            for (int s = -1; s <= 1; s += 2) m.box({float(s) * 0.78f, 0.3f, 0}, {0.16f, 0.28f, 0.95f}, 0.1f, 0x3A3028, 0.04f, b.part({float(s) * 0.78f, 0.3f, 0}, 3, 0.03f, 4.0f, 0));
            m.cylinder({0, 1.1f, 0.05f}, 0.18f, 0.42f, 0x9A7A4A, 0.06f).gloss = 220;
            SdfPrim& gun = m.capsule({0, 1.12f, -0.2f}, {0, 1.2f, -1.3f}, 0.12f, 0.1f, 0x5A4A30, 0.04f, b.part({0, 1.12f, 0}, 4, 0.15f, 0.3f, 0));
            gun.gloss = 230;
            m.capsule({0.3f, 1.0f, 0.5f}, {0.3f, 1.7f, 0.55f}, 0.09f, 0.11f, 0x403020, 0.03f);
            eyes(m, {0, 0.75f, -0.85f}, 0.5f, 0.07f, 0xFF9030);
            break;
        }
        case sim::kEPistonRam: {
            m.ellipsoid({0, 0.75f, 0.1f}, {0.5f, 0.45f, 0.75f}, 0x6A5A50, 0.12f).gloss = 200;
            m.box({0, 0.85f, -0.65f}, {0.3f, 0.3f, 0.25f}, 0.08f, 0x8A7A68, 0.08f, b.head({0, 0.8f, -0.4f}, 0.1f, 1.0f));
            const u8 ram = b.part({0, 0.85f, -0.85f}, 3, 0.4f, 2.0f, 0);
            m.capsule({0, 0.85f, -0.85f}, {0, 0.88f, -1.4f}, 0.14f, 0.14f, 0xC0C8D0, 0.03f, ram).gloss = 255;
            m.cylinder({0, 0.88f, -1.45f}, 0.06f, 0.25f, 0xE0E8F0, 0.02f, ram).pitch = 1.5708f;
            eyes(m, {0, 1.0f, -0.88f}, 0.3f, 0.05f, 0xFF6020);
            legs(b, 2, -0.35f, 0.45f, 0.45f, 0.38f, 0.13f, 0x5A4A40, 0.55f, 1.0f);
            break;
        }
        case sim::kEClockSpider: {
            m.sphere({0, 0.55f, 0.05f}, 0.38f, 0x9A7A40, 0.1f).gloss = 230;
            SdfPrim& g = m.cylinder({0, 0.92f, 0.05f}, 0.04f, 0.32f, 0xC8A858, 0.02f, b.part({0, 0.92f, 0.05f}, 4, 6.28f, 0.5f, 0));
            g.gloss = 240;
            m.sphere({0, 0.55f, -0.32f}, 0.18f, 0x806838, 0.08f);
            eyes(m, {0, 0.62f, -0.46f}, 0.2f, 0.04f, 0x60FFF0, 0, 4);
            legs(b, 4, -0.35f, 0.4f, 0.55f, 0.32f, 0.04f, 0x5A4828, 0.6f, 1.2f);
            break;
        }
        case sim::kERepairBot: {
            m.sphere({0, 0.45f, 0}, 0.35f, 0xE0C060, 0.08f).gloss = 230;
            m.sphere({0, 0.55f, -0.25f}, 0.14f, 0x60E0FF, 0.03f).emissive = 220;
            m.capsule({0, 0.78f, 0}, {0, 1.05f, 0}, 0.025f, 0.025f, 0x808080, 0.02f);
            m.sphere({0, 1.08f, 0}, 0.06f, 0xFF4040, 0.01f).emissive = 255;
            const u8 arm = b.part({0.3f, 0.5f, 0}, 2, 0.6f, 2.0f, 0);
            m.capsule({0.3f, 0.5f, 0}, {0.6f, 0.65f, -0.25f}, 0.05f, 0.05f, 0xA0A0A0, 0.03f, arm);
            m.box({0.65f, 0.67f, -0.3f}, {0.08f, 0.04f, 0.12f}, 0.02f, 0x707070, 0.02f, arm);
            m.torus({0, 0.12f, 0}, 0.25f, 0.08f, 0x404040, 0.04f);
            break;
        }
        case sim::kEVoidNull: {
            m.sphere({0, 0.75f, 0}, 0.62f, 0x07040C, 0.05f).gloss = 255;
            m.torus({0, 0.75f, 0}, 0.78f, 0.04f, 0x9A50FF, 0.02f, b.part({0, 0.75f, 0}, 4, 6.28f, 0.4f, 0)).emissive = 255;
            m.torus({0, 0.75f, 0}, 0.7f, 0.02f, 0x6020C0, 0.02f).pitch = 1.2f;
            eyes(m, {0, 0.8f, -0.6f}, 0.25f, 0.05f, 0xC080FF);
            b.rig->anim[0] = V4(0, 0.5f, 0, 0.1f);
            break;
        }
        case sim::kERiftWalker: {
            m.capsule({0, 0.1f, 0}, {0, 1.5f, 0}, 0.12f, 0.2f, 0x1A1030, 0.12f);
            m.sphere({0, 1.75f, 0}, 0.2f, 0x241840, 0.1f, b.head({0, 1.6f, 0}, 0.25f, 0.8f));
            for (int k = 0; k < 3; ++k) {
                SdfPrim& slash = m.box({0, 0.6f + 0.35f * float(k), -0.15f}, {0.25f, 0.02f, 0.02f}, 0.005f, 0xFF40FF, 0.01f);
                slash.roll = 0.5f - 0.4f * float(k);
                slash.emissive = 255;
            }
            eyes(m, {0, 1.78f, -0.18f}, 0.12f, 0.04f, 0xFF60FF);
            arms(b, 1.4f, 0.22f, 0.75f, 0.06f, 0x1A1030, 0.5f);
            legs(b, 1, 0, 0, 0.6f, 0.12f, 0.07f, 0x1A1030, 0.6f, 1.0f);
            break;
        }
        case sim::kEGravityWell: {
            m.sphere({0, 0.8f, 0}, 0.45f, 0x2A1850, 0.06f).gloss = 240;
            m.sphere({0, 0.8f, 0}, 0.25f, 0xC090FF, 0.03f).emissive = 200;
            const u8 orbit = b.part({0, 0.8f, 0}, 4, 6.28f, 0.6f, 0);
            for (int k = 0; k < 7; ++k)
                m.sphere({0.8f * dcosf(float(k) * 0.9f), 0.8f + 0.15f * dsinf(float(k) * 2.0f), 0.8f * dsinf(float(k) * 0.9f)}, 0.08f + 0.03f * float(k % 3), 0x5A4A70, 0.02f, orbit);
            eyes(m, {0, 0.9f, -0.42f}, 0.2f, 0.05f, 0xFFD0FF);
            b.rig->anim[0] = V4(0, 0.4f, 0, 0.08f);
            break;
        }
        case sim::kEStarEater: {
            m.ellipsoid({0, 0.85f, 0.1f}, {0.75f, 0.65f, 0.8f}, 0x14102A, 0.15f).gloss = 150;
            for (int k = 0; k < 14; ++k) m.sphere({0.6f * dcosf(float(k) * 2.4f), 0.95f + 0.45f * dsinf(float(k) * 1.7f), 0.6f * dsinf(float(k) * 2.4f)}, 0.04f, 0xFFFFE0, 0.01f).emissive = 255;
            const u8 jaw = b.part({0, 0.6f, -0.5f}, 1, 0.25f, 1.0f, 0);
            m.ellipsoid({0, 0.5f, -0.7f}, {0.5f, 0.15f, 0.3f}, 0x14102A, 0.08f, jaw);
            for (int k = 0; k < 7; ++k) m.capsule({-0.36f + 0.12f * float(k), 0.62f, -0.92f}, {-0.36f + 0.12f * float(k), 0.78f, -0.95f}, 0.03f, 0.005f, 0xF0E8FF, 0.01f, jaw);
            eyes(m, {0, 1.25f, -0.6f}, 0.5f, 0.1f, 0xFFE060, 0, 3);
            legs(b, 2, -0.35f, 0.45f, 0.45f, 0.5f, 0.15f, 0x14102A, 0.4f, 1.0f);
            break;
        }
        case sim::kEEclipsePriest: {
            m.capsule({0, 0.1f, 0}, {0, 1.0f, 0}, 0.4f, 0.18f, 0x20182A, 0.15f);
            m.sphere({0, 1.22f, 0}, 0.2f, 0x2A2034, 0.1f, b.head({0, 1.12f, 0}, 0.15f, 0.6f));
            eyes(m, {0, 1.25f, -0.18f}, 0.12f, 0.04f, 0xFFB040);
            const u8 disc = b.part({0, 1.35f, 0.2f}, 4, 0.3f, 0.3f, 0);
            SdfPrim& d = m.cylinder({0, 1.35f, 0.22f}, 0.02f, 0.5f, 0x050308, 0.02f, disc);
            d.pitch = 1.5708f;
            m.torus({0, 1.35f, 0.22f}, 0.52f, 0.04f, 0xFFB040, 0.02f, disc).pitch = 1.5708f;
            m.prims.back().emissive = 255;
            arms(b, 0.95f, 0.3f, 0.5f, 0.07f, 0x20182A, 0.4f);
            break;
        }
        case sim::kEHydra: {
            m.ellipsoid({0, 0.75f, 0.2f}, {0.6f, 0.5f, 0.7f}, 0x2A4A3A, 0.15f).gloss = 140;
            for (int h = 0; h < 3; ++h) {
                const float x = -0.45f + 0.45f * float(h);
                const u8 p = b.part({x * 0.5f, 1.0f, -0.2f}, 4, 0.35f, 0.8f, 0.33f * float(h));
                m.capsule({x * 0.5f, 1.0f, -0.2f}, {x, 1.6f, -0.6f}, 0.14f, 0.1f, 0x2A4A3A, 0.08f, p);
                m.ellipsoid({x, 1.7f, -0.7f}, {0.16f, 0.14f, 0.22f}, 0x3A5A4A, 0.06f, p);
                eyes(m, {x, 1.78f, -0.85f}, 0.14f, 0.035f, 0xFF4030, p);
            }
            legs(b, 2, -0.2f, 0.6f, 0.45f, 0.45f, 0.14f, 0x203A2A, 0.45f, 1.0f);
            break;
        }
        case sim::kESoulReaper: {
            m.capsule({0, 0.2f, 0}, {0, 1.25f, 0}, 0.35f, 0.2f, 0x18141E, 0.15f);
            m.sphere({0, 1.45f, 0.02f}, 0.24f, 0x0C0A10, 0.1f, b.head({0, 1.35f, 0}, 0.2f, 0.7f));
            eyes(m, {0, 1.45f, -0.18f}, 0.12f, 0.045f, 0x80FFD0);
            const u8 scythe = b.part({0.4f, 1.0f, 0}, 1, 0.7f, 1.0f, 0);
            m.capsule({0.4f, 0.2f, -0.1f}, {0.4f, 1.9f, -0.2f}, 0.035f, 0.035f, 0x3A2A20, 0.02f, scythe);
            SdfPrim& blade = m.ellipsoid({0.15f, 1.85f, -0.35f}, {0.4f, 0.04f, 0.12f}, 0xC8F8F0, 0.02f, scythe);
            blade.roll = 0.3f;
            blade.emissive = 160;
            blade.gloss = 255;
            b.rig->anim[0] = V4(0, 0.8f, 0, 0.1f);
            break;
        }
        case sim::kECorruptor: {
            m.sphere({0, 0.75f, 0}, 0.55f, 0x2A0A14, 0.1f).gloss = 180;
            for (int k = 0; k < 8; ++k)
                m.capsule({0, 0.75f, 0}, {0.58f * dcosf(float(k) * 0.8f), 0.75f + 0.45f * dsinf(float(k) * 1.3f), 0.58f * dsinf(float(k) * 0.8f)}, 0.035f, 0.02f, 0xFF1030, 0.02f).emissive = 255;
            for (int k = 0; k < 5; ++k) {
                const float a = float(k) * 1.256f;
                const u8 p = b.part({0.35f * dcosf(a), 0.4f, 0.35f * dsinf(a)}, 1, 0.5f, 1.0f, 0.2f * float(k));
                m.capsule({0.35f * dcosf(a), 0.4f, 0.35f * dsinf(a)}, {0.6f * dcosf(a), 0.03f, 0.6f * dsinf(a)}, 0.09f, 0.04f, 0x3A0A1A, 0.08f, p);
            }
            eyes(m, {0, 0.9f, -0.5f}, 0.0f, 0.12f, 0xFF2040, 0, 1);
            break;
        }
        case sim::kEDread: {
            m.ellipsoid({0, 1.25f, 0.15f}, {0.85f, 0.85f, 0.95f}, 0x16101C, 0.2f).gloss = 160;
            m.ellipsoid({0, 1.45f, -0.75f}, {0.42f, 0.4f, 0.38f}, 0x1E1626, 0.15f, b.head({0, 1.4f, -0.5f}, 0.12f, 0.6f));
            horns(m, {0, 1.7f, -0.7f}, 0.3f, 0.9f, 0x4A1420, 7, 0.5f);
            eyes(m, {0, 1.5f, -1.08f}, 0.3f, 0.09f, 0xFF2030, 7);
            for (int k = 0; k < 5; ++k) m.sphere({-0.4f + 0.2f * float(k), 2.05f + 0.06f * float(k & 1), 0.2f + 0.1f * float(k % 3)}, 0.18f, 0x2A1838, 0.06f);
            for (int k = 0; k < 5; ++k) m.sphere({-0.4f + 0.2f * float(k), 2.1f, 0.05f + 0.1f * float(k % 3)}, 0.04f, 0xFF4060, 0.01f).emissive = 255;
            spikes(m, {0, 2.0f, -0.2f}, {0, 1.6f, 0.9f}, 5, 0.45f, 0x5A1828);
            arms(b, 1.6f, 0.85f, 1.2f, 0.3f, 0x16101C, 0.3f);
            legs(b, 1, 0.2f, 0.2f, 0.7f, 0.5f, 0.3f, 0x16101C, 0.35f, 1.0f);
            break;
        }
        default:
            m.sphere({0, 0.5f, 0}, 0.5f, body);
            eyes(m, {0, 0.6f, -0.42f}, 0.25f, 0.07f, eye);
            break;
    }
}

}  // namespace

MeshCpu buildCreature(int kind, int world, int lod, Rig& rig) {
    rig = Rig{};
    for (int p = 0; p < 8; ++p) rig.pivot[p] = V4(0, 0, 0, 0), rig.anim[p] = V4(0, 1, 0, 0);
    rig.anim[0] = V4(0, 1.0f, 0, 0.03f);
    CB b;
    b.rig = &rig;
    const WorldLook& L = worldLook(world);
    // GLOWTIDE's glooms read as a bright crowd (purple in the first land): the world's dark body lifted toward its accent.
    auto lift = [](u32 c, u32 accent, float mix, float gain) {
        auto ch = [&](int s) {
            const float v = (float((c >> s) & 255) * (1.0f - mix) + float((accent >> s) & 255) * mix) * gain;
            return u32(clampv(int(v), 0, 255));
        };
        return (ch(16) << 16) | (ch(8) << 8) | ch(0);
    };
    b.body = lift(L.body, L.accent, 0.35f, 1.6f);
    b.belly = lift(L.belly, L.accent, 0.4f, 1.5f);
    b.eye = L.accent;
    build(b, kind, world);
    b.m.finalize();
    return sdfMesh(b.m, lod == 0 ? 26 : 13);
}

float creatureHeight(int kind) {
    switch (kind) {
        case sim::kEBrute: case sim::kEIceGolem: case sim::kEMirrorKnight: case sim::kEGloomKnight: case sim::kERiftWalker:
        case sim::kEDread: case sim::kEHydra: case sim::kESoulReaper: case sim::kEGaleShaman: return 2.0f;
        case sim::kESkyBarge: return 2.0f;
        default: return 1.3f;
    }
}

}  // namespace g2
