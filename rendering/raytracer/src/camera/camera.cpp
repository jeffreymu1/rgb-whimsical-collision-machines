#include <stdexcept>
#include "camera.h"
#include <cmath>

Camera::Camera(
    const SceneCameraData &cameraData, int width, int height):m_data(cameraData), m_width(width), m_height(height) {

    glm::vec3 position = glm::vec3(m_data.pos);
    glm::vec3 look = glm::vec3(m_data.look);
    glm::vec3 up = glm::vec3(m_data.up);

    glm::vec3 w = glm::normalize(-look);
    glm::vec3 u = glm::normalize(glm::cross(up, w));
    glm::vec3 v = glm::normalize(glm::cross(w,u));

    m_iviewMatrix = glm::mat4(
        glm::vec4(u, 0.0f),
        glm::vec4(v, 0.0f),
        glm::vec4(w, 0.0f),
        glm::vec4(position, 1.0f)
    );

    m_viewMatrix = glm::inverse(m_iviewMatrix);
}

Ray Camera::generateRay(float col, float row) const {
    float planeHeight = 2.0f * std::tan(getHeightAngle() / 2.0f);
    float planeWidth = planeHeight * getAspectRatio();

    float x = planeWidth * ((col + 0.5f) / m_width - 0.5f);
    float y = planeHeight * (0.5f - (row + 0.5f) / m_height);

    glm::vec4 cameraDirection(x, y, -1.0f, 0.0f);

    Ray ray;

    ray.origin = glm::vec3(m_iviewMatrix * glm::vec4(0, 0, 0, 1));

    ray.direction = glm::normalize(glm::vec3(m_iviewMatrix * cameraDirection));

    return ray;
}

std::array<glm::vec3, 2> Camera::directionDerivatives(const Ray &ray) const {
    float planeHeight = 2.0f * std::tan(getHeightAngle() / 2.0f);
    glm::vec3 dx = glm::vec3(m_iviewMatrix[0]) * (planeHeight * getAspectRatio() / m_width);
    glm::vec3 dy = -glm::vec3(m_iviewMatrix[1]) * (planeHeight / m_height);
    float inverseLength = glm::dot(ray.direction, -glm::vec3(m_iviewMatrix[2]));
    
    return {(dx - ray.direction * glm::dot(ray.direction, dx)) * inverseLength, (dy - ray.direction * glm::dot(ray.direction, dy)) * inverseLength};
}

Ray Camera::generateDOFRay(const Ray &pinholeRay, float diskX, float diskY) const {
    float focusDistance = getFocalLength();
    float lensRadius = 0.5f * getAperture();

    if (focusDistance <= 0.0f || lensRadius <= 0.0f) return pinholeRay;

    glm::vec3 forward = -glm::vec3(m_iviewMatrix[2]);
    float t = focusDistance / glm::dot(pinholeRay.direction, forward);
    glm::vec3 focusPoint = pinholeRay.origin + t * pinholeRay.direction;

    glm::vec3 lensOrigin = pinholeRay.origin + lensRadius * (diskX * glm::vec3(m_iviewMatrix[0]) + diskY * glm::vec3(m_iviewMatrix[1]));

    return Ray{lensOrigin, glm::normalize(focusPoint - lensOrigin)};
}


glm::mat4 Camera::getViewMatrix() const {

    return m_viewMatrix;
}

float Camera::getAspectRatio() const {
    // Optional TODO: implement the getter or make your own design
    return static_cast<float>(m_width) / m_height;
}

float Camera::getHeightAngle() const {
    // Optional TODO: implement the getter or make your own design
    return m_data.heightAngle;
}

float Camera::getFocalLength() const {
    // Optional TODO: implement the getter or make your own design
    return m_data.focalLength;
}

float Camera::getAperture() const {
    return m_data.aperture;
}
