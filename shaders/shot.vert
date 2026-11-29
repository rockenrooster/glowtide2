// The player's shots (TECH_SPEC 5.4, LOOK_AND_SOUND 4.3): GLOWTIDE's wisps grown up. A wisp is a teardrop of light seen
// from behind, its tip leaning and wobbling, hopping as it flies, popping in at a gate; the barrels' ammunition and the
// lane's bubbles are cards of their own. Two passes: the solid bodies (written to depth), then their light.
layout(location = 0) in vec4 iPos;   // x y z, size (m)
layout(location = 1) in vec4 iCol;   // rgb (linear, > 1 glows), pop (0.3 .. 1.15 at birth, else 1)
layout(location = 2) in vec4 iVel;   // vx, seed (0..1), vz (m/s), kind (0 wisp, 1 ball, 2 dart, 3 star, 4 spark, 5 bubble,
                                     // 6 a steel flechette: TUNGSTEN, 7 a comet: a wisp with a dim core)
uniform int uPass;                    // 0 the bodies, 1 the light (halo, streak)
out highp vec2 vQ;
out vec4 vCol;
out float vKind;
out float vSeed;
out float vPx;
out float vTail;
void main() {
    vec2 c = vec2(float(gl_VertexID & 1), float((gl_VertexID >> 1) & 1));
    float kind = iVel.w;
    float r = iPos.w * clamp(iCol.a, 0.2, 1.3);
    vec3 P = iPos.xyz;
    vec3 wp;
    vTail = 0.0;
    if (kind < 0.5 || kind > 6.5) {
        // GLOWTIDE's hop as it flies; room above for the tip, below for the streak (longer the faster it goes)
        float ph = fract(uTime.x * 2.4 + iVel.y);
        P.y += r * 0.5 * sin(ph * 3.14159);
        float speed = length(vec2(iVel.x, iVel.z));
        // no streak on Low (fill rate); past 20 m/s (TURBO) it keeps growing
        vTail = uPass == 1 && uTime.w > 0.5 ? 1.25 + min(speed * 0.2, 2.6) + max(speed - 20.0, 0.0) * 0.08 : 1.25;
        vec2 local = vec2(mix(-1.4, 1.4, c.x), mix(-vTail, 2.15, c.y));
        wp = P + uCamRight.xyz * (local.x * r) + uCamUp.xyz * (local.y * r);
        vQ = local;
    } else if (kind > 4.5 && kind < 5.5) {
        vec2 local = c * 2.0 - 1.0;
        wp = P + uCamRight.xyz * (local.x * r) + uCamUp.xyz * (local.y * r);
        vQ = local;
    } else {
        // ammunition: stretched along its motion
        vec2 corner = c * 2.0 - 1.0;
        vec3 v = vec3(iVel.x, 0.0, iVel.z);
        float sp = length(v);
        vec3 dir = sp > 0.01 ? v / sp : uCamUp.xyz;
        vec3 side = normalize(cross(dir, normalize(uCamPos.xyz - P)) + vec3(1e-4));
        float grow = uPass == 1 ? 2.2 : 1.0;
        float stretch = 1.0 + min(sp * 0.05, 1.6) * ((kind > 1.5 && kind < 2.5) || (kind > 5.5 && kind < 6.5) ? 1.0 : 0.35);
        wp = P + side * corner.x * r * grow + dir * corner.y * r * grow * stretch;
        vQ = corner * grow;
    }
    gl_Position = uViewProj * vec4(wp + uShake.xyz, 1.0);
    vCol = iCol;
    vKind = kind;
    vSeed = iVel.y;
    vec4 a = uViewProj * vec4(P, 1.0);
    vec4 b = uViewProj * vec4(P + uCamRight.xyz * r, 1.0);
    vPx = max(0.5, abs(b.x / b.w - a.x / a.w) * 0.5 * uScreen.x);
}
