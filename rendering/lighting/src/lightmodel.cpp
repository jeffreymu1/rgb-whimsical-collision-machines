#include "lightmodel.h"
#include <cmath>
#include <iostream>

// This file contains the phong function you need to fill in.
// This should be the ONLY file you modify.

// Helper function to convert illumination to RGBA, applying some form of tone-mapping (e.g. clamping) in the process
RGBA toRGBA(const glm::vec4 &illumination) {
    // Task 1
    auto r = std::uint8_t(255 * std::fmin(std::fmax(0,illumination[0]),1));
    auto g = std::uint8_t(255 * std::fmin(std::fmax(0,illumination[1]),1));
    auto b = std::uint8_t(255 * std::fmin(std::fmax(0,illumination[2]),1));
    return RGBA{r, g, b, 255};
}

// Calculates the RGBA of a pixel from intersection infomation and globally-defined coefficients
RGBA phong(glm::vec3  position,
           glm::vec3  normal,
           glm::vec3  directionToCamera,
           Material  &material,
           std::vector<LightInfo> &lights,
           Sampler   &reflectionSampler) {
    // Normalizing directions
    normal            = glm::normalize(normal);
    directionToCamera = glm::normalize(directionToCamera);

    // Output illumination (we can ignore opacity)
    glm::vec4 illumination(0, 0, 0, 1);

    // Task 3: add the ambient term
    glm::vec3 ambient = ka * glm::vec3(material.ambient);
    glm::vec3 diffuse = kd * glm::vec3(material.diffuse);
    glm::vec3 specular = ks * glm::vec3(material.specular);

    glm::vec3 N = glm::normalize(normal);
    glm::vec3 intensity = ambient;

    for (const LightInfo &light : lights) {
        // Task 6: compute the attenuation factor
        float dist = glm::length(light.pos - position);
        float attenuation = std::fmin(1, 1/(c1 + c2*dist + c3*dist*dist));
        // Task 4, task 6: add the diffuse term

        glm::vec3 L = glm::normalize(light.pos - position);
        float multd = std::fmax(glm::dot(N, L), 0);
        intensity += attenuation * diffuse * glm::vec3(light.color) * multd;


        // Task 5, task 6: add the specular term
        glm::vec3 R = -L - 2*glm::dot(-L, N) * N;
        R = glm::normalize(R);
        float mults = std::fmax(glm::dot(R, directionToCamera), 0);

        if (glm::dot(N, L) > 0) {
            intensity += attenuation * specular * glm::vec3(light.color) * std::pow(mults, static_cast<float>(material.shininess));
        }
    }


    // Task 7: uncomment the following lines and correct the reflection term.
    //      The following code uses Sampler::getReflection(glm::vec3 startPosition, glm::vec3 lightDirection)
    //      to get the reflection intensity when "recursively raytracing" in some direction from some position

    illumination = glm::vec4(intensity, 1);
    glm::vec3 reflectedRay = -directionToCamera - 2.f*glm::dot(-directionToCamera, normal)*normal;
    illumination += kr * reflectionSampler.getReflection(position, reflectedRay);

    RGBA returnValue = toRGBA(illumination);
    return returnValue;
}
