// Gate glass (TECH_SPEC 5.2 pass 5): an upright panel across the gate's opening.
layout(location = 0) in vec4 iA;    // centre x, z, half width, height
layout(location = 1) in vec4 iCol;  // rgb tint (linear), strength
layout(location = 2) in vec4 iInfo; // buffer (0 none, 1 + the second's share), flash, shimmer speed, off (frozen, jammed, rooted)
out highp vec2 vQ;
out vec4 vCol;
out vec4 vInfo;
void main() {
    vec2 corner = vec2(float(gl_VertexID & 1), float((gl_VertexID >> 1) & 1));
    vec3 P = vec3(iA.x + (corner.x * 2.0 - 1.0) * iA.z, 0.05 + corner.y * iA.w, iA.y);
    vQ = vec2(corner.x * 2.0 - 1.0, corner.y);
    vCol = iCol;
    vInfo = iInfo;
    gl_Position = uViewProj * vec4(P + uShake.xyz, 1.0);
}
