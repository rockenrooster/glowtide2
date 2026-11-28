// Animated creatures by instance (TECH_SPEC 5.4): each vertex belongs to a part; a part swings, flaps, bobs or squashes
// about its pivot by the instance's own phase, so a thousand legs move with no work on the CPU.
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec4 aNormal;
layout(location = 2) in vec4 aColor;
layout(location = 3) in vec4 aPart;
layout(location = 4) in vec4 iA;  // x y z, yaw
layout(location = 5) in vec4 iB;  // scale, phase (s), animation rate, flash
layout(location = 6) in vec4 iC;  // tint rgb, glow gain
uniform highp vec4 uPivot[8];     // xyz pivot, w motion (0 none, 1 swing about x, 2 flap about z, 3 bob, 4 sway about y, 5 squash)
uniform highp vec4 uAnim[8];      // x amplitude, y cycles a second, z phase offset (turns), w (part 0) the body's bob
out highp vec3 vP;
out vec3 vN;
out vec4 vColor;
out vec4 vMat;

vec3 rotX(vec3 v, float a) { float c = cos(a), s = sin(a); return vec3(v.x, v.y * c - v.z * s, v.y * s + v.z * c); }
vec3 rotZ(vec3 v, float a) { float c = cos(a), s = sin(a); return vec3(v.x * c - v.y * s, v.x * s + v.y * c, v.z); }
vec3 rotY(vec3 v, float a) { float c = cos(a), s = sin(a); return vec3(v.x * c + v.z * s, v.y, -v.x * s + v.z * c); }

void main() {
    int part = int(aPart.x + 0.5);
    vec3 p = aPos;
    vec3 n = aNormal.xyz;
    float ph = iB.y * iB.z;
    float bob = abs(sin(ph * 6.2831853 * uAnim[0].y)) * uAnim[0].w;
    if (part > 0 && part < 8) {
        vec4 pv = uPivot[part];
        vec4 an = uAnim[part];
        float a = an.x * sin((ph * an.y + an.z) * 6.2831853);
        vec3 q = p - pv.xyz;
        int m = int(pv.w + 0.5);
        if (m == 1) { q = rotX(q, a); n = rotX(n, a); }
        else if (m == 2) { float sg = pv.x >= 0.0 ? 1.0 : -1.0; q = rotZ(q, a * sg); n = rotZ(n, a * sg); }
        else if (m == 3) { q.y += a * 0.3; }
        else if (m == 4) { q = rotY(q, a); n = rotY(n, a); }
        else if (m == 5) { q *= vec3(1.0 - a * 0.3, 1.0 + a, 1.0 - a * 0.3); }
        p = q + pv.xyz;
    } else if (uPivot[0].w > 4.5) {
        float a = uAnim[0].x * sin(ph * 6.2831853 * uAnim[0].y);
        p *= vec3(1.0 - a * 0.25, 1.0 + a, 1.0 - a * 0.25);
    }
    p.y += bob;
    float c = cos(iA.w), s = sin(iA.w);
    p *= iB.x;
    p = vec3(p.x * c + p.z * s, p.y, -p.x * s + p.z * c);
    n = vec3(n.x * c + n.z * s, n.y, -n.x * s + n.z * c);
    vec3 P = p + iA.xyz;
    vP = P;
    vN = normalize(n + vec3(0.0, 1e-4, 0.0));
    vColor = vec4(aColor.rgb * iC.rgb, aColor.a);
    vMat = vec4(aNormal.w * 2.0, aPart.z / 255.0, iB.w, iC.w);
    gl_Position = uViewProj * vec4(P + uShake.xyz, 1.0);
}
