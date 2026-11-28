"""One-off: writes GLOWTIDE 2's scene shaders into shaders/ (kept as the record of their first version)."""
import os
import sys

out = sys.argv[1]
S = {}

S["sky.frag"] = r'''// The sky (TECH_SPEC 5.5): the world's gradient, the sun's halo, drifting cloud bands, stars and an aurora or a nebula by
// world, drawn behind everything in screen space.
in highp vec2 vUV;
uniform highp vec4 uSun;  // xy the sun on screen (0..1, y up), z halo radius, w stars
layout(location = 0) out vec4 oColor;

float noise2(highp vec2 p) {
    highp vec2 i = floor(p), f = fract(p);
    vec2 u = f * f * (3.0 - 2.0 * f);
    float a = hash12(i), b = hash12(i + vec2(1.0, 0.0)), c = hash12(i + vec2(0.0, 1.0)), d = hash12(i + vec2(1.0, 1.0));
    return mix(mix(a, b, u.x), mix(c, d, u.x), u.y);
}
float fbm2(highp vec2 p) {
    float s = 0.0, a = 0.5;
    for (int i = 0; i < 4; ++i) {
        s += a * noise2(p);
        p = p * 2.03 + vec2(1.7, 9.2);
        a *= 0.5;
    }
    return s;
}

void main() {
    highp vec2 uv = vUV;
    float t = uTime.x;
    float h = clamp(uv.y, 0.0, 1.0);
    vec3 c = mix(uSkyHorizon.rgb, uSkyTop.rgb, smoothstep(0.3, 1.0, h));
    highp vec2 d = (uv - uSun.xy) * vec2(uScreen.x * uScreen.w, 1.0);
    float r = length(d);
    c += uSkyGlow.rgb * (exp(-r / max(uSun.z, 0.01)) * 1.4 + exp(-r * 22.0) * 3.0);
    float cover = uWorld.z;
    if (cover > 0.01) {
        highp vec2 q = vec2(uv.x * 2.2 + t * 0.012, uv.y * 5.5);
        float n = fbm2(q * 1.6) * 0.75 + fbm2(q * 4.1 + vec2(t * 0.02, 0.0)) * 0.35;
        float cl = smoothstep(0.55 - cover * 0.35, 0.95, n) * smoothstep(0.15, 0.5, h) * (1.0 - smoothstep(0.85, 1.0, h));
        vec3 lit = mix(uSkyHorizon.rgb * 1.25, uSkyGlow.rgb, 0.35) + uSkyGlow.rgb * 0.4 * exp(-r * 3.0);
        c = mix(c, lit, cl * 0.75);
    }
    if (uSun.w > 0.0) {
        highp vec2 g = floor(uv * uScreen.xy / 3.0);
        float s = hash12(g);
        float tw = 0.6 + 0.4 * sin(t * 2.0 + s * 40.0);
        c += vec3(step(0.9965, s) * tw * uSun.w * smoothstep(0.35, 0.8, h)) * 2.0;
    }
    if (uWorld.x > 1.5 && uWorld.x < 2.5) {
        float band = sin(uv.x * 6.0 + t * 0.3 + fbm2(vec2(uv.x * 3.0, t * 0.05)) * 4.0) * 0.5 + 0.5;
        float a = smoothstep(0.55, 0.75, h) * (1.0 - smoothstep(0.85, 0.98, h)) * band;
        c += vec3(0.1, 0.9, 0.6) * a * 0.9 + vec3(0.5, 0.2, 0.9) * a * a * 0.6;
    }
    if (uWorld.x > 7.5 && uWorld.x < 8.5) {
        float n = fbm2(uv * vec2(3.0, 2.0) + vec2(t * 0.003, 0.0));
        c += mix(vec3(0.45, 0.1, 0.7), vec3(0.1, 0.6, 0.9), n) * smoothstep(0.45, 0.9, n) * 0.9;
    }
    oColor = sceneOut(c * (1.0 + uShake.w), 1.0);
}
'''

S["lane.vert"] = r'''// The lane (TECH_SPEC 5.5): one mesh, top and edges; the fragment shader paints it.
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec4 aInfo;  // x 0 top / 1 edge / 2 rail, y across 0..1
out highp vec3 vP;
out vec4 vInfo;
void main() {
    vP = aPos;
    vInfo = aInfo;
    gl_Position = uViewProj * vec4(aPos + uShake.xyz, 1.0);
}
'''

S["lane.frag"] = r'''// The causeway's surface: tiles of the world's stone, worn lines, rune inlays that glow, the flood's light (the light
// map) and a glossy sheen that catches the sky.
in highp vec3 vP;
in vec4 vInfo;
layout(location = 0) out vec4 oColor;
void main() {
    highp vec3 P = vP;
    vec3 N = vec3(0.0, 1.0, 0.0);
    float kind = vInfo.x;
    vec3 base = uLaneA.rgb;
    float gloss = 0.55;
    float glow = 0.0;
    vec3 inlay = vec3(0.0);
    if (kind < 0.5) {
        float ts = uLaneA.w;
        highp vec2 g = vec2(P.x, P.z) / ts;
        highp vec2 cell = floor(g);
        highp vec2 f = fract(g) - 0.5;
        float rnd = hash12(cell);
        float edge = max(abs(f.x), abs(f.y));
        float grout = smoothstep(0.44, 0.49, edge);
        base *= 0.8 + 0.35 * rnd;
        base = mix(base, uLaneB.rgb * 0.45, grout * 0.8);
        float mid = smoothstep(0.07, 0.0, abs(P.x)) * 0.7;
        float rune = step(0.92, hash12(cell + vec2(13.0, 7.0))) * smoothstep(0.32, 0.22, length(f)) * smoothstep(0.12, 0.2, length(f));
        float pulse = 0.6 + 0.4 * sin(uTime.x * 2.0 + P.z * 0.4);
        inlay = uLaneC.rgb * uLaneC.w * (mid * 0.35 + rune * pulse);
        float side = smoothstep(uLane.x - 0.3, uLane.x - 0.05, abs(P.x));
        base = mix(base, uLaneB.rgb, side * 0.75);
        gloss = 0.62 - grout * 0.45;
    } else if (kind < 1.5) {
        N = vec3(sign(P.x), 0.0, 0.0);
        base = uLaneA.rgb * 0.5;
        gloss = 0.2;
    } else {
        glow = 1.0;
        base = uLaneC.rgb;
    }
    vec3 c = shade(base * base, N, P, 1.0, gloss, 0.0);
    c += inlay * 3.0 + base * glow * 2.2;
    vec3 V = normalize(uCamPos.xyz - P);
    float fres = pow(1.0 - max(V.y, 0.0), 4.0);
    c += uSkyHorizon.rgb * fres * gloss * 0.4;
    c += floodLight(P, N) * 1.2;
    oColor = sceneOut(fogged(c, P), 1.0);
}
'''

S["mesh.vert"] = r'''// Lit meshes drawn by instance (TECH_SPEC 5.3): props, the lantern, towers, gates' frames, geodes. Each instance: place,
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
    vec3 p = aPos * iB.x;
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
'''

S["creature.vert"] = r'''// Animated creatures by instance (TECH_SPEC 5.4): each vertex belongs to a part; a part swings, flaps, bobs or squashes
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
'''

S["mountain.vert"] = r'''// The mountain (TECH_SPEC 5.6): one mesh of pre-broken chunks; a chunk that broke away falls, spins and sinks by its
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
'''

S["mesh.frag"] = r'''// Every lit mesh's surface (creatures, the mountain, props): the world's light on the vertex colour and occlusion, the
// emissive parts glowing past white into the bloom, a white flash when hit, fog into the distance.
in highp vec3 vP;
in vec3 vN;
in vec4 vColor;
in vec4 vMat;
layout(location = 0) out vec4 oColor;
void main() {
    vec3 N = normalize(vN);
    vec3 albedo = vColor.rgb * vColor.rgb;
    float glow = vColor.a * vMat.w;
    vec3 c = shade(albedo, N, vP, clamp(vMat.x, 0.0, 1.0), vMat.y, glow);
    c = mix(c, vec3(4.0), vMat.z);
    oColor = sceneOut(fogged(c, vP), 1.0);
}
'''

S["shot.vert"] = r'''// The player's shots (TECH_SPEC 5.4): camera-facing cards, a lit core and a soft halo, stretched along their motion.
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
'''

S["shot.frag"] = r'''in highp vec2 vQ;
in vec4 vCol;
in float vKind;
layout(location = 0) out vec4 oColor;
void main() {
    float r = length(vQ);
    if (r > 1.0) discard;
    float core = smoothstep(vCol.a, vCol.a * 0.35, r);
    float halo = (1.0 - r) * (1.0 - r);
    vec3 c = vCol.rgb * (halo * 0.6 + core * 2.4) + vec3(core * core) * 1.2;
    if (vKind > 2.5 && vKind < 3.5) c += vec3(1.0, 0.85, 0.4) * smoothstep(0.12, 0.0, abs(vQ.x * vQ.y)) * 2.5;
    oColor = sceneOut(c, 1.0);
}
'''

S["light.vert"] = r'''// The flood's light map (TECH_SPEC 5.7): every shot as a soft disc in lane space, added up at low resolution.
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
'''

S["light.frag"] = r'''in highp vec2 vQ;
in vec3 vCol;
layout(location = 0) out vec4 oColor;
void main() {
    float r = dot(vQ, vQ);
    if (r > 1.0) discard;
    oColor = vec4(vCol * (1.0 - r) * (1.0 - r), 1.0);
}
'''

S["fx.vert"] = r'''// Particles (TECH_SPEC 5.8): written once when they are born and moved here by the time since; kinds by shape.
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
    } else {
        off = right * corner.x * size + up * corner.y * size;
    }
    vQ = corner;
    vCol = iCol;
    vKind = float(kind);
    vAge = u;
    gl_Position = uViewProj * vec4(P + off + uShake.xyz, 1.0);
}
'''

S["fx.frag"] = r'''// kinds: 0 glow, 1 spark, 2 smoke (alpha, its own pass), 3 shard, 4 ring on the lane, 5 motes, 6 debris
in highp vec2 vQ;
in vec4 vCol;
in float vKind;
in float vAge;
layout(location = 0) out vec4 oColor;
void main() {
    int kind = int(vKind + 0.5);
    float r = length(vQ);
    float fade = 1.0 - vAge;
    float a;
    if (kind == 4) {
        float rr = 0.8 + 0.12 * vAge;
        a = smoothstep(0.14, 0.0, abs(r - rr)) * fade;
    } else if (kind == 3 || kind == 6) {
        a = step(abs(vQ.x) + abs(vQ.y), 0.9) * fade;
    } else if (kind == 2) {
        if (r > 1.0) discard;
        a = smoothstep(1.0, 0.2, r) * fade * 0.55;
        oColor = vec4(vCol.rgb * a * uTime.z, a * vCol.a);
        return;
    } else {
        a = smoothstep(1.0, 0.0, r);
        a = a * a * fade;
    }
    if (r > 1.0) discard;
    oColor = sceneOut(vCol.rgb * a * vCol.a * 2.0, 1.0);
}
'''

S["decal.vert"] = r'''// Flat marks on the lane (TECH_SPEC 5.5): shadows under things, strikes' warnings, pools, mines, rings.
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
'''

S["decal.frag"] = r'''// kinds: 0 shadow (darkens; drawn with alpha), 1 warning ring (fills as it nears), 2 pool, 3 mine, 4 glow disc
in highp vec2 vQ;
in vec4 vCol;
in vec4 vInfo;
layout(location = 0) out vec4 oColor;
void main() {
    float r = length(vQ);
    if (r > 1.0) discard;
    int kind = int(vInfo.x + 0.5);
    if (kind == 0) {
        float a = smoothstep(1.0, 0.15, r) * vCol.a;
        oColor = vec4(0.0, 0.0, 0.0, a);
        return;
    }
    vec3 c;
    if (kind == 1) {
        float p = vInfo.y;
        float ring = smoothstep(0.08, 0.0, abs(r - 0.94)) + smoothstep(0.06, 0.0, abs(r - p * 0.94)) * 0.8;
        float fill = step(r, p * 0.94) * 0.25;
        float blink = 0.6 + 0.4 * sin(uTime.x * 18.0);
        c = vCol.rgb * (ring * 2.5 * blink + fill);
    } else if (kind == 2) {
        float n = hash12(floor(vQ * 6.0 + vInfo.w * 17.0));
        float edge = smoothstep(1.0, 0.7, r);
        c = vCol.rgb * (1.0 + 0.7 * sin(uTime.x * 3.0 + n * 6.0)) * edge * vCol.a;
    } else if (kind == 3) {
        float blink = step(0.5, fract(uTime.x * 1.5 + vInfo.w));
        c = vCol.rgb * (smoothstep(0.35, 0.0, r) * (1.0 + 3.0 * blink)) * smoothstep(1.0, 0.85, r);
    } else {
        c = vCol.rgb * (1.0 - r) * (1.0 - r) * 2.0 * vCol.a;
    }
    oColor = sceneOut(c, 1.0);
}
'''

S["ribbon.vert"] = r'''// Beams, chains, bolts and trails (TECH_SPEC 5.8): a camera-facing strip of eight segments between two points.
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
'''

S["ribbon.frag"] = r'''in highp vec2 vQ;
in vec4 vCol;
in vec4 vInfo;
layout(location = 0) out vec4 oColor;
void main() {
    float a = 1.0 - abs(vQ.x);
    float core = smoothstep(0.55, 1.0, a);
    vec3 c = vCol.rgb * (a * a * 0.9 + core * 2.2) + vec3(core) * 1.0;
    oColor = sceneOut(c * vCol.a * (1.0 - vInfo.z), 1.0);
}
'''

S["glass.vert"] = r'''// Gate glass (TECH_SPEC 5.2 pass 5): an upright panel across the gate's opening.
layout(location = 0) in vec4 iA;    // centre x, z, half width, height
layout(location = 1) in vec4 iCol;  // rgb tint (linear), strength
layout(location = 2) in vec4 iInfo; // kind, flash, shimmer speed, off (frozen, jammed, rooted)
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
'''

S["glass.frag"] = r'''in highp vec2 vQ;
in vec4 vCol;
in vec4 vInfo;
layout(location = 0) out vec4 oColor;
void main() {
    float edge = smoothstep(0.82, 1.0, abs(vQ.x)) + smoothstep(0.9, 1.0, vQ.y) * 0.8 + smoothstep(0.1, 0.0, vQ.y) * 0.7;
    float sheen = smoothstep(0.1, 0.0, abs(fract(vQ.x * 0.5 + vQ.y * 0.8 - uTime.x * 0.35 * vInfo.z) - 0.5) - 0.28);
    float body = 0.16 + 0.14 * vQ.y;
    vec3 c = vCol.rgb * (body + edge * 1.7 + sheen * 0.55) * vCol.a;
    c += vCol.rgb * vInfo.y * 2.5;
    c *= 1.0 - vInfo.w * 0.8;
    oColor = sceneOut(c, 1.0);
}
'''

S["sky.vert"] = r'''out highp vec2 vUV;
void main() {
    vec2 p = vec2(float((gl_VertexID << 1) & 2), float(gl_VertexID & 2));
    vUV = p;
    gl_Position = vec4(p * 2.0 - 1.0, 0.9999, 1.0);
}
'''

for name, text in S.items():
    with open(os.path.join(out, name), "w", newline="\n", encoding="utf-8") as f:
        f.write(text)
print(len(S), "shaders")
