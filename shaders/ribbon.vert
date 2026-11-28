// Beams, chains, bolts and trails (TECH_SPEC 5.8): a camera-facing strip of eight segments between two points.
layout(location = 0) in vec4 iA;    // xyz from, half width
layout(location = 1) in vec4 iB;    // xyz to, jitter (m)
layout(location = 2) in vec4 iCol;  // rgb, alpha
layout(location = 3) in vec4 iInfo; // kind, seed, fade 0..1
out highp vec2 vQ;
out vec4 vCol;
out vec4 vInfo;
void main() {
    int id = gl_VertexID;
    int seg = id / 2;
    float side = (id & 1) == 0 ? -1.0 : 1.0;
    float t = float(seg) / 8.0;
    vec3 P = mix(iA.xyz, iB.xyz, t);
    vec3 dir = normalize(iB.xyz - iA.xyz + vec3(1e-4));
    vec3 view = normalize(uCamPos.xyz - P);
    vec3 n = normalize(cross(dir, view) + vec3(1e-4));
    float j = (seg == 0 || seg == 8) ? 0.0 : (hash1(float(seg) + iInfo.y * 7.0 + floor(uTime.x * 24.0)) - 0.5) * 2.0;
    P += n * (j * iB.w + side * iA.w);
    vQ = vec2(side, t);
    vCol = iCol;
    vInfo = iInfo;
    gl_Position = uViewProj * vec4(P + uShake.xyz, 1.0);
}
