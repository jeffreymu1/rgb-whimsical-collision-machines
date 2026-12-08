#include "force.h"

Force::Force(glm::vec3 ft, glm::vec3 pt, ForceType type, float t, bool isField) {
    isField_ = isField;
    ft_ = ft;
    pt_ = pt;
    type_ = type;
    t_ = t;
};

glm::vec3 Force::f(float t) {
    if (type_ == ForceType::FORCE_CONSTANT) {
        // turn on constant forces after time step
        if (t > t_) {
            return ft_;
        }
        else{
            return glm::vec3(0);
        }
    }
    else {
        if (abs(t - t_) < 0.001) {
            return ft_;
        }
        else {
            return glm::vec3(0);
        }
    }
}

glm::vec4 Force::pos(float t) {
    if (isField_) {
        return glm::vec4(0.f,0.f,0.f,1.f); //Origin / COM in body space
    }
    else {
        return glm::vec4(pt_,1.f);
    }
}

bool Force::isField() {
    return isField_;
}