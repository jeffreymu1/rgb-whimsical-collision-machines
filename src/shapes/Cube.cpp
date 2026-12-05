#include "Cube.h"
#include <algorithm>

void Cube::updateParams(int param1) {
    m_vertexData.clear();
    m_param1 = std::max(1, param1);
    setVertexData();
}

void Cube::makeTile(glm::vec3 tL, glm::vec3 tR, glm::vec3 bL, glm::vec3 bR) {
    const glm::vec3 normal = glm::normalize(glm::cross(bL - tL, tR - tL));
    for (glm::vec3 position : {tL, bL, tR, tR, bL, bR}) {
        insertVec3(m_vertexData, position);
        insertVec3(m_vertexData, normal);
    }
}

void Cube::makeFace(glm::vec3 tL, glm::vec3 tR,glm::vec3 bL, glm::vec3 bR) {

    const glm::vec3 lS = (bL - tL) / float(m_param1);
    const glm::vec3 rS = (bR - tR) / float(m_param1);

    for (int row = 0; row < m_param1; ++row) {
        const glm::vec3 leftTop = tL + float(row) * lS;
        const glm::vec3 leftBottom = tL + float(row + 1) * lS;
        const glm::vec3 topStep = (tR + float(row) * rS - leftTop) / float(m_param1);
        const glm::vec3 bottomStep = (tR + float(row + 1) * rS - leftBottom)/ float(m_param1);

        for (int col = 0; col < m_param1; ++col) {
            makeTile(leftTop + float(col) * topStep,
                     leftTop + float(col + 1) * topStep,
                     leftBottom + float(col) * bottomStep,
                     leftBottom + float(col + 1) * bottomStep);
        }
    }
}

void Cube::setVertexData() {

    makeFace({-0.5f, 0.5f, 0.5f}, {0.5f, 0.5f, 0.5f},
             {-0.5f, -0.5f, 0.5f}, {0.5f, -0.5f, 0.5f});
    makeFace({0.5f, 0.5f, -0.5f}, {-0.5f, 0.5f, -0.5f},
             {0.5f, -0.5f, -0.5f}, {-0.5f, -0.5f, -0.5f});
    makeFace({0.5f, 0.5f, 0.5f}, {0.5f, 0.5f, -0.5f},
             {0.5f, -0.5f, 0.5f}, {0.5f, -0.5f, -0.5f});
    makeFace({-0.5f, 0.5f, -0.5f}, {-0.5f, 0.5f, 0.5f},
             {-0.5f, -0.5f, -0.5f}, {-0.5f, -0.5f, 0.5f});
    makeFace({-0.5f, 0.5f, -0.5f}, {0.5f, 0.5f, -0.5f},
             {-0.5f, 0.5f, 0.5f}, {0.5f, 0.5f, 0.5f});
    makeFace({-0.5f, -0.5f, 0.5f}, {0.5f, -0.5f, 0.5f},
             {-0.5f, -0.5f, -0.5f}, {0.5f, -0.5f, -0.5f});
}
