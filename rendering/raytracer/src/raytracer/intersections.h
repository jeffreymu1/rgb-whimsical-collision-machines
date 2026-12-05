#ifndef INTERSECTIONS_H
#define INTERSECTIONS_H

#include "raytracer/ray.h"
#include "utils/scenedata.h"
#include <limits>

// intersect one shape in obj space

namespace Intersections {

struct ObjectHit {
    bool hit = false;
    float t = std::numeric_limits<float>::infinity();
    glm::vec3 normal{0.0f}; //obj space outward normal
};

ObjectHit intersectSphere(const Ray &objectRay);
ObjectHit intersectCube(const Ray &objectRay);
ObjectHit intersectCone(const Ray &objectRay);
ObjectHit intersectCylinder(const Ray &objectRay);

ObjectHit intersectPrimitive(const Ray &objectRay, PrimitiveType type);
}

#endif // INTERSECTIONS_H

