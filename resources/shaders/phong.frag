#version 330 core

in vec2 uv;
out vec4 fragColor;

uniform sampler2D gPosition;
uniform sampler2D gNormal;
uniform sampler2D gAlbedo; // diffuse color vector
uniform sampler2D gSpecular;
uniform sampler2D gAmbient;
uniform sampler2D shadowDepth;

struct Light {
    int type;
    vec3 color, position, direction, attenuation;
    vec2 angles;
};
uniform Light lights[64];
uniform int lightCount;
uniform vec3 eye;
uniform int shadowLight;
uniform mat4 lightVP;

float visibility(vec3 worldPosition, float nl) {
    vec4 lightPosition = lightVP * vec4(worldPosition, 1.0);
    vec3 p = 0.5 * (lightPosition.xyz / lightPosition.w) + 0.5;
    if (any(lessThan(p, vec3(0))) || any(greaterThan(p, vec3(1)))) {

        return 1.0;
    }
    vec2 texel = 1.0 / vec2(textureSize(shadowDepth, 0));
    float bias = max(0.00012, 0.0008 * (1.0 - nl));
    float lit = 0.0;
    for (int y = -1; y <= 1; ++y)
        for (int x = -1; x <= 1; ++x)
            lit += step(p.z - bias, texture(shadowDepth, p.xy + vec2(x,y) * texel).r);

    return lit / 9.0;
}

void main() {

    // read from G-buffer
    vec4 pos = texture(gPosition, uv);
    if (pos.a == 0.0) {
        fragColor = vec4(0.0, 0.0, 0.0, 1.0);
        return;
    }
    vec3 worldPosition = pos.xyz;
    vec3 n = normalize(texture(gNormal, uv).xyz);
    vec3 v = normalize(eye - worldPosition);
    vec3 surfaceDiffuse = texture(gAlbedo, uv).rgb;
    vec4 spec = texture(gSpecular, uv);
    vec3 specular = spec.rgb;
    float shininess = spec.a;
    vec3 color = texture(gAmbient, uv).rgb;

    // phong loop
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
        if (i == shadowLight) weight *= visibility(worldPosition, nl);
        color += weight * light.color * (surfaceDiffuse * nl + specular * highlight);
    }
    fragColor = vec4(color, 1);
}
