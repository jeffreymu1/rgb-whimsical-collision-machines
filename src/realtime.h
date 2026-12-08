#pragma once

#include "utils/sceneparser.h"
#include "camerapath.h"
#include <QElapsedTimer>
#include <QSet>
#include <QOpenGLFunctions_3_3_Core>
#include <QOpenGLShaderProgram>
#include <QOpenGLWidget>
#include <array>
#include <memory>
#include <map>

class Realtime : public QOpenGLWidget, protected QOpenGLFunctions_3_3_Core {
    Q_OBJECT
public:
    explicit Realtime(QWidget *parent = nullptr);
    ~Realtime() override;
    void finish();
    void setScene(RenderData scene);
    void settingsChanged() { update(); }
    bool hasFollowBall() const { return m_scene.followBallIndex.has_value(); }
    void setCameraPath(CameraPath path);
    void setPaused(bool paused) { m_paused = paused; }
    void resetAnimation();

signals:
    void manualCameraActivated();

protected:
    void initializeGL() override;
    void paintGL() override;
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;

private:
    void renderFrame(const SceneCameraData &camera, float focusDistance, float focusHalfWidth);
    void moveCamera(float seconds);
    void takeCameraControl();
    SceneCameraData currentCamera() const;
    void updateYaw(glm::vec3 momentum);
    void uploadMeshes();
    void uploadLights();
    void uploadMaterialTextures();
    void fitShadowCamera();
    void renderShadowMap();
    void drawShapes(bool depthOnly);
    GLuint makeTexture(GLint format, GLenum channels, QSize size, GLint filter);
    void resizeSceneTarget(QSize size);

    RenderData m_scene{};
    bool m_sceneChanged = true;
    CameraPath m_path = CameraPath::Fixed;
    double m_followYaw = 0;
    QSet<int> m_keys;
    QPointF m_mousePosition;
    QElapsedTimer m_movementClock;
    int m_rows = 0, m_wedges = 0;
    glm::mat4 m_lightVP{1.f};
    int m_shadowLight = -1;
    std::unique_ptr<QOpenGLShaderProgram> m_lit, m_shadow, m_focus;
    GLuint m_vao = 0, m_vbo = 0;
    GLuint m_shadowFbo = 0, m_shadowDepth = 0;
    GLuint m_sceneFbo = 0, m_color = 0, m_depth = 0;
    std::map<std::string, GLuint> m_textures;
    QSize m_targetSize;
    std::array<GLint, 5> m_first{};
    GLint m_model{}, m_normal{}, m_ambient{}, m_diffuse{}, m_specular{}, m_shininess{};
    GLint m_shadowModel{}, m_blend{}, m_repeat{}, m_shapeType{};
    bool m_paused = false;
    qint64 m_pathSteps = 0;

    // Add rigid body dynamics to primitives
    void addRigidBodyDynamics();
    // Extract effective T, R, S matrices from ctm
    std::tuple<glm::vec3, glm::mat4, glm::mat4> extractTRS(glm::mat4 ctm);
    // Simulation variables
    int stepsPerSecond = 120;
    float simT = 0.0f;
    void stepSimulation();
};
