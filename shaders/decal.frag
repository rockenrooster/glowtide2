// kinds: 0 shadow (darkens; drawn with alpha), 1 warning ring (fills as it nears), 2 pool, 3 mine, 4 glow disc
in highp vec2 vQ;
in vec4 vCol;
in vec4 vInfo;
layout(location = 0) out vec4 oColor;
void main() {
    float r = length(vQ);
    if (r > 1.0) discard;
    int kind = int(vInfo.x + 0.5);
    if (kind == 0) {
        float a = smoothstep(1.0, 0.15, r) * vCol.a;
        oColor = vec4(0.0, 0.0, 0.0, a);
        return;
    }
    vec3 c;
    if (kind == 1) {
        float p = vInfo.y;
        float ring = smoothstep(0.08, 0.0, abs(r - 0.94)) + smoothstep(0.06, 0.0, abs(r - p * 0.94)) * 0.8;
        float fill = step(r, p * 0.94) * 0.25;
        float blink = 0.6 + 0.4 * sin(uTime.x * 18.0);
        c = vCol.rgb * (ring * 2.5 * blink + fill);
    } else if (kind == 2) {
        float n = hash12(floor(vQ * 6.0 + vInfo.w * 17.0));
        float edge = smoothstep(1.0, 0.7, r);
        c = vCol.rgb * (1.0 + 0.7 * sin(uTime.x * 3.0 + n * 6.0)) * edge * vCol.a;
    } else if (kind == 3) {
        float blink = step(0.5, fract(uTime.x * 1.5 + vInfo.w));
        c = vCol.rgb * (smoothstep(0.35, 0.0, r) * (1.0 + 3.0 * blink)) * smoothstep(1.0, 0.85, r);
    } else {
        c = vCol.rgb * (1.0 - r) * (1.0 - r) * 2.0 * vCol.a;
    }
    oColor = sceneOut(c, 1.0);
}
