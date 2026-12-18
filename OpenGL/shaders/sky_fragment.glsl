#version 410 core
// The ray tracer's background (PerspectiveCamera3's bgcolorizer_): blend white to light blue by the view ray's height
in vec2 vNdc;

uniform mat4 invViewProj;
uniform vec3 viewPos;
uniform float gamma; // <= 0 turns gamma correction off

out vec4 FragColor;

void main() {
    vec4 farPt = invViewProj * vec4(vNdc, 1.0, 1.0);
    vec3 dir = normalize(farPt.xyz / farPt.w - viewPos);

    float a = 0.5 * (dir.y + 1.0);
    vec3 color = (1.0 - a) * vec3(1.0) + a * vec3(0.5, 0.7, 1.0);

    if (gamma > 0.0) color = pow(color, vec3(1.0 / gamma));
    FragColor = vec4(color, 1.0);
}
