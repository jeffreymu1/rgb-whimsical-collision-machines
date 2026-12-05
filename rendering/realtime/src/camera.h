#pragma once

#include "utils/scenedata.h"
#include <cmath>

inline glm::mat3 rotation(glm::vec3 axis, float angle) {
    axis = glm::normalize(axis);
    glm::mat3 cross(0, axis.z, -axis.y, -axis.z, 0, axis.x, axis.y, -axis.x, 0);
    float c = std::cos(angle);

    return c * glm::mat3(1) + (1 - c) * glm::outerProduct(axis, axis) + std::sin(angle) * cross;
}

inline glm::vec3 cameraRight(const SceneCameraData &camera) {
    return glm::normalize(glm::cross(glm::vec3(camera.look), glm::vec3(camera.up)));
}

inline glm::mat4 viewProjection(const SceneCameraData &camera, float aspect, float nearPlane, float farPlane) {
    glm::vec3 back = glm::normalize(-glm::vec3(camera.look));
    glm::vec3 right = cameraRight(camera);
    glm::mat4 viewToWorld(glm::vec4(right, 0), glm::vec4(glm::cross(back, right), 0), glm::vec4(back, 0), camera.pos);
    float f = 1/ std::tan(camera.heightAngle * .5);
    float depth = nearPlane - farPlane;
    glm::mat4 projection(f/aspect, 0, 0, 0, 0, f, 0, 0, 0, 0, (farPlane+nearPlane)/depth, -1, 0, 0, 2*farPlane*nearPlane/depth, 0);
    return projection * glm::inverse(viewToWorld);
}
