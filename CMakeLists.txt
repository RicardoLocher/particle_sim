cmake_minimum_required(VERSION 3.20)
project(particle_sim)

set(CMAKE_CXX_STANDARD 20)

find_package(OpenGL REQUIRED)
find_package(glfw3  3.3 REQUIRED)
find_package(GLEW        REQUIRED)

add_executable(particle_sim
    main.cpp
    src/Shader.cpp
    src/Renderer.cpp
    src/Grid.cpp
    src/Simulation.cpp
)

target_include_directories(particle_sim PRIVATE src)

target_link_libraries(particle_sim PRIVATE
    OpenGL::GL
    glfw
    GLEW::GLEW
)

file(COPY shaders DESTINATION ${CMAKE_BINARY_DIR})