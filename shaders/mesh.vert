// Lit meshes drawn by instance (TECH_SPEC 5.3): props, the lantern, towers, gates' frames, geodes. Each instance: place,
// yaw, scale, a phase, a white flash, a tint and a glow gain.
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec4 aNormal;  // xyz normal, w occlusion
layout(location = 2) in vec4 aColor;   // rgb, a glow
layout(location = 3) in vec4 aPart;    // x part, y chunk, z gloss (0..255)
layout(location = 4) in vec4 iA;       // x y z, yaw
layout(location = 5) in vec4 iB;       // scale, phase, speed, flash
layout(location = 6) in vec4 iC;       // tint rgb, glow gain
out highp vec3 vP;
out vec3 vN;
out vec4 vColor;
out vec4 vMat;
void main() {
    float c = cos(iA.w), s = sin(iA.w);
    vec3 p = aPos * iB.xyz;
    p = vec3(p.x * c + p.z * s, p.y, -p.x * s + p.z * c);
    vec3 n = aNormal.xyz;
    n = vec3(n.x * c + n.z * s, n.y, -n.x * s + n.z * c);
    vec3 P = p + iA.xyz;
    vP = P;
    vN = normalize(n + vec3(0.0, 1e-4, 0.0));
    vColor = vec4(aColor.rgb * iC.rgb, aColor.a);
    vMat = vec4(aNormal.w * 2.0, aPart.z / 255.0, iB.w, iC.w);
    gl_Position = uViewProj * vec4(P + uShake.xyz, 1.0);
}
