// The sky (TECH_SPEC 5.5): the world's gradient, the sun's halo, drifting cloud bands, stars and an aurora or a nebula by
// world, drawn behind everything in screen space.
in highp vec2 vUV;
uniform highp vec4 uSun;  // xy the sun on screen (0..1, y up), z halo radius, w stars
layout(location = 0) out vec4 oColor;

float noise2(highp vec2 p) {
    highp vec2 i = floor(p), f = fract(p);
    vec2 u = f * f * (3.0 - 2.0 * f);
    float a = hash12(i), b = hash12(i + vec2(1.0, 0.0)), c = hash12(i + vec2(0.0, 1.0)), d = hash12(i + vec2(1.0, 1.0));
    return mix(mix(a, b, u.x), mix(c, d, u.x), u.y);
}
float fbm2(highp vec2 p) {
    float s = 0.0, a = 0.5;
    for (int i = 0; i < 4; ++i) {
        s += a * noise2(p);
        p = p * 2.03 + vec2(1.7, 9.2);
        a *= 0.5;
    }
    return s;
}

void main() {
    highp vec2 uv = vUV;
    float t = uTime.x;
    float h = clamp(uv.y, 0.0, 1.0);
    vec3 c = mix(uSkyHorizon.rgb, uSkyTop.rgb, smoothstep(0.3, 1.0, h));
    highp vec2 d = (uv - uSun.xy) * vec2(uScreen.x * uScreen.w, 1.0);
    float r = length(d);
    c += uSkyGlow.rgb * (exp(-r / max(uSun.z, 0.01)) * 1.4 + exp(-r * 22.0) * 3.0);
    float cover = uWorld.z;
    if (cover > 0.01) {
        highp vec2 q = vec2(uv.x * 2.2 + t * 0.012, uv.y * 5.5);
        float n = fbm2(q * 1.6) * 0.75 + fbm2(q * 4.1 + vec2(t * 0.02, 0.0)) * 0.35;
        float cl = smoothstep(0.55 - cover * 0.35, 0.95, n) * smoothstep(0.15, 0.5, h) * (1.0 - smoothstep(0.85, 1.0, h));
        vec3 lit = mix(uSkyHorizon.rgb * 1.25, uSkyGlow.rgb, 0.35) + uSkyGlow.rgb * 0.4 * exp(-r * 3.0);
        c = mix(c, lit, cl * 0.75);
    }
    if (uSun.w > 0.0) {
        highp vec2 g = floor(uv * uScreen.xy / 3.0);
        float s = hash12(g);
        float tw = 0.6 + 0.4 * sin(t * 2.0 + s * 40.0);
        c += vec3(step(0.9965, s) * tw * uSun.w * smoothstep(0.35, 0.8, h)) * 2.0;
    }
    if (uWorld.x > 1.5 && uWorld.x < 2.5) {
        float band = sin(uv.x * 6.0 + t * 0.3 + fbm2(vec2(uv.x * 3.0, t * 0.05)) * 4.0) * 0.5 + 0.5;
        float a = smoothstep(0.55, 0.75, h) * (1.0 - smoothstep(0.85, 0.98, h)) * band;
        c += vec3(0.1, 0.9, 0.6) * a * 0.9 + vec3(0.5, 0.2, 0.9) * a * a * 0.6;
    }
    if (uWorld.x > 7.5 && uWorld.x < 8.5) {
        float n = fbm2(uv * vec2(3.0, 2.0) + vec2(t * 0.003, 0.0));
        c += mix(vec3(0.45, 0.1, 0.7), vec3(0.1, 0.6, 0.9), n) * smoothstep(0.45, 0.9, n) * 0.9;
    }
    oColor = sceneOut(c * (1.0 + uShake.w), 1.0);
}
