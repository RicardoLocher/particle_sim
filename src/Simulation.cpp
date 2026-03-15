#include "Simulation.hpp"
#include <cmath>
#include <random>
#include <algorithm>

Simulation::Simulation(float arena_radius, float max_radius)
    : grid_(max_radius * 2.0f)
    , arena_radius_(arena_radius)
    , max_radius_(max_radius)
{}

void Simulation::spawn(int count) {
    std::mt19937 rng(42);
    std::uniform_real_distribution<float> angle_dist(0.0f, 6.2831853f);
    std::uniform_real_distribution<float> radius_dist(arena_radius_ * 0.05f,
                                                       arena_radius_ * 0.6f);
    std::uniform_real_distribution<float> size_dist(max_radius_ * 0.4f, max_radius_);
    std::uniform_real_distribution<float> vel_dist(-200.0f, 200.0f);
    std::uniform_real_distribution<float> hue_dist(0.0f, 1.0f);

    // Simple HSV->RGB for colorful particles
    auto hsv_to_rgb = [](float h, float s, float v) -> glm::vec3 {
        float r, g, b;
        int   i = static_cast<int>(h * 6.0f);
        float f = h * 6.0f - i;
        float p = v * (1.0f - s);
        float q = v * (1.0f - f * s);
        float t = v * (1.0f - (1.0f - f) * s);
        switch (i % 6) {
            case 0: r=v; g=t; b=p; break;
            case 1: r=q; g=v; b=p; break;
            case 2: r=p; g=v; b=t; break;
            case 3: r=p; g=q; b=v; break;
            case 4: r=t; g=p; b=v; break;
            default:r=v; g=p; b=q; break;
        }
        return {r, g, b};
    };

    for (int i = 0; i < count; ++i) {
        float a   = angle_dist(rng);
        float d   = radius_dist(rng);
        float r   = size_dist(rng);
        ps_.position.push_back({std::cos(a) * d, std::sin(a) * d});
        ps_.velocity.push_back({vel_dist(rng), vel_dist(rng)});
        ps_.acceleration.push_back({0.0f, 0.0f});
        ps_.radius.push_back(r);
        ps_.color.push_back(hsv_to_rgb(hue_dist(rng), 0.8f, 0.95f));
    }
    ps_.count = ps_.position.size();
}

void Simulation::spawn_at(glm::vec2 pos, int count) {
    std::mt19937 rng(std::random_device{}());
    std::uniform_real_distribution<float> size_dist(max_radius_ * 0.4f, max_radius_);
    std::uniform_real_distribution<float> vel_dist(-120.0f, 120.0f);
    std::uniform_real_distribution<float> hue_dist(0.0f, 1.0f);

    auto hsv_to_rgb = [](float h, float s, float v) -> glm::vec3 {
        int   i = static_cast<int>(h * 6.0f);
        float f = h * 6.0f - i;
        float p = v * (1.0f - s);
        float q = v * (1.0f - f * s);
        float t = v * (1.0f - (1.0f - f) * s);
        switch (i % 6) {
            case 0: return {v, t, p};
            case 1: return {q, v, p};
            case 2: return {p, v, t};
            case 3: return {p, q, v};
            case 4: return {t, p, v};
            default:return {v, p, q};
        }
    };

    for (int i = 0; i < count; ++i) {
        ps_.position.push_back(pos);
        ps_.velocity.push_back({vel_dist(rng), vel_dist(rng)});
        ps_.acceleration.push_back({0.0f, 0.0f});
        ps_.radius.push_back(size_dist(rng));
        ps_.color.push_back(hsv_to_rgb(hue_dist(rng), 0.8f, 0.95f));
    }
    ps_.count = ps_.position.size();
}

void Simulation::step(float dt) {
    apply_gravity();
    integrate(dt);
    boundary_collide();

    // Rebuild grid and resolve particle collisions (multiple sub-iterations
    // improve stacking stability without changing the timestep)
    for (int iter = 0; iter < 3; ++iter) {
        grid_.clear();
        for (int i = 0; i < static_cast<int>(ps_.count); ++i)
            grid_.insert(i, ps_.position[i]);
        particle_collide();
    }

    // Reset accelerations
    for (size_t i = 0; i < ps_.count; ++i)
        ps_.acceleration[i] = {0.0f, 0.0f};
}

void Simulation::apply_gravity() {
    for (size_t i = 0; i < ps_.count; ++i)
        ps_.acceleration[i].y += GRAVITY;
}

void Simulation::integrate(float dt) {
    for (size_t i = 0; i < ps_.count; ++i) {
        ps_.velocity[i]  += ps_.acceleration[i] * dt;
        ps_.position[i]  += ps_.velocity[i]     * dt;
    }
}

void Simulation::boundary_collide() {
    for (size_t i = 0; i < ps_.count; ++i) {
        float max_dist = arena_radius_ - ps_.radius[i];
        float dist     = glm::length(ps_.position[i]);
        if (dist > max_dist && dist > 1e-6f) {
            glm::vec2 n    = ps_.position[i] / dist;
            ps_.position[i] = n * max_dist;
            float vdotn     = glm::dot(ps_.velocity[i], n);
            ps_.velocity[i] -= (1.0f + RESTITUTION) * vdotn * n;
        }
    }
}

void Simulation::particle_collide() {
    std::vector<int> neighbors;
    neighbors.reserve(32);

    for (int i = 0; i < static_cast<int>(ps_.count); ++i) {
        neighbors.clear();
        grid_.query_neighbors(ps_.position[i], neighbors);

        for (int j : neighbors) {
            if (j <= i) continue; // process each pair once

            glm::vec2 delta    = ps_.position[j] - ps_.position[i];
            float     dist_sq  = glm::dot(delta, delta);
            float     min_dist = ps_.radius[i] + ps_.radius[j];

            if (dist_sq >= min_dist * min_dist || dist_sq < 1e-8f) continue;

            float     dist        = std::sqrt(dist_sq);
            glm::vec2 n           = delta / dist;
            float     overlap     = min_dist - dist;
            float     mass_i      = ps_.radius[i] * ps_.radius[i];
            float     mass_j      = ps_.radius[j] * ps_.radius[j];
            float     inv_mass_sum = 1.0f / (mass_i + mass_j);

            // Positional correction
            ps_.position[i] -= n * (overlap * mass_j * inv_mass_sum);
            ps_.position[j] += n * (overlap * mass_i * inv_mass_sum);

            // Impulse response
            glm::vec2 rel_vel    = ps_.velocity[j] - ps_.velocity[i];
            float     vel_along_n = glm::dot(rel_vel, n);
            if (vel_along_n >= 0.0f) continue; // already separating

            float impulse        = -(1.0f + RESTITUTION) * vel_along_n * inv_mass_sum;
            ps_.velocity[i]     -= impulse * mass_j * n;
            ps_.velocity[j]     += impulse * mass_i * n;
        }
    }
}
