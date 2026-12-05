#pragma once

#include <glm/glm.hpp>

enum class CameraPath { Machine, Orbit, Fixed };

struct CameraShot {
    glm::vec3 eye;
    glm::vec3 target;
};

CameraShot machineTour(double seconds);

CameraShot primitiveOrbit(glm::vec3 eye, glm::vec3 target, double seconds);

float tourFocusHalfWidth(float focusDistance);
