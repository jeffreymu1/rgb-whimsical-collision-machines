#pragma once

#include <glm/glm.hpp>
#include <array>

enum class CameraPath { Orbit, Fixed, FollowBall, Bezier };

struct CameraShot {
    glm::vec3 eye;
    glm::vec3 target;
};

CameraShot primitiveOrbit(glm::vec3 eye, glm::vec3 target, double seconds);

glm::vec3 bezierPoint(const std::array<glm::vec3, 4> &points, float t);

float pathFocusHalfWidth(float focusDistance);
