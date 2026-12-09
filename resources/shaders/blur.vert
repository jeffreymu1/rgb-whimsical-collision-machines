#version 330 core
out vec2 uv;
uniform float shake;
uniform float time;
void main() {
    uv = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2);
    gl_Position = vec4(2.0 * uv - 1.0, 0.0, 1.0);

    if (shake > 0.5) {
        float strength = 0.07;
        gl_Position.x += cos(time * 10.0) * strength;
        gl_Position.y += cos(time * 15.0) * strength;
    }
}

