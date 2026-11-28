// The mountain (TECH_SPEC 5.6): one mesh of pre-broken chunks; a chunk that broke away falls, spins and sinks by its
// row of uniforms. Cracks glow brighter with every threshold.
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec4 aNormal;
layout(location = 2) in vec4 aColor;
layout(location = 3) in vec4 aPart;
layout(location = 4) in vec4 iA;  // x y z, yaw
layout(location = 5) in vec4 iB;  // scale, phase, -, flash
layout(location = 6) in vec4 iC;  // tint rgb, glow gain
uniform highp vec4 uChunkOff[48];   // xyz offset, w spin angle (radians)
uniform highp vec4 uChunkAxis[48];  // xyz spin axis, w crack glow
uniform highp vec4 uChunkC[48];     // xyz the chunk's centre, w its scale (0 gone)
out highp vec3 vP;
out vec3 vN;
out vec4 vColor;
out vec4 vMat;

vec3 rotAxis(vec3 v, vec3 k, float a) {
    float c = cos(a), s = sin(a);
    return v * c + cross(k, v) * s + k * dot(k, v) * (1.0 - c);
}

void main() {
    int ch = int(aPart.y + 0.5);
    vec4 off = uChunkOff[ch];
    vec4 ax = uChunkAxis[ch];
    vec4 cc = uChunkC[ch];
    vec3 p = aPos;
    vec3 n = aNormal.xyz;
    vec3 k = normalize(ax.xyz + vec3(1e-4, 2e-4, 3e-4));
    p = rotAxis(p - cc.xyz, k, off.w) * cc.w + cc.xyz + off.xyz;
    n = rotAxis(n, k, off.w);
    p *= iB.x;
    float c = cos(iA.w), s = sin(iA.w);
    p = vec3(p.x * c + p.z * s, p.y, -p.x * s + p.z * c);
    n = vec3(n.x * c + n.z * s, n.y, -n.x * s + n.z * c);
    vec3 P = p + iA.xyz;
    vP = P;
    vN = normalize(n + vec3(0.0, 1e-4, 0.0));
    vColor = vec4(aColor.rgb * iC.rgb, aColor.a);
    vMat = vec4(aNormal.w * 2.0, aPart.z / 255.0, iB.w, iC.w * (1.0 + ax.w * 3.0));
    gl_Position = uViewProj * vec4(P + uShake.xyz, 1.0);
}
