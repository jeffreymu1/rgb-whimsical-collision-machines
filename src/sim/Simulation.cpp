#include "simulation.h"

void compute_force_torque_per_body(RenderShapeData& p, float t) {
    RigidBody& rb = p.dynamics;
    glm::vec3 totalForce = glm::vec3(0);
    glm::vec3 totalTorque = glm::vec3(0);

    // flag for rigid body is fixed
    if (rb.mass <= 0) {
        rb.force = totalForce;
        rb.torque = totalTorque;
        return;
    }

    // Add all forces on the primitve
    for (auto& force : rb.allForces) {
        totalForce = totalForce + force.f(t);
        glm::vec3 r = glm::vec3(p.ctm * force.pos(t)) - rb.x;
        totalTorque = totalTorque + glm::cross(r, force.f(t));
    }
    rb.force = totalForce;
    rb.torque = totalTorque;
};

void derive_ddt_per_body(RigidBody& rb) {
    rb.v = rb.P / rb.mass;

    //Using quaternions
    rb.R = glm::mat3_cast(glm::normalize(rb.R_quat));

    rb.I_inv = rb.R * rb.Ibody_inv * glm::transpose(rb.R);
    rb.omega = rb.I_inv * rb.L;
};

void ode_per_body(RenderShapeData& p, double t_0, float h) {
    RigidBody& rb = p.dynamics;
    glm::vec3 x = rb.x;

    // Calculate state variables at next time step
    glm::vec3 x_h = x + h * rb.v;
    glm::quat q_h = rb.R_quat + h * 0.5f * glm::quat(0.0f, rb.omega) * rb.R_quat;
    // glm::mat3 R_h = glm::mat3_cast(glm::normalize(q_h));
    glm::vec3 P_h = rb.P + h * rb.force;
    glm::vec3 L_h = rb.L + h * rb.torque;

    rb.next_x = x_h;
    rb.next_R_quat = q_h;
    rb.next_P = P_h;
    rb.next_L = L_h;

    // Calculate corresponding next CTM and invCTM
    glm::mat4 translate = glm::mat4(1);
    translate[3][0] = rb.next_x[0];
    translate[3][1] = rb.next_x[1];
    translate[3][2] = rb.next_x[2];

    glm::mat3 R_h = glm::mat3_cast(glm::normalize(rb.next_R_quat));
    glm::mat4 rotate = glm::mat4(R_h);
    p.dynamics.nextCTM = translate * rotate * p.scaleTransform;
    // p.dynamics.nextInvCTM = glm::inverse(p.ctm);
    p.dynamics.nextInvCTM = glm::inverse(p.dynamics.nextCTM);
};

void updateFromODE(RenderShapeData& p) {
    RigidBody& rb = p.dynamics;

    //TODO: used cached values instead?

    // Update CTM and invCTM
    glm::mat4 translate = glm::mat4(1);
    translate[3][0] = rb.next_x[0];
    translate[3][1] = rb.next_x[1];
    translate[3][2] = rb.next_x[2];

    glm::mat3 R_h = glm::mat3_cast(glm::normalize(rb.next_R_quat));
    glm::mat4 rotate = glm::mat4(R_h);
    p.ctm = translate * rotate * p.scaleTransform;
    p.ictm = glm::inverse(p.ctm);
    p.normalM = glm::mat3(glm::transpose(p.ictm)); // CHECK THIS!!!!

    // Update variables
    rb.x = rb.next_x;
    rb.R_quat = glm::normalize(rb.next_R_quat);
    rb.P = rb.next_P;
    rb.L = rb.next_L;

    // Clear forces and torques
    rb.force = glm::vec3(0);
    rb.torque = glm::vec3(0);
}

std::vector<Contact> checkForCollisions(std::vector<RenderShapeData>& primitives) {
    std::vector<Contact> collisions{};
    for (int i = 0; i < primitives.size(); i++) {
        for (int j = i + 1; j < primitives.size(); j++) {
            RenderShapeData& p = primitives.at(i);
            RenderShapeData& m = primitives.at(j);
            // Don't add collisions between immoveable objects
            if (p.dynamics.mass <= 0 && m.dynamics.mass <=0) {
                continue;
            }
            // Don't add collisions between box-box
            else if (p.primitive.type == PrimitiveType::PRIMITIVE_CUBE && m.primitive.type == PrimitiveType::PRIMITIVE_CUBE) {
                continue;
            }
            // ignore cylinders for collisions
            else if (p.primitive.type == PrimitiveType::PRIMITIVE_CYLINDER || m.primitive.type == PrimitiveType::PRIMITIVE_CYLINDER) {
                continue;
            }
            // ignore cones for collisions
            else if (p.primitive.type == PrimitiveType::PRIMITIVE_CONE || m.primitive.type == PrimitiveType::PRIMITIVE_CONE) {
                continue;
            }
            else if (isColliding(p, m)) {
                collisions.push_back(Contact{&p, &m});
            }
        }
    }
    // std::cout << "LENGTH COLLISIONS: " << collisions.size() << std::endl;
    return collisions;
}

void stepSolver(std::vector<RenderShapeData>& primitives, float simT, int stepsPerSecond) {

    // Time step
    for (int i = 0; i < primitives.size(); i++) {
        RenderShapeData& p = primitives.at(i);
        compute_force_torque_per_body(p, simT);
        derive_ddt_per_body(p.dynamics);
        ode_per_body(p, simT, 1.f/float(stepsPerSecond));
    }

    // Check collisions
    std::vector<Contact> collisions = checkForCollisions(primitives);

    // Add impulses
    for (Contact c : collisions) {
        RenderShapeData& p1 = *c.a;
        RenderShapeData& p2 = *c.b;

        glm::vec3 cp1 = getClosestPoint(p1, p2);
        glm::vec3 cp2 = getClosestPoint(p2, p1);
        glm::vec3 n;
        glm::vec3 impulseForce;

        if ( p1.primitive.type == PrimitiveType::PRIMITIVE_SPHERE && p2.primitive.type == PrimitiveType::PRIMITIVE_SPHERE) {
            n = getContactNormalSphere(p2, cp2);
            impulseForce = getJ(p1, p2, cp1, cp2, n);
        }
        else if (p1.primitive.type == PrimitiveType::PRIMITIVE_SPHERE && p2.primitive.type == PrimitiveType::PRIMITIVE_CUBE) {
            n = getContactNormalSphere(p1, cp1);
            impulseForce = -getJ(p2, p1, cp2, cp1, n);
        }
        else if (p2.primitive.type == PrimitiveType::PRIMITIVE_SPHERE && p1.primitive.type == PrimitiveType::PRIMITIVE_CUBE) {
            n = getContactNormalSphere(p2, cp2);
            impulseForce = getJ(p1, p2, cp1, cp2, n);
        }
        // collision boolean
        float dv = 0.0f;
        if (p1.dynamics.mass > 0) dv = std::max(dv, glm::length(impulseForce) / p1.dynamics.mass);
        if (p2.dynamics.mass > 0) dv = std::max(dv, glm::length(impulseForce) / p2.dynamics.mass);
        //std::cout << "dv: " << dv << std::endl;
        if (dv > 1.5f) {
            g_hitThisStep = true;
        }


        // Add impulse to p1
        if (p1.dynamics.mass > 0) {
            p1.dynamics.P = p1.dynamics.P + impulseForce;
            p1.dynamics.L = p1.dynamics.L + glm::cross(cp1 - p1.dynamics.x, impulseForce);
        }


        // Add impulse to p2
        if (p2.dynamics.mass > 0) {
            p2.dynamics.P = p2.dynamics.P - impulseForce;
            p2.dynamics.L = p2.dynamics.L - glm::cross(cp2 - p2.dynamics.x, impulseForce);
        }
    }

    // Time step with resolved collisions
    for (int i = 0; i < primitives.size(); i++) {
        RenderShapeData& p = primitives.at(i);
        derive_ddt_per_body(p.dynamics);
        ode_per_body(p, simT, 1.f/float(stepsPerSecond));
        updateFromODE(p);
    }
}