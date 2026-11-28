// One level of the bloom pyramid (RAVEFORM look.md section 3): half the resolution, a dual-filter blur (the centre four
// times and four diagonal taps at half a source texel). Level k's blur stands for look.json's sigma k. The first level keeps
// only what the exposure takes past white (concept/look_post.py: "what is brighter than white spills").
in highp vec2 vUV;
uniform sampler2D uSrc;
uniform highp vec2 uTexel;  // one source texel in uv
uniform float uScale;       // the first level undoes the 8-bit fallback's 1/8
uniform float uThreshold;   // scene units: 1 / exposure on the first level, 0 after
layout(location = 0) out vec4 oColor;
vec3 tap(highp vec2 uv) { return max(texture(uSrc, uv).rgb * uScale - vec3(uThreshold), vec3(0.0)); }
void main() {
    vec3 s = 4.0 * tap(vUV);
    s += tap(vUV + vec2(-uTexel.x, -uTexel.y));
    s += tap(vUV + vec2(uTexel.x, -uTexel.y));
    s += tap(vUV + vec2(-uTexel.x, uTexel.y));
    s += tap(vUV + vec2(uTexel.x, uTexel.y));
    oColor = vec4(s * 0.125, 1.0);
}
