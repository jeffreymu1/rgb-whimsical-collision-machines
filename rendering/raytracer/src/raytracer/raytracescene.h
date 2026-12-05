#pragma once

#include "utils/scenedata.h"
#include "utils/sceneparser.h"
#include "camera/camera.h"
#include <vector>
#include "bvh.h"
#include "utils/ini_utils.h"
#include <QImage>
#include <string>
#include <unordered_map>

class Texture {
public:
    Texture(const std::string &filename, bool mipmapping);

    bool isNull() const {return m_levels.front().isNull();}
    int width() const {return m_levels.front().width();}
    int height() const {return m_levels.front().height();}
    glm::vec3 sample(glm::vec2 uv, TextureFilterType filter, float level, bool debugColors = false) const;

    static QImage downsample(const QImage &source, int width, int height);

private: std::vector<QImage> m_levels;

};

// A class representing a scene to be ray-traced

// Feel free to make your own design choices for RayTraceScene, the functions below are all optional / for your convenience.
// You can either implement and use these getters, or make your own design.
// If you decide to make your own design, feel free to delete these as TAs won't rely on them to grade your assignments.

class RayTraceScene
{
public:
    RayTraceScene(int width, int height, const RenderData &metaData, bool loadTextures = false, bool mipmapping = false);

    // The getter of the width of the scene
    const int& width() const;

    // The getter of the height of the scene
    const int& height() const;

    // The getter of the global data of the scene
    const SceneGlobalData& getGlobalData() const;

    // The getter of the shared pointer to the camera instance of the scene
    const Camera& getCamera() const;

    const std::vector<RenderShapeData> &getShapes() const;

    const BVH &getBVH() const;

    const std::vector<SceneLightData> &getLights() const;

    const Texture *getTexture(const std::string &filename) const;


private:
    int m_width;
    int m_height;

    SceneGlobalData m_globalData;
    Camera m_camera;
    std::vector<RenderShapeData> m_shapes;
    std::vector<SceneLightData> m_lights;

    BVH m_bvh;
    std::unordered_map<std::string, Texture> m_textures;
};


