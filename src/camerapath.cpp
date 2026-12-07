#include "camerapath.h"

#include <array>
#include <cmath>

static glm::vec3 spline(glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 d, float t) {

    return b + 0.5f * t * ((c-a) + t * ((2.f*a-5.f*b+4.f*c-d) + t*(3.f*b-a-3.f*c+d)));
}

CameraShot primitiveOrbit(glm::vec3 eye, glm::vec3 target, double seconds) {
    const glm::vec3 d = eye - target;
    const std::array<glm::vec3, 4> offsets{{d, {d.z, d.y, -d.x}, {-d.x, d.y, -d.z}, {-d.z, d.y, d.x}}};
    const double quarter = std::fmod(seconds, 24.0) / 6.0;
    const int i = static_cast<int>(quarter);
    const glm::vec3 offset = spline(offsets[(i+3)%4], offsets[i], offsets[(i+1)%4], offsets[(i+2)%4], float(quarter-i));

    return {target + offset, target};
}

float pathFocusHalfWidth(float focusDistance) {

    return glm::max(0.40f, 0.30f * (focusDistance - 5.f));
}
