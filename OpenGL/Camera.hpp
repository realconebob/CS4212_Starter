/**
 * @file Camera.hpp
 * @author Connor Walstrom (walst110@umn.edu)
 * @brief
 * @version 0.1
 * @date 2026-11-21
 *
 * @copyright Copyright (c) 2026
 *
 */

#ifndef CS4212_GRAPHICS__OPENGL__CAMERA__30575128852865___
#define CS4212_GRAPHICS__OPENGL__CAMERA__30575128852865___

#include <GLFW/glfw3.h>
#include <glm/ext/matrix_clip_space.hpp>
#include <glm/ext/matrix_float4x4.hpp>
#include <glm/fwd.hpp>
#include <memory>
#include <stdexcept>
#include <iostream>

class OGLCamera {
    int window_width_, plane_width_;
    float aspect_ratio_, fovy_;

    int fb_width_ = 0, fb_height_ = 0;

    glm::vec3 pos_ = glm::vec3(0,0,25), viewdir_ = glm::vec3(0,0,-1);
    glm::vec3 U_ = glm::vec3(1,0,0), V_ = glm::vec3(0,1,0), W_ = glm::vec3(0,0,1);

    std::unique_ptr<glm::mat4> ortho_, persp_;
    GLFWwindow* window_;

    public:
    OGLCamera(int winwidth = 1000, float aspect = 1.0, int plane_width = static_cast<int>(15.0 / 2.0), float fovy = glm::radians(20.0f)):
        window_width_(winwidth), aspect_ratio_(aspect), plane_width_(plane_width), fovy_(fovy), window_(nullptr) {
        ortho_ = std::make_unique<glm::mat4>(glm::ortho(left(), right(), bottom(), top(), near(), far()));
        persp_ = std::make_unique<glm::mat4>(glm::perspective(fovy_, aspect_ratio_, near(), far()));
    }

    // Wrote this to provide a camera to a renderer, but that caused issues with things being called before they should, so I'm not bothering anymore
    OGLCamera(OGLCamera&& other) {
        window_width_ = other.window_width_, plane_width_ = other.plane_width_;
        aspect_ratio_ = other.aspect_ratio_, fovy_ = other.fovy_;

        fb_width_ = other.fb_width_, fb_height_ = other.fb_height_;

        pos_ = other.pos_, viewdir_ = other.viewdir_;
        U_ = other.U_, V_ = other.V_, W_ = other.W_;

        window_ = other.window_;

        ortho_ = std::move(other.ortho_);
        persp_ = std::move(other.persp_);
    }

    void init_glViewport() {
        if(!window_) throw std::logic_error("Window has not been initialized");
        glfwGetFramebufferSize(window_, &fb_width_, &fb_height_);
        glViewport(0, 0, fb_width_, fb_height_);
    }

    void init_window() {
        if(window_) return;
        window_ = glfwCreateWindow(windowWidth(), windowHeight(), "GLFW Example", NULL, NULL);
        if (!window_) {
            std::cerr << "GLFW did not create a window!" << std::endl;

            glfwTerminate();
            exit(-1);
        }
    }

    const GLFWwindow* get_window() const {return window_;}
    GLFWwindow* get_window() {return window_;}

    const glm::mat4* get_ortho() const {return ortho_.get();}
    glm::mat4* get_ortho() {return ortho_.get();}

    const glm::mat4* get_persp() const {return persp_.get();}
    glm::mat4* get_persp() {return persp_.get();}


    int windowWidth() const {return window_width_;}
    int windowHeight() const {return window_width_ / aspect_ratio_;}

    float halfWidth()   const {return plane_width_ / 2.0;}
    float halfHeight()  const {return halfWidth() / aspect_ratio_;}

    float left()    const {return -halfWidth();}
    float right()   const {return halfWidth();}
    float top()     const {return halfHeight();}
    float bottom()  const {return -halfHeight();}
    float near()    const {return 0.1f;}
    float far()     const {return 100.0f;}

    glm::vec3 viewdir() const {return viewdir_;}
    glm::vec3 pos() const {return pos_;}
    glm::vec3 U() const {return U_;}
    glm::vec3 V() const {return V_;}
    glm::vec3 W() const {return W_;}
};

#endif