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
    void setScene(RenderData scene, bool useDH = false);
    void settingsChanged() { update(); }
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
    bool m_useDH = false;
    QSet<int> m_keys;
    QPointF m_mousePosition;
    QElapsedTimer m_movementClock;
    int m_rows = 0, m_wedges = 0;
    glm::mat4 m_lightVP{1.f};
    int m_shadowLight = -1;
    std::unique_ptr<QOpenGLShaderProgram> m_shadow, m_focus;
    GLuint m_vao = 0, m_vbo = 0;
    GLuint m_shadowFbo = 0, m_shadowDepth = 0;
    GLuint m_litColor = 0, m_depth = 0;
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
    //geometry pass
    std::unique_ptr<QOpenGLShaderProgram> m_gBuffer; //uses default.vert, default.frag
    GLuint m_gPosition = 0, m_gNormal = 0, m_gAlbedo = 0, m_gVelocity = 0, m_gSpecular = 0, m_gAmbient = 0; // texture 0, texture 1, texture 2, texture 3, etc.
    GLuint m_gBufferFBO = 0;

    //depth of field output
    GLuint m_focusFBO = 0, m_focusColor = 0;

    //deferred lighting
    std::unique_ptr<QOpenGLShaderProgram> m_phong; //uses phong.vert, phong.frag
    GLuint m_phongFBO = 0;

    // motion blur + gbuffer toggles
    std::unique_ptr<QOpenGLShaderProgram> m_blur; //uses blur.vert, blur.frag
    //GLuint m_blurFBO = 0;
    int m_gbuffView = 0;
    std::vector<glm::mat4> m_prevCTM;
    glm::mat4 m_prevVP;
    GLint m_prevModel{}, m_prevViewProj{};
    bool m_firstFrame = true;

    // fxaa
    //std::unique_ptr<QOpenGLShaderProgram> m_fxaa; //uses defaultFramebufferObject()

    //collission shake
    float m_shakeTime = 0.f;
    int m_beat = 0;
    bool noShadow(const RenderShapeData &s);
    bool m_toggleShake = false;





};
