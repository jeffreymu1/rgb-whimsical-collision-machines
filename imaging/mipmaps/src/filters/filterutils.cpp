#include "filterutils.h"
#include <algorithm>
#include <cstring>
#include <cstdint>
#include <cstdlib>
#include <cmath>
#include <vector>

namespace FilterUtils {

inline std::uint8_t floatToUint8(float x) {
    return round(x * 255.f);
}

// getPixelRepeated(), getPixelReflected(), and getPixelWrapped() all
// have the same input arguments:
//
// data   - the image's data
// width  - the image's width
// height - the image's height
// x      - the x coordinate of the pixel you're attempting to access
// y      - the y coordinate of the pixel you're attempting to access

// Repeats the pixel on the edge of the image such that A,B,C,D looks like ...A,A,A,B,C,D,D,D...
RGBA getPixelRepeated(std::vector<RGBA> &data, int width, int height, int x, int y) {
    int newX = (x < 0) ? 0 : std::min(x, width  - 1);
    int newY = (y < 0) ? 0 : std::min(y, height - 1);
    return data[width * newY + newX];
}

// Flips the edge of the image such that A,B,C,D looks like ...C,B,A,B,C,D,C,B...
RGBA getPixelReflected(std::vector<RGBA> &data, int width, int height, int x, int y) {
    // Task 5: implement this function

    return RGBA{0, 0, 0, 255};
}

// Wraps the image such that A,B,C,D looks like ...C,D,A,B,C,D,A,B...
RGBA getPixelWrapped(std::vector<RGBA> &data, int width, int height, int x, int y) {
    int newX = (x < 0) ? x + width  : x % width;
    int newY = (y < 0) ? y + height : y % height;
    return data[width * newY + newX];
}

// Assumes the input kernel is square, and has an odd-numbered side length
void convolve2D(std::vector<RGBA> &data, int width, int height, const std::vector<float> &kernel) {
    // Task 2: initialize a vector, called `result`, to temporarily store your output image data
    std::vector<RGBA> result(width*height);

    // Task 3: obtain the kernel's dimensions
    int kernel_dim = static_cast<int>(std::sqrt(kernel.size()));
    int radius = kernel_dim / 2;

    for (int r = 0; r < height; r++) {
        for (int c = 0; c < width; c++) {
            size_t centerIndex = r * width + c;

            // Task 4:
            // 1. Initialize redAcc, greenAcc, and blueAcc float variables
            float redAcc = 0;
            float greenAcc = 0;
            float blueAcc = 0;

            // 2. Iterate over the kernel using its dimensions from Task 3.
            for (int kr = 0; kr < kernel_dim; ++kr) {
                for (int kc = 0; kc < kernel_dim; ++kc) {
                    int flipped_row = kernel_dim - 1 - kr;
                    int flipped_col = kernel_dim - 1 - kc;
                    float weight = kernel[flipped_row * kernel_dim + flipped_col];

                    int pX = c + kc - radius;
                    int pY = r + kr - radius;
                    RGBA pixel = getPixelRepeated(data, width, height, pX, pY);

                    redAcc += weight * pixel.r;
                    greenAcc += weight * pixel.g;
                    blueAcc += weight * pixel.b;
                }
            }
            //    - Get the value, called `weight`, of the kernel at some position.
            //      - Remember that we're doing convolution, so we must "flip" the
            //        given kernel. How can you do that through (clever) indexing?
            //    - Get the value, called `pixel`, of the corresponding pixel in the canvas.
            // 3. Accumulate `weight * pixel` for each channel in redAcc, greenAcc, and blueAcc accordingly

            // Task 6: Update buffer with the new RGBA pixel value created from
            //          redAcc, greenAcc, and blueAcc

            result[centerIndex] = RGBA{
                static_cast<std::uint8_t>(std::clamp(std::round(redAcc), 0.0f, 255.0f)),
                static_cast<std::uint8_t>(std::clamp(std::round(greenAcc), 0.0f, 255.0f)),
                static_cast<std::uint8_t>(std::clamp(std::round(blueAcc), 0.0f, 255.0f)),
                data[centerIndex].a
            };
        }
    }

    // Task 7: Copy the RGBA data from `result` (Task 2) to `data`
    data = result;
}

}
