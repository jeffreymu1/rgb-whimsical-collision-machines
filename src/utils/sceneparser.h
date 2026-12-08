#pragma once

#include "scenedata.h"
#include "sim/RigidBody.h"
#include <optional>
#include <vector>
#include <string>

// Struct which contains data for a single primitive, to be used for rendering
struct RenderShapeData {
    ScenePrimitive primitive;
    glm::mat4 ctm; // the cumulative transformation matrix
    glm::mat4 ictm{1.0f};
    glm::mat3 normalM{1.0f};
    glm::mat4 initial_ctm;
    RigidBody dynamics; // handles rigid body dynamics
    glm::mat4 scaleTransform; // cache scaling to recreate ctm with new rotation and translation
};

// Struct which contains all the data needed to render a scene
struct RenderData {
    SceneGlobalData globalData;
    SceneCameraData cameraData;

    std::vector<SceneLightData> lights;
    std::vector<RenderShapeData> shapes;
    std::optional<std::size_t> followBallIndex;

    const RenderShapeData *followBall() const {
        return followBallIndex ? &shapes[*followBallIndex] : nullptr;
    }
};

class SceneParser {
public:
    // Parse the scene and store the results in renderData.
    // @param filepath    The path of the scene file to load.
    // @param renderData  On return, this will contain the metadata of the loaded scene.
    // @return            A boolean value indicating whether the parse was successful.
    static bool parse(std::string filepath, RenderData &renderData);
};
