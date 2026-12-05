#include "Cone.h"
#include <algorithm>
#include <glm/gtc/constants.hpp>

void Cone::updateParams(int param1, int param2) {
    m_vertexData = std::vector<float>();
    m_param1 = std::max(1, param1);
    m_param2 = std::max(3, param2);
    setVertexData();
}

void Cone::makeCapTile(glm::vec3 innerCurrent, glm::vec3 innerNext, glm::vec3 outerCurrent, glm::vec3 outerNext) {
    const glm::vec3 normal(0.f, -1.f, 0.f);
    for (glm::vec3 position : {innerCurrent, outerCurrent, innerNext, innerNext, outerCurrent, outerNext}) {
        insertVec3(m_vertexData, position);
        insertVec3(m_vertexData, normal);
    }
}

glm::vec3 Cone::calcNorm(glm::vec3 point) {
    return glm::normalize(glm::vec3(2.f * point.x, -0.25f * (2.f * point.y - 1.f), 2.f * point.z));
}

void Cone::makeSlopeTile(glm::vec3 topCurrent, glm::vec3 topNext, glm::vec3 bottomCurrent, glm::vec3 bottomNext, float middleTheta) {
    for (glm::vec3 position : {topCurrent, topNext, bottomCurrent, topNext, bottomNext, bottomCurrent}) {
        const glm::vec3 normal = position.y == 0.5f ? glm::normalize(glm::vec3(glm::cos(middleTheta), 0.5f, glm::sin(middleTheta))) : calcNorm(position);
        insertVec3(m_vertexData, position);
        insertVec3(m_vertexData, normal);
    }
}

void Cone::makeCapSlice(float currentTheta, float nextTheta){
    const auto point = [](float radius, float theta) {
        return glm::vec3(radius * glm::cos(theta), -0.5f, radius * glm::sin(theta));
    };
    for (int ring = 0; ring < m_param1; ++ring) {
        const float innerRadius = m_radius * float(ring) / float(m_param1);
        const float outerRadius = m_radius * float(ring + 1) / float(m_param1);
        makeCapTile(point(innerRadius, currentTheta), point(innerRadius, nextTheta), point(outerRadius, currentTheta), point(outerRadius, nextTheta));
    }
}

void Cone::makeSlopeSlice(float currentTheta, float nextTheta){
    const auto point = [this](float fraction, float theta) {
        const float radius = m_radius * fraction;
        return glm::vec3(radius * glm::cos(theta), 0.5f - fraction, radius * glm::sin(theta));
    };

    for (int row = 0; row < m_param1; ++row) {
        const float top = float(row) / float(m_param1);
        const float bottom = float(row + 1) / float(m_param1);
        makeSlopeTile(point(top, currentTheta), point(top, nextTheta), point(bottom, currentTheta), point(bottom, nextTheta), (currentTheta + nextTheta) * 0.5f);
    }
}

void Cone::makeWedge(float currentTheta, float nextTheta) {
    makeCapSlice(currentTheta, nextTheta);
    makeSlopeSlice(currentTheta, nextTheta);
}

void Cone::setVertexData() {
    const float thetaStep = glm::two_pi<float>() / float(m_param2);
    for (int wedge = 0; wedge < m_param2; ++wedge) makeWedge(float(wedge) * thetaStep, float(wedge + 1) * thetaStep);
}

// Inserts a glm::vec3 into a vector of floats.
// This will come in handy if you want to take advantage of vectors to build your shape!
void Cone::insertVec3(std::vector<float> &data, glm::vec3 v) {
    data.push_back(v.x);
    data.push_back(v.y);
    data.push_back(v.z);
}
