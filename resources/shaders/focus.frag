#version 330 core
uniform sampler2D sceneColor, sceneDepth;
uniform float nearPlane, farPlane, focusDistance, focusHalfWidth;
in vec2 uv;
out vec4 fragColor;

float eyeDepth(vec2 coord) {
    float z = texture(sceneDepth, coord).r;

    return nearPlane * farPlane / (farPlane - z * (farPlane - nearPlane));
}

void main() {
    vec3 sum = texture(sceneColor, uv).rgb;
    float center = eyeDepth(uv);
    vec2 size = vec2(textureSize(sceneColor, 0));
    float defocus = max(abs(center - focusDistance) - focusHalfWidth, 0.0);
    float radius = min(0.009, 0.014 * defocus / center) * size.y;
    // ret the original pixel as it would send zero focus distance
    if (focusDistance <= 0.0 || radius < 0.5) {
        fragColor = vec4(sum, 1.0);

        return;
    }

    float total = 1.0;
    for (int i = 0; i < 24; ++i) {
        float a = float(i) * 2.399963;
        vec2 disk = sqrt((float(i) + 0.5) / 24.0) * vec2(cos(a), sin(a));
        vec2 sampleUV = uv + disk * radius / size;
        float relativeGap = abs(eyeDepth(sampleUV) - center) / center;
        float weight = 1.0 - smoothstep(0.04, 0.20, relativeGap);
        sum += weight * texture(sceneColor, sampleUV).rgb;
        total += weight;
    }
    fragColor = vec4(sum / total, 1.0);
}
