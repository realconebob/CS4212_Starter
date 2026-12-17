/**
 * @file GLScene.hpp
 * @brief Turns the data SceneLoader parsed into triangles the GPU can draw
 * @version 0.1
 * @date 2026-12-17
 *
 * @copyright Copyright (c) 2026
 *
 */
#ifndef CS4212_GRAPHICS__OPENGL__GLSCENE__2612171930__
#define CS4212_GRAPHICS__OPENGL__GLSCENE__2612171930__

#include "SceneLoader.hpp"

#include <GL/glew.h>
#include <glm/glm.hpp>

#include <string>
#include <unordered_map>
#include <vector>

/// Shading values for one scene shader, laid out the way the fragment shader's uniforms want them
struct GLMaterial {
    glm::vec3 diffuse{0.5f}, specular{0.0f};
    float shininess = 1.0f;
    int mode = 1; // Matches fragment_normals.glsl: 1 = Lambertian, 2 = Blinn-Phong, 3 = normals
};

/// Triangles in local space. Interleaved position + normal (6 floats per vertex), optionally indexed
struct GLGeometry {
    std::vector<float> verts;
    std::vector<unsigned int> indices; // Empty means "draw verts in order"

    std::size_t vertexCount() const { return verts.size() / 6; }
    std::size_t triangleCount() const { return (indices.empty() ? vertexCount() : indices.size()) / 3; }
};

/// One draw call: which geometry, where it goes (Model matrix), and what it looks like
struct GLDrawItem {
    std::size_t geometry;
    glm::mat4 model{1.0f};
    std::string material;
};

struct GLLight {
    glm::vec3 pos, color;
};

/**
 * @brief Everything the rasterizer needs from a scene file, with no OpenGL calls, so it can be built and checked
 * without a window
 *
 * @note Spheres share a single unit-sphere geometry and are placed with their Model matrix. Triangles, planes and boxes
 * are batched into one geometry per (material, transform) so a scene like lotsOTriangles is a handful of draw calls
 */
struct GLSceneData {
    std::vector<GLGeometry> geometries;
    std::vector<GLDrawItem> items;
    std::unordered_map<std::string, GLMaterial> materials;
    std::vector<GLLight> lights;

    // Camera from the scene file
    glm::vec3 camPos{0.0f, 0.0f, 0.0f}, camDir{0.0f, 0.0f, -1.0f};
    float vfovDeg = 20.0f; // For the aspect ratio passed to build()

    glm::vec3 bgColor{0.0f};

    // World-space bounds of everything, used to pick near/far planes
    glm::vec3 boundsMin{0.0f}, boundsMax{0.0f};

    std::size_t triangleCount() const;

    /**
     * @param loader A loader the JSON parser has already filled. finalize() does not need to be called
     * @param aspect Window width / height, used for the vertical FOV
     * @param sceneDir Folder of the scene file, used to find OBJ meshes
     */
    static GLSceneData build(const cwrender::SceneLoader &loader, float aspect, const std::string &sceneDir);
};

/// GPU copy of a GLSceneData: one VAO per geometry. Needs a current OpenGL context
class GLSceneGPU {
    struct Buffers {
        GLuint vao = 0, vbo = 0, ebo = 0;
        GLsizei count = 0;
        bool indexed = false;
    };
    std::vector<Buffers> buffers_;

    public:
    explicit GLSceneGPU(const GLSceneData &data);
    ~GLSceneGPU();
    GLSceneGPU(const GLSceneGPU &) = delete;
    GLSceneGPU &operator=(const GLSceneGPU &) = delete;

    void draw(std::size_t geometry) const;
};

#endif
