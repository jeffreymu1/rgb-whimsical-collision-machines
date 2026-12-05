#include "intersections.h"
#include <cmath>
#include <algorithm>
#include <vector>

constexpr float eps = 1e-8f;

std::vector<float> solveQuadr(float a, float b, float c) {
    if (std::abs(a) < eps) {
        if (std::abs(b) < eps) return {};
        return {-c/b};
    }

    float discriminant = b*b-4*a*c;
    if (discriminant < 0) return {};

    float root = std::sqrt(discriminant);
    return {(-b-root)/(2*a), (-b+root)/(2*a)};
}

void considerHit(Intersections::ObjectHit &best, float t, const glm::vec3 &normal) {
    if (!std::isfinite(t) || t <= eps || t >=best.t) return;
    best.hit = true;
    best.t = t;
    best.normal = glm::normalize(normal);
}

// CONE
Intersections::ObjectHit Intersections::intersectCone(const Ray &objectRay) {
    ObjectHit best;

    const glm::vec3 &o = objectRay.origin;
    const glm::vec3 &d = objectRay.direction;

    float shiftedY = o.y - 0.5f;

    float a = d.x * d.x + d.z * d.z - 0.25f * d.y * d.y;
    float b = 2 * (o.x * d.x + o.z * d.z) - 0.5f * shiftedY * d.y;
    float c = o.x * o.x + o.z * o.z - 0.25f * shiftedY * shiftedY;

    std::vector<float> roots = solveQuadr(a,b,c);

    //side
    for (float t : roots) {
        glm::vec3 p = o+t*d;

        if (p.y < -0.5f || p.y > 0.5f) continue;

        glm::vec3 normal(2.0f * p.x, -0.5f * (p.y - 0.5f), 2.0f * p.z);

        if (glm::dot(normal, normal) == 0.0f) normal = glm::vec3(0.0f, 1.0f, 0.0f);

        considerHit(best, t, normal);
    }

    //bottom cap
    if (std::abs(d.y) >= eps) {
        float t = (-0.5f - o.y) / d.y;
        glm::vec3 p = o+t*d;

        if (p.x*p.x + p.z*p.z <= 0.25f) considerHit(best, t, glm::vec3(0.0f, -1.0f, 0.0f));
    }

    return best;
}


// CUBE
Intersections::ObjectHit Intersections::intersectCube(const Ray &objectRay) {
    ObjectHit best;

    const glm::vec3 &o = objectRay.origin;
    const glm::vec3 &d = objectRay.direction;

    // x,y,z
    for (int axis = 0; axis<3; ++axis) {
        if (std::abs(d[axis]) < eps) continue; // ray runs parallel to face places

        int other1 = (axis + 1)%3;
        int other2 = (axis + 2)%3;

        for (int sign : {-1,1}) {
            float plane = 0.5f * sign;
            float t = (plane - o[axis]) / d[axis];
            glm::vec3 p = o+t*d;

            if (std::abs(p[other1]) > 0.5f || std::abs(p[other2]) > 0.5f) continue;

            glm::vec3 normal(0.0f);
            normal[axis] = float(sign);

            considerHit(best,t,normal);
        }
    }

    return best;
}


// SPHERE
Intersections::ObjectHit Intersections::intersectSphere(const Ray &objectRay) {
    ObjectHit best;

    const glm::vec3 &o = objectRay.origin;
    const glm::vec3 &d = objectRay.direction;

    float a = glm::dot(d,d);
    float b = 2.0f * glm::dot(o,d);
    float c = glm::dot(o,o) - 0.25f;

    std::vector<float> roots = solveQuadr(a,b,c);

    for (float t : roots) {
        glm::vec3 p = o+t*d;
        considerHit(best, t, p);
    }

    return best;
}


Intersections::ObjectHit Intersections::intersectCylinder(const Ray &objectRay) {
    ObjectHit best;

    const glm::vec3 &o = objectRay.origin;
    const glm::vec3 &d = objectRay.direction;

    float a = d.x * d.x + d.z * d.z;
    float b = 2 * (o.x * d.x + o.z * d.z);
    float c = o.x * o.x + o.z * o.z - 0.25f;

    std::vector<float> roots = solveQuadr(a,b,c);

    //side
    for (float t : roots) {
        glm::vec3 p = o+t*d;

        if (p.y < -0.5f || p.y > 0.5f) continue;
        glm::vec3 normal(p.x, 0, p.z);
        considerHit(best, t, normal);
    }


    //bottom cap
    if (std::abs(d.y) >= eps) {
        for (int sign: {-1,1}) {
            float capY = 0.5f * sign;
            float t = (capY - o.y) / d.y;
            glm::vec3 p = o+t*d;

            if (p.x * p.x + p.z * p.z <= 0.25f) {
                considerHit(best, t, glm::vec3(0.0f, float(sign), 0.0f));
            }
        }
    }

    return best;
}




Intersections::ObjectHit Intersections::intersectPrimitive(const Ray &ray, PrimitiveType type) {
    switch (type) {
    case PrimitiveType::PRIMITIVE_SPHERE:
        return intersectSphere(ray);

    case PrimitiveType::PRIMITIVE_CUBE:
        return intersectCube(ray);

    case PrimitiveType::PRIMITIVE_CYLINDER:
        return intersectCylinder(ray);

    case PrimitiveType::PRIMITIVE_CONE:
        return intersectCone(ray);

    default:
        return ObjectHit{};
    }
}
