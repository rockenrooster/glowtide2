in highp vec2 vQ;
in vec4 vCol;
in vec4 vInfo;
layout(location = 0) out vec4 oColor;
void main() {
    float edge = smoothstep(0.82, 1.0, abs(vQ.x)) + smoothstep(0.9, 1.0, vQ.y) * 0.8 + smoothstep(0.1, 0.0, vQ.y) * 0.7;
    float sheen = smoothstep(0.1, 0.0, abs(fract(vQ.x * 0.5 + vQ.y * 0.8 - uTime.x * 0.35 * vInfo.z) - 0.5) - 0.28);
    float body = 0.16 + 0.14 * vQ.y;
    vec3 c = vCol.rgb * (body + edge * 1.7 + sheen * 0.55) * vCol.a;
    c += vCol.rgb * vInfo.y * 2.5;
    c *= 1.0 - vInfo.w * 0.8;
    oColor = sceneOut(c, 1.0);
}
