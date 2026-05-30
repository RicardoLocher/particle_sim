#include "Renderer.hpp"
#include "Shader.hpp"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <vector>
#include <cmath>
#include <iostream>
#include <glad/glad.h>

static constexpr int   CIRCLE_SEGMENTS = 48;
static constexpr float TAU             = 6.28318530718f;

// ---------------------------------------------------------------------------
// Public API
// ---------------------------------------------------------------------------

void Renderer::init(int window_width, int window_height) {
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    particle_program_ = create_shader_program("shaders/particle.vert",
                                               "shaders/particle.frag");
    proj_loc_         = glGetUniformLocation(particle_program_, "u_projection");

    arena_program_    = create_shader_program("shaders/arena.vert",
                                               "shaders/arena.frag");
    arena_proj_loc_   = glGetUniformLocation(arena_program_, "u_projection");

    upload_circle_mesh();

    update_projection(window_width, window_height);
}

void Renderer::resize(int window_width, int window_height) {
    glViewport(0, 0, window_width, window_height);
    update_projection(window_width, window_height);
}

void Renderer::draw(const ParticleSystem& ps, float arena_radius) {
    glClearColor(0.08f, 0.08f, 0.12f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    // --- Arena outline ---
    if (arena_vao_ == 0)
        build_arena_mesh(arena_radius);

    glUseProgram(arena_program_);
    glBindVertexArray(arena_vao_);
    glDrawArrays(GL_LINE_LOOP, 0, arena_vertex_count_);

    // --- Particles ---
    if (ps.count == 0) return;

    ensure_instance_buffer(ps.count);

    // Fill instance data
    std::vector<InstanceData> instances(ps.count);
    for (size_t i = 0; i < ps.count; ++i) {
        instances[i].position = ps.position[i];
        instances[i].radius   = ps.radius[i];
        instances[i].color    = ps.color[i];
    }

    glBindBuffer(GL_ARRAY_BUFFER, vbo_instances_);
    glBufferSubData(GL_ARRAY_BUFFER, 0,
                    static_cast<GLsizeiptr>(ps.count * sizeof(InstanceData)),
                    instances.data());

    glUseProgram(particle_program_);
    glBindVertexArray(particle_vao_);
    glDrawArraysInstanced(GL_TRIANGLE_FAN, 0, CIRCLE_SEGMENTS + 2,
                          static_cast<GLsizei>(ps.count));
}

void Renderer::shutdown() {
    glDeleteVertexArrays(1, &particle_vao_);
    glDeleteBuffers(1, &vbo_mesh_);
    glDeleteBuffers(1, &vbo_instances_);
    glDeleteProgram(particle_program_);

    glDeleteVertexArrays(1, &arena_vao_);
    glDeleteBuffers(1, &arena_vbo_);
    glDeleteProgram(arena_program_);
}

// ---------------------------------------------------------------------------
// Private helpers
// ---------------------------------------------------------------------------

void Renderer::upload_circle_mesh() {
    // Triangle fan: center + CIRCLE_SEGMENTS perimeter points + repeat first
    std::vector<glm::vec2> verts;
    verts.reserve(CIRCLE_SEGMENTS + 2);
    verts.push_back({0.0f, 0.0f}); // center
    for (int i = 0; i <= CIRCLE_SEGMENTS; ++i) {
        float a = TAU * static_cast<float>(i) / CIRCLE_SEGMENTS;
        verts.push_back({std::cos(a), std::sin(a)});
    }

    glGenVertexArrays(1, &particle_vao_);
    glBindVertexArray(particle_vao_);

    // VBO 0: static mesh
    glGenBuffers(1, &vbo_mesh_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_mesh_);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(verts.size() * sizeof(glm::vec2)),
                 verts.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(glm::vec2), nullptr);

    // VBO 1: instance data (allocated later by ensure_instance_buffer)
    glGenBuffers(1, &vbo_instances_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_instances_);

    // attrib 1: inst_pos  (vec2, offset 0)
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(InstanceData),
                          reinterpret_cast<void*>(offsetof(InstanceData, position)));
    glVertexAttribDivisor(1, 1);

    // attrib 2: inst_radius (float, offset 8)
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, sizeof(InstanceData),
                          reinterpret_cast<void*>(offsetof(InstanceData, radius)));
    glVertexAttribDivisor(2, 1);

    // attrib 3: inst_color (vec3, offset 12)
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, sizeof(InstanceData),
                          reinterpret_cast<void*>(offsetof(InstanceData, color)));
    glVertexAttribDivisor(3, 1);

    glBindVertexArray(0);
}

void Renderer::ensure_instance_buffer(size_t required) {
    if (required <= instance_capacity_) return;

    size_t new_cap = required * 2; // over-allocate to avoid frequent resizes
    glBindBuffer(GL_ARRAY_BUFFER, vbo_instances_);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(new_cap * sizeof(InstanceData)),
                 nullptr, GL_DYNAMIC_DRAW);
    instance_capacity_ = new_cap;
}

void Renderer::build_arena_mesh(float radius) {
    static constexpr int ARENA_SEGMENTS = 128;
    std::vector<glm::vec2> verts;
    verts.reserve(ARENA_SEGMENTS);
    for (int i = 0; i < ARENA_SEGMENTS; ++i) {
        float a = TAU * static_cast<float>(i) / ARENA_SEGMENTS;
        verts.push_back({std::cos(a) * radius, std::sin(a) * radius});
    }
    arena_vertex_count_ = ARENA_SEGMENTS;

    glGenVertexArrays(1, &arena_vao_);
    glBindVertexArray(arena_vao_);

    glGenBuffers(1, &arena_vbo_);
    glBindBuffer(GL_ARRAY_BUFFER, arena_vbo_);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(verts.size() * sizeof(glm::vec2)),
                 verts.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(glm::vec2), nullptr);

    glBindVertexArray(0);
}

void Renderer::update_projection(int w, int h) {
    float hw = w * 0.5f;
    float hh = h * 0.5f;
    glm::mat4 proj = glm::ortho(-hw, hw, -hh, hh, -1.0f, 1.0f);

    if (particle_program_) {
        glUseProgram(particle_program_);
        glUniformMatrix4fv(proj_loc_, 1, GL_FALSE, glm::value_ptr(proj));
    }
    if (arena_program_) {
        glUseProgram(arena_program_);
        glUniformMatrix4fv(arena_proj_loc_, 1, GL_FALSE, glm::value_ptr(proj));
    }
}
