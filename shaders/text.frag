in highp vec2 vUV;
in vec4 vFill;
in vec4 vStroke;
in vec4 vP0;
in vec4 vP1;
uniform sampler2D uAtlas;
// pack A3's images (Renderer::setUiImage): 0 the logo, 1 the icons, 2 the stamps, 3 the paper (sRGB bytes, as the UI's colours)
uniform sampler2D uImg0;
uniform sampler2D uImg1;
uniform sampler2D uImg2;
uniform sampler2D uImg3;
uniform float uSpread;    // atlas px
uniform float uOpacity;
layout(location = 0) out vec4 oColor;
void main() {
    if (vP0.x > 2.5) {  // an image: p1.w the texture, p1.z > 0.5 a colour image (else grey coverage tinted by the fill)
        float slot = vP1.w;
        vec4 t = slot < 0.5 ? texture(uImg0, vUV) : (slot < 1.5 ? texture(uImg1, vUV) : (slot < 2.5 ? texture(uImg2, vUV) : texture(uImg3, vUV)));
        vec4 o = vP1.z > 0.5 ? vec4(t.rgb * t.a, t.a) * vFill.a : vec4(vFill.rgb, 1.0) * (t.r * vFill.a);
        oColor = o * uOpacity;
        return;
    }
    float d;  // pixels, positive inside
    if (vP0.x < 0.5) {
        float s = texture(uAtlas, vUV).r;
        d = (s - 0.5) * 2.0 * uSpread * vP1.z;
    } else if (vP0.x < 1.5) {
        vec2 q = abs(vUV) - (vP1.xy - vec2(vP0.z));
        d = -(length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - vP0.z);
    } else {  // a four-point star of radius vP1.x
        vec2 q = abs(vUV) / vP1.x;
        float s = sqrt(q.x) + sqrt(q.y);
        d = (1.0 - s) * vP1.x * 0.45;
    }
    float fillA = clamp(d + 0.5, 0.0, 1.0) * vFill.a;
    float strokeA = vP0.y > 0.0 ? clamp(d + vP0.y + 0.5, 0.0, 1.0) * vStroke.a : 0.0;
    if (vFill.a < 0.004) strokeA *= 1.0 - clamp(d + 0.5, 0.0, 1.0);  // no fill: the stroke is a ring
    float shadowA = vP0.w > 0.0 ? smoothstep(-vP0.w, 0.0, d + vP0.y) * 0.35 : 0.0;
    // Composite: shadow, then stroke, then fill (premultiplied).
    vec3 c = vec3(0.0);
    float a = shadowA;
    c = vStroke.rgb * strokeA + c * (1.0 - strokeA);
    a = strokeA + a * (1.0 - strokeA);
    c = vFill.rgb * fillA + c * (1.0 - fillA);
    a = fillA + a * (1.0 - fillA);
    oColor = vec4(c, a) * uOpacity;
}
