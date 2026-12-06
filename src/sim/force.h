#ifndef FORCE_H
#define FORCE_H

#include <glm/glm.hpp>
#include <chrono>
#include <iostream>
#include <glm/gtx/string_cast.hpp>
#include <glm/mat4x4.hpp>

// #include "shapes/RigidBody.h"

enum class ForceType {
    FORCE_CONSTANT,
    FORCE_IMPULSE
};

class Force {
public:
    Force(glm::vec3 ft, glm::vec3 pt, ForceType type, float t, bool isField);

    glm::vec3 f(float t);
    glm::vec4 pos(float t);
    bool isField();

private:
    bool isField_;
    float t_;
    glm::vec3 ft_;
    glm::vec3 pt_;
    ForceType type_;

};
#endif // FORCE_H
