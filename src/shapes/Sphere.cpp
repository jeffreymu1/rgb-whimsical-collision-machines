#include "Sphere.h"
#include <algorithm>
#include <glm/gtc/constants.hpp>

void Sphere::updateParams(int param1, int param2) {
    m_vertexData.clear();
    m_param1 = std::max(2, param1);
    m_param2 = std::max(3, param2);
    setVertexData();
}

void Sphere::makeTile(glm::vec3 tL, glm::vec3 tR, glm::vec3 bL,glm::vec3 bR) {
    for (glm::vec3 position : {tL, bL, tR, tR, bL, bR}) {
        insertVec3(m_vertexData, position);
        insertVec3(m_vertexData, glm::normalize(position));
    }
}

void Sphere::makeWedge(float currT, float nextT) {
    const float phiStep = glm::pi<float>() / float(m_param1);
    const auto point = [this, phiStep](int latitude, float theta) {
        if (latitude == 0) return glm::vec3(0.f, m_radius, 0.f);
        if (latitude == m_param1) return glm::vec3(0.f, -m_radius, 0.f);
        const float phi = float(latitude) * phiStep;

        return glm::vec3(m_radius * glm::sin(phi) * glm::cos(theta), m_radius * glm::cos(phi), -m_radius * glm::sin(phi) * glm::sin(theta));
    };
    for (int row = 0; row < m_param1; ++row) makeTile(point(row, currT), point(row, nextT), point(row + 1, currT), point(row + 1, nextT));
}

void Sphere::makeSphere() {
    const float thetaStep = glm::two_pi<float>() / float(m_param2);
    for (int wedge = 0; wedge < m_param2; ++wedge) makeWedge(float(wedge) * thetaStep, float(wedge + 1) * thetaStep);
}

void Sphere::setVertexData() { makeSphere(); }
