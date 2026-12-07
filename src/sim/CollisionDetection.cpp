#include "CollisionDetection.h"

bool isCollidingCubes(RenderShapeData& p1, RenderShapeData& p2) {
    // p1 world space verts
    glm::mat4 p1_nextCTM = p1.dynamics.nextCTM;
    std::vector<glm::vec4> p1WorldVerts {
        p1_nextCTM * glm::vec4(0.5f, 0.5f, 0.5f, 1.f),
        p1_nextCTM * glm::vec4(0.5f, 0.5f, -0.5f, 1.f),
        p1_nextCTM * glm::vec4(0.5f, -0.5f, 0.5f, 1.f),
        p1_nextCTM * glm::vec4(0.5f, -0.5f, -0.5f, 1.f),
        p1_nextCTM * glm::vec4(-0.5f, 0.5f, 0.5f, 1.f),
        p1_nextCTM * glm::vec4(-0.5f, 0.5f, -0.5f, 1.f),
        p1_nextCTM * glm::vec4(-0.5f, -0.5f, 0.5f, 1.f),
        p1_nextCTM * glm::vec4(-0.5f, -0.5f, -0.5f, 1.f),
    };

    // p2 world space verts
    glm::mat4 p2_nextCTM = p2.dynamics.nextCTM;
    std::vector<glm::vec4> p2WorldVerts {
        p2_nextCTM * glm::vec4(0.5f, 0.5f, 0.5f, 1.f),
        p2_nextCTM * glm::vec4(0.5f, 0.5f, -0.5f, 1.f),
        p2_nextCTM * glm::vec4(0.5f, -0.5f, 0.5f, 1.f),
        p2_nextCTM * glm::vec4(0.5f, -0.5f, -0.5f, 1.f),
        p2_nextCTM * glm::vec4(-0.5f, 0.5f, 0.5f, 1.f),
        p2_nextCTM * glm::vec4(-0.5f, 0.5f, -0.5f, 1.f),
        p2_nextCTM * glm::vec4(-0.5f, -0.5f, 0.5f, 1.f),
        p2_nextCTM * glm::vec4(-0.5f, -0.5f, -0.5f, 1.f),
    };

    // Axes
    glm::mat3 p1_Rh = glm::mat3_cast(glm::normalize(p1.dynamics.next_R_quat));
    glm::vec3 a1 = p1_Rh[0];
    glm::vec3 b1 = p1_Rh[1];
    glm::vec3 c1 = p1_Rh[2];

    glm::mat3 p2_Rh = glm::mat3_cast(glm::normalize(p2.dynamics.next_R_quat));
    glm::vec3 a2 = p2_Rh[0];
    glm::vec3 b2 = p2_Rh[1];
    glm::vec3 c2 = p2_Rh[2];

    std::vector<glm::vec3> allAxes {
        a1, b1, c1, a2, b2, c2,
        glm::cross(a1,a2), glm::cross(a1,b2), glm::cross(a1,c2),
        glm::cross(b1,a2), glm::cross(b1,b2), glm::cross(b1,c2),
        glm::cross(c1,a2), glm::cross(c1,b2), glm::cross(c1,c2),
    };

    for (glm::vec3& axis : allAxes) {

        // skip axes that are parallel
        if (glm::length(axis) > 0.f) {
            std::vector<float> projP1Vs;
            for (glm::vec4 v : p1WorldVerts) {
                projP1Vs.push_back(glm::dot(glm::vec3(v), axis));
            }

            float min_P1 = *std::min_element(projP1Vs.begin(), projP1Vs.end());
            float max_P1 = *std::max_element(projP1Vs.begin(), projP1Vs.end());

            std::vector<float> projP2Vs;
            for (glm::vec4 v : p2WorldVerts) {
                projP2Vs.push_back(glm::dot(glm::vec3(v), axis));
            }

            float min_P2 = *std::min_element(projP2Vs.begin(), projP2Vs.end());
            float max_P2 = *std::max_element(projP2Vs.begin(), projP2Vs.end());

            if (!(max_P2 > min_P1 && min_P2 < max_P1)) {
                return false;
            }
        }

    }
    return true;

};

bool isColliding(RenderShapeData& p1, RenderShapeData& p2) {
    // SPHERE - SPHERE COLLISION CHECK
    if (p1.primitive.type == PrimitiveType::PRIMITIVE_SPHERE && p2.primitive.type == PrimitiveType::PRIMITIVE_SPHERE) {
        glm::vec3 x1 = p1.dynamics.next_x;
        glm::vec3 x2 = p2.dynamics.next_x;
        float r1 = p1.scaleTransform[0][0] * 0.5f;
        float r2 = p2.scaleTransform[0][0] * 0.5f;

        // sphere COMs are less than (r1 + r2) distance apart
        if (glm::length(x2-x1) < r1+r2) {
            return true;
        }
        return false;
    }

    // SPHERE - CUBE COLLISION CHECK
    else if (
        p1.primitive.type == PrimitiveType::PRIMITIVE_SPHERE && p2.primitive.type == PrimitiveType::PRIMITIVE_CUBE
        ) {
        // sphere COM
        glm::vec4 sphereCOM = glm::vec4(p1.dynamics.next_x,1.f);
        // sphere radius
        float r1 = p1.scaleTransform[0][0] * 0.5f;
        // sphere COM in cube space
        glm::vec4 sphereCOMcube = p2.dynamics.nextInvCTM * sphereCOM;
        std::vector<glm::vec3> cube_planes{glm::vec3(1,0,0),glm::vec3(0,1,0),glm::vec3(0,0,1),glm::vec3(-1,0,0),glm::vec3(0,-1,0),glm::vec3(0,0,-1)};
        // Find projection of sphere COM onto cube planes by
        // clamping to cube face dimensions
        glm::vec4 projected = glm::vec4(
            std::fmin(std::fmax(sphereCOMcube[0],-0.5f),0.5f),
            std::fmin(std::fmax(sphereCOMcube[1],-0.5f),0.5f),
            std::fmin(std::fmax(sphereCOMcube[2],-0.5f),0.5f),
            1.f
            );
        // Transform point back to world space --> closest point now
        glm::vec4 closestPoint = p2.dynamics.nextCTM * projected;
        // Check if distance from closest point is less than r to sphere COM
        if (glm::length(sphereCOM - closestPoint) < r1) {
            return true;
        }
        return false;
    }

    // CUBE - SPHERE COLLISION CHECK
    // TODO: collapse this with previous check
    else if (
        p1.primitive.type == PrimitiveType::PRIMITIVE_CUBE && p2.primitive.type == PrimitiveType::PRIMITIVE_SPHERE
        ) {
        // sphere COM
        glm::vec4 sphereCOM = glm::vec4(p2.dynamics.next_x,1.f);
        // sphere radius
        float r2 = p2.scaleTransform[0][0] * 0.5f;
        // sphere COM in cube space
        glm::vec4 sphereCOMcube = p1.dynamics.nextInvCTM * sphereCOM;
        glm::vec4 projected = glm::vec4(
            std::fmin(std::fmax(sphereCOMcube[0],-0.5f),0.5f),
            std::fmin(std::fmax(sphereCOMcube[1],-0.5f),0.5f),
            std::fmin(std::fmax(sphereCOMcube[2],-0.5f),0.5f),
            1.f
            );
        // Transform point back to world space -> closest point now
        glm::vec4 closestPoint = p1.dynamics.nextCTM * projected;
        // Check if distance from closest point is less than r to sphere COM
        if (glm::length(sphereCOM - closestPoint) < r2) {
            return true;
        }
        return false;
    }

    // CUBE - CUBE COLLISION CHECK
    else if (p1.primitive.type == PrimitiveType::PRIMITIVE_CUBE && p2.primitive.type == PrimitiveType::PRIMITIVE_CUBE
             ) {
        bool colliding = isCollidingCubes(p1, p2);
        if (colliding) {
            p1.primitive.material.cAmbient = glm::vec4(1.0,1.0,0.0,1.0);
            p2.primitive.material.cAmbient = glm::vec4(1.0,1.0,0.0,1.0);
        }
        else {
            p1.primitive.material.cAmbient = glm::vec4(0.0,0.0,1.0,1.0);
            p2.primitive.material.cAmbient = glm::vec4(0.0,0.0,1.0,1.0);
        }
        return colliding;
    }
}

glm::vec3 getPointVelocity(RenderShapeData& primitive, glm::vec3 point) {
    return primitive.dynamics.v + glm::cross(primitive.dynamics.omega, point - primitive.dynamics.x);
}

glm::vec3 getJ(RenderShapeData& p1, RenderShapeData& p2, glm::vec3 cp1, glm::vec3 cp2, glm::vec3 n) {
    glm::vec3 v1 = getPointVelocity(p1, cp1);
    glm::vec3 v2 = getPointVelocity(p2, cp2);
    glm::vec3 r1 = cp1 - p1.dynamics.x;
    glm::vec3 r2 = cp2 - p2.dynamics.x;
    float v_rel = glm::dot(n, v1-v2);

    // moving away from each other, or stationary
    if (v_rel >= 0) {
        return glm::vec3(0);
    }

    float e = 0.8f;
    float numerator = -(1.f + e) * v_rel;

    // if mass is < 0, flag that it is a stationary object
    // set inverse mass to be 0, meaning infinitely large mass --> immovable
    float inv_mass1 = 1.f/p1.dynamics.mass;
    if (p1.dynamics.mass <= 0) {
        inv_mass1 = 0;
    }
    float inv_mass2 = 1.f/p2.dynamics.mass;
    if (p2.dynamics.mass <= 0) {
        inv_mass2 = 0;
    }

    float term1 = inv_mass1; //1.f/p1.dynamics.mass;
    float term2 = inv_mass2; //1.f/p2.dynamics.mass;
    float term3 = glm::dot(n, glm::cross((p1.dynamics.I_inv * glm::cross(r1,n)),r1));
    float term4 = glm::dot(n, glm::cross((p2.dynamics.I_inv * glm::cross(r2,n)),r2));

    float j = numerator / (term1 + term2 + term3 + term4);
    return j * n;
}


glm::vec3 getClosestPoint(RenderShapeData& p1, RenderShapeData& p2) {
    if (p1.primitive.type == PrimitiveType::PRIMITIVE_SPHERE && p2.primitive.type == PrimitiveType::PRIMITIVE_SPHERE) {
        glm::vec3 x1 = p1.dynamics.x;
        glm::vec3 x2 = p2.dynamics.x;
        float r1 = p1.scaleTransform[0][0] * 0.5f;

        glm::vec3 dirToP2 = glm::normalize(x2 - x1);
        glm::vec3 closestPoint = x1 + r1 * dirToP2;
        return closestPoint;
    }
    else if (
        p1.primitive.type == PrimitiveType::PRIMITIVE_SPHERE && p2.primitive.type == PrimitiveType::PRIMITIVE_CUBE
        ) {
        // sphere COM
        glm::vec4 sphereCOM = glm::vec4(p1.dynamics.next_x,1.f);
        // sphere radius
        float r1 = p1.scaleTransform[0][0] * 0.5f;
        // sphere COM in cube space

        // TODO: check this!!!
        // glm::vec4 sphereCOMcube = p2.inv_ctm * sphereCOM;
        glm::vec4 sphereCOMcube = p2.dynamics.nextInvCTM * sphereCOM;

        // Find projection of sphere COM onto cube planes by
        // clamping to cube face dimensions
        glm::vec4 projected = glm::vec4(
            std::fmin(std::fmax(sphereCOMcube[0],-0.5f),0.5f),
            std::fmin(std::fmax(sphereCOMcube[1],-0.5f),0.5f),
            std::fmin(std::fmax(sphereCOMcube[2],-0.5f),0.5f),
            1.f
            );
        // Transform point back to world space --> closest point now
        glm::vec4 closestPointCube = p2.dynamics.nextCTM * projected; //TODO: nextCTM or CTM?
        glm::vec4 dirToCube = glm::normalize(closestPointCube - sphereCOM);
        glm::vec4 closestPointSphere = sphereCOM + r1*dirToCube;

        return glm::vec3(closestPointSphere);
    }
    else if (
        p1.primitive.type == PrimitiveType::PRIMITIVE_CUBE && p2.primitive.type == PrimitiveType::PRIMITIVE_SPHERE
        ) {
        // sphere COM
        glm::vec4 sphereCOM = glm::vec4(p2.dynamics.next_x,1.f);
        // sphere COM in cube space

        // TODO: check this!!!
        // glm::vec4 sphereCOMcube = p2.inv_ctm * sphereCOM;
        glm::vec4 sphereCOMcube = p1.dynamics.nextInvCTM * sphereCOM;
        // Find projection of sphere COM onto cube planes by
        // clamping to cube face dimensions
        glm::vec4 projected = glm::vec4(
            std::fmin(std::fmax(sphereCOMcube[0],-0.5f),0.5f),
            std::fmin(std::fmax(sphereCOMcube[1],-0.5f),0.5f),
            std::fmin(std::fmax(sphereCOMcube[2],-0.5f),0.5f),
            1.f
            );
        // Transform point back to world space --> closest point now
        glm::vec4 closestPointCube = p1.dynamics.nextCTM * projected; //TODO: nextCTM or CTM?
        return glm::vec3(closestPointCube);
    }
}

glm::vec3 getContactNormalSphere(RenderShapeData& p1, glm::vec3 cp1) {
    glm::vec3 dir = cp1 - p1.dynamics.x;
    return glm::normalize(dir);
}

glm::vec4 getPlaneNormal(float sideLength, glm::vec4 point) {
    float bound = sideLength/2.f;
    float i_eps = 0.001f;
    // x-plane
    if (abs(point[0] - bound) < i_eps) {
        return glm::vec4{1.0f,0.0f,0.0f,0.0f};
    }
    else if (abs(point[0] + bound) < i_eps) {
        // std::cout << "-x?" << std::endl;
        return glm::vec4{-1.0f,0.0f,0.0f,0.0f};
    }

    // y-plane
    else if (abs(point[1] - bound) < i_eps) {
        return glm::vec4{0.0f,1.0f,0.0f,0.0f};
    }
    else if (abs(point[1] + bound) < i_eps) {
        // std::cout << "-y?" << std::endl;
        return glm::vec4{0.0f,-1.0f,0.0f,0.0f};
    }

    // z-plane
    else if (abs(point[2] - bound) < i_eps) {
        return glm::vec4{0.0f,0.0f,1.0f,0.0f};
    }
    else if (abs(point[2] + bound) < i_eps) {
        // std::cout << "-z?" << std::endl;
        return glm::vec4{0.0f,0.0f,-1.0f,0.0f};
    }
    else {
        //TODO: raise an actual error or something
        std::cout << "ISSUES" << std::endl;
        std::cout << glm::to_string(point) << std::endl;
    }
    return glm::vec4{1.f, 1.f, 1.f, 0.f};
}

glm::vec3 getContactNormalPlane(RenderShapeData& p1, glm::vec3 cp1) {
    glm::vec4 cp1Cube = p1.ictm * glm::vec4(cp1, 1.f);
    float sideLength = 1.f; //in cube space
    glm::vec4 cubeNormal = getPlaneNormal(sideLength, cp1Cube);
    glm::vec3 normalWorldSpace = glm::normalize(p1.normalM * glm::vec3(cubeNormal));
    return normalWorldSpace;

}