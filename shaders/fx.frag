// kinds: 0 glow, 1 spark, 2 smoke (alpha, its own pass), 3 shard, 4 ring on the lane, 5 motes, 6 debris, 7 ring facing
// the camera (a ripple on a gate's glass)
in highp vec2 vQ;
in vec4 vCol;
in float vKind;
in float vAge;
layout(location = 0) out vec4 oColor;
void main() {
    int kind = int(vKind + 0.5);
    float r = length(vQ);
    float fade = 1.0 - vAge;
    float a;
    if (kind == 4 || kind == 7) {
        float rr = 0.8 + 0.12 * vAge;
        a = smoothstep(0.14, 0.0, abs(r - rr)) * fade;
    } else if (kind == 3 || kind == 6) {
        a = step(abs(vQ.x) + abs(vQ.y), 0.9) * fade;
    } else if (kind == 2) {
        if (r > 1.0) discard;
        a = smoothstep(1.0, 0.2, r) * fade * 0.55;
        oColor = vec4(vCol.rgb * a * uTime.z, a * vCol.a);
        return;
    } else {
        a = smoothstep(1.0, 0.0, r);
        a = a * a * fade;
    }
    if (r > 1.0) discard;
    oColor = sceneOut(vCol.rgb * a * vCol.a * 2.0 * uLaneB.w, 1.0);
}
