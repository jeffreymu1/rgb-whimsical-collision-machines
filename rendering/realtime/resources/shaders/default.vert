#version 330 core

layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
uniform mat4 model, viewProjection;
uniform mat3 normalMatrix;
out vec3 worldPosition, worldNormal;

void main() {
    vec4 world = model * vec4(position, 1);
    worldPosition = world.xyz;
    worldNormal = normalMatrix * normal;
    gl_Position = viewProjection * world;
}
