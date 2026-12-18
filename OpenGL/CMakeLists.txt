include_directories(${CMAKE_SOURCE_DIR}/src)

add_executable (glfwExample
  glfwExample.cpp
  GLSL.cpp GLSL.h
  GLScene.cpp GLScene.hpp
  Camera.hpp FlyCamera.hpp
)

target_link_libraries (glfwExample
    PRIVATE
    GLEW::GLEW
    glfw
)

if(APPLE)
    target_link_libraries(glfwExample PRIVATE
        "-framework OpenGL"
        "-framework Cocoa"
        "-framework IOKit"
        "-framework CoreVideo"
    )
else()
    target_link_libraries(glfwExample PRIVATE OpenGL::GL)
endif()

target_link_libraries (glfwExample
    PRIVATE
    PNG::PNG
    ZLIB::ZLIB
    cwrender
    cs4212-util
)
