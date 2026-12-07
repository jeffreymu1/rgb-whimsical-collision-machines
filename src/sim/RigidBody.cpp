#include "RigidBody.h"

glm::mat3 getIBody(PrimitiveType type, float m, glm::mat4 s) {

    // non uniform scaling not allowed for all except Cube
    if (!(type == PrimitiveType::PRIMITIVE_CUBE)) {
        if (s[0][0] != s[1][1] || s[0][0] != s[2][2]) {
            std::cout << "NOT CUBE: NON UNIFORM SCALING, MOMENT OF INERTIA WILL BE INCORRECT" << std::endl;
            std::cout << glm::to_string(s) << std::endl;
        }
    }

    float uniformScale = s[0][0];
    if (type == PrimitiveType::PRIMITIVE_CONE) {
        float r = uniformScale * 0.5f;
        float h =  uniformScale * 1.f;
        glm::mat3 Ibody = glm::mat3(0);
        Ibody[0][0] = m * (3.f/20.f*r*r + 3.f/80.f*h*h);
        Ibody[1][1] = m * (3.f/20.f*r*r + 3.f/80.f*h*h);
        Ibody[2][2] = 0.3f * m * r * r;
        return Ibody;
    }
    if (type == PrimitiveType::PRIMITIVE_SPHERE) {
        float r = uniformScale * 0.5f;
        return glm::mat3(1) * 2.f/5.f * m * r * r;
    }
    if (type == PrimitiveType::PRIMITIVE_CYLINDER) {
        float r = uniformScale * 0.5f;
        float h =  uniformScale * 1.f;
        glm::mat3 Ibody = glm::mat3(0);
        Ibody[0][0] = 1.f/12.f * m * (3.f*r*r + h*h);
        Ibody[1][1] = 1.f/12.f * m * (3.f*r*r + h*h);
        Ibody[2][2] = 0.5f * m * r * r;
        return Ibody;
    }

    if (type == PrimitiveType::PRIMITIVE_CUBE) {
        float h = s[1][1] * 1.f;
        float w = s[0][0] * 1.f;
        float d = s[2][2] * 1.f;

        glm::mat3 Ibody = glm::mat3(0);
        Ibody[0][0] = 1.f/12.f * m * (d*d + h*h);
        Ibody[1][1] = 1.f/12.f * m * (w*w + d*d);
        Ibody[2][2] = 1.f/12.f * m * (w*w + h*h);
        return Ibody;
    }
}