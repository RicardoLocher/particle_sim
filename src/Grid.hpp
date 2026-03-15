#pragma once
#include <vector>
#include <unordered_map>
#include <cstdint>
#include <glm/glm.hpp>

class Grid {
public:
    explicit Grid(float cell_size);

    void clear();
    void insert(int index, glm::vec2 pos);

    // Fills `out` with indices of all particles in the 3x3 neighbourhood of pos.
    // Does NOT deduplicate — caller must handle pairs.
    void query_neighbors(glm::vec2 pos, std::vector<int>& out) const;

private:
    float cell_size_;
    std::unordered_map<uint64_t, std::vector<int>> cells_;

    glm::ivec2 cell_of(glm::vec2 pos) const;
    uint64_t   pack(int cx, int cy) const;
};
