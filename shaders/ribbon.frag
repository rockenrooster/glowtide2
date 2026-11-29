in highp vec2 vQ;
in vec4 vCol;
in vec4 vInfo;
layout(location = 0) out vec4 oColor;
void main() {
    float a = 1.0 - abs(vQ.x);
    float core = smoothstep(0.55, 1.0, a);
    vec3 c = vCol.rgb * (a * a * 0.9 + core * 2.2) + vec3(core) * 1.0;
    oColor = sceneOut(c * vCol.a * (1.0 - vInfo.z) * uLaneB.w, 1.0);
}
