// The shots' pixels: GLOWTIDE's wisp (a teardrop of light, three tones and a white-hot core) grown up with a halo of its
// own light and a streak down the lane behind it; the ammunition as lit balls, darts, stars and sparks; bubbles as soft
// discs. Pass 0 writes the solid bodies (opaque, depth tested and written); pass 1 adds their light.
in highp vec2 vQ;
in vec4 vCol;
in float vKind;
in float vSeed;
in float vPx;
in float vTail;
uniform int uPass;
layout(location = 0) out vec4 oColor;

float sdUnevenCapsule(vec2 p, float r1, float r2, float h) {
    p.x = abs(p.x);
    float b = (r1 - r2) / h;
    float a = sqrt(1.0 - b * b);
    float k = dot(p, vec2(-b, a));
    if (k < 0.0) return length(p) - r1;
    if (k > a * h) return length(p - vec2(0.0, h)) - r2;
    return dot(p, vec2(a, b)) - r1;
}

void main() {
    highp vec2 p = vQ;
    vec3 col = vCol.rgb;
    if (vKind < 0.5) {
        // The tip leans and wobbles; the body is a circle joined smoothly to it (GLOWTIDE's wisp).
        float t = uTime.x;
        float lean = (vSeed - 0.5) * 0.7 + 0.18 * sin(t * 6.0 + vSeed * 30.0);
        vec2 q = vec2(p.x - lean * clamp(p.y, 0.0, 2.0) / 1.85, p.y);
        float d = sdUnevenCapsule(q, 1.0, 0.12, 1.75);
        if (uPass == 0) {
            if (d > 0.0) discard;
            float inner = -d;
            vec3 rim = col * vec3(0.85, 0.42, 0.16);
            vec3 c = mix(rim, col, smoothstep(0.0, 0.2, inner));
            float lightD = length((p - vec2(-0.12, 0.18)) / vec2(0.5, 0.48));
            c = mix(c, col * 1.5 + vec3(0.25, 0.2, 0.1), (1.0 - smoothstep(0.7, 1.0, lightD)) * 0.8);
            float core = length((p - vec2(-0.14, 0.26)) / vec2(0.22, 0.21));
            c = mix(c, vec3(4.0, 3.7, 3.1), (1.0 - smoothstep(0.55, 1.0, core)) * 0.95);
            // At dawn the wisps turn round: two happy eyes.
            if (uTime.y > 0.3) {
                for (int s = 0; s < 2; ++s) {
                    vec2 e = p - vec2(s == 0 ? -0.34 : 0.34, 0.02);
                    float arc = abs(length(e - vec2(0.0, -0.1)) - 0.17);
                    float m = (e.y > -0.08 ? 1.0 : 0.0) * (1.0 - smoothstep(0.035, 0.08, arc));
                    c = mix(c, vec3(0.35, 0.16, 0.05), m * smoothstep(0.3, 0.6, uTime.y));
                }
            }
            oColor = sceneOut(c, 1.0);
        } else {
            // its own light: a halo hugging the body, brighter at the core's side, and a streak behind it. The halo fades
            // to nothing before the card's edges (cut off there, each wisp's light was a box: the stream looked low-res).
            float edge = (1.0 - smoothstep(0.75, 1.38, abs(p.x))) * (1.0 - smoothstep(1.3, 2.12, p.y)) * smoothstep(-vTail, 0.25 - vTail, p.y);
            float halo = d > 0.0 ? exp(-d * 3.6) * 0.6 * edge : 0.0;
            float streak = 0.0;
            if (p.y < -0.6) {
                float u = clamp((-0.6 - p.y) / max(0.3, vTail - 0.6), 0.0, 1.0);
                float halfW = 0.72 * (1.0 - u);
                streak = (1.0 - smoothstep(halfW * 0.3, halfW + 0.05, abs(p.x))) * (1.0 - u) * (1.0 - u) * 0.6;
            }
            float a = halo + streak;
            if (a < 0.004) discard;
            oColor = sceneOut(col * a, 1.0);
        }
        return;
    }
    float r = length(p);
    if (vKind > 4.5) {  // a bubble: a soft disc, rim brighter (light pass only)
        if (uPass == 0 || r > 1.0) discard;
        float rim = smoothstep(0.7, 0.98, r) * (1.0 - smoothstep(0.98, 1.0, r));
        oColor = sceneOut(col * (0.25 + rim * 2.5) * (1.0 - r * 0.3), 1.0);
        return;
    }
    if (uPass == 0) {
        // a lit body: a sphere's shading in the ammunition's colour, a highlight, a hot centre
        if (r > 0.55) discard;
        vec2 n2 = p / 0.55;
        float z = sqrt(max(0.0, 1.0 - dot(n2, n2)));
        float lit = 0.45 + 0.55 * max(dot(vec3(n2, z), normalize(vec3(-0.4, 0.5, 0.75))), 0.0);
        vec3 c = col * lit + vec3(pow(max(z, 0.0), 6.0)) * 1.6;
        if (vKind > 2.5 && vKind < 3.5) c = col * 1.5 + vec3(2.0, 1.6, 0.6) * smoothstep(0.12, 0.0, abs(p.x * p.y));
        oColor = sceneOut(c, 1.0);
    } else {
        float halo = r > 0.5 ? exp(-(r - 0.5) * 3.0) * 0.6 : 0.0;
        if (vKind > 2.5 && vKind < 3.5) halo += smoothstep(0.1, 0.0, abs(p.x * p.y)) * (1.0 - smoothstep(0.0, 2.2, r)) * 2.0;
        if (halo < 0.004) discard;
        oColor = sceneOut(col * halo, 1.0);
    }
}
