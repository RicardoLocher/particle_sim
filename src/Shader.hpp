#pragma once
#include <glad/glad.h>
#include <string>

// Compiles and links a GLSL vertex + fragment shader pair.
// On failure, logs to stderr and returns 0.
GLuint create_shader_program(const std::string& vert_path,
                             const std::string& frag_path);
