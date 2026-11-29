// Per-frame values shared by every program (TECH_SPEC 5; src/gfx/frame.h mirrors it field for field). highp members so
// both stages agree on precision.
layout(std140) uniform Frame {
    highp mat4 uViewProj;
    highp vec4 uCamPos;      // xyz eye, w lane length
    highp vec4 uCamRight;    // xyz the camera's right, w the shots' own light (tune.shotGlow)
    highp vec4 uCamUp;       // xyz the camera's up
    highp vec4 uTime;        // x seconds (wrapped to 1000), y dawn 0..1, z HDR output scale, w tier (0 low, 1 medium, 2 high)
    highp vec4 uScreen;      // w, h, 1/w, 1/h
    highp vec4 uSunDir;      // xyz toward the sun, w strength
    highp vec4 uSunColor;    // rgb linear, w rim strength
    highp vec4 uSkyAmb;      // rgb ambient from above
    highp vec4 uGroundAmb;   // rgb ambient from below
    highp vec4 uFog;         // rgb, w density a metre
    highp vec4 uLane;        // x half-width, y length, z flood light gain, w the mountain's face z
    highp vec4 uFlood;       // rgb the player's light, w the light map's v scale (1 / len)
    highp vec4 uGloomGlow;   // rgb the enemy's accent, w the world's shimmer
    highp vec4 uSkyTop;      // rgb zenith
    highp vec4 uSkyHorizon;  // rgb horizon
    highp vec4 uSkyGlow;     // rgb the sun's halo, w its size
    highp vec4 uWorld;       // x world 0-9, y weather kind, z cloud cover, w reduce flashing
    highp vec4 uLaneA;       // rgb lane stone, w tile size
    highp vec4 uLaneB;       // rgb lane lines and edges, w the glow (tune.glowStrength: light passes, effects, ribbons)
    highp vec4 uLaneC;       // rgb inlay glow, w its strength
    highp vec4 uShake;       // xyz the shake's offset (view), w a flash over the whole scene
};

// Cheap hashes for sparkle, grain and jitter (both stages).
float hash12(highp vec2 p) {
    highp vec3 p3 = fract(vec3(p.xyx) * 0.1031);
    p3 += dot(p3, p3.yzx + 33.33);
    return fract((p3.x + p3.y) * p3.z);
}
float hash1(highp float n) { return fract(sin(n * 12.9898) * 43758.5453); }

#ifdef G2_FRAG
// The scene's output: linear HDR, scaled for an 8-bit fallback target.
vec4 sceneOut(vec3 c, float a) { return vec4(c * uTime.z, a); }

// Distance fog toward the horizon colour (the far lane and the mountain sink into the sky).
vec3 fogged(vec3 c, highp vec3 P) {
    float d = length(P - uCamPos.xyz);
    float f = 1.0 - exp(-uFog.w * max(d - 12.0, 0.0));
    return mix(c, uFog.rgb, clamp(f, 0.0, 0.92));
}

// The flood's light on what stands near the lane (the light map in lane space: x across, z along).
uniform sampler2D uFloodMap;
vec3 floodLight(highp vec3 P, vec3 N) {
    highp vec2 uv = vec2((P.x + uLane.x + 1.0) / (2.0 * uLane.x + 2.0), P.z * uFlood.w);
    if (uv.y < 0.0 || uv.y > 1.0) return vec3(0.0);
    vec3 l = texture(uFloodMap, uv).rgb;
    float fall = clamp(1.0 - max(P.y, 0.0) * 0.28, 0.0, 1.0);
    return l * uLane.z * fall * (0.55 + 0.45 * max(N.y, 0.0));
}

// Lit surface: sun, hemisphere ambient, rim, a tight highlight, the flood's light, emission.
vec3 shade(vec3 albedo, vec3 N, highp vec3 P, float ao, float gloss, float glow) {
    vec3 V = normalize(uCamPos.xyz - P);
    vec3 L = uSunDir.xyz;
    float ndl = max(dot(N, L), 0.0);
    vec3 H = normalize(L + V);
    float shin = mix(10.0, 120.0, gloss);
    float spec = pow(max(dot(N, H), 0.0), shin) * (0.08 + 0.9 * gloss) * (shin + 8.0) / 64.0;
    vec3 amb = mix(uGroundAmb.rgb, uSkyAmb.rgb, N.y * 0.5 + 0.5);
    float rim = pow(1.0 - max(dot(N, V), 0.0), 4.0) * uSunColor.w * 0.45;
    vec3 c = albedo * (amb * ao + uSunColor.rgb * uSunDir.w * ndl * (0.35 + 0.65 * ao));
    c += uSunColor.rgb * uSunDir.w * spec * ndl * ao;
    c += mix(uSkyAmb.rgb, uSunColor.rgb, 0.5) * rim * ao;
    c += albedo * floodLight(P, N) * ao;
    c += albedo * glow * 4.0 + vec3(glow * glow) * 0.6;
    return c;
}

#endif
