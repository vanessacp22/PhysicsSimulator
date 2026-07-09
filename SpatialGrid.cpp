#include "SpatialGrid.hpp"
#include "Particle.hpp"

#include <algorithm>
#include <cmath>

void SpatialGrid::build(const std::vector<Particle>& particles, float cellSize,
                        const Vec2& bounds) {
    cols_ = std::max(1, static_cast<int>(std::ceil(bounds.x / cellSize)));
    rows_ = std::max(1, static_cast<int>(std::ceil(bounds.y / cellSize)));

    // Keep the buckets' allocated capacity across frames where the grid
    // dimensions are unchanged (they are, since bounds and cell size are fixed).
    const int cellCount = cols_ * rows_;
    if (static_cast<int>(cells_.size()) != cellCount) {
        cells_.assign(cellCount, {});
    } else {
        for (auto& c : cells_) c.clear();
    }

    for (int i = 0; i < static_cast<int>(particles.size()); ++i) {
        int gx = static_cast<int>(particles[i].position.x / cellSize);
        int gy = static_cast<int>(particles[i].position.y / cellSize);
        // Clamp so particles at or beyond the bounds still land in a valid cell.
        gx = std::clamp(gx, 0, cols_ - 1);
        gy = std::clamp(gy, 0, rows_ - 1);
        cells_[index(gx, gy)].push_back(i);
    }
}
