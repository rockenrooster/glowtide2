in highp vec2 vQ;
in vec3 vCol;
layout(location = 0) out vec4 oColor;
void main() {
    float r = dot(vQ, vQ);
    if (r > 1.0) discard;
    oColor = vec4(vCol * (1.0 - r) * (1.0 - r), 1.0);
}
