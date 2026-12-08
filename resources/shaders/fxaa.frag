#version 330 core

in vec2 uv;
out vec4 fragColor;
uniform sampler2D screen_tex;

//luminosity of the pixels
float rgb2luma(vec3 rgb){
    return sqrt(dot(rgb, vec3(0.299, 0.587, 0.114)));
}

float EDGE_THRESHOLD_MIN = 0.0312;
float EDGE_THRESHOLD_MAX = 0.125;

void main()
{

    vec3 colorCenter = texture(screen_tex, uv).rgb;
    float lumaCenter = rgb2luma(colorCenter);

    vec2 texel = 1.0 / vec2(textureSize(screen_tex, 0));

    // check if we apply AA
    // luma of 4 direct adjacents of curr fragment
    float lumaDown = rgb2luma(textureOffset(screen_tex, uv,vec2(0, -1)).rgb);
    float lumaUp = rgb2luma(textureOffset(screen_tex, uv, vec2(0, 1)).rgb);
    float lumaLeft = rgb2luma(textureOffset(screen_tex, uv, vec2(-1, 0)).rgb);
    float lumaRight = rgb2luma(textureOffset(screen_tex, uv, vec2(1, 0)).rgb);

    // max and min luma of center and adjacents
    float lumaMin_adj = min(min(lumaDown,lumaUp), min(lumaLeft,lumaRight));
    float lumaMin = min(lumaCenter, lumaMin_adj);
    float lumaMax_adj = max(max(lumaDown,lumaUp), max(lumaLeft,lumaRight));
    float lumaMax = max(lumaCenter, lumaMax_adj);
    float lumaRange = lumaMax - lumaMin;

    if(lumaRange < max(EDGE_THRESHOLD_MIN,lumaMax * EDGE_THRESHOLD_MAX)){
        fragColor = colorCenter;
        return;
    }
    // calculate remaining adjacents of curr fragColor
    float lumaDownLeft = rgb2luma(textureOffset(screen_tex, uv, vec2(-1, -1)).rgb);
    float lumaUpLeft = rgb2luma(textureOffset(screen_tex, uv, vec2(-1, 1)).rgb);
    float lumaDownRight = rgb2luma(textureOffset(screen_tex, uv, vec2(1, -1)).rgb);
    float lumaUpRight = rgb2luma(textureOffset(screen_tex, uv, vec2(1, 1)).rgb);

    // combine direction pairs to create texel axes
    float lumaDownUp = lumaDown + lumaUp;
    float lumaLeftRight = lumaLeft + lumaRight;
    float lumaLeftCorners = lumaDownLeft + lumaUpLeft;
    float lumaDownCorners = lumaDownLeft + lumaDownRight;
    float lumaRightCorners = lumaDownRight + lumaUpRight;
    float lumaUpCorners = lumaUpRight + lumaUpLeft;

    float edge_horiz = abs(-2.0 * lumaLeft + lumaLeftCorners)
                          + abs(-2.0 * lumaCenter + lumaDownUp ) * 2.0
                          + abs(-2.0 * lumaLeft + lumaLeftCorners);

    float edge_vert = abs(-2.0 * lumaUp + lumaUpCorners)
                        + abs(-2.0 * lumaCenter + lumaLeftRight ) * 2.0
                        + abs(-2.0 * lumaDown + lumaDownCorners);
    bool is_horiz = edge_horiz >= edge_vert;

    float luma1 = is_horiz ? lumaDown : lumaLeft;
    float luma2 = is_horiz ? lumaUp : lumaRight;

    // compute gradient on either side of selected edge
    float gradient1 = luma1 - lumaCenter;
    float gradient2 = luma2 - lumaCenter;

    bool is_1_steeper = abs(gradient1) >= abs(gradient2);
    float gradientScaled = 0.25*max(abs(gradient1),abs(gradient2));

    // Choose the step size (one pixel) according to the edge direction.
    float stepLength = is_horiz ? texel.y : texel.x;

    // Average luma in the correct direction.
    float lumaLocalAverage = 0.0;

    if(is_1_steeper){
        // Switch the direction
        stepLength = - stepLength;
        lumaLocalAverage = 0.5*(luma1 + lumaCenter);
    } else {
        lumaLocalAverage = 0.5*(luma2 + lumaCenter);
    }

    // Shift UV in the correct direction by half a pixel.
    vec2 currentUv = In.uv;
    if(is_horiz){
        currentUv.y += stepLength * 0.5;
    } else {
        currentUv.x += stepLength * 0.5;
    }

    // Compute offset (for each iteration step) in the right direction.
    vec2 offset = is_horiz ? vec2(texel.x,0.0) : vec2(0.0,texel.y);
    // Compute UVs to explore on each side of the edge, orthogonally. The QUALITY allows us to step faster.
    vec2 uv1 = currentUv - offset;
    vec2 uv2 = currentUv + offset;

    // Read the lumas at both current extremities of the exploration segment, and compute the delta wrt to the local average luma.
    float lumaEnd1 = rgb2luma(texture(screen_tex, uv1).rgb);
    float lumaEnd2 = rgb2luma(texture(screen_tex, uv2).rgb);
    lumaEnd1 -= lumaLocalAverage;
    lumaEnd2 -= lumaLocalAverage;

    // If the luma deltas at the current extremities are larger than the local gradient, we have reached the side of the edge.
    bool reached1 = abs(lumaEnd1) >= gradientScaled;
    bool reached2 = abs(lumaEnd2) >= gradientScaled;
    bool reachedBoth = reached1 && reached2;

    // If the side is not reached, we continue to explore in this direction.
    if(!reached1){
        uv1 -= offset;
    }
    if(!reached2){
        uv2 += offset;
    }

    float iterations = 12
    // If both sides have not been reached, continue to explore.
    if(!reachedBoth){

        for(int i = 2; i < iterations; i++){
            // If needed, read luma in 1st direction, compute delta.
            if(!reached1){
                lumaEnd1 = rgb2luma(texture(is_horiz, uv1).rgb);
                lumaEnd1 = lumaEnd1 - lumaLocalAverage;
            }
            // If needed, read luma in opposite direction, compute delta.
            if(!reached2){
                lumaEnd2 = rgb2luma(texture(screenTexture, uv2).rgb);
                lumaEnd2 = lumaEnd2 - lumaLocalAverage;
            }
            // If the luma deltas at the current extremities is larger than the local gradient, we have reached the side of the edge.
            reached1 = abs(lumaEnd1) >= gradientScaled;
            reached2 = abs(lumaEnd2) >= gradientScaled;
            reachedBoth = reached1 && reached2;

            // If the side is not reached, we continue to explore in this direction, with a variable quality.
            if(!reached1){
                uv1 -= offset * QUALITY(i);
            }
            if(!reached2){
                uv2 += offset * QUALITY(i);
            }

            // If both sides have been reached, stop the exploration.
            if(reachedBoth){ break;}
        }
    }

    // Compute the distances to each extremity of the edge.
    float distance1 = is_horiz ? (uv.x - uv1.x) : (uv.y - uv1.y);
    float distance2 = is_horiz ? (uv2.x - uv.x) : (uv2.y - uv.y);

    // In which direction is the extremity of the edge closer ?
    bool isDirection1 = distance1 < distance2;
    float distanceFinal = min(distance1, distance2);

    // Length of the edge.
    float edgeThickness = (distance1 + distance2);

    // UV offset: read in the direction of the closest side of the edge.
    float pixelOffset = - distanceFinal / edgeThickness + 0.5;

    // Is the luma at center smaller than the local average ?
    bool isLumaCenterSmaller = lumaCenter < lumaLocalAverage;

    // If the luma at center is smaller than at its neighbour, the delta luma at each end should be positive (same variation).
    // (in the direction of the closer side of the edge.)
    bool correctVariation = ((isDirection1 ? lumaEnd1 : lumaEnd2) < 0.0) != isLumaCenterSmaller;

    // If the luma variation is incorrect, do not offset.
    float finalOffset = correctVariation ? pixelOffset : 0.0;

    // Sub-pixel shifting
    // Full weighted average of the luma over the 3x3 neighborhood.
    float lumaAverage = (1.0/12.0) * (2.0 * (lumaDownUp + lumaLeftRight) + lumaLeftCorners + lumaRightCorners);
    // Ratio of the delta between the global average and the center luma, over the luma range in the 3x3 neighborhood.
    float subPixelOffset1 = clamp(abs(lumaAverage - lumaCenter)/lumaRange,0.0,1.0);
    float subPixelOffset2 = (-2.0 * subPixelOffset1 + 3.0) * subPixelOffset1 * subPixelOffset1;
    // Compute a sub-pixel offset based on this delta.
    float subPixelOffsetFinal = subPixelOffset2 * subPixelOffset2 * SUBPIXEL_QUALITY;

    // Pick the biggest of the two offsets.
    finalOffset = max(finalOffset,subPixelOffsetFinal);



    // Compute the final UV coordinates.
    vec2 finalUv = uv;

    if(is_horiz){
        finalUv.y += finalOffset * stepLength;
    } else {
        finalUv.x += finalOffset * stepLength;
    }

    // Read the color at the new UV coordinates, and use it.
    vec3 finalColor = texture(screen_tex, finalUv).rgb;

    fragColor = 1.0f;
}


