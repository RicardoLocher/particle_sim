#pragma once
#include <vector>
#include <glm/glm.hpp>

struct ParticleSystem {
    std::vector<glm::vec2> position;
    std::vector<glm::vec2> velocity;
    std::vector<glm::vec2> acceleration;
    std::vector<float>     radius;
    std::vector<glm::vec3> color;
    size_t count = 0;
};

// Flat GPU-ready struct for the instance VBO
struct InstanceData {
    glm::vec2 position;  // offset  0
    float     radius;    // offset  8
    glm::vec3 color;     // offset 12
};                       // stride = 24 bytes
