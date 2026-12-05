#pragma once

#include "Shape.h"

class Cone : public CappedShape
{
public:
    void updateParams(int param1, int param2);

private:
    void setVertexData();
    void makeSlopeSlice(float currentTheta, float nextTheta);
    void makeWedge(float currentTheta, float nextTheta);
    void makeSlopeTile(glm::vec3 topCurrent, glm::vec3 topNext,glm::vec3 bottomCurrent, glm::vec3 bottomNext, float middleTheta);
    glm::vec3 calcNorm(glm::vec3 point);
};
