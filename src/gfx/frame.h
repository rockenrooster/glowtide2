#pragma once
// The std140 "Frame" uniform block (shaders/prelude.glsl), field for field.

#include "core/mathx.h"

namespace g2 {

struct FrameUniforms {
    float viewProj[16];
    V4 camPos, camRight, camUp;
    V4 time;       // x seconds, y dawn, z HDR output scale, w tier
    V4 screen;
    V4 sunDir, sunColor, skyAmb, groundAmb, fog, lane, flood, gloomGlow;
    V4 skyTop, skyHorizon, skyGlow, world;
    V4 laneA, laneB, laneC;
    V4 shake;
};
static_assert(sizeof(FrameUniforms) == 64 + 16 * 22, "std140 layout");

}  // namespace g2
