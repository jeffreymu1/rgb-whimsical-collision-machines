#include "camerapath.h"

#include <array>
#include <cmath>

static glm::vec3 spline(glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 d, float t) {

    return b + 0.5f * t * ((c-a) + t * ((2.f*a-5.f*b+4.f*c-d) + t*(3.f*b-a-3.f*c+d)));
}

CameraShot machineTour(double seconds) {
    static constexpr CameraShot overview{{5.3f, 4.8f, 11.7f}, {0.f, 0.52f, 0.f}};
    static constexpr CameraShot marble{{-3.5f, 2.5f, 2.48f}, {-4.394f, 1.62f, -0.3f}};
    static constexpr CameraShot rampExit{{-1.95f, 2.25f, 4.f}, {-0.95f, 0.45f, -0.3f}};
    static constexpr CameraShot dominoes{{-0.72f, 2.1f, 3.65f}, {1.11f, 0.52f, -0.17f}};
    static constexpr CameraShot bell{{3.35f, 1.96f, 3.62f}, {4.58f, 0.88f, 0.22f}};
    static constexpr CameraShot pullback{{2.5f, 5.2f, 9.8f}, {1.35f, 0.7f, 0.05f}};
    static constexpr std::array shots{overview, marble, rampExit, dominoes, bell, pullback};

    constexpr double segmentSeconds = 4.0;
    double frame = std::fmod(seconds / segmentSeconds, double(shots.size()));
    int i = int(frame);
    float t = float(frame - i);
    auto at = [i](int offset) -> const CameraShot & {
        constexpr int count = int(shots.size());

        return shots[(i + offset + count) % count];
    };
    const glm::vec3 eye = spline(at(-1).eye, at(0).eye, at(1).eye, at(2).eye, t);
    const glm::vec3 target = spline(at(-1).target, at(0).target, at(1).target, at(2).target, t);

    return {eye, target};
}

CameraShot primitiveOrbit(glm::vec3 eye, glm::vec3 target, double seconds) {
    const glm::vec3 d = eye - target;
    const std::array<glm::vec3, 4> offsets{{d, {d.z, d.y, -d.x}, {-d.x, d.y, -d.z}, {-d.z, d.y, d.x}}};
    const double quarter = std::fmod(seconds, 24.0) / 6.0;
    const int i = static_cast<int>(quarter);
    const glm::vec3 offset = spline(offsets[(i+3)%4], offsets[i], offsets[(i+1)%4], offsets[(i+2)%4], float(quarter-i));

    return {target + offset, target};
}

float tourFocusHalfWidth(float focusDistance) {

    return glm::max(0.40f, 0.30f * (focusDistance - 5.f));
}
