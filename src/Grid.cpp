#include "Grid.hpp"
#include <cmath>

Grid::Grid(float cell_size) : cell_size_(cell_size) {}

void Grid::clear() {
    cells_.clear();
}

glm::ivec2 Grid::cell_of(glm::vec2 pos) const {
    return {
        static_cast<int>(std::floor(pos.x / cell_size_)),
        static_cast<int>(std::floor(pos.y / cell_size_))
    };
}

uint64_t Grid::pack(int cx, int cy) const {
    // Shift to avoid negative numbers corrupting the pack
    uint32_t ux = static_cast<uint32_t>(cx + 100000);
    uint32_t uy = static_cast<uint32_t>(cy + 100000);
    return (static_cast<uint64_t>(ux) << 32) | uy;
}

void Grid::insert(int index, glm::vec2 pos) {
    auto c = cell_of(pos);
    cells_[pack(c.x, c.y)].push_back(index);
}

void Grid::query_neighbors(glm::vec2 pos, std::vector<int>& out) const {
    auto c = cell_of(pos);
    int cx = c.x, cy = c.y;
    for (int dx = -1; dx <= 1; ++dx) {
        for (int dy = -1; dy <= 1; ++dy) {
            auto it = cells_.find(pack(cx + dx, cy + dy));
            if (it != cells_.end()) {
                out.insert(out.end(), it->second.begin(), it->second.end());
            }
        }
    }
}
