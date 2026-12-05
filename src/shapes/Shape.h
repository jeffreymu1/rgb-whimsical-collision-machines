#pragma once

#include <vector>
#include <glm/glm.hpp>

class Shape {
public:
    const std::vector<float> &generateShape() const { return m_vertexData; }

protected:
    static void insertVec3(std::vector<float> &data, glm::vec3 v) { data.insert(data.end(), {v.x, v.y, v.z}); }
    std::vector<float> m_vertexData;
    int m_param1, m_param2;
    static constexpr float m_radius = .5f;
};

class CappedShape : public Shape {
protected:
    void makeCapSlice(float currentTheta, float nextTheta, float normalY = -1);
};
