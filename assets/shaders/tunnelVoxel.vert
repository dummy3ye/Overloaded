#version 330 core

layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aUv;

uniform mat4 uViewProj;
uniform vec3 uOffset;

out vec3 vWorldPos;
out float vAcross;
flat out float vFace;

void main() {
    vec3 worldPos = aPos + uOffset;
    vWorldPos = worldPos;
    vAcross = aUv.x;
    vFace = aUv.y;
    gl_Position = uViewProj * vec4(worldPos, 1.0);
}
