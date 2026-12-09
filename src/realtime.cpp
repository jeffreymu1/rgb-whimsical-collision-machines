#include "realtime.h"
#include "camera.h"
#include "settings.h"
#include "camerapath.h"
#include "utils/mipmaps.h"
#include "shapes/Cone.h"
#include "shapes/Cube.h"
#include "shapes/Cylinder.h"
#include "shapes/Sphere.h"

#include "sim/simulation.h"

#include <QTimer>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QDebug>
#include <QImage>
#include <glm/gtc/constants.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

constexpr int shadowSize = 8192; // change if needed
constexpr float demoOS = 13;

static std::unique_ptr<QOpenGLShaderProgram> loadProgram(const QString &name) {
    auto program = std::make_unique<QOpenGLShaderProgram>();
    QString base = ":/resources/shaders/" + name;
    const bool vertexReady = program->addShaderFromSourceFile(QOpenGLShader::Vertex, base + ".vert");
    const bool fragmentReady = vertexReady && program->addShaderFromSourceFile(QOpenGLShader::Fragment, base + ".frag");
    if (!fragmentReady || !program->link())
        qFatal("Cannot load %s shader: %s", qPrintable(name), qPrintable(program->log()));

    return program;
}

Realtime::Realtime(QWidget *parent) : QOpenGLWidget(parent) {
    setFocusPolicy(Qt::StrongFocus);
    auto *frameTimer = new QTimer(this);
    frameTimer->setTimerType(Qt::PreciseTimer);
    m_movementClock.start();
    connect(frameTimer, &QTimer::timeout, this, [this] {
        const float seconds = m_movementClock.restart() / 1000.f;
        // update path playback repaint wo keyboard input, this needs to happen
        // if (m_path != CameraPath::Fixed) update();
        if (g_hitThisStep) {
            m_shakeTime = 0.05f;
            g_hitThisStep = false;
        }
        m_shakeTime = std::max(0.f, m_shakeTime - seconds);

        if (!m_scene.shapes.empty() && !m_keys.isEmpty()) moveCamera(seconds);
        // always update, for simulation
        update();
    });
    frameTimer->start(16);

    auto *simTimer = new QTimer(this);
    simTimer->setTimerType(Qt::PreciseTimer);
    connect(simTimer, &QTimer::timeout, this, &Realtime::stepSimulation);
    simTimer->start(int(1000/stepsPerSecond));
}

void Realtime::setScene(RenderData scene, bool useDH) { // entry point for upload
    m_scene = std::move(scene);
    m_useDH = useDH;
    m_paused = false;
    m_sceneChanged = true;
    m_firstFrame = true;
    m_keys.clear();
    setCameraPath(CameraPath::Fixed);
    setFocus();
    update();
}

void Realtime::setCameraPath(CameraPath path) {
    if (m_path == path) return;
    m_path = path;
    // start spline at t=0
    m_pathSteps = 0;
    
    update();
}

void Realtime::resetAnimation() {
    addRigidBodyDynamics();
    simT = 0.f;
    m_pathSteps = 0;
    //reset collision beats
    m_shakeTime = 0.f;
    g_hitThisStep = false;

    update();
}

void Realtime::takeCameraControl() {
    if (m_path == CameraPath::Fixed) return;
    m_scene.cameraData = currentCamera();  // continue manual movement from current spline pos
    setCameraPath(CameraPath::Fixed);
    emit manualCameraActivated();
}

// performs basic movement calculation
void Realtime::moveCamera(float seconds) {
    takeCameraControl();
    auto &camera = m_scene.cameraData;
    // first line reads a, d from set and adds movement along camera NORMALIZED LOOK
    // second line reads a, d from set and adds movement along camera RIGHT
    glm::vec3 move = float(m_keys.contains(Qt::Key_W) - m_keys.contains(Qt::Key_S)) * glm::normalize(glm::vec3(camera.look))
                   + float(m_keys.contains(Qt::Key_D) - m_keys.contains(Qt::Key_A)) * cameraRight(camera);
    move.y += m_keys.contains(Qt::Key_E) - m_keys.contains(Qt::Key_Q);
    if (glm::dot(move, move) > 0) {
        camera.pos += glm::vec4(glm::normalize(move) * (5.f * seconds), 0);
        update();
    }
}

// invoked when the widget receives key pres
void Realtime::keyPressEvent(QKeyEvent *event) {
    // Restart simulation
    if (event->key() == Qt::Key_R) {
        resetAnimation();
        return;
    }
    switch (event->key()) {
    case Qt::Key_W: case Qt::Key_A: case Qt::Key_S: case Qt::Key_D:
    case Qt::Key_E: case Qt::Key_Q:
        m_keys.insert(event->key());
        return;

    case Qt::Key_T:
        m_gbuffView = (m_gbuffView + 1) % 6;
        update();
        return;

    //custom brainrot section
    case Qt::Key_B: {
        int cycle[] = {0, 2, 3, 4}; // lit, position, normal, albedo
        m_beat = (m_beat + 1) % 4;
        m_gbuffView = cycle[m_beat];
        m_shakeTime = 0.05f;
        update();
        return;
    }

    case Qt::Key_V: {
        m_toggleShake = !m_toggleShake;
        update();
        return;
    }

    default:
        QOpenGLWidget::keyPressEvent(event);
    }
}

// handle keyboard reelease
void Realtime::keyReleaseEvent(QKeyEvent *event) {
    // ignore
    if (!event->isAutoRepeat()) m_keys.remove(event->key());
    QOpenGLWidget::keyReleaseEvent(event);
}

// this is the handler called when the viewport doesnt have the keyboard anymore
void Realtime::focusOutEvent(QFocusEvent *event) {
    m_keys.clear();
    QOpenGLWidget::focusOutEvent(event);
}

// mouse press handler
void Realtime::mousePressEvent(QMouseEvent *event) {
    m_mousePosition = event->position();
    QOpenGLWidget::mousePressEvent(event);
}

// movement handler
void Realtime::mouseMoveEvent(QMouseEvent *event) {
    if (m_scene.shapes.empty() || !(event->buttons() & Qt::LeftButton)) return;
    const QPointF delta = event->position() - m_mousePosition;
    m_mousePosition = event->position();
    takeCameraControl();
    auto &camera = m_scene.cameraData;
    const auto yaw = rotation({0, 1, 0}, -.005f * delta.x());
    const auto pitch = rotation(yaw * cameraRight(camera), -.005f * delta.y());
    const glm::mat4 turn(pitch * yaw); // combine these two rotations and convert to 4x4
    
    //apply turn to look and up
    camera.look = turn * camera.look; 
    camera.up = turn * camera.up;
    update();
}

Realtime::~Realtime() {
    if (context()) disconnect(context(), nullptr, this, nullptr);
    finish();
}

void Realtime::finish() {
    if (!m_vao) {

        return;
    }
    makeCurrent();
    glDeleteTextures(1, &m_shadowDepth);
    glDeleteTextures(1, &m_litColor);
    glDeleteTextures(1, &m_depth);
    glDeleteFramebuffers(1, &m_shadowFbo);

    // gbuffer
    glDeleteTextures(1, &m_gPosition);
    glDeleteTextures(1, &m_gNormal);
    glDeleteTextures(1, &m_gAlbedo);
    glDeleteTextures(1, &m_gSpecular);
    glDeleteTextures(1, &m_gAmbient);
    glDeleteTextures(1, &m_focusColor);
    glDeleteTextures(1, &m_gVelocity);
    glDeleteFramebuffers(1, &m_gBufferFBO);
    glDeleteFramebuffers(1, &m_focusFBO);
    glDeleteFramebuffers(1, &m_phongFBO);
    //glDeleteFramebuffers(1, &m_blurFBO);

    for (const auto &[file, texture] : m_textures) glDeleteTextures(1, &texture);
    m_textures.clear();
    glDeleteBuffers(1, &m_vbo);
    glDeleteVertexArrays(1, &m_vao);
    m_vao = m_litColor = m_depth = 0;
    m_targetSize = {};
    m_gBuffer.reset();
    m_shadow.reset();
    m_focus.reset();
    m_blur.reset();
    m_phong.reset();

    doneCurrent();
}

void Realtime::initializeGL() {

    if (!initializeOpenGLFunctions()) qFatal("OpenGL 3.3 core is required");
    connect(context(), &QOpenGLContext::aboutToBeDestroyed, this, &Realtime::finish);
    m_gBuffer = loadProgram("default");
    m_shadow = loadProgram("shadow");
    m_focus = loadProgram("focus");
    m_blur = loadProgram("blur");
    m_phong = loadProgram("phong");

    m_model = m_gBuffer->uniformLocation("model");
    m_normal = m_gBuffer->uniformLocation("normalMatrix");
    m_ambient = m_gBuffer->uniformLocation("ambient");
    m_diffuse = m_gBuffer->uniformLocation("diffuse");
    m_specular = m_gBuffer->uniformLocation("specular");
    m_shininess = m_gBuffer->uniformLocation("shininess");
    m_shadowModel = m_shadow->uniformLocation("model");
    m_blend = m_gBuffer->uniformLocation("materialBlend");
    m_repeat = m_gBuffer->uniformLocation("materialRepeat");
    m_shapeType = m_gBuffer->uniformLocation("shapeType");

    m_prevModel = m_gBuffer->uniformLocation("prevModel");
    m_prevViewProj = m_gBuffer->uniformLocation("prevViewProj");

    glGenVertexArrays(1, &m_vao);
    glGenBuffers(1, &m_vbo);
    uploadMeshes();
    m_sceneChanged = true;

    glGenFramebuffers(1, &m_shadowFbo);
    glBindFramebuffer(GL_FRAMEBUFFER, m_shadowFbo);
    m_shadowDepth = makeTexture(GL_DEPTH_COMPONENT24, GL_DEPTH_COMPONENT, QSize(shadowSize, shadowSize), GL_NEAREST);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, m_shadowDepth, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        qFatal("Shadow framebuffer is incomplete");
    glGenFramebuffers(1, &m_gBufferFBO);
    glGenFramebuffers(1, &m_focusFBO);
    glGenFramebuffers(1, &m_phongFBO);

    glBindFramebuffer(GL_FRAMEBUFFER, defaultFramebufferObject());

}

void Realtime::uploadMeshes() {
    Cube cube;
    Cone cone;
    Cylinder cylinder;
    Sphere sphere;
    cube.updateParams(settings.shapeParameter1);
    cone.updateParams(settings.shapeParameter1, settings.shapeParameter2);
    cylinder.updateParams(settings.shapeParameter1, settings.shapeParameter2);
    sphere.updateParams(settings.shapeParameter1, settings.shapeParameter2);

    std::vector<float> data;
    const Shape *shapes[] = {&cube, &cone, &cylinder, &sphere};
    for (int i = 0; i < 4; ++i) {
        const auto &vertices = shapes[i]->generateShape();
        data.insert(data.end(), vertices.begin(), vertices.end());
        m_first[i+1] = GLint(data.size() / 6);
    }
    m_rows = settings.shapeParameter1;
    m_wedges = settings.shapeParameter2;
    glBindVertexArray(m_vao);
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glBufferData(GL_ARRAY_BUFFER, data.size() * sizeof(float), data.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), nullptr);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), reinterpret_cast<void *>(3 * sizeof(float)));
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

std::tuple<glm::vec3, glm::mat4, glm::mat4> Realtime::extractTRS(glm::mat4 ctm) {
    glm::vec3 t;
    glm::mat4 r;
    glm::mat4 s;

    // Extract translation vector
    t = glm::vec3{ctm[3][0], ctm[3][1], ctm[3][2]};

    // Subtract T to get just RS
    glm::mat4 rs = ctm;
    rs[3][0] = 0.f;
    rs[3][1] = 0.f;
    rs[3][2] = 0.f;

    // Assuming scale was applied before any rotations, no shearing
    // Columns of RS matrix should be sx, sy, sz times the local axes, which are normalized
    // Referencing Depaul handout
    s = glm::mat4(1);
    s[0][0] = glm::length(rs[0]);
    s[1][1] = glm::length(rs[1]);
    s[2][2] = glm::length(rs[2]);

    r = rs * glm::inverse(s);

    return std::tuple<glm::vec3, glm::mat4, glm::mat4>{t,r,s};
}

static double horizontalYaw(glm::dvec3 direction, double fallback) {
    return direction.x == 0 && direction.z == 0 ? fallback : std::atan2(direction.x, -direction.z);
}

void Realtime::updateYaw(glm::vec3 momentum) {
    const double target = horizontalYaw(momentum, m_followYaw);
    const double turn = std::remainder(target - m_followYaw, glm::two_pi<double>());
    const double halfLife = m_scene.cameraData.followTurnT;
    const double blend = halfLife == 0 ? 1.0 : 1.0 - std::exp2(-1.0 / stepsPerSecond / halfLife);
    m_followYaw += blend * turn;
}

void Realtime::addRigidBodyDynamics() {
    m_followYaw = horizontalYaw(m_scene.cameraData.look, 0);
    for (auto &p : m_scene.shapes) {

        // Reset CTM (handles resetting scene dynamics without reloading)
        p.ctm = p.initial_ctm;
        p.ictm = glm::inverse(p.ctm);
        p.normalM = glm::transpose(glm::mat3(p.ictm));

        // Extract TRS
        std::tuple<glm::vec3, glm::mat4, glm::mat4> trs = extractTRS(p.ctm);
        glm::vec3 t = std::get<0>(trs);
        glm::mat4 r = std::get<1>(trs);
        glm::mat4 s = std::get<2>(trs);

        // Set simulation state
        p.dynamics.x = t;
        p.dynamics.R_quat = glm::quat_cast(r);
        p.dynamics.P = glm::vec3(0);
        p.dynamics.L = glm::vec3(0);
        p.scaleTransform = s;

        // Set mass, inertia tensors, forces
        p.dynamics.mass = p.primitive.mass;
        p.dynamics.Ibody = getIBody(p.primitive.type, p.primitive.mass, s);
        p.dynamics.Ibody_inv = glm::inverse(p.dynamics.Ibody);
        p.dynamics.allForces = p.primitive.forces;

        // Stationary bodies
        if (p.dynamics.mass <= 0) {
            // p->dynamics.Ibody = glm::mat3(0);
            p.dynamics.Ibody_inv = glm::mat3(0);
        }
    }
}

void Realtime::uploadMaterialTextures() {
    for (const auto &shape : m_scene.shapes) {
        const auto &map = shape.primitive.material.textureMap;
        if (!map.isUsed || m_textures.contains(map.filename)) continue;
        QImage image(QString::fromStdString(map.filename));
        if (image.isNull()) {
            qWarning("Could not load texture %s", map.filename.c_str());
            continue;
        }
        const auto levels = materialMipLevels(image);
        GLuint texture;
        glGenTextures(1, &texture);
        glBindTexture(GL_TEXTURE_2D, texture);
        for (int level = 0; level < int(levels.size()); ++level) {
            QImage pixels = levels[level].convertToFormat(QImage::Format_RGBA8888);
            glTexImage2D(GL_TEXTURE_2D, level, GL_RGBA8, pixels.width(), pixels.height(), 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels.constBits());
        }
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        // anisotropic filtering to keep textures sharp at shallow angles (especially POV)
        GLfloat maxAniso = 1.f;
        glGetFloatv(0x84FF, &maxAniso);// GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT
        glTexParameterf(GL_TEXTURE_2D, 0x84FE, std::min(16.f, maxAniso));// GL_TEXTURE_MAX_ANISOTROPY_EXT
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_LOD_BIAS, -1.0f);
        m_textures.emplace(map.filename, texture);
    }
    glBindTexture(GL_TEXTURE_2D, 0);
}

void Realtime::uploadLights() {
    m_phong->bind();
    int count = std::min<int>(64, m_scene.lights.size());
    m_phong->setUniformValue("lightCount", count);
    for (int i = 0; i < count; ++i) {
        const auto &light = m_scene.lights[i];
        std::string prefix = "lights[" + std::to_string(i) + "].";
        auto field = [&](const char *name) {

            return m_phong->uniformLocation((prefix + name).c_str());
        };
        glUniform1i(field("type"), int(light.type));
        glUniform3fv(field("color"), 1, glm::value_ptr(light.color));
        glUniform3fv(field("position"), 1, glm::value_ptr(light.pos));
        glUniform3fv(field("direction"), 1, glm::value_ptr(light.dir));
        glUniform3fv(field("attenuation"), 1, glm::value_ptr(light.function));
        glUniform2f(field("angles"), light.angle, light.penumbra);
        if (m_shadowLight < 0 && light.type == LightType::LIGHT_DIRECTIONAL)
            m_shadowLight = i;
    }
    m_phong->release();
}

void Realtime::fitShadowCamera() {
    if (m_shadowLight < 0 || m_scene.shapes.empty()) {

        return;
    }
    glm::vec3 dir = glm::normalize(glm::vec3(m_scene.lights[m_shadowLight].dir));
    glm::vec3 up = std::abs(dir.y) > 0.95f ? glm::vec3(0,0,1) : glm::vec3(0,1,0);
    glm::mat4 view = glm::lookAt(-dir, glm::vec3(0), up);
    glm::vec3 lo(std::numeric_limits<float>::max()), hi(-lo);
    for (const auto &shape : m_scene.shapes) {
        if (shape.primitive.mass == -2.f) continue;
        auto localToLight = view * shape.ctm;
        for (int x : {-1, 1}) for (int y : {-1, 1}) for (int z : {-1, 1}) {
            glm::vec3 p(localToLight * glm::vec4(x*.5f, y*.5f, z*.5f, 1));
            lo = glm::min(lo, p);
            hi = glm::max(hi, p);
        }
    }
    lo -= glm::vec3(.15f);
    hi += glm::vec3(.15f);
    m_lightVP = glm::ortho(lo.x, hi.x, lo.y, hi.y, -hi.z, -lo.z) * view;
}

GLuint Realtime::makeTexture(GLint format, GLenum channels, QSize size, GLint filter) {
    GLuint texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    GLenum type = channels == GL_DEPTH_COMPONENT ? GL_UNSIGNED_INT : GL_UNSIGNED_BYTE;
    glTexImage2D(GL_TEXTURE_2D, 0, format, size.width(), size.height(), 0, channels, type, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D, 0);

    return texture;
}

void Realtime::resizeSceneTarget(QSize size) {
    if (size == m_targetSize) {
        return;
    }
    glBindFramebuffer(GL_FRAMEBUFFER, m_gBufferFBO);
    glDeleteTextures(1, &m_litColor);
    glDeleteTextures(1, &m_depth);

    glDeleteTextures(1, &m_gPosition);
    glDeleteTextures(1, &m_gNormal);
    glDeleteTextures(1, &m_gAlbedo);
    glDeleteTextures(1, &m_gVelocity);
    glDeleteTextures(1, &m_gSpecular);
    glDeleteTextures(1, &m_gAmbient);

    m_litColor = makeTexture(GL_RGBA8, GL_RGBA, size, GL_LINEAR);
    m_depth = makeTexture(GL_DEPTH_COMPONENT24, GL_DEPTH_COMPONENT, size, GL_NEAREST);

    m_gPosition = makeTexture(GL_RGBA32F, GL_RGBA, size, GL_NEAREST);
    m_gNormal = makeTexture(GL_RGBA16F, GL_RGBA, size, GL_NEAREST);
    m_gAlbedo = makeTexture(GL_RGBA, GL_RGBA, size, GL_NEAREST);
    m_gVelocity = makeTexture(GL_RGBA16F, GL_RG, size, GL_NEAREST);
    m_gSpecular = makeTexture(GL_RGBA16F, GL_RGBA, size, GL_NEAREST);
    m_gAmbient = makeTexture(GL_RGBA, GL_RGBA, size, GL_NEAREST);

    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, m_gPosition, 0);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT2, GL_TEXTURE_2D, m_gNormal, 0);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT3, GL_TEXTURE_2D, m_gAlbedo, 0);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT4, GL_TEXTURE_2D, m_gVelocity, 0);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT5, GL_TEXTURE_2D, m_gSpecular, 0);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT6, GL_TEXTURE_2D, m_gAmbient, 0);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, m_depth, 0);

    GLuint buffers[7] = {GL_NONE, GL_COLOR_ATTACHMENT1, GL_COLOR_ATTACHMENT2, GL_COLOR_ATTACHMENT3, GL_COLOR_ATTACHMENT4, GL_COLOR_ATTACHMENT5, GL_COLOR_ATTACHMENT6};
    glDrawBuffers(7, buffers);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        qFatal("G-Buffer framebuffer is incomplete");

    //LIGHTING FBO
    glBindFramebuffer(GL_FRAMEBUFFER, m_phongFBO);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_litColor, 0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        qFatal("Phong framebuffer is incomplete");

    // DOF FBO
    glBindFramebuffer(GL_FRAMEBUFFER, m_focusFBO);
    glDeleteTextures(1, &m_focusColor);
    m_focusColor = makeTexture(GL_RGBA8, GL_RGBA, size, GL_LINEAR);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_focusColor, 0);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        qFatal("Focus framebuffer is incomplete");
    m_targetSize = size;
    m_firstFrame = true;
}

void Realtime::drawShapes(bool depthOnly) {
    const auto &global = m_scene.globalData;
    for (size_t j = 0; j < m_scene.shapes.size(); j++) {
        const auto &shape = m_scene.shapes[j];
        if (depthOnly && shape.primitive.mass <= -2.f) continue;
        //skip
        if (shape.primitive.type == PrimitiveType::PRIMITIVE_MESH) continue;
        int i = int(shape.primitive.type);
        glUniformMatrix4fv(depthOnly ? m_shadowModel : m_model, 1, GL_FALSE, glm::value_ptr(shape.ctm));

        if (!depthOnly) {
            const glm::mat4 &prev = (!m_firstFrame && j < m_prevCTM.size()) ? m_prevCTM[j] : shape.ctm;
            glUniformMatrix4fv(m_prevModel, 1, GL_FALSE,glm::value_ptr(prev));

            const auto &mat = shape.primitive.material;
            glUniformMatrix3fv(m_normal, 1, GL_FALSE, glm::value_ptr(shape.normalM));
            glUniform3fv(m_ambient, 1, glm::value_ptr(global.ka * mat.cAmbient));
            glUniform3fv(m_diffuse, 1, glm::value_ptr(global.kd * mat.cDiffuse));
            glUniform3fv(m_specular, 1, glm::value_ptr(global.ks * mat.cSpecular));
            glUniform1f(m_shininess, mat.shininess);
            auto texture = m_textures.find(mat.textureMap.filename);
            bool textured = settings.extraCredit2 && mat.textureMap.isUsed && texture != m_textures.end();
            glUniform1f(m_blend, textured ? std::clamp(mat.blend, 0.f, 1.f) : 0.f);
            if (textured) {
                glBindTexture(GL_TEXTURE_2D, texture->second);
                glUniform2f(m_repeat, mat.textureMap.repeatU, mat.textureMap.repeatV);
                glUniform1i(m_shapeType, i);
            }
        }
        glDrawArrays(GL_TRIANGLES, m_first[i], m_first[i+1] - m_first[i]);
    }
}

void Realtime::renderShadowMap() {
    if (m_shadowLight < 0) {

        return;
    }
    glBindFramebuffer(GL_FRAMEBUFFER, m_shadowFbo);
    glViewport(0, 0, shadowSize, shadowSize);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_FRONT);
    glClear(GL_DEPTH_BUFFER_BIT);
    glBindVertexArray(m_vao);
    m_shadow->bind();
    glUniformMatrix4fv(m_shadow->uniformLocation("lightVP"), 1, GL_FALSE, glm::value_ptr(m_lightVP));
    drawShapes(true);
    m_shadow->release();
    glBindVertexArray(0);
    glCullFace(GL_BACK);
}

SceneCameraData Realtime::currentCamera() const {
    auto camera = m_scene.cameraData;
    const auto *ball = m_scene.followBall();
    if (m_path == CameraPath::Fixed || (m_path == CameraPath::FollowBall && !ball)) return camera;
    const double seconds = double(m_pathSteps) / stepsPerSecond;
    const glm::vec3 target = camera.pos + camera.look;
    const glm::vec3 subject = ball ? glm::vec3(ball->ctm[3]) : target;
    CameraShot shot;
    if (m_useDH && m_path == CameraPath::FollowBall && simT >= demoOS) {
        const float orbitTime = simT - demoOS + 4.00;
        shot = primitiveOrbit({53, 0, -22}, {17, -32, 10}, -0.8 * orbitTime);
        const auto direction = glm::normalize(shot.eye - shot.target);
        const float distance = glm::mix(58.f, 26.f, glm::smoothstep(2.f, 15.f, orbitTime));
        shot.target = glm::mix(shot.target, glm::vec3(11, -41, 21), glm::smoothstep(6.f, 12.f, orbitTime));
        shot.eye = shot.target + distance * direction;
    } else if (m_path == CameraPath::FollowBall) {
        const float diameter = glm::length(glm::vec3(ball->initial_ctm[0]));
        const glm::vec3 heading(std::sin(m_followYaw), 0, -std::cos(m_followYaw));
        const glm::vec3 offset = glm::vec3(0, camera.followAbove, 0) - camera.followBehind * heading;
        shot = {subject + diameter * offset, subject};
    } else if (m_path == CameraPath::Bezier) {
        const float t = float(std::min(seconds / camera.bezierT, 1.0));
        shot = {bezierPoint(camera.bezierPoints, t), subject};
    }
    else {
        shot = primitiveOrbit(camera.pos, target, seconds);
    }
    camera.pos = glm::vec4(shot.eye, 1);
    if (shot.target != shot.eye) camera.look = glm::vec4(shot.target - shot.eye, 0);
    // taking care of edge case where vertical direction is parallel to world up
    if (camera.look.x != 0.f || camera.look.z != 0.f)
        camera.up = glm::vec4(0, 1, 0, 0);
    else if (camera.up.x == 0.f && camera.up.z == 0.f)
        camera.up = glm::vec4(0, 0, 1, 0);
    return camera;
}

void Realtime::paintGL() {
    // this begins works that runs when the scene has been replaced
    if (m_sceneChanged) {
        for (const auto &[file, texture] : m_textures) glDeleteTextures(1, &texture);
        m_textures.clear();
        m_shadowLight = -1;
        uploadMaterialTextures();
        uploadLights();
        fitShadowCamera();
    }
    const bool meshesChanged = m_rows != settings.shapeParameter1 || m_wedges != settings.shapeParameter2;
    if (meshesChanged) uploadMeshes();
    if (settings.extraCredit1 && m_shadowLight >= 0) {
        renderShadowMap();
    }

    // Initialize rigid body simulation
    if (m_sceneChanged) {
        simT = 0.0f;
        addRigidBodyDynamics();
        std::cout << "initialized dynamics" << std::endl;
        // simTimer.restart();
    }


    m_sceneChanged = false;

    // this selects the widget's display framebuffer to make the empty frame clear surface
    if (m_scene.shapes.empty()) {
        glBindFramebuffer(GL_FRAMEBUFFER, defaultFramebufferObject());
        glClearColor(0.f, 0.f, 0.f, 1.f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        return;
    }
    const auto camera = currentCamera();
    const bool onPath = m_path != CameraPath::Fixed;
    const float distance = onPath ? glm::length(glm::vec3(camera.look)) : camera.focalLength;
    renderFrame(camera, settings.extraCredit3 ? distance : 0.f,
                onPath ? pathFocusHalfWidth(distance) : 0.f);
}

void Realtime::renderFrame(const SceneCameraData &camera, float focusDistance, float focusHalfWidth) {

    QSize pixels = size() * devicePixelRatioF();
    if (pixels.isEmpty()) {

        return;
    }
    resizeSceneTarget(pixels);
    glBindVertexArray(m_vao);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glViewport(0, 0, pixels.width(), pixels.height());

    glBindFramebuffer(GL_FRAMEBUFFER, m_gBufferFBO);

    glClearColor(0.f, 0.f, 0.f, 1.f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    // zero out attachments
    GLfloat zeros[4] = {0.f,0.f,0.f,0.f};
    for (int i = 1; i <= 6; i++) glClearBufferfv(GL_COLOR, i, zeros);

    m_gBuffer->bind();
    auto vp = viewProjection(camera, float(pixels.width()) / pixels.height(), settings.nearPlane, settings.farPlane);
    if (m_firstFrame) m_prevVP = vp;
    glUniformMatrix4fv(m_gBuffer->uniformLocation("prevViewProj"), 1, GL_FALSE, glm::value_ptr(m_prevVP));
    glUniformMatrix4fv(m_gBuffer->uniformLocation("viewProjection"), 1, GL_FALSE, glm::value_ptr(vp));
    //m_gBuffer->setUniformValue("shadowDepth", 0);
    //glActiveTexture(GL_TEXTURE0);
    //glBindTexture(GL_TEXTURE_2D, m_shadowDepth);
    m_gBuffer->setUniformValue("materialTexture", 0);
    glActiveTexture(GL_TEXTURE0);
    drawShapes(false);
    glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE0);
    m_gBuffer->release();

    glBindFramebuffer(GL_FRAMEBUFFER, m_phongFBO);
    glDisable(GL_DEPTH_TEST);
    m_phong->bind();
    m_phong->setUniformValue("gPosition", 0);
    m_phong->setUniformValue("gNormal", 1);
    m_phong->setUniformValue("gAlbedo", 2);
    m_phong->setUniformValue("gSpecular", 3);
    m_phong->setUniformValue("gAmbient", 4);
    m_phong->setUniformValue("shadowDepth", 5);
    // sends existing shadow-light index when the ec 1 is enabled
    m_phong->setUniformValue("shadowLight", settings.extraCredit1 ? m_shadowLight : -1);
    glUniformMatrix4fv(m_phong->uniformLocation("lightVP"), 1, GL_FALSE, glm::value_ptr(m_lightVP));
    glUniform3fv(m_phong->uniformLocation("eye"), 1, glm::value_ptr(camera.pos));
    GLuint phong_tex[6] = {m_gPosition, m_gNormal, m_gAlbedo, m_gSpecular, m_gAmbient, m_shadowDepth};
    for (int i = 0; i < std::size(phong_tex); i++) {
        glActiveTexture(GL_TEXTURE0 + i);
        glBindTexture(GL_TEXTURE_2D, phong_tex[i]);
    }

    glDrawArrays(GL_TRIANGLES, 0, 3);

    for (int i = 0; i < std::size(phong_tex); i++) {
        glActiveTexture(GL_TEXTURE0 + i);
        glBindTexture(GL_TEXTURE_2D, 0);
    }
    glActiveTexture(GL_TEXTURE0);
    m_phong->release();

    glBindFramebuffer(GL_FRAMEBUFFER, m_focusFBO);
    glDisable(GL_DEPTH_TEST);
    m_focus->bind();
    m_focus->setUniformValue("sceneColor", 0);
    m_focus->setUniformValue("sceneDepth", 1);
    // this line sends sidebar near plane to focus shader
    m_focus->setUniformValue("nearPlane", settings.nearPlane);
    // this line sends far plane to that
    m_focus->setUniformValue("farPlane", settings.farPlane);
    m_focus->setUniformValue("focusDistance", focusDistance);
    m_focus->setUniformValue("focusHalfWidth", focusHalfWidth);
    glBindTexture(GL_TEXTURE_2D, m_litColor);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, m_depth);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, 0);
    m_focus->release();

    // bind motion blur
    glBindFramebuffer(GL_FRAMEBUFFER, defaultFramebufferObject());
    m_blur->bind();
    m_blur->setUniformValue("color_texture", 0);
    m_blur->setUniformValue("depth_texture", 1);
    m_blur->setUniformValue("gPosition", 2);
    m_blur->setUniformValue("gNormal", 3);
    m_blur->setUniformValue("gAlbedo", 4);
    m_blur->setUniformValue("gVelocity", 5);
    m_blur->setUniformValue("near", settings.nearPlane);
    m_blur->setUniformValue("far", settings.farPlane);
    m_blur->setUniformValue("toggleDepth",  m_gbuffView == 1);
    m_blur->setUniformValue("togglePos",    m_gbuffView == 2);
    m_blur->setUniformValue("toggleNorm",   m_gbuffView == 3);
    m_blur->setUniformValue("toggleAlbedo", m_gbuffView == 4);
    m_blur->setUniformValue("toggleSpec",   m_gbuffView == 5);
    m_blur->setUniformValue("toggleBlur",   settings.extraCredit4);
    m_blur->setUniformValue("shake", (m_toggleShake && m_shakeTime > 0.f) ? 1.f : 0.f);
    m_blur->setUniformValue("time", simT);
    GLuint textures[6] = {m_focusColor, m_depth, m_gPosition, m_gNormal, m_gAlbedo, m_gVelocity};

    for (int i = 0; i < std::size(textures); i++) {
        glActiveTexture(GL_TEXTURE0 + i);
        glBindTexture(GL_TEXTURE_2D, textures[i]);
    }

    glDrawArrays(GL_TRIANGLES, 0, 3);

    for (int i = 0; i < std::size(textures); i++) {
        glActiveTexture(GL_TEXTURE0 + i);
        glBindTexture(GL_TEXTURE_2D, 0);
    }
    glBindVertexArray(0);
    glActiveTexture(GL_TEXTURE0);
    m_blur->release();
    // set prev VP and prev CTMs
    m_prevVP = vp;
    m_prevCTM.resize(m_scene.shapes.size());
    for (size_t j = 0; j < m_scene.shapes.size(); j++) {
        m_prevCTM[j] = m_scene.shapes[j].ctm;
    }
    m_firstFrame = false;
}



void Realtime::stepSimulation() {
    if (m_paused || m_sceneChanged) return;
    stepSolver(m_scene.shapes, simT, stepsPerSecond);
    if (const auto *ball = m_scene.followBall()) updateYaw(ball->dynamics.P);
    if (m_path != CameraPath::Fixed) ++m_pathSteps;
    simT = simT + 1.f/ float(stepsPerSecond);

    if ((abs(int(simT) - simT) < 1.f/ float(stepsPerSecond)) && int(simT) % 5 == 0) {
        std::cout << simT << std::endl;
    }
}

bool Realtime::noShadow(const RenderShapeData &s) {
    return s.primitive.mass == -2.f;
}
