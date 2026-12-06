#ifndef COLLISIONDETECTION_H
#define COLLISIONDETECTION_H

#include "utils/sceneparser.h"

struct Contact {
    RenderShapeData* a;
    RenderShapeData* b;
};

bool isCollidingCubes(RenderShapeData& p1, RenderShapeData& p2);
bool isColliding(RenderShapeData& p1, RenderShapeData& p2);

glm::vec3 getPointVelocity(RenderShapeData& primitive, glm::vec3 point);

glm::vec3 getClosestPoint(RenderShapeData& p1, RenderShapeData& p2);

glm::vec3 getContactNormalSphere(RenderShapeData& p1, glm::vec3 cp1);
glm::vec4 getPlaneNormal(float sideLength, glm::vec4 point);
glm::vec3 getContactNormalPlane(RenderShapeData& p1, glm::vec3 cp1);


glm::vec3 getJ(RenderShapeData& p1, RenderShapeData& p2, glm::vec3 cp1, glm::vec3 cp2, glm::vec3 n);

#endif // COLLISIONDETECTION_H
