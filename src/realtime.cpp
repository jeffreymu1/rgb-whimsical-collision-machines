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
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

constexpr int shadowSize = 2048; // change if needed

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
        if (!m_scene.shapes.empty() && !m_keys.isEmpty()) moveCamera(seconds);
        // update path playback repaint wo keyboard input, this needs to happen
        // if (m_path != CameraPath::Fixed) update();

        // always update, for simulation
        update();
    });
    frameTimer->start(16);

    auto *simTimer = new QTimer(this);
    simTimer->setTimerType(Qt::PreciseTimer);
    connect(simTimer, &QTimer::timeout, this, &Realtime::stepSimulation);
    simTimer->start(int(1000/stepsPerSecond));
}

void Realtime::setScene(RenderData scene) { // entry point for upload
    m_scene = std::move(scene);
    m_paused = false;
    m_sceneChanged = true;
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
    glDeleteTextures(1, &m_color);
    glDeleteTextures(1, &m_depth);
    glDeleteFramebuffers(1, &m_shadowFbo);
    glDeleteFramebuffers(1, &m_sceneFbo);
    glDeleteFramebuffers(1, &m_msFbo);
    glDeleteRenderbuffers(1, &m_msColor);
    glDeleteRenderbuffers(1, &m_msDepth);
    m_msFbo = m_msColor = m_msDepth = 0;
    for (const auto &[file, texture] : m_textures) glDeleteTextures(1, &texture);
    m_textures.clear();
    glDeleteBuffers(1, &m_vbo);
    glDeleteVertexArrays(1, &m_vao);
    m_vao = m_color = m_depth = 0;
    m_targetSize = {};
    m_lit.reset();
    m_shadow.reset();
    m_focus.reset();
    doneCurrent();
}

void Realtime::initializeGL() {

    if (!initializeOpenGLFunctions()) qFatal("OpenGL 3.3 core is required");
    connect(context(), &QOpenGLContext::aboutToBeDestroyed, this, &Realtime::finish);
    m_lit = loadProgram("default");
    m_shadow = loadProgram("shadow");
    m_focus = loadProgram("focus");
    m_model = m_lit->uniformLocation("model");
    m_normal = m_lit->uniformLocation("normalMatrix");
    m_ambient = m_lit->uniformLocation("ambient");
    m_diffuse = m_lit->uniformLocation("diffuse");
    m_specular = m_lit->uniformLocation("specular");
    m_shininess = m_lit->uniformLocation("shininess");
    m_shadowModel = m_shadow->uniformLocation("model");
    m_blend = m_lit->uniformLocation("materialBlend");
    m_repeat = m_lit->uniformLocation("materialRepeat");
    m_shapeType = m_lit->uniformLocation("shapeType");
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
    glGenFramebuffers(1, &m_sceneFbo);
    glGetIntegerv(GL_MAX_SAMPLES, &m_samples);
    m_samples = std::min(4, m_samples);
    if (m_samples > 1) {
        glGenFramebuffers(1, &m_msFbo);
        glGenRenderbuffers(1, &m_msColor);
        glGenRenderbuffers(1, &m_msDepth);
    }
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

void Realtime::addRigidBodyDynamics() {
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
        m_textures.emplace(map.filename, texture);
    }
    glBindTexture(GL_TEXTURE_2D, 0);
}

void Realtime::uploadLights() {
    m_lit->bind();
    int count = std::min<int>(8, m_scene.lights.size());
    m_lit->setUniformValue("lightCount", count);
    for (int i = 0; i < count; ++i) {
        const auto &light = m_scene.lights[i];
        std::string prefix = "lights[" + std::to_string(i) + "].";
        auto field = [&](const char *name) {

            return m_lit->uniformLocation((prefix + name).c_str());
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
    m_lit->release();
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
    glBindFramebuffer(GL_FRAMEBUFFER, m_sceneFbo);
    glDeleteTextures(1, &m_color);
    glDeleteTextures(1, &m_depth);
    m_color = makeTexture(GL_RGBA8, GL_RGBA, size, GL_LINEAR);
    m_depth = makeTexture(GL_DEPTH_COMPONENT24, GL_DEPTH_COMPONENT, size, GL_NEAREST);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_color, 0);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, m_depth, 0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        qFatal("Scene framebuffer is incomplete");
    if (m_msFbo) {
        glBindFramebuffer(GL_FRAMEBUFFER, m_msFbo);
        auto attach = [&](GLuint buffer, GLenum format, GLenum attachment) {
            glBindRenderbuffer(GL_RENDERBUFFER, buffer);
            glRenderbufferStorageMultisample(GL_RENDERBUFFER, m_samples, format, size.width(), size.height());
            glFramebufferRenderbuffer(GL_FRAMEBUFFER, attachment, GL_RENDERBUFFER, buffer);
        };
        attach(m_msColor, GL_RGBA8, GL_COLOR_ATTACHMENT0);
        attach(m_msDepth, GL_DEPTH_COMPONENT24, GL_DEPTH_ATTACHMENT);
        glBindRenderbuffer(GL_RENDERBUFFER, 0);
        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
            qFatal("Multisample framebuffer is incomplete");
    }
    m_targetSize = size;
}

void Realtime::drawShapes(bool depthOnly) {
    const auto &global = m_scene.globalData;
    for (const auto &shape : m_scene.shapes) {
        if (shape.primitive.type == PrimitiveType::PRIMITIVE_MESH) continue;
        int i = int(shape.primitive.type);
        glUniformMatrix4fv(depthOnly ? m_shadowModel : m_model, 1, GL_FALSE, glm::value_ptr(shape.ctm));
        if (!depthOnly) {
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
    if (m_path == CameraPath::Fixed) return camera;
    const double seconds = double(m_pathSteps) / stepsPerSecond;
    const glm::vec3 eye = camera.pos;
    const glm::vec3 target = camera.pos + camera.look;
    const CameraShot shot = primitiveOrbit(eye, target, seconds);
    camera.pos = glm::vec4(shot.eye, 1);
    camera.look = glm::vec4(shot.target - shot.eye, 0);
    // taking care of edge case where vertical direction is parallel to world up
    if (camera.look.x != 0.f || camera.look.z != 0.f)
        camera.up = glm::vec4(0, 1, 0, 0);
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
    }
    const bool meshesChanged = m_rows != settings.shapeParameter1 || m_wedges != settings.shapeParameter2;
    if (meshesChanged) uploadMeshes();
    if (settings.extraCredit1 && m_shadowLight >= 0) {
        fitShadowCamera();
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
    // send multisample framebuffer/regular scene framebuffer
    const bool multisample = settings.extraCredit4 && m_msFbo;
    glBindFramebuffer(GL_FRAMEBUFFER, multisample ? m_msFbo : m_sceneFbo);
    glEnable(GL_MULTISAMPLE);
    glClearColor(0.f, 0.f, 0.f, 1.f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    m_lit->bind();
    auto vp = viewProjection(camera, float(pixels.width()) / pixels.height(), settings.nearPlane, settings.farPlane);
    glUniformMatrix4fv(m_lit->uniformLocation("viewProjection"), 1, GL_FALSE, glm::value_ptr(vp));
    glUniformMatrix4fv(m_lit->uniformLocation("lightVP"), 1, GL_FALSE, glm::value_ptr(m_lightVP));
    glUniform3fv(m_lit->uniformLocation("eye"), 1, glm::value_ptr(camera.pos));
    // sends existing shadow-light index when the ec 1 is enabled
    m_lit->setUniformValue("shadowLight", settings.extraCredit1 ? m_shadowLight : -1);
    m_lit->setUniformValue("shadowDepth", 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, m_shadowDepth);
    m_lit->setUniformValue("materialTexture", 2);
    glActiveTexture(GL_TEXTURE2);
    drawShapes(false);
    glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE0);

    if (multisample) {
        glBindFramebuffer(GL_READ_FRAMEBUFFER, m_msFbo);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, m_sceneFbo);
        glBlitFramebuffer(0, 0, pixels.width(), pixels.height(), 0, 0, pixels.width(), pixels.height(), GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT, GL_NEAREST);
    }

    glBindFramebuffer(GL_FRAMEBUFFER, defaultFramebufferObject());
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
    glBindTexture(GL_TEXTURE_2D, m_color);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, m_depth);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, 0);
    glBindVertexArray(0);
    m_focus->release();
}

void Realtime::stepSimulation() {
    if (m_paused || m_sceneChanged) return;
    stepSolver(m_scene.shapes, simT, stepsPerSecond);
    if (m_path != CameraPath::Fixed) ++m_pathSteps;
    // simT = simT + 1.f/ float(stepsPerSecond);
}
