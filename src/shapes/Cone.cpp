#include "Cone.h"
#include <algorithm>
#include <glm/gtc/constants.hpp>

void Cone::updateParams(int param1, int param2) {
    m_vertexData.clear();
    m_param1 = std::max(1, param1);
    m_param2 = std::max(3, param2);
    setVertexData();
}

glm::vec3 Cone::calcNorm(glm::vec3 point) {
    return glm::normalize(glm::vec3(2.f * point.x, -0.25f * (2.f * point.y - 1.f), 2.f * point.z));
}

void Cone::makeSlopeTile(glm::vec3 tC, glm::vec3 tN, glm::vec3 bC, glm::vec3 bN, float mT) {
    for (glm::vec3 position : {tC, tN, bC, tN, bN, bC}) {
        const glm::vec3 normal = position.y == 0.5f ? glm::normalize(glm::vec3(glm::cos(mT), 0.5f, glm::sin(mT))) : calcNorm(position);
        insertVec3(m_vertexData,position);
        insertVec3(m_vertexData,normal);
    }
}

void Cone::makeSlopeSlice(float currT, float nextT){
    const auto point = [this](float frac, float theta) {
        const float radius = m_radius * frac;
        return glm::vec3(radius * glm::cos(theta), 0.5f - frac, radius * glm::sin(theta));
    };

    for (int row = 0; row < m_param1; ++row) {
        const float top = float(row) / float(m_param1);
        const float bottom = float(row + 1) / float(m_param1);
        makeSlopeTile(point(top, currT), point(top, nextT), point(bottom, currT), point(bottom, nextT), (currT + nextT) * 0.5f);
    }
}

void Cone::makeWedge(float currT, float nextT) {
    makeCapSlice(currT,nextT);
    makeSlopeSlice(currT,nextT);
}

void Cone::setVertexData() {
    const float thetaStep = glm::two_pi<float>() / float(m_param2);
    for (int wedge = 0; wedge < m_param2; ++wedge) makeWedge(float(wedge) * thetaStep, float(wedge + 1) * thetaStep);
}
