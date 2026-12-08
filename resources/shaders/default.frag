#version 330 core
in vec3 worldPosition, worldNormal;
//out vec4 fragColor;
in vec3 localPosition, localNormal;
in vec4 curr_clip_pos, prev_clip_pos;

uniform vec3 ambient, diffuse, specular;
uniform float shininess;
uniform sampler2D materialTexture;
uniform float materialBlend;
uniform vec2 materialRepeat;
uniform int shapeType;


layout (location = 0) out vec4 fragColor;
layout (location = 1) out vec4 gPosition;
layout (location = 2) out vec4 gNormal;
layout (location = 3) out vec4 gAlbedo; // diffuse color vector
layout (location = 4) out vec2 gVelocity; // velocity vector
layout (location = 5) out vec4 gSpecular;
layout (location = 6) out vec4 gAmbient;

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

void main() {
    // texture blend
    vec3 surfaceDiffuse = diffuse;
    if (materialBlend > 0.0) {
        vec2 uv = materialUV() * materialRepeat;
        vec3 texel = texture(materialTexture, vec2(uv.x, 1.0 - uv.y)).rgb;
        surfaceDiffuse = mix(diffuse, texel, materialBlend);
    }
    // set g buffers
    gPosition = vec4(worldPosition, 1.0);
    gNormal = vec4(normalize(worldNormal), 1.0);
    gAlbedo = vec4(surfaceDiffuse, specular.r);
    gSpecular = vec4(specular, shininess);
    gAmbient = vec4(ambient, 1.0);

    // calculate change in position on 2d screen = velocity
    vec2 curr_clip_pos_2d = curr_clip_pos.xy / curr_clip_pos.w;
    vec2 prev_clip_pos_2d = prev_clip_pos.xy / prev_clip_pos.w;
    gVelocity = (curr_clip_pos_2d - prev_clip_pos_2d) * 0.5;
}
