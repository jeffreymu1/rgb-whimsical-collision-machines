#version 330 core

// Task 16: Create a UV coordinate in variable
in vec2 uv;
// Task 8: Add a sampler2D uniform
uniform sampler2D color_texture; //scene color
uniform sampler2D depth_texture; // scene depth
uniform sampler2D gPosition; //geometry position
uniform sampler2D gNormal; // geometry normal
uniform sampler2D gAlbedo; // geometry albedo and specular
uniform sampler2D gVelocity;
// Task 29: Add a bool on whether or not to filter the texture
uniform bool toggleDepth;
uniform bool togglePos;
uniform bool toggleNorm;
uniform bool toggleAlbedo;
uniform bool toggleSpec;
uniform bool toggleBlur;
uniform float near;
uniform float far;

out vec4 fragColor;

//linearize depth
float linearize(float d) {
    float z = d * 2.0 - 1.0; // convert back to [-1, 1]
    float undo_proj = (2.0 * near * far) / (far + near - z * (far - near)) ; // undo projection matrix
    float lin_d = undo_proj / far; // normalize back to [0, 1] range

    return lin_d;
}

void main()
{
    vec2 tex_coord = vec2(uv);
    if (toggleDepth) {
        float depth = texture(depth_texture, tex_coord).x;
        float lin_d = linearize(depth);
        fragColor = vec4(vec3(lin_d), 1.0);
    }
    else if (togglePos) {
        fragColor = vec4(texture(gPosition, tex_coord).xyz, 1.0);
    }
    else if (toggleNorm) {
        fragColor = vec4(texture(gNormal, tex_coord).xyz, 1.0);
    }
    else if (toggleAlbedo) {
        fragColor = vec4(texture(gAlbedo, tex_coord).rgb, 1.0);
    }
    else if (toggleSpec) {
        fragColor = vec4(vec3(texture(gAlbedo, tex_coord).a), 1.0);
    }
    else if (toggleBlur) {
        //27-3
        // Get the initial color at this pixel
        vec3 color_sum = texture(color_texture, tex_coord).rgb;

        vec2 velocity = texture(gVelocity, tex_coord).xy * 1;
        float maxLen = 0.03;
        float len = length(velocity);
        if (len > maxLen) velocity *= maxLen / len;

        int g_numSamples = 32;
         // create velocity step sizes to increment texture coord
        vec2 v_step = velocity / g_numSamples;
        tex_coord -= v_step;

        for (int i = 1; i < g_numSamples; i++, tex_coord -= v_step) {

            // Sample the color buffer along the velocity vector.
            vec3 curr_color = texture(color_texture, clamp(tex_coord, 0.0, 1.0)).rgb;
            // Add the current color to our color sum.
            color_sum += curr_color;
        }
        // Average all of the samples to get the final blur color.
        vec3 finalColor = color_sum / float(g_numSamples);

        fragColor = vec4(finalColor, 1.0);
    }

    else {
        fragColor = texture(color_texture, tex_coord);
        // debug velocity
        //vec2 v = texture(gVelocity, tex_coord).xy;
        //fragColor = vec4(v * 20, 0.0, 1.0);
    }
}


