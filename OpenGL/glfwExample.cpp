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
#include "GLScene.hpp"
#include "png++/png.hpp"
#include "SceneParser_JSON.hpp"

#include <filesystem>
#include <memory>
#include <string>

// INCLUDE ORDER MATTERS! INCLUDE THESE AS FAR DOWN AS POSSIBLE!!!
#include "Renderer.hpp"
#include "Camera.hpp"

int CheckGLErrors(const char *s)
{
    int errCount = 0;
    return errCount;
}

/// Write what's currently in the back buffer to a PNG. Call after drawing and before glfwSwapBuffers
void saveScreenshot(GLFWwindow *window, const std::string &path) {
    int w = 0, h = 0;
    glfwGetFramebufferSize(window, &w, &h);
    std::vector<unsigned char> pixels(std::size_t(w) * h * 3);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadBuffer(GL_BACK);
    glReadPixels(0, 0, w, h, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());

    // OpenGL's rows start at the bottom, PNG's at the top
    png::image<png::rgb_pixel> img(w, h);
    for (int y = 0; y < h; y++) {
        const unsigned char *row = &pixels[std::size_t(h - 1 - y) * w * 3];
        for (int x = 0; x < w; x++) img[y][x] = png::rgb_pixel(row[x * 3], row[x * 3 + 1], row[x * 3 + 2]);
    }
    img.write(path);
    std::cout << "Saved " << path << std::endl;
}

int main(int argc, char *argv[]) {
    // Usage: glfwExample [scene.json] [output.png]   (run from the project root so the shaders are found)
    // With output.png given, renders one frame from the scene's camera, saves it, and exits
    const std::string scenePath = (argc > 1) ? argv[1] : "sceneData/scenes_A/spheresAndTriangles.json";
    const std::string oneShotPath = (argc > 2) ? argv[2] : "";
    const float gamma = 2.2f; // Same default as ts_gold; set <= 0 to see the linear output

    // Parse the scene with the same loader the ray tracer uses. finalize() is never called: it builds the
    // ray-tracer scene (and throws on boxes/meshes), while we only want the parsed descriptions
    cwrender::Scene3D unusedRayTracerScene;
    auto loader = std::make_shared<cwrender::SceneLoader>(unusedRayTracerScene, false);
    SceneParser_JSON(loader).parseFileData(scenePath);

    OGLRenderer renderer = OGLRenderer();
    renderer.init_opengl();

    OGLCamera camera = OGLCamera();
    camera.init_window();

    /* Make the window's context current */
    glfwMakeContextCurrent(camera.get_window());

    glewExperimental = GL_TRUE;
    renderer.init_glew();
    renderer.print_renderversion();

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    renderer.setClearColor({0.125, 0.125, 0.125, 1.0});

    camera.init_glViewport();

    /** Build the scene's triangles and copy them to the GPU */
    const float aspect = float(camera.windowWidth()) / float(camera.windowHeight());
    const GLSceneData sceneData = GLSceneData::build(*loader, aspect, std::filesystem::path(scenePath).parent_path().string());
    std::cout << "Loaded " << scenePath << ": " << sceneData.triangleCount() << " triangles in "
              << sceneData.items.size() << " draw calls" << std::endl;
    auto sceneGPU = std::make_unique<GLSceneGPU>(sceneData); // Freed before glfwTerminate(), while the context still exists
    // No clear colour from the scene: like the ray tracer, the background is the sky gradient (sky shaders below)

    /** Make a shader */
    // Create a shader using my GLSLObject class
    sivelab::GLSLObject shader;
    shader.addShader( "./OpenGL/shaders/vertex_normals.glsl", sivelab::GLSLObject::VERTEX_SHADER );
    shader.addShader( "./OpenGL/shaders/fragment_normals.glsl", sivelab::GLSLObject::FRAGMENT_SHADER );
    // Run the example program from the project source or it won't find these shaders
    shader.createProgram();

    // Background: a full-screen triangle that draws the ray tracer's sky gradient
    sivelab::GLSLObject skyShader;
    skyShader.addShader( "./OpenGL/shaders/sky_vertex.glsl", sivelab::GLSLObject::VERTEX_SHADER );
    skyShader.addShader( "./OpenGL/shaders/sky_fragment.glsl", sivelab::GLSLObject::FRAGMENT_SHADER );
    skyShader.createProgram();
    GLuint skyInvViewProjID = skyShader.createUniform("invViewProj");
    GLuint skyViewPosID     = skyShader.createUniform("viewPos");
    GLuint skyGammaID       = skyShader.createUniform("gamma");
    GLuint skyVAO;
    glGenVertexArrays(1, &skyVAO); // Core profile needs a VAO bound to draw, even with no vertex data

    //// Make the uniform matrix work
    GLuint projMatrixID, viewMatrixID, modelMatrixID;
    projMatrixID = shader.createUniform( "projMatrix" );
    viewMatrixID = shader.createUniform( "viewMatrix" );
    modelMatrixID = shader.createUniform("modelMatrix");

    // Camera basis from the scene file. W points backwards (away from the view direction), like the ray tracer
    glm::vec3 m_pos = sceneData.camPos;
    glm::vec3 m_W = -sceneData.camDir;
    // Scene files have no up vector. Use +y, unless the camera looks straight up/down (e.g. StanfordBunny.json),
    // where cross(up, W) would be zero and the whole basis NaN
    const glm::vec3 up = (std::abs(m_W.y) > 0.999f) ? glm::vec3(0, 0, -1) : glm::vec3(0, 1, 0);
    glm::vec3 m_U = glm::normalize(glm::cross(up, m_W));
    glm::vec3 m_V = glm::cross(m_W, m_U);

    // Near/far from the scene's size, so both tiny and huge scenes keep usable depth precision
    const glm::vec3 sceneCenter = 0.5f * (sceneData.boundsMin + sceneData.boundsMax);
    const float sceneRadius = 0.5f * glm::length(sceneData.boundsMax - sceneData.boundsMin);
    const float farPlane = glm::length(m_pos - sceneCenter) + sceneRadius * 2.0f + 1.0f;
    const float nearPlane = farPlane * 1e-4f;
    const glm::mat4 M_proj = glm::perspective(glm::radians(sceneData.vfovDeg), aspect, nearPlane, farPlane);

    // The shaders handle one point light. Fall back to a white light at the camera if the scene has none
    GLLight light = sceneData.lights.empty() ? GLLight{m_pos, glm::vec3(1.0f)} : sceneData.lights.front();
    if (sceneData.lights.size() > 1)
        std::cerr << "Scene has " << sceneData.lights.size() << " lights, only the first is used" << std::endl;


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
    GLuint gammaID        = shader.createUniform("gamma");

    int shadingOverride = 0; // 0 = each material's own model, 1 = Lambertian, 2 = Blinn-Phong, 3 = normals
    bool pressed = false, screenshotPressed = false, screenshotRequested = false;
    int screenshotCount = 0;
    const std::string sceneName = std::filesystem::path(scenePath).stem().string();

    /* Loop until the user closes the window */
    double timeDiff = 0.0, startFrameTime = 0.0, endFrameTime = 0.0;
    while (!glfwWindowShouldClose(camera.get_window()))
    {
        endFrameTime = glfwGetTime();
        timeDiff = endFrameTime - startFrameTime;
        startFrameTime = glfwGetTime();

        // Clear the window's buffer (or clear the screen to our
        // background color)
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glm::mat4 M_view = glm::lookAt( m_pos, m_pos - m_W, m_V );

        // Sky first, without depth testing, so everything else draws over it
        glDisable(GL_DEPTH_TEST);
        skyShader.activate();
        glm::mat4 M_invViewProj = glm::inverse(M_proj * M_view);
        glUniformMatrix4fv(skyInvViewProjID, 1, GL_FALSE, glm::value_ptr(M_invViewProj));
        glUniform3fv(skyViewPosID, 1, glm::value_ptr(m_pos));
        glUniform1f(skyGammaID, gamma);
        glBindVertexArray(skyVAO);
        glDrawArrays(GL_TRIANGLES, 0, 3);
        glBindVertexArray(0);
        skyShader.deactivate();
        glEnable(GL_DEPTH_TEST);

        /* Render your objects here */
        shader.activate();

        // Per-frame uniforms
        glUniformMatrix4fv(projMatrixID, 1, GL_FALSE, glm::value_ptr(M_proj));
        glUniformMatrix4fv(viewMatrixID, 1, GL_FALSE, glm::value_ptr( M_view ));
        glUniform3fv(lightPosID, 1, glm::value_ptr(light.pos));
        glUniform3fv(lightColorID, 1, glm::value_ptr(light.color));
        glUniform3fv(viewPosID, 1, glm::value_ptr(m_pos));   // updates as WASD moves the camera
        glUniform3f(ambientID, 0.0f, 0.0f, 0.0f); // The ray tracer has no ambient term
        glUniform1f(gammaID, gamma);

        // Per-object uniforms: Model matrix, its normal matrix, and the material
        for (const GLDrawItem &item : sceneData.items) {
            const GLMaterial &mat = sceneData.materials.at(item.material);
            glm::mat3 M_normal = glm::transpose(glm::inverse(glm::mat3(item.model)));

            glUniformMatrix4fv(modelMatrixID, 1, GL_FALSE, glm::value_ptr(item.model));
            glUniformMatrix3fv(normalMatrixID, 1, GL_FALSE, glm::value_ptr(M_normal));
            glUniform3fv(diffuseID, 1, glm::value_ptr(mat.diffuse));
            glUniform3fv(specularID, 1, glm::value_ptr(mat.specular));
            glUniform1f(shininessID, mat.shininess);
            glUniform1i(modeID, shadingOverride ? shadingOverride : mat.mode);

            sceneGPU->draw(item.geometry);
        }
        shader.deactivate();

        if (!oneShotPath.empty()) {
            saveScreenshot(camera.get_window(), oneShotPath);
            break;
        }
        if (screenshotRequested) {
            saveScreenshot(camera.get_window(), "opengl_" + sceneName + "_" + std::to_string(screenshotCount++) + ".png");
            screenshotRequested = false;
        }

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
            shadingOverride = (shadingOverride + 1) % 4;
            pressed = true;
        }
        if(!(glfwGetKey(camera.get_window(), GLFW_KEY_F) == GLFW_PRESS)) {pressed = false;}

        // P: save a screenshot of the next frame to opengl_<scene>_<n>.png in the current folder
        bool pDown = glfwGetKey(camera.get_window(), GLFW_KEY_P) == GLFW_PRESS;
        if (pDown && !screenshotPressed) screenshotRequested = true;
        screenshotPressed = pDown;

        if (glfwGetKey(camera.get_window(), GLFW_KEY_T) == GLFW_PRESS) {
        std::cout << "fps: " << 1.0 / timeDiff << std::endl;
        }

        if (glfwGetKey( camera.get_window(), GLFW_KEY_ESCAPE ) == GLFW_PRESS) {
            glfwSetWindowShouldClose(camera.get_window(), 1);
        }
    }

    glDeleteVertexArrays(1, &skyVAO);
    sceneGPU.reset();
    glfwTerminate();
    return 0;
}
