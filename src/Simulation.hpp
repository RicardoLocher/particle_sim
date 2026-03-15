#pragma once
#include "Particle.hpp"
#include "Grid.hpp"

class Simulation {
public:
    Simulation(float arena_radius, float max_radius);

    void spawn(int count);
    void spawn_at(glm::vec2 pos, int count);
    void step(float dt);

    const ParticleSystem& particles() const { return ps_; }

    float arena_radius() const { return arena_radius_; }

private:
    ParticleSystem ps_;
    Grid           grid_;
    float          arena_radius_;
    float          max_radius_;

    static constexpr float GRAVITY     = -980.0f;
    static constexpr float RESTITUTION = 0.6f;

    void apply_gravity();
    void integrate(float dt);
    void boundary_collide();
    void particle_collide();
};
