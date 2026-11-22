#include "cwrender/Helpers.hpp"

#include <cstdlib>
#include <glm/ext/matrix_clip_space.hpp>
#include <glm/trigonometric.hpp>
#include <iostream>
#include <vector>

#include <GL/glew.h>
#include <GLFW/glfw3.h>

#define GLM_FORCE_RADIANS
#include "glm/glm.hpp"
#include "glm/gtc/matrix_transform.hpp"
#include "glm/gtc/type_ptr.hpp"

#include "GLSL.h"

// INCLUDE ORDER MATTERS! INCLUDE THIS AS FAR DOWN AS POSSIBLE!!!
#include "Camera.hpp"

int CheckGLErrors(const char *s)
{
    int errCount = 0;
    return errCount;
}

int main(void)
{
    /* Initialize the library */
    if (!glfwInit()) {
        exit (-1);
    }
    // throw std::runtime_error("Error! initialization of glfw failed!");

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);

    OGLCamera camera = OGLCamera();

    /* Make the window's context current */
    glfwMakeContextCurrent(camera.get_window());

    glewExperimental = GL_TRUE;
    GLenum err=glewInit();
    if(err != GLEW_OK) {
        std::cerr <<"GLEW Error! glewInit failed, exiting."<< std::endl;
        exit(EXIT_FAILURE);
    }

    const GLubyte* renderer = glGetString (GL_RENDERER);
    const GLubyte* version = glGetString (GL_VERSION);
    std::cout << "Renderer: " << renderer << std::endl;
    std::cout << "OpenGL version supported: " << version << std::endl;

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glClearColor(0.125, 0.125, 0.125, 1.0);

    camera.init_glViewport();

    GLint major_version;
    glGetIntegerv(GL_MAJOR_VERSION, &major_version);
    std::cout << "GL_MAJOR_VERSION: " << major_version << std::endl;

    double timeDiff = 0.0, startFrameTime = 0.0, endFrameTime = 0.0;

    /** Create the storage necessary for the first triangle */
    // create a Vertex Array Buffer to hold our triangle data
    GLuint m_triangleVBO[2]{};
    glGenBuffers(1, m_triangleVBO);
    glBindBuffer(GL_ARRAY_BUFFER, m_triangleVBO[0]);

    // this is the actual triangle data that will be copied to
    // the GPU memory
    std::vector<float> host_VertexBuffer{
        // pos               // normal
        -3.0f, -3.0f, 0.0f,  0.0f, 0.0f, 1.0f,
        3.0f, -3.0f, 0.0f,   0.0f, 0.0f, 1.0f,
        1.5f, 3.0f, 0.0f,    0.0f, 0.0f, 1.0f
    };

    int numBytes = host_VertexBuffer.size() * sizeof(float);

    // copy the numBytes from host_VertexBuffer t the GPU and store in
    // the currently bound VBO
    glBufferData(GL_ARRAY_BUFFER, numBytes, host_VertexBuffer.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    // once copied, we no longer need the data on the host
    host_VertexBuffer.clear();

    /** Create Vertex Array Objects */
    // create a vertex array object that will map the attributes in
    // our vertex buffer to different location attributes for our
    // shaders
    GLuint m_VAO;
    glGenVertexArrays(1, &m_VAO);
    glBindVertexArray(m_VAO);

    glBindBuffer(GL_ARRAY_BUFFER, m_triangleVBO[0]);

    // VAO details here - we only have 1 attribute or location
    // (Position of the vertex)
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(GLfloat), (void*)0);

    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(GLfloat), (void*)(3*sizeof(GLfloat)));

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    /** Make a shader */
    // Create a shader using my GLSLObject class
    sivelab::GLSLObject shader;
    shader.addShader( "./OpenGL/shaders/vertex_normals.glsl", sivelab::GLSLObject::VERTEX_SHADER );
    shader.addShader( "./OpenGL/shaders/fragment_normals.glsl", sivelab::GLSLObject::FRAGMENT_SHADER );
    // Run the example program from the project source or it won't find these shaders
    shader.createProgram();

    //// Make the uniform matrix work
    GLuint projMatrixID, viewMatrixID, modelMatrixID;
    projMatrixID = shader.createUniform( "projMatrix" );
    viewMatrixID = shader.createUniform( "viewMatrix" );
    modelMatrixID = shader.createUniform("modelMatrix");

    glm::vec3 m_pos = camera.pos(), m_viewDir = camera.viewdir();
    glm::vec3 m_U = camera.U(), m_V = camera.V(), m_W = camera.W();

    glm::vec3 lightPos(4.0f, 4.0f, 5.0f);


    /// Setting up uniforms
    GLuint normalMatrixID = shader.createUniform("normalMatrix");
    GLuint lightPosID     = shader.createUniform("lightPos");
    GLuint lightColorID   = shader.createUniform("lightColor");
    GLuint viewPosID      = shader.createUniform("viewPos");
    GLuint diffuseID      = shader.createUniform("diffuseColor");
    GLuint specularID     = shader.createUniform("specularColor");
    GLuint shininessID    = shader.createUniform("shininess");
    GLuint ambientID      = shader.createUniform("ambient");
    GLuint modeID         = shader.createUniform("shadingMode");

    int shadingMode = 1; // 1 = Lambertian, 2 = Blinn-Phong
    bool pressed = false;

    /* Loop until the user closes the window */
    while (!glfwWindowShouldClose(camera.get_window()))
    {
        endFrameTime = glfwGetTime();
        timeDiff = endFrameTime - startFrameTime;
        startFrameTime = glfwGetTime();

        // Clear the window's buffer (or clear the screen to our
        // background color)
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glm::mat4 M_view = glm::lookAt( m_pos, m_pos - m_W, m_V );
        glm::mat4 M_model = glm::rotate(glm::mat4(1.0f),(float)glfwGetTime(),glm::vec3(0, 1, 0));

        /* Render your objects here */
        shader.activate();

        // copy from the host to the device the view matrix and the projection matrix
        glUniformMatrix4fv(projMatrixID, 1, GL_FALSE, glm::value_ptr( *camera.get_persp()));
        glUniformMatrix4fv(viewMatrixID, 1, GL_FALSE, glm::value_ptr( M_view ));
        glUniformMatrix4fv(modelMatrixID, 1, GL_FALSE, glm::value_ptr(M_model));


        /// Shader transforms
        glm::mat3 M_normal = glm::transpose(glm::inverse(glm::mat3(M_model)));
        glUniformMatrix3fv(normalMatrixID, 1, GL_FALSE, glm::value_ptr(M_normal));

        glUniform3fv(lightPosID, 1, glm::value_ptr(lightPos));
        glUniform3f(lightColorID, 1.0f, 1.0f, 1.0f);
        glUniform3fv(viewPosID, 1, glm::value_ptr(m_pos));   // updates as WASD moves the camera
        glUniform3f(diffuseID, 0.8f, 0.3f, 0.3f);
        glUniform3f(specularID, 1.0f, 1.0f, 1.0f);
        glUniform1f(shininessID, 32.0f);
        glUniform3f(ambientID, 0.05f, 0.05f, 0.05f);
        glUniform1i(modeID, shadingMode);

        glBindVertexArray(m_VAO);
        glDrawArrays(GL_TRIANGLES, 0, 3);
        glBindVertexArray(0);
        shader.deactivate();

        // Swap the front and back buffers
        glfwSwapBuffers(camera.get_window());

        /* Poll for and process events */
        glfwPollEvents();

        float moveRatePerFrame = 2.0f;
        float deltaMovePerFrame = moveRatePerFrame * timeDiff;

        if (glfwGetKey(camera.get_window(), GLFW_KEY_W) == GLFW_PRESS) {m_pos = m_pos - m_V * deltaMovePerFrame;}
        if (glfwGetKey(camera.get_window(), GLFW_KEY_A) == GLFW_PRESS) {m_pos = m_pos + m_U * deltaMovePerFrame;}
        if (glfwGetKey(camera.get_window(), GLFW_KEY_S) == GLFW_PRESS) {m_pos = m_pos + m_V * deltaMovePerFrame;}
        if (glfwGetKey(camera.get_window(), GLFW_KEY_D) == GLFW_PRESS) {m_pos = m_pos - m_U * deltaMovePerFrame;}
        if (glfwGetKey(camera.get_window(), GLFW_KEY_Q) == GLFW_PRESS) {m_pos = m_pos - m_W * deltaMovePerFrame;}
        if (glfwGetKey(camera.get_window(), GLFW_KEY_E) == GLFW_PRESS) {m_pos = m_pos + m_W * deltaMovePerFrame;}

        if(glfwGetKey(camera.get_window(), GLFW_KEY_F) == GLFW_PRESS && !pressed) {
            shadingMode = (shadingMode % 3) + 1;
            pressed = true;
        }
        if(!(glfwGetKey(camera.get_window(), GLFW_KEY_F) == GLFW_PRESS)) {pressed = false;}

        if (glfwGetKey(camera.get_window(), GLFW_KEY_T) == GLFW_PRESS) {
        std::cout << "fps: " << 1.0 / timeDiff << std::endl;
        }

        if (glfwGetKey( camera.get_window(), GLFW_KEY_ESCAPE ) == GLFW_PRESS) {
            glfwSetWindowShouldClose(camera.get_window(), 1);
        }
    }

    glfwTerminate();
    return 0;
}
