// The player's shots (TECH_SPEC 5.4): camera-facing cards, a lit core and a soft halo, stretched along their motion.
layout(location = 0) in vec4 iPos;   // x y z, size (m)
layout(location = 1) in vec4 iCol;   // rgb (linear, > 1 glows), a core share
layout(location = 2) in vec4 iVel;   // xyz motion (m/s) for the stretch, w kind (0 wisp, 1 ball, 2 dart, 3 star, 4 spark)
out highp vec2 vQ;
out vec4 vCol;
out float vKind;
void main() {
    vec2 corner = vec2(float(gl_VertexID & 1), float((gl_VertexID >> 1) & 1)) * 2.0 - 1.0;
    vec3 v = iVel.xyz;
    float sp = length(v);
    vec3 up = uCamUp.xyz;
    vec3 dir = sp > 0.01 ? v / sp : up;
    vec3 side = normalize(cross(dir, normalize(uCamPos.xyz - iPos.xyz)) + vec3(1e-4));
    float stretch = 1.0 + min(sp * 0.05, 1.6) * (iVel.w < 0.5 ? 1.0 : 0.5);
    vec3 P = iPos.xyz + side * corner.x * iPos.w + dir * corner.y * iPos.w * stretch;
    vQ = corner;
    vCol = iCol;
    vKind = iVel.w;
    gl_Position = uViewProj * vec4(P + uShake.xyz, 1.0);
}
