// The player's side and the lane's objects (LOOK_AND_SOUND 4.1): the lantern and its twelve barrels, the towers, the
// allies, gate posts and lintels, geodes, walls, bumpers, snuffers, rings, mines, the thorn barricade, and the ammunition
// that reads as an object. They face +z (up the lane).

#include <cmath>

#include "gfx/models.h"

#include "sim/content.h"
#include "sim/level.h"

namespace g2 {

namespace {

MeshCpu finish(SdfModel& m, int res) {
    m.finalize();
    return sdfMesh(m, res);
}

SdfPrim& glowSphere(SdfModel& m, V3 c, float r, u32 col, u8 part = 0) {
    SdfPrim& s = m.sphere(c, r, col, 0.03f, part);
    s.emissive = 255;
    s.gloss = 255;
    return s;
}

}  // namespace

// The lantern: GLOWTIDE's launcher grown up (the owner, 2026-11-28: "a lot better but kind of similar to glowtide 1",
// and bigger). Seen from behind, as the camera sees it: a broad dark disc with a brass rim (the core's pips stand on
// its back half, drawn apart: buildPip), a low faceted enamel body with lit windows and a brass waist, and GLOWTIDE's
// long thick barrel up the lane, banded in brass, ending in a flared muzzle and a glowing lens at z 0.95, height 1.3
// (the stream leaves it there: kMuzzleZ with the lantern drawn at z 0.05). Behind the barrel's root, a small glass
// lantern with the light inside and GLOWTIDE's glowing diamond over it; wings at the body's sides.
MeshCpu buildLantern() {
    SdfModel m;
    const u32 brass = 0xD8A850, brassDark = 0x9A7034, enamel = 0x2C2850, dark = 0x1C1830, glass = 0xFFF0C0, light = 0xFFE6A8;
    const float bz = -0.5f;  // the body's centre
    // the body first: an octagon (two boxes, the second intersected: an intersection cuts all that came before it)
    SdfPrim& b0 = m.box({0, 0.46f, bz}, {0.74f, 0.3f, 0.74f}, 0.1f, enamel, 0.06f);
    b0.gloss = 170;
    SdfPrim& b1 = m.box({0, 0.46f, bz}, {0.74f, 0.3f, 0.74f}, 0.1f, enamel, 0.06f);
    b1.yaw = 0.7854f;
    b1.op = kOpIntersect;
    // the disc and its rim
    m.ellipsoid({0, 0.05f, bz}, {1.2f, 0.1f, 1.2f}, dark, 0.04f).gloss = 200;
    m.torus({0, 0.1f, bz}, 1.12f, 0.06f, brass, 0.03f).gloss = 235;
    // a brass waist, a foot, a collar under the barrel
    m.cylinder({0, 0.5f, bz}, 0.05f, 0.82f, brass, 0.03f).gloss = 240;
    m.cylinder({0, 0.17f, bz}, 0.06f, 0.86f, brassDark, 0.03f).gloss = 200;
    m.cylinder({0, 0.8f, bz}, 0.06f, 0.52f, brass, 0.04f).gloss = 240;
    for (int k = 0; k < 4; ++k) {  // four windows on the diagonal faces, the lantern's light behind them
        const float a = 0.7854f + 1.5708f * float(k);
        SdfPrim& w = m.box({0.73f * dsinf(a), 0.52f, bz + 0.73f * dcosf(a)}, {0.15f, 0.09f, 0.05f}, 0.03f, light, 0.02f);
        w.yaw = a;
        w.emissive = 200;
        w.gloss = 255;
    }
    // the barrel: long and thick, tapering, polished brass with two dark enamel bands, a flared muzzle and the lens
    const V3 a{0, 0.9f, bz - 0.1f}, b{0, 1.3f, 0.9f};
    const float pitch = -std::atan2(b.y - a.y, b.z - a.z);  // the barrel's lift
    m.capsule(a, b, 0.34f, 0.25f, brass, 0.06f).gloss = 245;
    for (int k = 0; k < 2; ++k) {
        const float u = 0.42f + 0.3f * float(k);
        SdfPrim& ring = m.torus(a + (b - a) * u, 0.34f - 0.09f * u + 0.005f, 0.05f, enamel, 0.02f);
        ring.pitch = 1.5708f + pitch;
        ring.gloss = 190;
    }
    for (int s = -1; s <= 1; s += 2) {  // a rail along each side of the barrel
        SdfPrim& rail = m.capsule(a + V3{float(s) * 0.3f, 0.02f, 0.25f}, b + V3{float(s) * 0.22f, 0, -0.2f}, 0.04f, 0.035f, brassDark, 0.02f);
        rail.gloss = 220;
    }
    SdfPrim& muzzle = m.torus(b, 0.27f, 0.08f, enamel, 0.03f);
    muzzle.pitch = 1.5708f + pitch;
    muzzle.gloss = 200;
    SdfPrim& lens = m.ellipsoid(b + V3{0, 0.01f, 0.04f}, {0.21f, 0.21f, 0.06f}, 0xFFF4D0, 0.02f);
    lens.pitch = pitch;
    lens.emissive = 255;
    lens.gloss = 255;
    // the glass lantern behind the barrel's root, its light inside, ribs over it, the glowing diamond on top
    const V3 lc{0, 1.12f, bz - 0.38f};
    SdfPrim& dome = m.sphere(lc, 0.3f, glass, 0.04f);
    dome.emissive = 55;
    dome.gloss = 255;
    glowSphere(m, lc, 0.11f, 0xFFF6D8);
    for (int k = 0; k < 2; ++k) {
        SdfPrim& rib = m.torus(lc, 0.3f, 0.035f, brass, 0.02f);
        rib.roll = 1.5708f;
        rib.yaw = 1.5708f * float(k);
        rib.gloss = 240;
    }
    m.cylinder(lc + V3{0, 0.36f, 0}, 0.05f, 0.08f, brass, 0.03f).gloss = 240;
    SdfPrim& gem = m.box(lc + V3{0, 0.55f, 0}, {0.11f, 0.11f, 0.11f}, 0.01f, 0xFFF2C0, 0.02f);
    gem.pitch = 0.7854f;
    gem.roll = 0.6155f;
    gem.emissive = 255;
    gem.gloss = 255;
    // wings at the body's sides, swept back
    for (int s = -1; s <= 1; s += 2) {
        SdfPrim& fin = m.ellipsoid({float(s) * 0.8f, 0.82f, bz - 0.15f}, {0.07f, 0.4f, 0.26f}, brass, 0.05f);
        fin.roll = float(s) * 0.5f;
        fin.gloss = 230;
    }
    return finish(m, 72);
}

// A twin lantern (TWIN LANTERN): a smaller barrel with its own lit housing on a post, standing beside the lantern with
// its lens at the same muzzle.
MeshCpu buildLanternPod() {
    SdfModel m;
    const u32 brass = 0xD8A850;
    m.ellipsoid({0, 0.04f, -0.15f}, {0.32f, 0.07f, 0.3f}, 0x1C1830, 0.03f);
    m.capsule({0, 0.05f, -0.15f}, {0, 0.85f, -0.15f}, 0.11f, 0.08f, 0x2C2850, 0.04f).gloss = 180;
    SdfPrim& house = m.sphere({0, 1.02f, -0.12f}, 0.2f, 0xFFF0C0, 0.04f);
    house.emissive = 70;
    house.gloss = 255;
    const V3 a{0, 1.05f, -0.05f}, b{0, 1.3f, 0.9f};
    const float pitch = -std::atan2(b.y - a.y, b.z - a.z);
    m.capsule(a, b, 0.17f, 0.13f, brass, 0.04f).gloss = 245;
    SdfPrim& muzzle = m.torus(b, 0.14f, 0.05f, 0x2C2850, 0.02f);
    muzzle.pitch = 1.5708f + pitch;
    muzzle.gloss = 200;
    SdfPrim& lens = m.ellipsoid(b + V3{0, 0.01f, 0.03f}, {0.11f, 0.11f, 0.04f}, 0xFFF4D0, 0.02f);
    lens.pitch = pitch;
    lens.emissive = 255;
    return finish(m, 30);
}

// The arm that holds a twin lantern to the one beside it toward the middle (the owner, 2026-11-28: "additional lanterns
// also need a better visual attachment to the main one"): two brass straps across the gap tie the pod's barrel to the
// inner barrel, a third and two thirds of the way up (both barrels stand at the same height there), an enamel band
// round the pod's barrel at each, and a glowing conduit carries the light from the inner lamp to the pod's. Drawn where
// the inner lantern stands; `side` +1 reaches right, -1 left; `fromPod` starts at a pod (the third lantern on,
// outward) rather than at the lantern; `gap` is the distance between them (tune.lanternGap).
MeshCpu buildLanternArm(int side, bool fromPod, float gap) {
    SdfModel m;
    const u32 brass = 0xD8A850, enamel = 0x2C2850;
    const float s = side < 0 ? -1.0f : 1.0f;
    const V3 pa{s * gap, 1.05f, -0.05f}, pb{s * gap, 1.3f, 0.9f};  // the pod's barrel (buildLanternPod)
    const float podPitch = -std::atan2(pb.y - pa.y, pb.z - pa.z);
    for (int k = 0; k < 2; ++k) {
        const float z = k ? 0.7f : 0.25f;
        const float u = (z - pa.z) / (pb.z - pa.z);
        const V3 at = pa + (pb - pa) * u;  // on the pod's barrel's axis
        const float x0 = fromPod ? 0.0f : s * 0.22f;  // inside the inner barrel
        m.capsule({x0, at.y, z}, at, 0.065f, 0.065f, brass, 0.02f).gloss = 240;
        SdfPrim& band = m.torus(at, 0.18f - 0.04f * u, 0.04f, enamel, 0.02f);
        band.pitch = 1.5708f + podPitch;
        band.gloss = 200;
    }
    const V3 lampTo{s * gap, 1.02f, -0.12f};
    const V3 lampFrom = fromPod ? V3{0, 1.02f, -0.12f} : V3{0, 1.12f, -0.88f};  // the lantern's glass, or the inner pod's
    SdfPrim& conduit = m.capsule(lampFrom, lampTo, 0.04f, 0.04f, 0xFFE6A8, 0.01f);
    conduit.emissive = 230;
    conduit.gloss = 255;
    glowSphere(m, (lampFrom + lampTo) * 0.5f, 0.065f, 0xFFF2C8);  // a bead of light on the way
    return finish(m, 64);
}

// A pip of the core's health: a gem on the lantern's rim (GLOWTIDE's ring of pips), lit or dark by its tint.
MeshCpu buildPip() {
    SdfModel m;
    SdfPrim& g = m.box({0, 0.1f, 0}, {0.075f, 0.075f, 0.075f}, 0.008f, 0xFFFFFF, 0.01f);
    g.pitch = 0.7854f;
    g.roll = 0.6155f;
    g.emissive = 255;
    g.gloss = 255;
    return finish(m, 12);
}

MeshCpu buildBarrel(int u) {
    SdfModel m;
    switch (u) {
        case sim::kUCannon:
            m.capsule({0, 0, -0.2f}, {0, 0.05f, 0.55f}, 0.16f, 0.14f, 0x2A2A30, 0.04f).gloss = 220;
            m.torus({0, 0.05f, 0.5f}, 0.15f, 0.04f, 0xD8A850, 0.02f).pitch = 1.5708f;
            break;
        case sim::kUTungsten:
            for (int s = -1; s <= 1; s += 2) m.box({float(s) * 0.07f, 0, 0.25f}, {0.025f, 0.05f, 0.42f}, 0.01f, 0x9AA0B0, 0.01f).gloss = 255;
            glowSphere(m, {0, 0, 0.62f}, 0.04f, 0xB0E0FF);
            break;
        case sim::kUFrostLance: {
            SdfPrim& c = m.box({0, 0, 0.25f}, {0.07f, 0.07f, 0.38f}, 0.01f, 0xA0E8FF, 0.02f);
            c.emissive = 140;
            c.gloss = 255;
            c.roll = 0.78f;
            break;
        }
        case sim::kUScatter:
            m.capsule({0, 0, -0.1f}, {0, 0, 0.4f}, 0.1f, 0.2f, 0x4A3A30, 0.04f);
            break;
        case sim::kUAcid:
            m.capsule({0, 0.08f, -0.1f}, {0, 0.08f, 0.3f}, 0.14f, 0.14f, 0x80FF50, 0.04f).emissive = 120;
            m.capsule({0, 0, 0.2f}, {0, 0, 0.5f}, 0.05f, 0.05f, 0x3A4A30, 0.02f);
            break;
        case sim::kUGlaive:
            m.torus({0, 0, 0.2f}, 0.22f, 0.04f, 0xE0E8F0, 0.02f).gloss = 255;
            break;
        case sim::kUArc:
            for (int s = -1; s <= 1; s += 2) m.capsule({float(s) * 0.06f, 0, 0}, {float(s) * 0.12f, 0.05f, 0.5f}, 0.03f, 0.02f, 0xC0C8D8, 0.02f);
            glowSphere(m, {0, 0.03f, 0.48f}, 0.06f, 0x80E0FF);
            break;
        case sim::kURocket:
            for (int k = 0; k < 4; ++k) m.cylinder({(k & 1 ? 0.08f : -0.08f), (k & 2 ? 0.08f : -0.08f), 0.2f}, 0.25f, 0.07f, 0x5A5048, 0.02f).pitch = 1.5708f;
            break;
        case sim::kUSaw:
            m.cylinder({0, 0, 0.2f}, 0.02f, 0.2f, 0xD0D8E0, 0.01f).gloss = 255;
            break;
        case sim::kURailgun:
            for (int s = -1; s <= 1; s += 2) m.box({float(s) * 0.09f, 0, 0.35f}, {0.03f, 0.04f, 0.6f}, 0.01f, 0x5A6070, 0.01f).gloss = 255;
            glowSphere(m, {0, 0, 0.9f}, 0.05f, 0x80FFFF);
            break;
        case sim::kUMortar:
            m.capsule({0, 0, 0}, {0, 0.3f, 0.2f}, 0.17f, 0.15f, 0x3A3A40, 0.04f);
            break;
        case sim::kUPlasma:
            glowSphere(m, {0, 0.05f, 0.25f}, 0.14f, 0xC080FF);
            m.torus({0, 0.05f, 0.25f}, 0.18f, 0.03f, 0x4A3A60, 0.02f);
            break;
        default: m.sphere({0, 0, 0.2f}, 0.1f, 0x808080); break;
    }
    return finish(m, 20);
}

MeshCpu buildTower(int u) {
    SdfModel m;
    const u32 stone = 0x5A5468, brass = 0xD8A850;
    m.cylinder({0, 0.25f, 0}, 0.25f, 0.55f, stone, 0.08f);
    switch (u) {
        case sim::kUSentry:
            m.cylinder({0, 0.7f, 0}, 0.25f, 0.22f, 0x3A3644, 0.05f);
            m.sphere({0, 1.05f, 0}, 0.3f, brass, 0.05f, 1).gloss = 230;
            for (int s = -1; s <= 1; s += 2) m.capsule({float(s) * 0.1f, 1.05f, 0.1f}, {float(s) * 0.1f, 1.05f, 0.75f}, 0.06f, 0.05f, 0x2A2A30, 0.02f, 1).gloss = 240;
            glowSphere(m, {0, 1.12f, 0.22f}, 0.07f, 0xFFD070, 1);
            break;
        case sim::kUTesla:
            m.capsule({0, 0.4f, 0}, {0, 1.6f, 0}, 0.16f, 0.1f, 0x6A6A78, 0.05f);
            for (int k = 0; k < 4; ++k) m.torus({0, 0.7f + 0.25f * float(k), 0}, 0.3f - 0.04f * float(k), 0.04f, 0xC07A40, 0.02f).gloss = 240;
            glowSphere(m, {0, 1.75f, 0}, 0.2f, 0x80E0FF);
            break;
        case sim::kUFlak:
            m.sphere({0, 0.85f, 0}, 0.35f, 0x4A5040, 0.05f, 1);
            for (int k = 0; k < 4; ++k) m.capsule({-0.15f + 0.1f * float(k), 1.0f, 0.1f}, {-0.15f + 0.1f * float(k), 1.6f, 0.45f}, 0.04f, 0.035f, 0x2A2A30, 0.02f, 1);
            break;
        case sim::kULighthouse:
            m.capsule({0, 0.3f, 0}, {0, 2.2f, 0}, 0.36f, 0.24f, 0xF0F0F8, 0.05f);
            for (int k = 0; k < 3; ++k) m.torus({0, 0.7f + 0.55f * float(k), 0}, 0.33f - 0.04f * float(k), 0.06f, 0xD04040, 0.02f);
            glowSphere(m, {0, 2.45f, 0}, 0.24f, 0xFFF8C0);
            m.capsule({0, 2.68f, 0}, {0, 2.95f, 0}, 0.2f, 0.02f, 0x3A3A40, 0.04f);
            break;
        case sim::kULaser: {
            SdfPrim& c = m.box({0, 1.2f, 0}, {0.18f, 0.8f, 0.18f}, 0.02f, 0xFF6080, 0.05f);
            c.yaw = 0.78f;
            c.emissive = 120;
            c.gloss = 255;
            glowSphere(m, {0, 2.05f, 0}, 0.16f, 0xFF4060);
            break;
        }
        case sim::kUPrism: {
            for (int k = 0; k < 3; ++k) {
                SdfPrim& c = m.box({-0.2f + 0.2f * float(k), 1.1f + 0.2f * float(k & 1), 0}, {0.12f, 0.75f, 0.12f}, 0.01f, k == 1 ? 0xFF80F0 : 0x80F8FF, 0.05f);
                c.roll = -0.3f + 0.3f * float(k);
                c.emissive = 160;
                c.gloss = 255;
            }
            break;
        }
        default:
            glowSphere(m, {0, 1.0f, 0}, 0.25f, 0xFFD070);
            break;
    }
    return finish(m, 26);
}

MeshCpu buildAlly(int u, Rig& rig) {
    rig = Rig{};
    for (int p = 0; p < 8; ++p) rig.pivot[p] = V4(0, 0, 0, 0), rig.anim[p] = V4(0, 1, 0, 0);
    SdfModel m;
    switch (u) {
        case sim::kUGolem: {
            m.ellipsoid({0, 1.6f, 0}, {0.75f, 0.75f, 0.55f}, 0x8A8498, 0.2f);
            glowSphere(m, {0, 1.65f, 0.48f}, 0.22f, 0xFFD070);
            m.sphere({0, 2.45f, 0.05f}, 0.32f, 0x9A94A8, 0.15f);
            for (int s = -1; s <= 1; s += 2) glowSphere(m, {float(s) * 0.12f, 2.5f, 0.32f}, 0.06f, 0xFFE8A0);
            for (int s = -1; s <= 1; s += 2) {
                rig.pivot[s < 0 ? 1 : 2] = V4(float(s) * 0.8f, 2.0f, 0, 1);
                rig.anim[s < 0 ? 1 : 2] = V4(0.5f, 1.0f, s < 0 ? 0.0f : 0.5f, 0);
                m.capsule({float(s) * 0.8f, 2.0f, 0}, {float(s) * 0.95f, 0.9f, 0.2f}, 0.3f, 0.36f, 0x7A7488, 0.12f, u8(s < 0 ? 1 : 2));
                rig.pivot[s < 0 ? 3 : 4] = V4(float(s) * 0.35f, 0.9f, 0, 1);
                rig.anim[s < 0 ? 3 : 4] = V4(0.45f, 1.0f, s < 0 ? 0.5f : 0.0f, 0);
                m.capsule({float(s) * 0.35f, 0.9f, 0}, {float(s) * 0.4f, 0.1f, 0}, 0.28f, 0.3f, 0x7A7488, 0.12f, u8(s < 0 ? 3 : 4));
            }
            break;
        }
        case sim::kUKnights: {
            m.ellipsoid({0, 0.75f, 0}, {0.28f, 0.38f, 0.24f}, 0xF0E8D0, 0.08f).gloss = 240;
            m.sphere({0, 1.2f, 0}, 0.18f, 0xF8F0D8, 0.06f).gloss = 240;
            glowSphere(m, {0, 1.22f, 0.16f}, 0.05f, 0xFFE070);
            m.capsule({0.3f, 0.6f, 0.1f}, {0.3f, 1.4f, 0.4f}, 0.03f, 0.03f, 0xFFF0B0, 0.02f).emissive = 220;
            m.box({-0.3f, 0.75f, 0.15f}, {0.05f, 0.3f, 0.22f}, 0.03f, 0xFFD070, 0.02f).gloss = 255;
            for (int s = -1; s <= 1; s += 2) {
                rig.pivot[s < 0 ? 1 : 2] = V4(float(s) * 0.12f, 0.45f, 0, 1);
                rig.anim[s < 0 ? 1 : 2] = V4(0.7f, 1.0f, s < 0 ? 0.0f : 0.5f, 0);
                m.capsule({float(s) * 0.12f, 0.45f, 0}, {float(s) * 0.14f, 0.05f, 0}, 0.08f, 0.07f, 0xE0D8C0, 0.05f, u8(s < 0 ? 1 : 2));
            }
            break;
        }
        case sim::kUDrones:
            m.cylinder({0, 0, 0}, 0.06f, 0.3f, 0xD8DCE8, 0.03f).gloss = 255;
            glowSphere(m, {0, 0.02f, 0.2f}, 0.08f, 0x80E8FF);
            m.torus({0, 0.08f, 0}, 0.35f, 0.03f, 0x9AA0B0, 0.02f);
            break;
        case sim::kUPhoenix: {
            SdfPrim& b = m.ellipsoid({0, 0, 0}, {0.3f, 0.3f, 0.7f}, 0xFF8030, 0.1f);
            b.emissive = 255;
            glowSphere(m, {0, 0.15f, 0.65f}, 0.2f, 0xFFD060);
            for (int s = -1; s <= 1; s += 2) {
                rig.pivot[s < 0 ? 1 : 2] = V4(float(s) * 0.25f, 0.05f, 0, 2);
                rig.anim[s < 0 ? 1 : 2] = V4(0.7f, 2.0f, 0, 0);
                SdfPrim& w = m.ellipsoid({float(s) * 1.0f, 0.1f, -0.1f}, {0.85f, 0.05f, 0.4f}, 0xFFA040, 0.1f, u8(s < 0 ? 1 : 2));
                w.emissive = 230;
            }
            m.capsule({0, 0, -0.6f}, {0, 0.1f, -1.4f}, 0.15f, 0.02f, 0xFF5020, 0.1f).emissive = 255;
            break;
        }
        default: m.sphere({0, 0.5f, 0}, 0.4f, 0xFFD070); break;
    }
    return finish(m, u == sim::kUGolem ? 28 : 18);
}

MeshCpu buildGateFrame(int kind, float halfWidth) {
    // A post (the view places two at +-hw) with a crystal cap in the kind's colour; `halfWidth` < 0: the lintel, a unit
    // beam one metre long along x that the view stretches across the opening.
    SdfModel m;
    u32 col = 0x60F0FF;
    switch (kind) {
        case sim::kGDiv: col = 0xFF5A80; break;
        case sim::kGHeavy: col = 0xFFC840; break;
        case sim::kGReservoir: col = 0x70FF90; break;
        case sim::kGMystery: col = 0xC080FF; break;
        case sim::kGFlip: col = 0xFF90E0; break;
        case sim::kGAdd: col = 0xA8FF50; break;
        case sim::kGSub: col = 0xFF7040; break;
        case sim::kGPow: col = 0x5A8CFF; break;
        case sim::kGRoot: col = 0xFF4A4A; break;
        case sim::kGLog: col = 0xFF8A60; break;
        case sim::kGPi: col = 0x70FFE0; break;
        case sim::kGFact: col = 0xF0F0FF; break;
        case sim::kGEquation: col = 0x9AA4FF; break;
        default: break;
    }
    if (halfWidth < 0) {
        m.box({0, 0, 0}, {0.5f, 0.08f, 0.1f}, 0.04f, 0x2A2838, 0.02f).gloss = 230;
        m.box({0, -0.1f, 0}, {0.5f, 0.025f, 0.05f}, 0.01f, col, 0.01f).emissive = 255;
        return finish(m, 24);
    }
    m.box({0, 0.9f, 0}, {0.13f, 0.9f, 0.13f}, 0.05f, 0x2A2838, 0.05f).gloss = 220;
    m.box({0, 0.08f, 0}, {0.22f, 0.08f, 0.22f}, 0.04f, 0x3A3650, 0.04f);
    SdfPrim& cap = m.box({0, 1.95f, 0}, {0.12f, 0.2f, 0.12f}, 0.02f, col, 0.04f);
    cap.yaw = 0.78f;
    cap.emissive = 255;
    cap.gloss = 255;
    if (kind == sim::kGDiv)
        for (int k = 0; k < 3; ++k) m.capsule({0.12f, 0.5f + 0.4f * float(k), 0}, {0.3f, 0.6f + 0.4f * float(k), 0}, 0.04f, 0.01f, col, 0.03f).emissive = 200;
    if (kind == sim::kGHeavy) m.box({0, 1.7f, 0}, {0.25f, 0.12f, 0.16f}, 0.03f, 0xFFD860, 0.03f).emissive = 120;
    if (kind == sim::kGReservoir) m.capsule({0, 0.3f, 0}, {0, 1.5f, 0}, 0.2f, 0.2f, 0x70FF90, 0.05f).emissive = 120;
    return finish(m, 22);
}

MeshCpu buildGeode(int kind) {
    SdfModel m;
    if (kind == sim::kGeodeBoost) {  // a boost orb: a glowing core in two rings, no rock (it is not mined, only popped)
        SdfPrim& core = m.sphere({0, 0.55f, 0}, 0.32f, 0x90FFE0, 0.05f);
        core.emissive = 255;
        core.gloss = 255;
        m.torus({0, 0.55f, 0}, 0.5f, 0.05f, 0xFFFFFF, 0.02f).emissive = 220;
        SdfPrim& r2 = m.torus({0, 0.55f, 0}, 0.42f, 0.04f, 0x60E0FF, 0.02f);
        r2.roll = 1.2f;
        r2.emissive = 200;
        return finish(m, 22);
    }
    const float sc = kind == sim::kGeodeRunner ? 0.65f : 1.0f;
    const u32 rock = 0x4A4058;
    if (kind == sim::kGeodeCache) m.ellipsoid({0, 0.4f, 0}, {0.8f, 0.5f, 0.7f}, rock, 0.15f);
    else m.ellipsoid({0, 0.25f * sc, 0}, {0.55f * sc, 0.3f * sc, 0.5f * sc}, rock, 0.1f);
    const u32 cols[3] = {0x80F8FF, 0xFFE080, 0xFF90F0};
    for (int k = 0; k < 5; ++k) {
        SdfPrim& c = m.box({(float(k) - 2.0f) * 0.15f * sc, (0.6f + 0.15f * float(k & 1)) * sc, 0.05f * float(k - 2) * sc}, {0.13f * sc, (0.42f - 0.05f * float(k & 1)) * sc, 0.13f * sc},
                           0.01f, cols[k % 3], 0.05f);
        c.roll = (float(k) - 2.0f) * 0.25f;
        c.yaw = 0.6f * float(k);
        c.emissive = 180;
        c.gloss = 255;
    }
    return finish(m, 22);
}

MeshCpu buildBarrier() {
    SdfModel m;  // a unit of wall one metre long (the view stretches it along x)
    m.box({0, 0.75f, 0}, {0.5f, 0.75f, 0.3f}, 0.08f, 0x6A5A70, 0.05f).gloss = 120;
    m.box({0, 1.52f, 0}, {0.5f, 0.06f, 0.32f}, 0.03f, 0x8A7AA0, 0.03f);
    m.box({0, 0.75f, -0.31f}, {0.5f, 0.05f, 0.02f}, 0.01f, 0xFF6A90, 0.01f).emissive = 200;
    return finish(m, 20);
}

MeshCpu buildBumper(int world) {
    const WorldLook& L = worldLook(world);
    SdfModel m;
    m.capsule({0, 0, 0}, {0, 1.2f, 0}, 0.9f, 0.7f, L.rock, 0.1f);
    m.torus({0, 0.9f, 0}, 0.78f, 0.06f, L.crystal, 0.03f).emissive = 220;
    return finish(m, 22);
}

MeshCpu buildSnuffer() {
    SdfModel m;
    m.sphere({0, 0.7f, 0}, 0.55f, 0x0A0610, 0.05f).gloss = 255;
    for (int k = 0; k < 8; ++k) m.capsule({0, 0.7f, 0}, {0.85f * dcosf(float(k) * 0.785f), 0.7f + 0.3f * dsinf(float(k) * 1.4f), 0.85f * dsinf(float(k) * 0.785f)}, 0.06f, 0.01f, 0x2A0A30, 0.05f);
    m.torus({0, 0.7f, 0}, 0.62f, 0.03f, 0xB040FF, 0.02f).emissive = 255;
    return finish(m, 20);
}

MeshCpu buildRing() {
    SdfModel m;
    SdfPrim& r = m.torus({0, 1.3f, 0}, 1.1f, 0.12f, 0xFFE070, 0.03f);
    r.pitch = 1.5708f;
    r.emissive = 200;
    r.gloss = 255;
    m.box({0, 0.1f, 0}, {0.35f, 0.1f, 0.25f}, 0.05f, 0x3A3650, 0.04f);
    return finish(m, 26);
}

MeshCpu buildMine() {
    SdfModel m;
    m.ellipsoid({0, 0.1f, 0}, {0.3f, 0.12f, 0.3f}, 0x3A3A40, 0.04f).gloss = 220;
    glowSphere(m, {0, 0.2f, 0}, 0.07f, 0xFF4040);
    return finish(m, 14);
}

// A lamp post at the causeway's edge (GLOWTIDE's): a slim dark post, a ring, a warm globe of light.
MeshCpu buildLamp() {
    SdfModel m;
    m.cylinder({0, 0.08f, 0}, 0.08f, 0.16f, 0x2A2438, 0.04f);
    m.capsule({0, 0.1f, 0}, {0, 1.25f, 0}, 0.05f, 0.035f, 0x3A3448, 0.03f).gloss = 180;
    m.torus({0, 1.28f, 0}, 0.13f, 0.025f, 0x6A5A78, 0.02f);
    glowSphere(m, {0, 1.4f, 0}, 0.13f, 0xFFE2A0);
    return finish(m, 16);
}

MeshCpu buildSpikes() {
    SdfModel m;  // a metre of thorn wall (stretched along x by the view)
    m.box({0, 0.25f, 0}, {0.5f, 0.25f, 0.25f}, 0.05f, 0x3A2A1A, 0.05f);
    for (int k = 0; k < 3; ++k) {
        m.capsule({-0.33f + 0.33f * float(k), 0.4f, 0}, {-0.33f + 0.33f * float(k), 1.1f, -0.25f}, 0.08f, 0.01f, 0xC8E078, 0.04f).gloss = 200;
        m.capsule({-0.16f + 0.33f * float(k), 0.4f, 0.1f}, {-0.2f + 0.33f * float(k), 0.95f, 0.25f}, 0.07f, 0.01f, 0xA8C060, 0.04f);
    }
    return finish(m, 18);
}

MeshCpu buildAmmo(int u) {
    SdfModel m;
    switch (u) {
        case sim::kUCannon:
            m.sphere({0, 0, 0}, 0.3f, 0x2A2A34, 0.02f).gloss = 255;
            m.torus({0, 0, 0}, 0.3f, 0.04f, 0xFFB040, 0.02f).emissive = 220;
            break;
        case sim::kUSaw:
            m.cylinder({0, 0, 0}, 0.03f, 0.35f, 0xE0E8F0, 0.01f).gloss = 255;
            for (int k = 0; k < 8; ++k) m.capsule({0.33f * dcosf(float(k) * 0.785f), 0, 0.33f * dsinf(float(k) * 0.785f)}, {0.45f * dcosf(float(k) * 0.785f + 0.3f), 0, 0.45f * dsinf(float(k) * 0.785f + 0.3f)}, 0.04f, 0.01f, 0xE0E8F0, 0.01f);
            break;
        case sim::kUGlaive:
            m.torus({0, 0, 0}, 0.32f, 0.07f, 0xF0F4FF, 0.02f).gloss = 255;
            glowSphere(m, {0, 0, 0}, 0.08f, 0x80E8FF);
            break;
        case sim::kURocket:
            m.capsule({0, 0, -0.3f}, {0, 0, 0.3f}, 0.09f, 0.06f, 0xD0C8C0, 0.02f);
            glowSphere(m, {0, 0, -0.36f}, 0.08f, 0xFF8030);
            break;
        case sim::kUMortar:
            m.capsule({0, 0, -0.15f}, {0, 0, 0.15f}, 0.16f, 0.12f, 0x3A3A40, 0.02f);
            break;
        default:
            glowSphere(m, {0, 0, 0}, 0.3f, 0xC080FF);
            break;
    }
    return finish(m, 14);
}

}  // namespace g2
