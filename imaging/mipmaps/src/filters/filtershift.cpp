#include "canvas2d.h"
#include "filterutils.h"

std::vector<float> createShiftKernel(ShiftDirection shiftDir, int num) {
    std::vector<float> kernel;

    // [Optional] Implement this function that creates a shift kernel
    //            which can shift an image by `num` pixels

    return kernel; // Note: this creates and returns a copy
}

void Canvas2D::filterShift(ShiftDirection shiftDir) {
    // Task 9: Create your shift kernel, depending on shiftDir. Alternatively, you
    //          may implement and call createShiftKernel().
    //
    // Remember:
    // - we're doing convolution, not correlation, and
    // - your kernel must be square, with an odd-numbered side length

    std::vector<float> kernel = {
        0,    0,    0,
        1,    0,    0, // changing the right zero to 1 shifts right instead
        0,    0,    0
    };



    FilterUtils::convolve2D(m_data, m_canvasW, m_canvasH, kernel);
    // Task 10: Using the kernel you made in Task 9 and the Canvas2D's
    //          canvas data, call FilterUtils::convolve2D()
}
