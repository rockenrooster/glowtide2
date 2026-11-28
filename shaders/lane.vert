// The lane (TECH_SPEC 5.5): one mesh, top and edges; the fragment shader paints it.
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec4 aInfo;  // x 0 top / 1 edge / 2 rail, y across 0..1
out highp vec3 vP;
out vec4 vInfo;
void main() {
    vP = aPos;
    vInfo = aInfo;
    gl_Position = uViewProj * vec4(aPos + uShake.xyz, 1.0);
}
