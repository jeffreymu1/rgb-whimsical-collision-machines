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
in vec3 localPosition, localNormal;
uniform sampler2D materialTexture;
uniform float materialBlend;
uniform vec2 materialRepeat;
uniform int shapeType;

vec2 materialUV() {
    vec3 p = localPosition, n = localNormal;
    if (shapeType == 0) {
        if (abs(n.x) > 0.5) {

            return vec2(-sign(n.x) * p.z, p.y) + 0.5;
        }
        if (abs(n.y) > 0.5) {

            return vec2(p.x, -sign(n.y) * p.z) + 0.5;
        }

        return vec2(sign(n.z) * p.x, p.y) + 0.5;
    }
    if (shapeType != 3 && abs(n.y) > 0.999) {

        return vec2(p.x, -sign(n.y) * p.z) + 0.5;
    }
    const float pi = 3.14159265;
    float u = dot(p.xz, p.xz) < 1e-12 ? 0.5 : 1.0 - atan(p.z, p.x) / (2.0 * pi);
    float v = shapeType == 3 ? asin(clamp(2.0 * p.y, -1.0, 1.0)) / pi : p.y;

    return vec2(u, v + 0.5);
}


uniform sampler2D shadowDepth;
uniform int shadowLight;
in vec4 lightPosition;

float visibility(float nl) {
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
    vec3 n = normalize(worldNormal), v = normalize(eye - worldPosition);
    vec3 surfaceDiffuse = diffuse;
    if (materialBlend > 0.0) {
        vec2 uv = materialUV() * materialRepeat;
        vec3 texel = texture(materialTexture, vec2(uv.x, 1.0 - uv.y)).rgb;
        surfaceDiffuse = mix(diffuse, texel, materialBlend);
    }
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
        if (i == shadowLight) weight *= visibility(nl);
        color += weight * light.color * (surfaceDiffuse * nl + specular * highlight);
    }
    fragColor = vec4(color, 1);
}
