#include "Cube.h"
#include <algorithm>

void Cube::updateParams(int param1) {
    m_vertexData = std::vector<float>();
    m_param1 = std::max(1, param1);
    setVertexData();
}

void Cube::makeTile(glm::vec3 topLeft,
                    glm::vec3 topRight,
                    glm::vec3 bottomLeft,
                    glm::vec3 bottomRight) {
    const glm::vec3 normal = glm::normalize(glm::cross(bottomLeft - topLeft, topRight - topLeft));
    for (glm::vec3 position : {topLeft, bottomLeft, topRight, topRight, bottomLeft, bottomRight}) {
        insertVec3(m_vertexData, position);
        insertVec3(m_vertexData, normal);
    }
}

void Cube::makeFace(glm::vec3 topLeft,
                    glm::vec3 topRight,
                    glm::vec3 bottomLeft,
                    glm::vec3 bottomRight) {
    
    const glm::vec3 leftStep = (bottomLeft - topLeft) / float(m_param1);
    const glm::vec3 rightStep = (bottomRight - topRight) / float(m_param1);
    for (int row = 0; row < m_param1; ++row) {
        const glm::vec3 leftTop = topLeft + float(row) * leftStep;
        const glm::vec3 leftBottom = topLeft + float(row + 1) * leftStep;
        const glm::vec3 topStep = (topRight + float(row) * rightStep - leftTop) / float(m_param1);
        const glm::vec3 bottomStep = (topRight + float(row + 1) * rightStep - leftBottom) / float(m_param1);
        for (int col = 0; col < m_param1; ++col) {
            makeTile(leftTop + float(col) * topStep,
                     leftTop + float(col + 1) * topStep,
                     leftBottom + float(col) * bottomStep,
                     leftBottom + float(col + 1) * bottomStep);
        }
    }
}

void Cube::setVertexData() {
    // Front, back, right, left, top, bottom, each viewed from outside.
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

// Inserts a glm::vec3 into a vector of floats.
// This will come in handy if you want to take advantage of vectors to build your shape!
void Cube::insertVec3(std::vector<float> &data, glm::vec3 v) {
    data.push_back(v.x);
    data.push_back(v.y);
    data.push_back(v.z);
}
