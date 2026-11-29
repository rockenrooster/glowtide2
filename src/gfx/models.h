#pragma once
// GLOWTIDE 2's models (LOOK_AND_SOUND 4, TECH_SPEC 9.5): every creature, mountain, tower, barrel, ally, gate, geode and
// world prop is built here from signed-distance shapes; each world has its look (sky, light, lane, accents). Enemies face
// -z (they walk down the lane toward the lantern); the player's things face +z.

#include <cmath>

#include "gfx/sdf.h"

namespace g2 {

inline float dcosf(float a) { return std::cos(a); }
inline float dsinf(float a) { return std::sin(a); }

// How a creature's parts move (creature.vert's uPivot / uAnim).
struct Rig {
    V4 pivot[8];  // xyz pivot, w motion (0 none, 1 swing about x, 2 flap about z, 3 bob, 4 sway about y, 5 squash)
    V4 anim[8];   // amplitude, cycles a second at speed 1, phase offset (turns), body bob (row 0)
    float walkRate = 1.0f;  // cycles a second of the walk at the kind's speed
};

struct WorldLook {
    const char* name;
    V3 skyTop, skyHorizon, skyGlow, sunColor, skyAmb, groundAmb, fog;
    V3 sunDir;           // toward the sun
    float sunStrength, rim, fogDensity, cloud, stars, glowSize;
    V3 laneA, laneB, laneC;  // stone, lines, inlay glow
    float tile, inlay;
    V3 flood;            // the player's light
    V3 gloom;            // the enemy's accent
    u32 rock, rock2, crystal, accent;  // the mountains' and props' colours (sRGB hex)
    u32 body, belly;     // the gloom's own body colours
    float exposure, saturation, contrast, bloom, vignette;
    V3 shadowTint, highlightTint;
    int weather;         // 0 none, 1 motes, 2 ash, 3 snow, 4 spores, 5 rain, 6 bubbles, 7 sand, 8 sparks, 9 stars
};
const WorldLook& worldLook(int world);

// Each builder returns a model ready for sdfMesh, or the mesh itself.
MeshCpu buildCreature(int kind, int world, int lod, Rig& rig);
float creatureHeight(int kind);  // metres, to place numbers and shadows
MeshCpu buildMountain(int form, int world);
MeshCpu buildPart(int partType, int world);
MeshCpu buildLantern();
MeshCpu buildLanternPod();  // a twin lantern beside it
MeshCpu buildLanternArm(int side, bool fromPod, float gap);  // the arm holding a twin lantern to the one inside it
MeshCpu buildPip();         // a pip of the core's health on the lantern's rim
MeshCpu buildBarrel(int upgrade);
MeshCpu buildTower(int upgrade);
MeshCpu buildAlly(int upgrade, Rig& rig);
MeshCpu buildGateFrame(int gateKind, float halfWidth);
MeshCpu buildGeode(int kind);
MeshCpu buildBarrier();
MeshCpu buildBumper(int world);
MeshCpu buildSnuffer();
MeshCpu buildRing();
MeshCpu buildMine();
MeshCpu buildSpikes();
MeshCpu buildLamp();  // a lamp post at the causeway's edge
MeshCpu buildProp(int world, int k);  // three prop kinds a world
MeshCpu buildAmmo(int upgrade);       // a barrel's ammunition that reads as an object (cannonball, saw, glaive, rocket, orb, shell)

}  // namespace g2
