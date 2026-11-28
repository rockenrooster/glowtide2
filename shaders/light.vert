// The flood's light map (TECH_SPEC 5.7): every shot as a soft disc in lane space, added up at low resolution.
layout(location = 0) in vec4 iPos;  // x y z, size
layout(location = 1) in vec4 iCol;
out highp vec2 vQ;
out vec3 vCol;
void main() {
    vec2 corner = vec2(float(gl_VertexID & 1), float((gl_VertexID >> 1) & 1)) * 2.0 - 1.0;
    float rad = 0.8 + iPos.w * 2.5;
    float u = (iPos.x + corner.x * rad + uLane.x + 1.0) / (2.0 * uLane.x + 2.0);
    float v = (iPos.z + corner.y * rad) * uFlood.w;
    vQ = corner;
    vCol = iCol.rgb * (0.04 + 0.08 * iPos.w);
    gl_Position = vec4(u * 2.0 - 1.0, v * 2.0 - 1.0, 0.0, 1.0);
}
