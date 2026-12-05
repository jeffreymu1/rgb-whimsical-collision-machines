#pragma once

#include <glm/glm.hpp>
#include "raytracer/ray.h"
#include "utils/ini_utils.h"
#include "utils/rgba.h"
#include <limits>
#include <string>

#define RAY_TRACE_MAX_DEPTH 4
#define RAY_TRACE_DEFAULT_SPP 64

// A forward declaration for the RaytraceScene class

class RayTraceScene;

struct RenderShapeData;

// A class representing a ray-tracer

class RayTracer
{
public:
    struct Config {
        bool enableShadow        = false;
        bool enableReflection    = false;
        bool enableRefraction    = false;
        bool enableTextureMap    = false;
        TextureFilterType textureFilterType = TextureFilterType::Nearest;
        bool enableParallelism   = false;
        bool enableSuperSample   = false;
        bool enableAcceleration  = false;
        bool enableDepthOfField  = false;
        int maxRecursiveDepth    = RAY_TRACE_MAX_DEPTH;
        int samplesPerPixel      = RAY_TRACE_DEFAULT_SPP;
        SuperSamplerPattern superSamplerPattern = SuperSamplerPattern::Grid;
        bool onlyRenderNormals   = false;
        bool enableMipMapping    = false;
        bool mipDebugColors      = false;
    };

public:
    RayTracer(Config config);

    // Renders the scene synchronously.
    // The ray-tracer will render the scene and fill imageData in-place.
    // @param imageData The pointer to the imageData to be filled.
    // @param scene The scene to be rendered.
    void render(RGBA *imageData, const RayTraceScene &scene);

private:
    const Config m_config;
    struct SceneHit {
        bool hit = false;
        float t = std::numeric_limits<float>::infinity();
        glm::vec3 worldNormal{0.0f};

        const RenderShapeData *shape = nullptr;
        glm::vec3 objectPoint{0.0f};
        glm::vec3 objectNormal{0.0f};
    };

    SceneHit findClosestHit(
        const Ray &worldRay,
        const RayTraceScene &scene
    ) const;

    glm::mat2 textureDerivatives(const Ray &ray, const SceneHit &hit, const RayTraceScene &scene) const;
    glm::vec3 diffuseColor(const SceneHit &hit, const RayTraceScene &scene, const glm::mat2 &footprint) const;
    glm::vec3 traceRay(const Ray &ray, const RayTraceScene &scene, int depth, glm::mat2 footprint = glm::mat2(0.0f)) const;

};

