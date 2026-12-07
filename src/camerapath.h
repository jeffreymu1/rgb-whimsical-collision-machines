#pragma once

#include <glm/glm.hpp>

enum class CameraPath { Orbit, Fixed };

struct CameraShot {
    glm::vec3 eye;
    glm::vec3 target;
};

CameraShot primitiveOrbit(glm::vec3 eye, glm::vec3 target, double seconds);

float pathFocusHalfWidth(float focusDistance);
