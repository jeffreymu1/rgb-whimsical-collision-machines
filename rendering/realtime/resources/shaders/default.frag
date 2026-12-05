#version 330 core

struct Light {
    int type;
    vec3 color, position, direction, attenuation;
    vec2 angles;
};
uniform Light lights[8];
uniform int lightCount;
uniform vec3 eye, ambient, diffuse, specular;
uniform float shininess;
in vec3 worldPosition, worldNormal;
out vec4 fragColor;

void main() {
    vec3 n = normalize(worldNormal), v = normalize(eye - worldPosition);
    vec3 color = ambient;
    for (int i = 0; i < lightCount; ++i) {
        Light light = lights[i];
        vec3 delta = light.type == 1 ? -light.direction : light.position - worldPosition;
        float d = length(delta);
        if (d == 0) continue;
        vec3 l = delta / d;
        float weight = 1;
        if (light.type != 1) weight /= max(1.0, dot(light.attenuation, vec3(1, d, d*d)));
        if (light.type == 2) {
            float angle = acos(clamp(dot(-l, normalize(light.direction)), -1.0, 1.0));
            if (angle >= light.angles.x) continue;
            if (light.angles.y > 0) weight *= 1 - smoothstep(light.angles.x - light.angles.y, light.angles.x, angle);
        }
        
        float nl = max(dot(n, l), 0.0);
        float rv = dot(2 * nl * n - l, v);
        float highlight = nl > 0 && rv > 0 ? pow(rv, shininess) : 0;
        color += weight * light.color * (diffuse * nl + specular * highlight);
    }
    fragColor = vec4(color, 1);
}
