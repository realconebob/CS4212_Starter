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

out vec4 FragColor;

void main() {
    vec3 N = normalize(vNormal);
    if (!gl_FrontFacing) N = -N;

    // mode 3: visualize normals
    if (shadingMode == 3) {
        FragColor = vec4(N * 0.5 + 0.5, 1.0);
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

    FragColor = vec4(color, 1.0);
}