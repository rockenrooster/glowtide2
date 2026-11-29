// Particles (TECH_SPEC 5.8): written once when they are born and moved here by the time since; kinds by shape.
layout(location = 0) in vec4 iOrigin;  // x y z, birth time
layout(location = 1) in vec4 iVel;     // velocity xyz, life (s)
layout(location = 2) in vec4 iCol;     // rgb (linear), alpha
layout(location = 3) in vec4 iShape;   // size, kind, grow, drag
out highp vec2 vQ;
out vec4 vCol;
out float vKind;
out float vAge;
void main() {
    vec2 corner = vec2(float(gl_VertexID & 1), float((gl_VertexID >> 1) & 1)) * 2.0 - 1.0;
    float age = uTime.x - iOrigin.w;
    if (age < -100.0) age += 1000.0;
    float life = iVel.w;
    if (age < 0.0 || age > life) { gl_Position = vec4(2.0, 2.0, 2.0, 1.0); vQ = vec2(0.0); vCol = vec4(0.0); vKind = 0.0; vAge = 1.0; return; }
    float u = age / life;
    float drag = iShape.w;
    float k = drag > 0.0 ? (1.0 - exp(-drag * age)) / drag : age;
    vec3 P = iOrigin.xyz + iVel.xyz * k;
    int kind = int(iShape.y + 0.5);
    if (kind == 1 || kind == 6 || kind == 3) P.y -= 4.9 * age * age;
    if (kind == 2) P.y += age * 0.9;
    float size = iShape.x * (1.0 + iShape.z * u);
    vec3 right = uCamRight.xyz, up = uCamUp.xyz;
    vec3 off;
    if (kind == 1) {
        vec3 v = iVel.xyz * exp(-drag * age) - vec3(0.0, 9.8 * age, 0.0);
        float sp = length(v);
        vec3 dir = sp > 0.01 ? v / sp : up;
        vec3 side = normalize(cross(dir, normalize(uCamPos.xyz - P)) + vec3(1e-4));
        off = side * corner.x * size * 0.3 + dir * corner.y * size * (1.0 + sp * 0.07);
    } else if (kind == 4) {
        off = vec3(corner.x, 0.0, corner.y) * size;
    } else if (kind == 7) {  // a ring facing the camera (a ripple on a gate's glass)
        off = right * corner.x * size + up * corner.y * size;
    } else {
        off = right * corner.x * size + up * corner.y * size;
    }
    vQ = corner;
    vCol = iCol;
    vKind = float(kind);
    vAge = u;
    gl_Position = uViewProj * vec4(P + off + uShake.xyz, 1.0);
}
