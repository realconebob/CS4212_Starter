#version 410 core
in vec3 vWorldPos;
in vec3 vNormal;

uniform vec3 lightPos;
uniform vec3 lightColor;
uniform vec3 viewPos;
uniform vec3 diffuseColor;
uniform vec3 specularColor;
uniform float shininess;
uniform vec3 ambient;
uniform int shadingMode;
uniform float gamma; // <= 0 turns gamma correction off

out vec4 FragColor;

void main() {
    vec3 N = normalize(vNormal);
    if (!gl_FrontFacing) N = -N;

    // mode 3: visualize normals
    if (shadingMode == 3) {
        vec3 n = N * 0.5 + 0.5;
        if (gamma > 0.0) n = pow(n, vec3(1.0 / gamma));
        FragColor = vec4(n, 1.0);
        return;
    }

    vec3 L = normalize(lightPos - vWorldPos);
    vec3 V = normalize(viewPos - vWorldPos);

    float diff = max(dot(N, L), 0.0);
    vec3 color = ambient * diffuseColor + diffuseColor * lightColor * diff;

    if (shadingMode == 2 && diff > 0.0) {
        vec3 H = normalize(L + V);
        color += specularColor * lightColor * pow(max(dot(N, H), 0.0), shininess);
    }

    // Same as the ray tracer's PNGRenderer: clamp to [0,1], then raise to 1/gamma
    color = clamp(color, 0.0, 1.0);
    if (gamma > 0.0) color = pow(color, vec3(1.0 / gamma));
    FragColor = vec4(color, 1.0);
}