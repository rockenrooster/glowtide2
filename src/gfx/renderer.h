#pragma once
// The renderer (TECH_SPEC 5): the flood's light map, then the scene in HDR (sky, lane, lit meshes by instance, creatures
// animated by part, the breaking mountain, decals, gate glass, shots, beams, particles), then the lens (gfx/post: bloom,
// tone map, the world's grade, FXAA) and the HUD. It owns every GL object; all of it can be rebuilt after a lost context.

#include "gfx/frame.h"
#include "gfx/gl.h"
#include "gfx/models.h"
#include "gfx/post.h"
#include "gfx/text.h"

namespace g2 {

struct MeshInst {
    float a[4];  // x y z, yaw
    float b[4];  // static: scale x y z, flash; creature: scale, phase, rate, flash; mountain: scale, -, -, flash
    float c[4];  // tint rgb, glow gain
};
struct ShotInst {
    float pos[4];  // x y z, size
    float col[4];  // rgb, core share
    float vel[4];  // xyz, kind
};
struct FxInst {
    float origin[4];  // x y z, birth time
    float vel[4];     // xyz, life
    float col[4];     // rgb, alpha
    float shape[4];   // size, kind, grow, drag
};
struct DecalInst {
    float pos[4];   // x, z, half width, half depth
    float col[4];
    float info[4];  // kind, progress, y, seed
};
struct RibbonInst {
    float a[4];     // from, half width
    float b[4];     // to, jitter
    float col[4];
    float info[4];  // kind, seed, fade
};
struct GlassInst {
    float a[4];     // centre x, z, half width, height
    float col[4];
    float info[4];  // a calculator's buffer (0 none, 1 + its second's share), flash, shimmer, off
};

enum MeshProg : u8 { kProgStatic, kProgCreature, kProgMountain };
struct MeshDraw {
    int mesh = -1;
    int first = 0, count = 0;  // into FrameDraw::inst
    u8 prog = kProgStatic;
    const Rig* rig = nullptr;
};

struct FrameDraw {
    FrameUniforms fu;
    V4 sun;  // the sky's sun: xy on screen, z halo, w stars
    const MeshInst* inst = nullptr;
    int instCount = 0;
    const MeshDraw* draws = nullptr;
    int drawCount = 0;
    const V4* chunkOff = nullptr;
    const V4* chunkAxis = nullptr;
    const V4* chunkC = nullptr;
    const ShotInst* shots = nullptr;
    int shotCount = 0;
    const FxInst* fx = nullptr;
    int fxCapacity = 0;
    bool fxDirty = true;
    const DecalInst* decals = nullptr;
    int decalCount = 0;
    int shadowDecals = 0;  // the first ones are shadows (alpha blended)
    const RibbonInst* ribbons = nullptr;
    int ribbonCount = 0;
    const GlassInst* glass = nullptr;
    int glassCount = 0;
    const UiBatch* labels = nullptr;
    const UiBatch* ui = nullptr;
    float uiOpacity = 1;
    CompositeParams comp;
    bool scene = true;
    int frameIndex = 0;
};

class Renderer {
public:
    static constexpr int kMaxInst = 4096;
    static constexpr int kMaxShots = 3200;
    static constexpr int kMaxFx = 4096;
    static constexpr int kMaxDecals = 1024;
    static constexpr int kMaxRibbons = 256;
    static constexpr int kMaxGlass = 64;
    static constexpr int kMaxMeshes = 192;

    bool init(int w, int h, int tier);
    void destroy();
    void resize(int w, int h);
    int addMesh(const MeshCpu& m);
    void truncateMeshes(int count);  // drop every mesh from `count` on (a new level's)
    int meshCount() const { return meshCount_; }
    void setLane(float len);
    void draw(const FrameDraw& d, GLuint fbo, int w, int h);
    int lastDrawCalls() const { return drawCalls_; }
    int tier() const { return tier_; }
    const char* hdrName() const { return post_.format().name; }

private:
    struct GpuMesh {
        GLuint vbo = 0, ibo = 0;
        int indices = 0;
    };
    void drawUi(const UiBatch& b, float opacity);
    void bindMeshVao(const GpuMesh& m);
    int w_ = 0, h_ = 0, tier_ = 1, drawCalls_ = 0;
    Post post_;
    Target light_;
    GLuint ubo_ = 0;
    GLuint pSky_ = 0, pLane_ = 0, pMesh_ = 0, pCreature_ = 0, pMountain_ = 0, pShot_ = 0, pLight_ = 0, pFx_ = 0, pDecal_ = 0,
           pRibbon_ = 0, pGlass_ = 0, pText_ = 0;
    GLint uShotPass_ = -1;
    GLint uSkySun_ = -1, uCrPivot_ = -1, uCrAnim_ = -1, uMoOff_ = -1, uMoAxis_ = -1, uMoC_ = -1, uTextSpread_ = -1, uTextOpacity_ = -1;
    GLuint vaoEmpty_ = 0, vaoMesh_ = 0, vaoShot_ = 0, vaoLight_ = 0, vaoFx_ = 0, vaoDecal_ = 0, vaoRibbon_ = 0, vaoGlass_ = 0, vaoText_ = 0,
           vaoLane_ = 0;
    GLuint vboInst_ = 0, vboShot_ = 0, vboFx_ = 0, vboDecal_ = 0, vboRibbon_ = 0, vboGlass_ = 0, vboText_ = 0, iboQuads_ = 0, vboLane_ = 0,
           iboLane_ = 0, atlas_ = 0;
    int laneIndices_ = 0;
    GpuMesh meshes_[kMaxMeshes];
    int meshCount_ = 0;
};

}  // namespace g2
