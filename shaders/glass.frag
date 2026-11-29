in highp vec2 vQ;
in vec4 vCol;
in vec4 vInfo;
layout(location = 0) out vec4 oColor;
void main() {
    float edge = smoothstep(0.82, 1.0, abs(vQ.x)) + smoothstep(0.9, 1.0, vQ.y) * 0.8 + smoothstep(0.1, 0.0, vQ.y) * 0.7;
    float sheen = smoothstep(0.1, 0.0, abs(fract(vQ.x * 0.5 + vQ.y * 0.8 - uTime.x * 0.35 * vInfo.z) - 0.5) - 0.28);
    float body = 0.16 + 0.14 * vQ.y;
    vec3 c = vCol.rgb * (body + edge * 1.7 + sheen * 0.55) * vCol.a;
    // A calculator gate's buffer (info.x 1 + its second's share): a tank of light filling as the second runs, its
    // surface a bright line, bubbles rising through it; it empties when the next second starts.
    if (vInfo.x >= 1.0) {
        float lvl = clamp(vInfo.x - 1.0, 0.0, 1.0) * 0.94;
        float inside = step(vQ.y, lvl);
        highp vec2 cell = floor(vec2(vQ.x * 7.0, vQ.y * 11.0 - uTime.x * 2.6));
        highp float h = fract(sin(dot(cell, vec2(12.9898, 78.233))) * 43758.5453);
        float bubble = step(0.84, h) * inside;
        float wave = 0.025 * sin(vQ.x * 9.0 + uTime.x * 5.0);  // the surface ripples
        float below = step(vQ.y, lvl + wave);
        c += vCol.rgb * below * (0.9 + 0.7 * lvl) + vCol.rgb * bubble * below * 1.3;
        c += vec3(1.0) * 0.35 * below * smoothstep(0.6, 1.0, lvl);  // nearly full: it whitens
        c += (vCol.rgb + 0.4) * smoothstep(0.06, 0.0, abs(vQ.y - lvl - wave)) * 3.2;
    }
    c += vCol.rgb * vInfo.y * 1.1;
    c *= 1.0 - vInfo.w * 0.8;
    oColor = sceneOut(c, 1.0);
}
