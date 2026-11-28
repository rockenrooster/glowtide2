in highp vec2 vQ;
in vec4 vCol;
in float vKind;
layout(location = 0) out vec4 oColor;
void main() {
    float r = length(vQ);
    if (r > 1.0) discard;
    float core = smoothstep(vCol.a, vCol.a * 0.35, r);
    float halo = (1.0 - r) * (1.0 - r);
    vec3 c = vCol.rgb * (halo * 0.6 + core * 2.4) + vec3(core * core) * 1.2;
    if (vKind > 2.5 && vKind < 3.5) c += vec3(1.0, 0.85, 0.4) * smoothstep(0.12, 0.0, abs(vQ.x * vQ.y)) * 2.5;
    oColor = sceneOut(c, 1.0);
}
