#include "sceneparser.h"
#include <glm/gtx/transform.hpp>
#include "scenefilereader.h"

#include <chrono>
#include <iostream>

using namespace Parsing;

void visit(SceneNode* node, glm::mat4 ctm, RenderData& renderData) {
    if (!node) return;

    for (SceneTransformation* transformation : node->transformations) {
        switch (transformation->type) {
        case TransformationType::TRANSFORMATION_TRANSLATE:
            ctm = ctm * glm::translate(transformation->translate);
            break;
        case TransformationType::TRANSFORMATION_ROTATE:
            ctm = ctm * glm::rotate(transformation->angle, transformation->rotate);
            break;
        case TransformationType::TRANSFORMATION_MATRIX:
            ctm = ctm * transformation->matrix;
            break;
        case TransformationType::TRANSFORMATION_SCALE:
            ctm = ctm * glm::scale(transformation->scale);
            break;
        }
    }




    for (ScenePrimitive* primitive : node->primitives) renderData.shapes.push_back({*primitive, ctm});



    for (SceneLight* light : node->lights) {
        SceneLightData data{};
        data.id = light->id;
        data.type = light->type;
        data.color = light->color;
        data.penumbra = light->penumbra;
        data.angle = light->angle;
        data.function = light->function;

        data.pos = ctm * glm::vec4(0,0,0,1);
        data.dir = ctm * glm::vec4(glm::vec3(light->dir),0);
        renderData.lights.push_back(data);
    }

    // recurse yay
    for (SceneNode* child : node->children) visit(child, ctm, renderData);
}

bool SceneParser::parse(std::string filepath, RenderData& renderData) {
    ScenefileReader fileReader = ScenefileReader(filepath);
    bool success = fileReader.readJSON();
    if (!success) {
        return false;
    }

    // Task 10: populate renderData with global data, lights, and camera data
    renderData.globalData = fileReader.getGlobalData();
    renderData.cameraData = fileReader.getCameraData();

    // Task 11: populate renderData's list of primitives and their transforms.
    //          This will involve traversing the scene graph, and we recommend
    //          you create a helper function to do so!



    renderData.shapes.clear();
    renderData.lights.clear();

    SceneNode* root = fileReader.getRootNode();
    visit(root, glm::mat4(1), renderData);

    return true;
}


