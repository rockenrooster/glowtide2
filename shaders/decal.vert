// Flat marks on the lane (TECH_SPEC 5.5): shadows under things, strikes' warnings, pools, mines, rings.
layout(location = 0) in vec4 iPos;   // x, z, half width, half depth
layout(location = 1) in vec4 iCol;   // rgb, alpha
layout(location = 2) in vec4 iInfo;  // kind, progress 0..1, y above the lane, seed
out highp vec2 vQ;
out vec4 vCol;
out vec4 vInfo;
void main() {
    vec2 corner = vec2(float(gl_VertexID & 1), float((gl_VertexID >> 1) & 1)) * 2.0 - 1.0;
    vec3 P = vec3(iPos.x + corner.x * iPos.z, 0.02 + iInfo.z, iPos.y + corner.y * iPos.w);
    vQ = corner;
    vCol = iCol;
    vInfo = iInfo;
    gl_Position = uViewProj * vec4(P + uShake.xyz, 1.0);
}
