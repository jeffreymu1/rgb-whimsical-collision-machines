#include "glrenderer.h"
#include "debug.h"

#include <QCoreApplication>
#include "shaderloader.h"

GLRenderer::GLRenderer(QWidget *parent)
    : QOpenGLWidget(parent)
{

}

void GLRenderer::finish()
{
    makeCurrent();

    // Task 19: Clean up your VBO and VAO memory here
    glDeleteBuffers(1, &m_vbo);
    glDeleteVertexArrays(1, &m_vao);

    glDeleteProgram(m_shader);
    doneCurrent();
}

void GLRenderer::initializeGL()
{
    // Initializes the GLEW library/provides access to OpenGL functions
    glewExperimental = GL_TRUE;
    GLenum err = glewInit();
    if (GLEW_OK != err) fprintf(stderr, "Error: %s\n", glewGetErrorString(err));
    fprintf(stdout, "Using GLEW %s\n", glewGetString(GLEW_VERSION));

    glViewport(0, 0, size().width(), size().height()); // Tells your computer the size of the screen it will draw to

    // Task 4: Set the clear color here
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);

    // Shader setup (DO NOT EDIT)
    m_shader = ShaderLoader::createShaderProgram(":/resources/shaders/default.vert", ":/resources/shaders/default.frag");

    // ================== Vertex Buffer Objects

    // Task 5: Generate a VBO here and store it in m_vbo
    glGenBuffers(1, &m_vbo);

    // Task 6: Bind the VBO you created here
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);

    // Task 8: Construct your std::vector of triangle data here | TASK 10: Add colors to your triangle here
    std::vector<GLfloat> triangleData = {
        -0.5f, -0.5f, 0.0f, 1.0f, 0.0f, 0.0f,
         0.5f, -0.5f, 0.0f, 0.0f, 1.0f, 0.0f,
         0.0f,  0.5f, 0.0f, 0.0f, 0.0f, 1.0f
    };

    // Task 9: Pass the triangle vector into your VBO here
    glBufferData(GL_ARRAY_BUFFER, triangleData.size() * sizeof(GLfloat), triangleData.data(), GL_STATIC_DRAW);

    // ================== Vertex Array Objects

    // Task 11: Generate a VAO here and store it in m_vao
    glGenVertexArrays(1, &m_vao);

    // Task 12: Bind the VAO you created here
    glBindVertexArray(m_vao);

    // Task 13: Add position and color attributes to your VAO here
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(GLfloat), nullptr);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(GLfloat), reinterpret_cast<void *>(3 * sizeof(GLfloat)));

    // Task 13: Verify your position and color attributes with our verifyVAO function
    verifyVAO(triangleData, 0, 3, 6 * sizeof(GLfloat), nullptr);
    verifyVAO(triangleData, 1, 3, 6 * sizeof(GLfloat), reinterpret_cast<void *>(3 * sizeof(GLfloat)));

    // ================== Returning to Default State

    // Task 14: Unbind your VBO and VAO here
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

void GLRenderer::paintGL()
{
    // Task 15: Clear the screen here
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // Bind the shader
    glUseProgram(m_shader);

    // Task 16: Bind your VAO here
    glBindVertexArray(m_vao);

    // Task 17: Draw your VAO here
    glDrawArrays(GL_TRIANGLES, 0, 3);

    // Task 18: Unbind your VAO here
    glBindVertexArray(0);

    // Unbind the shader
    glUseProgram(0);
}

void GLRenderer::resizeGL(int w, int h) {}
