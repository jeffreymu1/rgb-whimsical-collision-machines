#include "Shape.h"
#include <cmath>

void CappedShape::makeCapSlice(float currT, float nextT, float normalY) {
    auto point = [normalY](float radius, float theta) {
        return glm::vec3(radius * std::cos(theta), .5f * normalY, -normalY * radius * std::sin(theta));
    };

    for (int ring = 0; ring < m_param1; ++ring) {
        float inner = m_radius * float(ring) / m_param1;
        float outer = m_radius * float(ring + 1) / m_param1;
        auto a = point(inner, currT), b = point(outer, currT);
        auto c = point(inner, nextT), d = point(outer, nextT);
        for (glm::vec3 position : {a, b, c, c, b, d}) {
            insertVec3(m_vertexData, position);
            insertVec3(m_vertexData, {0, normalY, 0});
        }
    }
}
