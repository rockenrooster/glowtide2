// The causeway's surface: tiles of the world's stone, worn lines, rune inlays that glow, the flood's light (the light
// map) and a glossy sheen that catches the sky.
in highp vec3 vP;
in vec4 vInfo;
layout(location = 0) out vec4 oColor;
void main() {
    highp vec3 P = vP;
    vec3 N = vec3(0.0, 1.0, 0.0);
    float kind = vInfo.x;
    vec3 base = uLaneA.rgb;
    float gloss = 0.55;
    float glow = 0.0;
    vec3 inlay = vec3(0.0);
    if (kind < 0.5) {
        float ts = uLaneA.w;
        highp vec2 g = vec2(P.x, P.z) / ts;
        highp vec2 cell = floor(g);
        highp vec2 f = fract(g) - 0.5;
        float rnd = hash12(cell);
        float edge = max(abs(f.x), abs(f.y));
        float grout = smoothstep(0.44, 0.49, edge);
        base *= 0.8 + 0.35 * rnd;
        base = mix(base, uLaneB.rgb * 0.22, grout * 0.6);
        float mid = smoothstep(0.07, 0.0, abs(P.x)) * 0.7;
        float rune = step(0.955, hash12(cell + vec2(13.0, 7.0))) * smoothstep(0.32, 0.22, length(f)) * smoothstep(0.12, 0.2, length(f)) * 0.45;
        float pulse = 0.6 + 0.4 * sin(uTime.x * 2.0 + P.z * 0.4);
        inlay = uLaneC.rgb * uLaneC.w * (mid * 0.35 + rune * pulse);
        float side = smoothstep(uLane.x - 0.3, uLane.x - 0.05, abs(P.x));
        base = mix(base, uLaneB.rgb, side * 0.75);
        gloss = 0.62 - grout * 0.45;
    } else if (kind < 1.5) {
        N = vec3(sign(P.x), 0.0, 0.0);
        base = uLaneA.rgb * 0.5;
        gloss = 0.2;
    } else {
        glow = 1.0;
        base = uLaneC.rgb;
    }
    vec3 c = shade(base * base, N, P, 1.0, gloss, 0.0);
    c += inlay * 3.0 + base * glow * 2.2;
    vec3 V = normalize(uCamPos.xyz - P);
    float fres = pow(1.0 - max(V.y, 0.0), 4.0);
    c += uSkyHorizon.rgb * fres * gloss * 0.4;
    c += floodLight(P, N) * 1.2;
    oColor = sceneOut(fogged(c, P), 1.0);
}
