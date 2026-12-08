#include "sceneparser.h"
#include "scenefilereader.h"
#include "camera.h"

static std::size_t visit(const SceneNode &node, glm::mat4 ctm, RenderData &scene, bool inFollowGroup) {
    std::size_t matches = 0;
    inFollowGroup = inFollowGroup || node.name == scene.cameraData.followTarget;
    for (const auto *t : node.transformations) {
        switch (t->type) {
        case TransformationType::TRANSFORMATION_TRANSLATE:
            ctm *= glm::mat4(1,0,0,0, 0,1,0,0, 0,0,1,0, t->translate.x,t->translate.y,t->translate.z,1);
            break;
        case TransformationType::TRANSFORMATION_SCALE:
            ctm *= glm::mat4(t->scale.x,0,0,0, 0,t->scale.y,0,0, 0,0,t->scale.z,0, 0,0,0,1);
            break;
        case TransformationType::TRANSFORMATION_ROTATE:
            ctm *= glm::mat4(rotation(t->rotate, t->angle));
            break;
        case TransformationType::TRANSFORMATION_MATRIX:
            ctm *= t->matrix;
            break;
        }
    }
    if (!node.primitives.empty()) {
        const glm::mat4 ictm = glm::inverse(ctm);
        const glm::mat3 normalM = glm::transpose(glm::mat3(ictm));
        for (const auto *p : node.primitives) {
            if (inFollowGroup && p->type == PrimitiveType::PRIMITIVE_SPHERE && p->mass > 0) {
                scene.followBallIndex = scene.shapes.size();
                ++matches;
            }
            scene.shapes.push_back({*p, ctm, ictm, normalM, ctm});
        }
        // Special case for cones not included, since we're not using them in the final scene
    }
    for (const auto *l : node.lights) scene.lights.push_back({l->id, l->type, l->color, l->function, ctm[3], ctm * l->dir, l->penumbra, l->angle});
    for (const auto *child : node.children) matches += visit(*child, ctm, scene, inFollowGroup);
    return matches;
}

bool SceneParser::parse(std::string filepath, RenderData &renderData) {
    ScenefileReader reader(filepath);
    if (!reader.readJSON()) {

        return false;
    }

    renderData = {reader.getGlobalData(), reader.getCameraData(), {}, {}, std::nullopt};
    const auto matches = visit(*reader.getRootNode(), glm::mat4(1), renderData, renderData.cameraData.followTarget.empty());
    if (matches != 1) renderData.followBallIndex.reset();

    return true;
}
