#pragma once
#include <cstddef>
#include "Particle.hpp"
#include <glad/glad.h>

class Renderer {
public:
    void init(int window_width, int window_height);
    void resize(int window_width, int window_height);

    // Draws the arena boundary circle and all particles.
    void draw(const ParticleSystem& ps, float arena_radius);

    void shutdown();

private:
    // Particle instanced rendering
    GLuint particle_vao_       = 0;
    GLuint vbo_mesh_           = 0;
    GLuint vbo_instances_      = 0;
    GLuint particle_program_   = 0;
    GLint  proj_loc_           = -1;
    size_t instance_capacity_  = 0;

    // Arena outline
    GLuint arena_vao_          = 0;
    GLuint arena_vbo_          = 0;
    GLuint arena_program_      = 0;
    GLint  arena_proj_loc_     = -1;
    int    arena_vertex_count_ = 0;

    void upload_circle_mesh();
    void ensure_instance_buffer(size_t required);
    void build_arena_mesh(float radius);
    void update_projection(int w, int h);
};
