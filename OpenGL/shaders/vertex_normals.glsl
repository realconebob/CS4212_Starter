#version 410 core
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;

uniform mat4 projMatrix;
uniform mat4 viewMatrix;
uniform mat4 modelMatrix;
uniform mat3 normalMatrix;

out vec3 vWorldPos;
out vec3 vNormal;

void main() {
    vec4 worldPos = modelMatrix * vec4(aPos, 1.0);
    vWorldPos = worldPos.xyz;
    vNormal = normalMatrix * aNormal;
    gl_Position = projMatrix * viewMatrix * worldPos;
}