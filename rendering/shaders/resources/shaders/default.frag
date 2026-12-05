#version 330 core

in vec3 worldPosition, worldNormal;
uniform vec4 lightPos, cameraPos;
uniform float ka, kd, ks, shininess;
out vec4 fragColor;

void main() {
    vec3 n = normalize(worldNormal);
    vec3 l = normalize(lightPos.xyz - worldPosition);
    vec3 v = normalize(cameraPos.xyz - worldPosition);
    float diffuse = max(dot(n, l), 0.0);
    float specular = diffuse > 0.0 ? pow(max(dot(reflect(-l, n), v), 0.0), shininess) : 0.0;
    fragColor = vec4(vec3(ka + kd * diffuse + ks * specular), 1);
}
