#pragma once
// The lens (TECH_SPEC 5.2 passes 6 to 8; 5.8): the HDR scene target, its half-resolution copy (the warp reads it), the bloom
// pyramid, the composite (the world's grade of design/look.json) and FXAA.

#include "core/mathx.h"
#include "gfx/target.h"

namespace g2 {

struct CompositeParams {
    float exposure = 1.0f;
    float bloomStrength = 0.5f;
    float bloomWeights[6] = {0.50f, 0.34f, 0.22f, 0.14f, 0.07f, 0.04f};  // finest first
    float saturation = 1.0f, contrast = 1.0f;
    V3 shadowTint{1, 1, 1}, highlightTint{1, 1, 1};
    float vignette = 0.2f;
    float aberrationPx = 0.0f;     // at 2400 px wide
    float grain = 1.5f;            // code values
    int bloomLevels = 6;           // 4 Low, 5 Medium, 6 High (TECH_SPEC 5.9)
    bool fxaa = true;
    // Shock waves: centre (uv, bottom-up), radius and strength (shares of the frame's height); strength 0 = none.
    float shock[4][4] = {};
};

class Post {
public:
    bool init(int w, int h, const HdrFormat& f);
    void destroy();
    // The scene and its copy at this size (a resize or a turned browser window).
    bool resize(int w, int h);
    const HdrFormat& format() const { return fmt_; }

    Target scene;  // full resolution, HDR, depth
    Target half;   // half resolution: the scene copied for the warp
    void copyHalf();
    // Bloom from the scene, the composite into `out` (FXAA through an 8-bit target when asked).
    void finish(GLuint out, int w, int h, const CompositeParams& p, int frameIndex);

private:
    void bloom(int levels, const float* w, float threshold);
    HdrFormat fmt_;
    int w_ = 0, h_ = 0;
    Target down_[6], up_[5], ldr_;
    GLuint pDown_ = 0, pUp_ = 0, pComp_ = 0, pFxaa_ = 0, vaoEmpty_ = 0;
    GLint dTexel_ = -1, dScale_ = -1, dThreshold_ = -1, uTexel_ = -1, uW_ = -1;
    GLint cTone_ = -1, cTint0_ = -1, cTint1_ = -1, cFrame_ = -1, cInvOut_ = -1, fRcp_ = -1, cShock_[4] = {-1, -1, -1, -1};
    float weights_[6] = {};
};

}  // namespace g2
