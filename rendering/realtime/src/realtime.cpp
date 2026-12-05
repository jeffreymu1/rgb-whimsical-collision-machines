#include "realtime.h"

#include "camera.h"
#include "shapes/Cone.h"
#include "shapes/Cube.h"
#include "shapes/Cylinder.h"
#include "shapes/Sphere.h"
#include "utils/shaderloader.h"
#include <glm/gtc/type_ptr.hpp>
#include <algorithm>
#include <QMouseEvent>
#include <QKeyEvent>
#include <iostream>
#include "settings.h"

// ================== Rendering the Scene!

Realtime::Realtime(QWidget *parent)
    : QOpenGLWidget(parent)
{
    m_prev_mouse_pos = glm::vec2(size().width()/2, size().height()/2);
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);

    m_keyMap[Qt::Key_W]       = false;
    m_keyMap[Qt::Key_A]       = false;
    m_keyMap[Qt::Key_S]       = false;
    m_keyMap[Qt::Key_D]       = false;
    m_keyMap[Qt::Key_Control] = false;
    m_keyMap[Qt::Key_Space]   = false;

    // If you must use this function, do not edit anything above this
}

void Realtime::finish() {
    if (!m_timer) return;
    killTimer(m_timer);
    this->makeCurrent();

    glDeleteBuffers(1, &m_vbo);
    glDeleteVertexArrays(1, &m_vao);
    glDeleteProgram(m_shader);

    this->doneCurrent();
}

void Realtime::initializeGL() {
    m_timer = startTimer(1000/60);
    m_elapsedTimer.start();

    // Initializing GL.
    // GLEW (GL Extension Wrangler) provides access to OpenGL functions.
    glewExperimental = GL_TRUE;
    GLenum err = glewInit();
    if (err != GLEW_OK) {
        std::cerr << "Error while initializing GL: " << glewGetErrorString(err) << std::endl;
    }
    std::cout << "Initialized GL: Version " << glewGetString(GLEW_VERSION) << std::endl;

    // Allows OpenGL to draw objects appropriately on top of one another
    glEnable(GL_DEPTH_TEST);
    // Tells OpenGL to only draw the front face
    glEnable(GL_CULL_FACE);
    glClearColor(0, 0, 0, 1);

    m_shader = ShaderLoader::createShaderProgram(":/resources/shaders/default.vert", ":/resources/shaders/default.frag");
    m_model = uniform("model");
    m_normal = uniform("normalMatrix");
    m_ambient = uniform("ambient");
    m_diffuse = uniform("diffuse");
    m_specular = uniform("specular");
    m_shininess = uniform("shininess");

    glGenBuffers(1, &m_vbo);
    glGenVertexArrays(1, &m_vao);
    glBindVertexArray(m_vao);
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), nullptr);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), reinterpret_cast<void *>(3 * sizeof(float)));
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    rebuildMeshes();
}

//pack into one vertex buff
void Realtime::rebuildMeshes() {
    int p1 = settings.shapeParameter1, p2 = settings.shapeParameter2;

    Cube cube;
    Cone cone;
    Cylinder cylinder;
    Sphere sphere;

    cube.updateParams(p1);
    cone.updateParams(p1, p2);
    cylinder.updateParams(p1, p2);
    sphere.updateParams(p1, p2);

    std::vector<float> data;
    const Shape *shapes[] = {&cube, &cone, &cylinder, &sphere};

    for (int i = 0; i < 4; ++i) {
        const auto &vertices = shapes[i]->generateShape();
        data.insert(data.end(), vertices.begin(), vertices.end());
        m_first[i+1] = data.size() / 6;
    }
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glBufferData(GL_ARRAY_BUFFER, data.size() * sizeof(float), data.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    m_tessellation = {p1, p2};
}

void Realtime::uploadLights() {
    int count = std::min<int>(8, m_scene.lights.size());
    glUniform1i(uniform("lightCount"), count);
    for (int i = 0; i < count; ++i) {
        const auto &light = m_scene.lights[i];
        std::string prefix = "lights[" + std::to_string(i) + "].";
        auto field = [&](const char *name) { return uniform((prefix + name).c_str()); };
        glUniform1i(field("type"), int(light.type));
        glUniform3fv(field("color"), 1, glm::value_ptr(light.color));
        glUniform3fv(field("position"), 1, glm::value_ptr(light.pos));
        glUniform3fv(field("direction"), 1, glm::value_ptr(light.dir));
        glUniform3fv(field("attenuation"), 1, glm::value_ptr(light.function));
        glUniform2f(field("angles"), light.angle, light.penumbra);
    }
    m_lightsChanged = false;
}

// paint (draw frame)
void Realtime::paintGL() {
    //start fresh frame and clear rpev
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    if (m_scene.shapes.empty() || settings.nearPlane >= settings.farPlane) return;
    if (m_tessellation != glm::ivec2(settings.shapeParameter1, settings.shapeParameter2)) rebuildMeshes();
    glUseProgram(m_shader);
    glBindVertexArray(m_vao);

    if (m_lightsChanged) uploadLights();

    const auto &camera = m_scene.cameraData;
    auto vp = viewProjection(camera, float(width()) / height(), settings.nearPlane, settings.farPlane);
    glUniformMatrix4fv(uniform("viewProjection"), 1, GL_FALSE, glm::value_ptr(vp));
    glUniform3fv(uniform("eye"), 1, glm::value_ptr(camera.pos));
    const auto &global = m_scene.globalData;

    for (const auto &shape : m_scene.shapes) {
        int i = int(shape.primitive.type);
        if (shape.primitive.type == PrimitiveType::PRIMITIVE_MESH) continue;
        const auto &material = shape.primitive.material;
        glUniformMatrix4fv(m_model, 1, GL_FALSE, glm::value_ptr(shape.ctm));
        glUniformMatrix3fv(m_normal, 1, GL_FALSE, glm::value_ptr(shape.normalMatrix));
        glUniform3fv(m_ambient, 1, glm::value_ptr(global.ka * material.cAmbient));
        glUniform3fv(m_diffuse, 1, glm::value_ptr(global.kd * material.cDiffuse));
        glUniform3fv(m_specular, 1, glm::value_ptr(global.ks * material.cSpecular));
        glUniform1f(m_shininess, material.shininess);
        glDrawArrays(GL_TRIANGLES, m_first[i], m_first[i+1] - m_first[i]);
    }
    glBindVertexArray(0);
    glUseProgram(0);
}

void Realtime::resizeGL(int w, int h) {
    glViewport(0, 0, qRound(w * devicePixelRatioF()), qRound(h * devicePixelRatioF()));
}

void Realtime::sceneChanged() {
    if (SceneParser::parse(settings.sceneFilePath, m_scene)) {
        m_lightsChanged = true;
        setFocus();
        update();
    }
}

void Realtime::settingsChanged() {
    update();
}

// ================== Camera Movement!

void Realtime::keyPressEvent(QKeyEvent *event) {
    m_keyMap[Qt::Key(event->key())] = true;
}

void Realtime::keyReleaseEvent(QKeyEvent *event) {
    m_keyMap[Qt::Key(event->key())] = false;
}

void Realtime::mousePressEvent(QMouseEvent *event) {
    if (event->buttons().testFlag(Qt::LeftButton)) {
        m_mouseDown = true;
        m_prev_mouse_pos = glm::vec2(event->position().x(), event->position().y());
    }
}

void Realtime::mouseReleaseEvent(QMouseEvent *event) {
    if (!event->buttons().testFlag(Qt::LeftButton)) {
        m_mouseDown = false;
    }
}

void Realtime::mouseMoveEvent(QMouseEvent *event) {
    if (m_mouseDown && !m_scene.shapes.empty()) {
        int posX = event->position().x();
        int posY = event->position().y();
        int deltaX = posX - m_prev_mouse_pos.x;
        int deltaY = posY - m_prev_mouse_pos.y;
        m_prev_mouse_pos = glm::vec2(posX, posY);

        auto &camera = m_scene.cameraData;
        auto yaw = rotation({0, 1, 0}, -.005f * deltaX);
        auto pitch = rotation(yaw * cameraRight(camera), -.005f * deltaY);
        auto turn = glm::mat4(pitch * yaw);
        camera.look = turn * camera.look;
        camera.up = turn * camera.up;

        update(); // asks for a PaintGL() call to occur
    }
}

void Realtime::timerEvent(QTimerEvent *event) {
    int elapsedms   = m_elapsedTimer.elapsed();
    float deltaTime = elapsedms * 0.001f;
    m_elapsedTimer.restart();

    if (m_scene.shapes.empty()) return;
    auto &camera = m_scene.cameraData;
    glm::vec3 move = float(m_keyMap[Qt::Key_W] - m_keyMap[Qt::Key_S]) * glm::normalize(glm::vec3(camera.look))
                   + float(m_keyMap[Qt::Key_D] - m_keyMap[Qt::Key_A]) * cameraRight(camera);
    move.y += m_keyMap[Qt::Key_Space] - (m_keyMap[Qt::Key_Control] || m_keyMap[Qt::Key_Meta]);
    if (glm::dot(move, move) > 0) {
        camera.pos += glm::vec4(glm::normalize(move) * (5.f * deltaTime), 0);
        update();
    }
}

// DO NOT EDIT
void Realtime::saveViewportImage(std::string filePath) {
    // Make sure we have the right context and everything has been drawn
    makeCurrent();

    GLint viewport[4];
    glGetIntegerv(GL_VIEWPORT, viewport);
    int fixedWidth = viewport[2];
    int fixedHeight = viewport[3];

    // Create Frame Buffer
    GLuint fbo;
    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);

    // Create a color attachment texture
    GLuint texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, fixedWidth, fixedHeight, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture, 0);

    // Optional: Create a depth buffer if your rendering uses depth testing
    GLuint rbo;
    glGenRenderbuffers(1, &rbo);
    glBindRenderbuffer(GL_RENDERBUFFER, rbo);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT, fixedWidth, fixedHeight);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, rbo);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "Error: Framebuffer is not complete!" << std::endl;
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        return;
    }

    // Render to the FBO
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glViewport(0, 0, fixedWidth, fixedHeight);

    // Clear and render your scene here
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    paintGL();

    // Read pixels from framebuffer
    std::vector<unsigned char> pixels(((fixedWidth * 3 + 3) & ~3) * fixedHeight);
    glReadPixels(0, 0, fixedWidth, fixedHeight, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());

    // Unbind the framebuffer to return to default rendering to the screen
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    // Convert to QImage
    QImage image(pixels.data(), fixedWidth, fixedHeight, QImage::Format_RGB888);
    QImage flippedImage = image.mirrored(); // Flip the image vertically

    // Save to file using Qt
    QString qFilePath = QString::fromStdString(filePath);
    if (!flippedImage.save(qFilePath)) {
        std::cerr << "Failed to save image to " << filePath << std::endl;
    }

    // Clean up
    glDeleteTextures(1, &texture);
    glDeleteRenderbuffers(1, &rbo);
    glDeleteFramebuffers(1, &fbo);
}
