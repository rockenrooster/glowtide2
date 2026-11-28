#pragma once
// Models from signed-distance shapes (TECH_SPEC 9.5): a model is a list of primitives blended smoothly; the mesher
// samples it on a grid and builds a smooth surface (surface nets) with normals, colour, baked occlusion, a part id per
// vertex (the vertex shader animates parts) and a chunk id (a mountain breaks along chunks). Built at start-up or at a
// level's start; nothing is downloaded or drawn by hand.

#include <vector>

#include "core/mathx.h"

namespace g2 {

enum SdfType : u8 { kSdSphere, kSdEllipsoid, kSdCapsule, kSdBox, kSdTorus, kSdCylinder };
enum SdfOp : u8 { kOpUnion, kOpSubtract, kOpIntersect };

struct SdfPrim {
    u8 type = kSdSphere;
    u8 op = kOpUnion;
    u8 part = 0;        // the animation part (0: body)
    u8 gloss = 64;      // 0 matte .. 255 glossy
    V3 a{0, 0, 0};      // centre (capsule: one end)
    V3 b{0, 0, 0};      // capsule: the other end; box and ellipsoid: half size / radii; torus: (R, r, 0)
    float r = 0.5f;     // radius (capsule: at a); box: rounding
    float r2 = -1;      // capsule: radius at b (-1: same as r)
    float blend = 0.1f; // smooth blend with what came before
    float yaw = 0, pitch = 0, roll = 0;  // box, ellipsoid, cylinder, torus orientation (radians)
    u32 color = 0xFFFFFF;
    u8 emissive = 0;    // 0..255: how much it glows
    // cached by finalize()
    float m[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
    V3 bc;              // bounding sphere
    float br = 1;
};

struct SdfModel {
    std::vector<SdfPrim> prims;
    float noiseAmp = 0, noiseFreq = 1;  // a rocky displacement over everything (mountains)
    u32 noiseSeed = 1;
    V3 lo{-1, -1, -1}, hi{1, 1, 1};     // bounds (finalize grows them to fit)
    int chunks = 0;                     // Voronoi chunks for breaking (0: none), each a closed solid
    u32 chunkSeed = 7;
    u32 innerColor = 0x403848;          // the chunks' broken faces: the rock within (sRGB hex), the veins that run
    u32 innerVein = 0xC0B0FF;           // through it and how much they glow
    u8 innerGlow = 0;

    SdfPrim& add(const SdfPrim& p) {
        prims.push_back(p);
        return prims.back();
    }
    // helpers
    SdfPrim& sphere(V3 c, float r, u32 color, float blend = 0.1f, u8 part = 0);
    SdfPrim& ellipsoid(V3 c, V3 radii, u32 color, float blend = 0.1f, u8 part = 0);
    SdfPrim& capsule(V3 a, V3 b, float ra, float rb, u32 color, float blend = 0.1f, u8 part = 0);
    SdfPrim& box(V3 c, V3 half, float round, u32 color, float blend = 0.05f, u8 part = 0);
    SdfPrim& torus(V3 c, float R, float r, u32 color, float blend = 0.05f, u8 part = 0);
    SdfPrim& cylinder(V3 c, float halfH, float r, u32 color, float blend = 0.05f, u8 part = 0);
    void finalize();  // rotation matrices, bounding spheres, bounds
};

struct MeshVertex {
    float px, py, pz;
    i8 nx, ny, nz, ao;   // normal (snorm), baked occlusion 0..127
    u8 r, g, b, glow;    // colour, emissive
    u8 part, chunk, gloss, pad;
};
static_assert(sizeof(MeshVertex) == 24, "mesh vertex");

struct MeshCpu {
    std::vector<MeshVertex> v;
    std::vector<u32> idx;
    V3 lo, hi;
    // per chunk: its centre (for the break's spin)
    std::vector<V3> chunkCentre;
    void append(const MeshCpu& o, V3 offset, float scale, float yaw);  // merges another mesh in
};

float sdfEval(const SdfModel& m, V3 p, int* nearest = nullptr);
// Builds the mesh at `res` cells along the longest side of the bounds.
MeshCpu sdfMesh(const SdfModel& m, int res);

}  // namespace g2
