#version 330 core

layout(location = 0) in vec3 position;
uniform mat4 model, view, proj;
out vec3 worldPosition, worldNormal;

void main() {
    vec4 world = model * vec4(position, 1);
    worldPosition = world.xyz;
    worldNormal = normalize(transpose(inverse(mat3(model))) * position);
    gl_Position = proj * view * world;
}
