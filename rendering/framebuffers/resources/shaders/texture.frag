#version 330 core

// Task 16: Create a UV coordinate in variable
in vec2 texCoord;
// Task 8: Add a sampler2D uniform
uniform sampler2D tex;
// Task 29: Add a bool on whether or not to filter the texture
uniform bool invert;
out vec4 fragColor;

void main() {
    // Task 17: Set fragColor using the sampler2D at the UV coordinate
    fragColor = texture(tex, texCoord);
    // Task 33: Invert fragColor's r, g, and b color channels if your bool is true
    if (invert)
        fragColor.rgb = 1.0 - fragColor.rgb;
}
