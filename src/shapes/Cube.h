#pragma once

#include "Shape.h"

class Cube : public Shape
{
public:
    void updateParams(int param1);

private:
    void setVertexData();
    void makeTile(glm::vec3 tL, glm::vec3 tR, glm::vec3 bL, glm::vec3 bR);

    void makeFace(glm::vec3 tL, glm::vec3 tR, glm::vec3 bL, glm::vec3 bR);
};
