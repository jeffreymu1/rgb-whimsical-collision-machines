#include "Triangle.h"

void Triangle::updateParams() {
    m_vertexData = std::vector<float>();
    setVertexData();
}

void Triangle::setVertexData() {
    // Counterclockwise when viewed from +z.
    const glm::vec3 normal(0.f, 0.f, 1.f);
    for (glm::vec3 position : {glm::vec3(-0.5f, 0.5f, 0.f), glm::vec3(-0.5f, -0.5f, 0.f), glm::vec3(0.5f, -0.5f, 0.f)}) {
        insertVec3(m_vertexData, position);
        insertVec3(m_vertexData, normal);
    }
}

// Inserts a glm::vec3 into a vector of floats.
// This will come in handy if you want to take advantage of vectors to build your shape!
void Triangle::insertVec3(std::vector<float> &data, glm::vec3 v) {
    data.push_back(v.x);
    data.push_back(v.y);
    data.push_back(v.z);
}
