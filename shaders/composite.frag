// Composite (TECH_SPEC 5.8; the grade of concept/look_post.py, numbers from design/look.json's world row): scene + bloom,
// shock waves, chromatic aberration, exposure, the ACES fit, saturation, contrast, shadow and highlight tints, vignette,
// grain, sRGB encode. Alpha carries luma for FXAA.
in highp vec2 vUV;
uniform sampler2D uScene;
uniform sampler2D uBloom;
uniform vec4 uTone;     // exposure, bloom strength, saturation, contrast
uniform vec4 uTint0;    // shadow tint rgb, vignette
uniform vec4 uTint1;    // highlight tint rgb, grain (code values)
uniform highp vec4 uFrame;  // 1/w, 1/h, frame index, aberration (px at 2400 wide)
uniform float uInvOut;  // 1 / the HDR target's output scale
// Shock waves (an explosion, a Sweep): rings that bend the image, centre (px, bottom-up), radius px, strength px.
uniform highp vec4 uShock0;
uniform highp vec4 uShock1;
uniform highp vec4 uShock2;
uniform highp vec4 uShock3;
layout(location = 0) out vec4 oColor;

highp vec2 shockAt(highp vec2 p, highp vec4 s) {
    if (s.w == 0.0) return vec2(0.0);
    highp vec2 d = p - s.xy;
    highp float r = length(d);
    highp float x = (r - s.z) / (12.0 + 0.22 * s.z);
    return d / max(r, 1.0) * (s.w * x * exp(-x * x * 2.0));
}

float encode1(float x) {
    x = clamp(x, 0.0, 1.0);
    return x <= 0.0031308 ? 12.92 * x : 1.055 * pow(x, 1.0 / 2.4) - 0.055;
}

vec3 aces(vec3 x) { return clamp((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14), 0.0, 1.0); }

void main() {
    highp vec2 uv = vUV;
    highp vec2 px = uv / uFrame.xy;
    highp vec2 sh = (shockAt(px, uShock0) + shockAt(px, uShock1) + shockAt(px, uShock2) + shockAt(px, uShock3)) * uFrame.xy;
    uv -= sh;
    vec3 c = texture(uScene, uv).rgb;
    if (uFrame.w > 0.0) {  // the red image a hair larger (look_post.py's aberration)
        highp vec2 rv = (uv - 0.5) / (1.0 + uFrame.w * uFrame.x * 2.0) + 0.5;
        c.r = texture(uScene, rv).r;
    }
    c = c * uInvOut + uTone.y * texture(uBloom, uv).rgb;
    vec3 o = aces(max(c * uTone.x, vec3(0.0)) * 0.9);
    float l = dot(o, vec3(0.2126, 0.7152, 0.0722));
    o = vec3(l) + (o - vec3(l)) * uTone.z;
    o = clamp((o - 0.5) * uTone.w + 0.5, 0.0, 1.0);
    o *= uTint0.rgb + (uTint1.rgb - uTint0.rgb) * l;
    highp vec2 q = (vUV - 0.5) * 2.0;
    float r2 = float(dot(q, q));
    o *= 1.0 - uTint0.a * clamp(r2 - 0.25, 0.0, 2.0) * 0.55;
    vec3 e = vec3(encode1(o.r), encode1(o.g), encode1(o.b));
    highp vec2 f = gl_FragCoord.xy + 5.588238 * mod(uFrame.z, 64.0);
    highp float ign = fract(52.9829189 * fract(dot(f, vec2(0.06711056, 0.00583715))));
    e = clamp(e + (float(ign) - 0.5) * uTint1.a / 255.0, 0.0, 1.0);
    oColor = vec4(e, dot(e, vec3(0.299, 0.587, 0.114)));
}
