/**
 * @file Renderer.hpp
 * @author your name (you@domain.com)
 * @brief
 * @version 0.1
 * @date 2026-11-23
 *
 * @copyright Copyright (c) 2026
 *
 */
#ifndef CS4212_GRAPHICS__OPENGL__RENDERER__17121320394213___
#define CS4212_GRAPHICS__OPENGL__RENDERER__17121320394213___

#include "cwrender/BaseTypes/VecX.hpp"

#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include <stdlib.h>
#include <iostream>

class OGLRenderer {
    private:
    cwrender::VecX<float, 4> clear_color_ = {0.125, 0.125, 0.125, 1.0};

    public:
    void init_opengl() {
        static bool init = false;
        if(init) return;

        /* Initialize the library */
        if (!glfwInit()) {
            std::cerr << "Could not initialize glfw!" << std::endl;
            exit (-1);
        }

        // Give window hints
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
        glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
        glfwWindowHint(GLFW_SAMPLES, 4); // 4x MSAA, so edges look closer to the ray tracer's supersampling

        init = true;
        return;
    }

    void init_glew() {
        if(glewInit() != GLEW_OK) {
            std::cerr <<"GLEW Error! glewInit failed, exiting."<< std::endl;
            exit(EXIT_FAILURE);
        }
    }

    void print_renderversion() {
        const GLubyte* render_str = glGetString (GL_RENDERER);
        const GLubyte* version_str = glGetString (GL_VERSION);
        std::cout << "Renderer: " << render_str << std::endl;
        std::cout << "OpenGL version supported: " << version_str << std::endl;

        GLint major_version;
        glGetIntegerv(GL_MAJOR_VERSION, &major_version);
        std::cout << "GL_MAJOR_VERSION: " << major_version << std::endl;
    }


    void setClearColor(cwrender::VecX<float, 4> color) {
        clear_color_ = color;
        glClearColor(color[0], color[1], color[2], color[3]);
    }
    cwrender::VecX<float, 4> getClearColor() const {return clear_color_;}
};

#endif