#pragma once

#include "Shape.h"

class Sphere : public Shape
{
public:
    void updateParams(int param1, int param2);

private:
    void setVertexData();
    void makeTile(glm::vec3 tL, glm::vec3 tR, glm::vec3 bL, glm::vec3 bR);
    void makeWedge(float currTheta, float nextTheta);
    void makeSphere();
};
