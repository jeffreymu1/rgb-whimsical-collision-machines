#version 330 core

layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
uniform mat4 model, viewProjection;
uniform mat3 normalMatrix;
out vec3 worldPosition, worldNormal;
out vec3 localPosition, localNormal;
uniform mat4 prevViewProj, prevModel;
out vec4 curr_clip_pos, prev_clip_pos;

uniform mat4 lightVP;
out vec4 lightPosition;

void main() {
    vec4 world = model * vec4(position, 1);
    lightPosition = lightVP * world;
    localPosition = position;
    localNormal = normal;
    worldPosition = world.xyz;
    worldNormal = normalMatrix * normal;

    curr_clip_pos = viewProjection * world;
    prev_clip_pos = prevViewProj * prevModel * vec4(position, 1);
    gl_Position = curr_clip_pos;
}
