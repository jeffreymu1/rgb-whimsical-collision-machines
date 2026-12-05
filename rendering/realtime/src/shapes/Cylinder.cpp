#include "Cylinder.h"
#include <algorithm>
#include <glm/gtc/constants.hpp>

void Cylinder::updateParams(int param1, int param2) {
    m_vertexData.clear();
    m_param1 = std::max(1, param1);
    m_param2 = std::max(3, param2);
    setVertexData();
}

void Cylinder::setVertexData() {
    float step = glm::two_pi<float>() / m_param2;
    for (int i = 0; i < m_param2; ++i) {
        float a = i * step, b = (i + 1) * step;
        makeCapSlice(a, b, -1);
        makeCapSlice(a, b, 1);
        glm::vec3 left(std::cos(a), 0, std::sin(a)), right(std::cos(b), 0, std::sin(b));
        for (int row = 0; row < m_param1; ++row) {
            float top = .5f - float(row)/m_param1, bottom = .5f - float(row+1)/m_param1;
            
            for (auto [normal, y] : {std::pair{left,top}, {right,top}, {left,bottom}, {right,top}, {right,bottom}, {left,bottom}}) {
                insertVec3(m_vertexData, m_radius * normal + glm::vec3(0,y,0));
                insertVec3(m_vertexData, normal);
            }
        }
    }
}
