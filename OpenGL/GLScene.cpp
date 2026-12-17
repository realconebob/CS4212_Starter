/**
 * @file GLScene.cpp
 * @brief Tessellation of scene shapes and upload to the GPU
 * @version 0.1
 * @date 2026-12-17
 *
 * @copyright Copyright (c) 2026
 *
 */
#include "GLScene.hpp"

#include "model_obj.h"

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <limits>
#include <map>
#include <numbers>
#include <stdexcept>
#include <utility>

namespace {

using ShapeDesc = ISceneLoader::ShapeDesc;

glm::vec3 toGlm(const ISceneLoader::vec &v) { return {v.x, v.y, v.z}; }
glm::vec3 toGlm(const cwrender::SceneLoader::Vec3 &v) { return {float(v[0]), float(v[1]), float(v[2])}; }

void pushVertex(GLGeometry &g, const glm::vec3 &p, const glm::vec3 &n) {
    g.verts.insert(g.verts.end(), {p.x, p.y, p.z, n.x, n.y, n.z});
}

/// Flat-shaded triangle. Counter-clockwise a->b->c is the front face, same as Triangle3's normal
void pushTriangle(GLGeometry &g, const glm::vec3 &a, const glm::vec3 &b, const glm::vec3 &c) {
    glm::vec3 n = glm::cross(b - a, c - a);
    float len = glm::length(n);
    if (len == 0.0f) return; // Degenerate, nothing to draw
    n /= len;
    pushVertex(g, a, n);
    pushVertex(g, b, n);
    pushVertex(g, c, n);
}

void pushQuad(GLGeometry &g, const glm::vec3 &a, const glm::vec3 &b, const glm::vec3 &c, const glm::vec3 &d) {
    pushTriangle(g, a, b, c);
    pushTriangle(g, a, c, d);
}

/// Same corner logic as Plane3: find the flat axis, then build the other two corners
void pushPlane(GLGeometry &g, const glm::vec3 &bl, const glm::vec3 &tr) {
    int flat = 3;
    for (int i = 0; i < 3; i++) if (bl[i] == tr[i]) { flat = i; break; }
    const int swapAxis = (flat == 1) ? 2 : 1;
    glm::vec3 tl = bl, br = tr;
    tl[swapAxis] = tr[swapAxis];
    br[swapAxis] = bl[swapAxis];
    pushQuad(g, bl, br, tr, tl);
}

/// Axis-aligned box, 12 triangles wound so every face is front facing from outside
void pushBox(GLGeometry &g, const glm::vec3 &lo, const glm::vec3 &hi) {
    const glm::vec3
        p000{lo.x, lo.y, lo.z}, p100{hi.x, lo.y, lo.z}, p010{lo.x, hi.y, lo.z}, p110{hi.x, hi.y, lo.z},
        p001{lo.x, lo.y, hi.z}, p101{hi.x, lo.y, hi.z}, p011{lo.x, hi.y, hi.z}, p111{hi.x, hi.y, hi.z};
    pushQuad(g, p001, p101, p111, p011); // +z
    pushQuad(g, p100, p000, p010, p110); // -z
    pushQuad(g, p101, p100, p110, p111); // +x
    pushQuad(g, p000, p001, p011, p010); // -x
    pushQuad(g, p011, p111, p110, p010); // +y
    pushQuad(g, p000, p100, p101, p001); // -y
}

/// Unit sphere at the origin with smooth normals. Placed and sized by its Model matrix
GLGeometry makeUnitSphere(int stacks = 32, int slices = 64) {
    GLGeometry g;
    const float pi = std::numbers::pi_v<float>;
    for (int i = 0; i <= stacks; i++) {
        float phi = pi * float(i) / float(stacks); // 0 at +y, pi at -y
        for (int j = 0; j <= slices; j++) {
            float theta = 2.0f * pi * float(j) / float(slices);
            glm::vec3 p{std::sin(phi) * std::cos(theta), std::cos(phi), -std::sin(phi) * std::sin(theta)};
            pushVertex(g, p, p); // On a unit sphere the position is the normal
        }
    }
    const unsigned int row = slices + 1;
    for (int i = 0; i < stacks; i++) {
        for (int j = 0; j < slices; j++) {
            unsigned int a = i * row + j, b = a + row, c = b + 1, d = a + 1;
            // Skip the zero-area triangles at the poles
            if (i != 0) g.indices.insert(g.indices.end(), {a, b, d});
            if (i != stacks - 1) g.indices.insert(g.indices.end(), {d, b, c});
        }
    }
    return g;
}

bool loadObj(const std::string &path, GLGeometry &g) {
    ModelOBJ obj;
    if (!obj.import(path.c_str())) return false;
    if (!obj.hasNormals()) {
        obj.destroy();
        if (!obj.import(path.c_str(), true)) return false;
    }
    g.verts.reserve(std::size_t(obj.getNumberOfVertices()) * 6);
    for (int i = 0; i < obj.getNumberOfVertices(); i++) {
        const ModelOBJ::Vertex &v = obj.getVertex(i);
        pushVertex(g, {v.position[0], v.position[1], v.position[2]}, {v.normal[0], v.normal[1], v.normal[2]});
    }
    const int *idx = obj.getIndexBuffer();
    g.indices.assign(idx, idx + obj.getNumberOfIndices());
    return true;
}

GLMaterial toMaterial(const ISceneLoader::ShaderDesc &d) {
    GLMaterial m;
    m.diffuse = toGlm(d.diffuse.data);
    m.specular = toGlm(d.specular.data);
    m.shininess = d.phongExp;
    if (d.type == "BlinnPhong" || d.type == "Phong") m.mode = 2;
    else if (d.type == "Normal") m.mode = 3;
    else {
        m.mode = 1;
        if (d.type != "Lambertian" && d.type != "Diffuse")
            std::fprintf(stderr, "GLScene: shader '%s' of type '%s' drawn as Lambertian\n", d.name.c_str(), d.type.c_str());
    }
    return m;
}

void growBounds(GLSceneData &s, const GLGeometry &g, const glm::mat4 &model) {
    for (std::size_t i = 0; i < g.verts.size(); i += 6) {
        glm::vec3 p = glm::vec3(model * glm::vec4(g.verts[i], g.verts[i + 1], g.verts[i + 2], 1.0f));
        s.boundsMin = glm::min(s.boundsMin, p);
        s.boundsMax = glm::max(s.boundsMax, p);
    }
}

} // namespace

std::size_t GLSceneData::triangleCount() const {
    std::size_t n = 0;
    for (const auto &item : items) n += geometries[item.geometry].triangleCount();
    return n;
}

GLSceneData GLSceneData::build(const cwrender::SceneLoader &loader, float aspect, const std::string &sceneDir) {
    GLSceneData s;

    if (loader.cameras().empty()) throw std::runtime_error("GLScene: scene has no camera");
    const auto &cam = loader.cameras()[0];
    s.camPos = toGlm(cam.position);
    s.camDir = glm::normalize(toGlm(cam.viewDir));
    s.vfovDeg = float(loader.verticalFovDeg(aspect, 0));
    s.bgColor = toGlm(loader.backgroundColor());

    for (const auto &l : loader.pointLights()) s.lights.push_back({toGlm(l.pos), toGlm(l.color)});
    for (const auto &[name, d] : loader.shaders()) s.materials[name] = toMaterial(d);

    // Batches for flat geometry, keyed by material + transform so each batch is one draw call
    std::map<std::pair<std::string, std::array<float, 16>>, std::size_t> batches;
    auto batchFor = [&](const ShapeDesc &d) -> GLGeometry & {
        std::array<float, 16> key{};
        std::memcpy(key.data(), &d.localXForm[0][0], sizeof(key));
        auto [it, inserted] = batches.try_emplace({d.shaderNameReference, key}, s.geometries.size());
        if (inserted) {
            s.geometries.emplace_back();
            s.items.push_back({it->second, d.localXForm, d.shaderNameReference});
        }
        return s.geometries[it->second];
    };

    std::size_t sphereGeom = std::numeric_limits<std::size_t>::max();

    for (const ShapeDesc &d : loader.shapes()) {
        if (!s.materials.count(d.shaderNameReference))
            throw std::runtime_error("GLScene: shape '" + d.name + "' references unknown shader '" + d.shaderNameReference + "'");

        if (d.type == "triangle") {
            pushTriangle(batchFor(d), toGlm(d.v0), toGlm(d.v1), toGlm(d.v2));
        } else if (d.type == "plane") {
            pushPlane(batchFor(d), toGlm(d.minPt), toGlm(d.maxPt));
        } else if (d.type == "box") {
            pushBox(batchFor(d), toGlm(d.minPt), toGlm(d.maxPt));
        } else if (d.type == "sphere") {
            if (sphereGeom == std::numeric_limits<std::size_t>::max()) {
                sphereGeom = s.geometries.size();
                s.geometries.push_back(makeUnitSphere());
            }
            // Local space: unit sphere. Model: the file's transform, then move/scale the unit sphere into place
            glm::mat4 model = glm::translate(d.localXForm, toGlm(d.center));
            model = glm::scale(model, glm::vec3(d.radius));
            s.items.push_back({sphereGeom, model, d.shaderNameReference});
        } else if (d.type == "mesh") {
            std::string path = (std::filesystem::path(sceneDir) / d.meshFilePath).string();
            GLGeometry g;
            if (!loadObj(path, g)) {
                std::fprintf(stderr, "GLScene: could not load mesh '%s', skipping\n", path.c_str());
                continue;
            }
            s.items.push_back({s.geometries.size(), d.localXForm, d.shaderNameReference});
            s.geometries.push_back(std::move(g));
        } else {
            std::fprintf(stderr, "GLScene: unsupported shape type '%s' ('%s'), skipping\n", d.type.c_str(), d.name.c_str());
        }
    }

    s.boundsMin = glm::vec3(std::numeric_limits<float>::max());
    s.boundsMax = glm::vec3(std::numeric_limits<float>::lowest());
    for (const auto &item : s.items) growBounds(s, s.geometries[item.geometry], item.model);
    if (s.items.empty()) s.boundsMin = s.boundsMax = glm::vec3(0.0f);

    return s;
}

GLSceneGPU::GLSceneGPU(const GLSceneData &data) {
    buffers_.resize(data.geometries.size());
    for (std::size_t i = 0; i < data.geometries.size(); i++) {
        const GLGeometry &g = data.geometries[i];
        Buffers &b = buffers_[i];

        glGenVertexArrays(1, &b.vao);
        glBindVertexArray(b.vao);

        glGenBuffers(1, &b.vbo);
        glBindBuffer(GL_ARRAY_BUFFER, b.vbo);
        glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(g.verts.size() * sizeof(float)), g.verts.data(), GL_STATIC_DRAW);

        // location 0: position, location 1: normal (see vertex_normals.glsl)
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(GLfloat), (void *)0);
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(GLfloat), (void *)(3 * sizeof(GLfloat)));

        if (!g.indices.empty()) {
            glGenBuffers(1, &b.ebo);
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, b.ebo);
            glBufferData(GL_ELEMENT_ARRAY_BUFFER, GLsizeiptr(g.indices.size() * sizeof(unsigned int)), g.indices.data(), GL_STATIC_DRAW);
            b.indexed = true;
            b.count = GLsizei(g.indices.size());
        } else {
            b.count = GLsizei(g.vertexCount());
        }

        glBindVertexArray(0); // Unbind the VAO first so it keeps its element buffer binding
        glBindBuffer(GL_ARRAY_BUFFER, 0);
    }
}

GLSceneGPU::~GLSceneGPU() {
    for (Buffers &b : buffers_) {
        glDeleteBuffers(1, &b.vbo);
        if (b.ebo) glDeleteBuffers(1, &b.ebo);
        glDeleteVertexArrays(1, &b.vao);
    }
}

void GLSceneGPU::draw(std::size_t geometry) const {
    const Buffers &b = buffers_[geometry];
    glBindVertexArray(b.vao);
    if (b.indexed) glDrawElements(GL_TRIANGLES, b.count, GL_UNSIGNED_INT, (void *)0);
    else glDrawArrays(GL_TRIANGLES, 0, b.count);
    glBindVertexArray(0);
}
