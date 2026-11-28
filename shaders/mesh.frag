// Every lit mesh's surface (creatures, the mountain, props): the world's light on the vertex colour and occlusion, the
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
