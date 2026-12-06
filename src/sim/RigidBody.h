#ifndef RIGIDBODY_H
#define RIGIDBODY_H

#include <glm/glm.hpp>
#include "sim/force.h"
#include "utils/scenedata.h"

struct RigidBody {
    float mass;
    glm::mat3 Ibody;
    glm::mat3 Ibody_inv;

    glm::vec3 x;
    glm::quat R_quat;
    glm::vec3 P;
    glm::vec3 L;

    // Cache for collision detection
    glm::vec3 next_x;
    glm::quat next_R_quat;
    glm::vec3 next_P;
    glm::vec3 next_L;
    glm::mat4 nextCTM;
    glm::mat4 nextInvCTM;

    glm::mat3 I_inv;
    glm::mat3 R;
    glm::vec3 v;
    glm::vec3 omega;

    glm::vec3 force;
    glm::vec3 torque;

    std::vector<Force> allForces;

};

glm::mat3 getIBody(PrimitiveType type, float mass, glm::mat4 scale);

#endif // RIGIDBODY_H
