#include "raytracer.h"
#include "raytracescene.h"
#include "intersections.h"
#include <algorithm>
#include <cstdint>
#include <cmath>
#include <iostream>
#include <numbers>
#include <random>

constexpr float rayOffset = 1e-4f;
constexpr float pi = std::numbers::pi_v<float>;

//construct
RayTracer::RayTracer(Config config) : m_config(config) {}


RGBA toRGBA(const glm::vec3 &color) {
    auto toByte = [](float channel) -> std::uint8_t {return static_cast<std::uint8_t>(std::clamp(channel, 0.0f, 1.0f) * 255.0f);};
    return RGBA{
        toByte(color.r),
        toByte(color.g),
        toByte(color.b),
        255
    };
}

RGBA normalToRGBA(const glm::vec3 &normal) {
    return toRGBA((normal + glm::vec3(1.0f)) * 0.5f);
}

//illuminate
glm::vec3 reflected(const glm::vec3 &incoming, const glm::vec3 &normal) {
    return incoming - 2.0f * glm::dot(incoming, normal) * normal;
}

glm::vec2 textureUV(PrimitiveType type, const glm::vec3 &p, const glm::vec3 &n) {
    //CUBE
    if (type == PrimitiveType::PRIMITIVE_CUBE) {
        if (n.x > 0.5f) return {0.5f - p.z, p.y + 0.5f};
        if (n.x < -0.5f) return {p.z + 0.5f, p.y + 0.5f};
        if (n.y > 0.5f) return {p.x + 0.5f, 0.5f - p.z};
        if (n.y < -0.5f) return {p.x + 0.5f, p.z + 0.5f};
        if (n.z > 0.5f) return {p.x + 0.5f, p.y + 0.5f};
        if (n.z < -0.f) return {0.5f - p.x, p.y + 0.5f};
    }

    //CYLINDER + CONE caps

    if (type == PrimitiveType::PRIMITIVE_CYLINDER || type == PrimitiveType::PRIMITIVE_CONE) {
        if (n.y == 1.0f) return {p.x + 0.5f, 0.5f - p.z};
        if (n.y == -1.0f) return {p.x + 0.5f, p.z + 0.5f};
    }


    // SPHERE
    float theta = std::atan2(p.z, p.x);
    float u = theta < 0.0f ? -theta/(2.0f * pi) : 1.0f - theta / (2.0f * pi);

    if (type == PrimitiveType::PRIMITIVE_SPHERE) {
        float v = std::asin(std::clamp(2.0f * p.y, -1.0f, 1.0f)) / pi+0.5f;

        if (p.x * p.x + p.z * p.z < 1e-12f) u = 0.5f;

        return {u, v};
    }

    return {u, p.y + 0.5f};
}


RayTracer::SceneHit RayTracer::findClosestHit(const Ray &worldRay,const RayTraceScene &scene) const {
    if (m_config.enableAcceleration) {
        BVH::Hit hit = scene.getBVH().intersect(worldRay, scene.getShapes());

        SceneHit result;

        if (hit.shapeIndex != -1) {
            const RenderShapeData &shape = scene.getShapes()[hit.shapeIndex];

            result.hit = true;
            result.t = hit.objectHit.t;
            result.shape = &shape;
            result.objectNormal = hit.objectHit.normal;
            result.objectPoint = glm::vec3(shape.ictm * glm::vec4(worldRay.origin + result.t * worldRay.direction,1.0f));
            result.worldNormal = glm::normalize(shape.normalM * hit.objectHit.normal);
        }

        return result;
    }


    SceneHit closest;

    for (const RenderShapeData &shape : scene.getShapes()) {
        Ray objectRay;

        objectRay.origin = glm::vec3(shape.ictm * glm::vec4(worldRay.origin, 1.0f));
        objectRay.direction = glm::vec3(shape.ictm * glm::vec4(worldRay.direction, 0.0f));

        Intersections::ObjectHit hit = Intersections::intersectPrimitive(objectRay, shape.primitive.type);

        if (!hit.hit || hit.t >= closest.t) continue;

        closest.hit = true;
        closest.t = hit.t;
        closest.shape = &shape;
        closest.objectPoint = objectRay.origin + hit.t * objectRay.direction;
        closest.objectNormal =hit.normal;

        closest.worldNormal = glm::normalize(shape.normalM * hit.normal);
    }

    return closest;
}


glm::mat2 RayTracer::textureDerivatives(const Ray &ray, const SceneHit &hit, const RayTraceScene &scene) const {
    
    const glm::vec3 &p = hit.objectPoint;
    const glm::vec3 &n = hit.objectNormal;
    PrimitiveType type = hit.shape->primitive.type;
    glm::vec3 du(0.0f), dv(0.0f);

    if (type == PrimitiveType::PRIMITIVE_CUBE) {
        if (std::abs(n.x) > 0.5f) {
            du.z = -n.x;
            dv.y = 1.0f;
        } else if (std::abs(n.y) > 0.5f) {
            du.x = 1.0f;
            dv.z = -n.y;
        } else {
            du.x = n.z;
            dv.y = 1.0f;
        }

    } else if ((type == PrimitiveType::PRIMITIVE_CYLINDER || type == PrimitiveType::PRIMITIVE_CONE) && std::abs(n.y) == 1.0f) {
        du.x = 1.0f;
        dv.z = -n.y;
    } else {
        float radiusSquared = std::max(p.x * p.x + p.z * p.z, 1e-12f);
        du = glm::vec3(p.z, 0.0f, -p.x) / (2.0f * pi * radiusSquared);
        dv.y = type == PrimitiveType::PRIMITIVE_SPHERE ? 2.0f / (pi * std::sqrt(std::max(1.0f - 4.0f * p.y * p.y, 1e-12f))) : 1.0f;
    }

    glm::mat2 result(0.0f);
    auto directions = scene.getCamera().directionDerivatives(ray);
    for (int axis = 0; axis < 2; ++axis) {
        glm::vec3 dp = hit.t * directions[axis];
        float denominator = glm::dot(hit.worldNormal, ray.direction);
        
        if (std::abs(denominator) < 1e-12f) denominator = std::copysign(1e-12f, denominator);
        
        dp -= ray.direction * (glm::dot(hit.worldNormal, dp)/denominator);
        dp = glm::mat3(hit.shape->ictm) * dp;
        result[axis] = glm::vec2(glm::dot(du, dp), glm::dot(dv, dp));
    }

    return result;
}


glm::vec3 RayTracer::diffuseColor(const SceneHit &hit, const RayTraceScene &scene, const glm::mat2 &footprint) const {
    const SceneMaterial &material = hit.shape->primitive.material;

    glm::vec3 diffuse =scene.getGlobalData().kd * glm::vec3(material.cDiffuse);

    if (!m_config.enableTextureMap || !material.textureMap.isUsed) return diffuse;

    const Texture *texture = scene.getTexture(material.textureMap.filename);
    if (!texture || texture->isNull()) return diffuse;

    glm::vec2 uv = textureUV(hit.shape->primitive.type, hit.objectPoint, hit.objectNormal);

    glm::vec2 repeat(material.textureMap.repeatU, material.textureMap.repeatV);
    float level = 0.0f;
    if (m_config.enableMipMapping) {
        glm::vec2 texels = repeat * glm::vec2(texture->width(), texture->height());
        float size = std::max(glm::length(footprint[0] * texels), glm::length(footprint[1] * texels));
        level = std::log2(std::max(size, 1.0f));
    }

    //FLAG
    glm::vec3 textureColor = texture->sample(uv * repeat, m_config.textureFilterType, level, m_config.mipDebugColors);

    float blend = std::clamp(material.blend, 0.0f, 1.0f);

    // kd is already included in diffuse
    return (1.0f - blend) * diffuse + blend * textureColor;
}


glm::vec3 RayTracer::traceRay(const Ray &ray, const RayTraceScene &scene, int depth, glm::mat2 footprint) const {
    SceneHit hit = findClosestHit(ray, scene);

    if (!hit.hit) return glm::vec3(0.0f);

    const SceneMaterial &material = hit.shape->primitive.material;
    const SceneGlobalData &global = scene.getGlobalData();

    glm::vec3 point = ray.origin + hit.t * ray.direction;
    glm::vec3 normal = hit.worldNormal;

    if (glm::dot(normal, ray.direction) > 0.0f) normal = -normal;
    glm::vec3 view = glm::normalize(-ray.direction);

    if (m_config.enableMipMapping && depth == 0) footprint = textureDerivatives(ray, hit, scene);
    glm::vec3 diffuse = diffuseColor(hit, scene, footprint);
    glm::vec3 specular = global.ks * glm::vec3(material.cSpecular);
    glm::vec3 color = global.ka * glm::vec3(material.cAmbient);

    for (const SceneLightData &light : scene.getLights()) {
        glm::vec3 toLight;
        float attenuation = 1.0f;
        bool directional = light.type == LightType::LIGHT_DIRECTIONAL;

        if (directional) {
            glm::vec3 direction(light.dir);
            // do a check if its a problem
            if (glm::dot(direction, direction) == 0.0f) continue;
            toLight = glm::normalize(-direction);

        } else {
            glm::vec3 difference = glm::vec3(light.pos) - point;
            float distance = glm::length(difference);
            if (distance == 0.0f) continue;
            toLight = difference / distance;

            float denominator = light.function.x + light.function.y * distance + light.function.z * distance * distance;

            attenuation = denominator > 0.0f ? std::min(1.0f, 1.0f / denominator) : 1.0f;

            if (light.type == LightType::LIGHT_SPOT) {
                glm::vec3 direction(light.dir);

                if (glm::dot(direction, direction) == 0.0f) continue;

                float cosine = glm::dot(glm::normalize(direction), -toLight);
                float angle = std::acos(std::clamp(cosine, -1.0f, 1.0f));

                if (angle > light.angle) continue;

                float innerAngle = light.angle - light.penumbra;

                if (light.penumbra > 0.0f && angle > innerAngle) {
                    float t = (angle - innerAngle) / light.penumbra;
                    attenuation *= 1.0f - 3.0f * t * t + 2.0f * t * t * t;
                }
            }
        }

        float nDotL = std::max(glm::dot(normal, toLight), 0.0f );

        if (nDotL <= 0.0f || attenuation <= 0.0f) continue;

        if (m_config.enableShadow) {
            Ray shadowRay{point + rayOffset * normal, toLight};

            float lightDistance = std::numeric_limits<float>::infinity();

            if (!directional) {
                glm::vec3 difference = glm::vec3(light.pos) - shadowRay.origin;
                lightDistance = glm::length(difference);
                if (lightDistance == 0.0f) continue;
                shadowRay.direction = difference / lightDistance;
            }

            SceneHit blocker = findClosestHit(shadowRay, scene);

            if (blocker.hit && blocker.t < lightDistance) continue;
        }

        glm::vec3 reflectedLight = reflected(-toLight, normal);

        float highlight = std::pow(std::max(glm::dot(reflectedLight, view), 0.0f), material.shininess);

        color += attenuation * glm::vec3(light.color) * (diffuse * nDotL + specular * highlight);
    }

    glm::vec3 reflectivity(material.cReflective);

    if (m_config.enableReflection && depth < m_config.maxRecursiveDepth && (reflectivity.r > 0.0f || reflectivity.g > 0.0f || reflectivity.b > 0.0f)) {

        glm::vec3 direction = glm::normalize(reflected(ray.direction, normal));

        float side = glm::dot(direction, normal) >= 0.0f ? 1.0f : -1.0f;

        Ray reflectionRay{point + side * rayOffset * normal, direction};

        color += global.ks * reflectivity * traceRay(reflectionRay, scene, depth + 1, footprint);
    }

    return color;
}



void RayTracer::render(RGBA *imageData, const RayTraceScene &scene) {
    int width = scene.width();
    int height = scene.height();
    const Camera &camera = scene.getCamera();
    int gridSize = m_config.enableSuperSample ? static_cast<int>(std::ceil(std::sqrt(std::max(1, m_config.samplesPerPixel)))) : 1;
    int samples = m_config.enableSuperSample
                ? (m_config.superSamplerPattern == SuperSamplerPattern::Random
                ? std::max(1, m_config.samplesPerPixel) : gridSize * gridSize)
                : m_config.enableDepthOfField ? std::max(1, m_config.samplesPerPixel) : 1;

    std::mt19937 rng(12345u);
    std::uniform_real_distribution<float> uniform(0.0f, 1.0f);
    for (int row = 0; row < height; ++row) {
        for (int col = 0; col < width; ++col) {
            glm::vec3 color(0.0f);
            for (int sample = 0; sample < samples; ++sample) {
                glm::vec2 offset(0.0f);
                if (m_config.enableSuperSample) {
                    if (m_config.superSamplerPattern == SuperSamplerPattern::Random) {
                        offset = glm::vec2{uniform(rng), uniform(rng)} - 0.5f;
                    } else {
                        glm::vec2 jitter(0.5f);
                        if (m_config.superSamplerPattern == SuperSamplerPattern::Stratified)
                            jitter = glm::vec2{uniform(rng), uniform(rng)};
                        offset = (glm::vec2(sample % gridSize, sample / gridSize) + jitter) / static_cast<float>(gridSize) - 0.5f;
                    }
                }
                Ray ray = camera.generateRay(col + offset.x, row + offset.y);
                if (m_config.enableDepthOfField) {
                    float radius = std::sqrt(uniform(rng));
                    float angle = 2.0f*pi*uniform(rng);
                    ray = camera.generateDOFRay(ray, radius * std::cos(angle), radius * std::sin(angle));
                }
                if (m_config.onlyRenderNormals) {
                    SceneHit hit = findClosestHit(ray, scene);
                    if (hit.hit) color += (hit.worldNormal + glm::vec3(1.0f)) * 0.5f;
                } else {
                    color += traceRay(ray, scene, 0);
                }
            }
            imageData[row * width + col] = toRGBA(color / static_cast<float>(samples));
        }
    }
}
