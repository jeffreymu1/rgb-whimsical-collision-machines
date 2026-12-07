#pragma once

#include "utils/sceneparser.h"
#include "camerapath.h"
#include <QElapsedTimer>
#include <QOpenGLFunctions_3_3_Core>
#include <QOpenGLShaderProgram>
#include <QOpenGLWidget>
#include <array>
#include <memory>
#include <map>

class Realtime : public QOpenGLWidget, protected QOpenGLFunctions_3_3_Core {
public:
    explicit Realtime(RenderData scene, CameraPath path, QWidget *parent = nullptr);
    ~Realtime() override;

protected:
    void initializeGL() override;
    void paintGL() override;

private:
    void renderFrame(const SceneCameraData &camera, float focusDistance, float focusHalfWidth);
    void releaseGL();
    void uploadMeshes();
    void uploadLights();
    void uploadMaterialTextures();
    void fitShadowCamera();
    void renderShadowMap();
    void drawShapes(bool depthOnly);
    GLuint makeTexture(GLint format, GLenum channels, QSize size, GLint filter);
    void resizeSceneTarget(QSize size);

    RenderData m_scene;
    CameraPath m_path;
    glm::mat4 m_lightVP{1.f};
    int m_shadowLight = -1;
    std::unique_ptr<QOpenGLShaderProgram> m_lit, m_shadow, m_focus;
    GLuint m_vao = 0, m_vbo = 0;
    GLuint m_shadowFbo = 0, m_shadowDepth = 0;
    GLuint m_sceneFbo = 0, m_color = 0, m_depth = 0;
    GLuint m_msFbo = 0, m_msColor = 0, m_msDepth = 0;
    GLint m_samples = 1;
    std::map<std::string, GLuint> m_textures;
    QSize m_targetSize;
    std::array<GLint, 5> m_first{};
    GLint m_model{}, m_normal{}, m_ambient{}, m_diffuse{}, m_specular{}, m_shininess{};
    GLint m_shadowModel{}, m_blend{}, m_repeat{}, m_shapeType{};
    QElapsedTimer m_tourClock;

    // Add rigid body dynamics to primitives
    void addRigidBodyDynamics();
    // Extract effective T, R, S matrices from ctm
    std::tuple<glm::vec3, glm::mat4, glm::mat4> extractTRS(const glm::mat4 &ctm);
    // Simulation variables
    QElapsedTimer simTimer;
    int stepsPerSecond = 120;
    float simT = 0.0f;
    void stepSimulation();
};
