#pragma once
#include <vector>
#include <cstddef>
#include "Vec2.hpp"

class Particle;

// Uniform-grid broad phase for collision detection.
//
// Broad phase vs narrow phase: the broad phase (this class) cheaply rejects
// pairs that are far apart by only proposing pairs that share a cell or sit in
// adjacent cells. The narrow phase (CollisionResolver::resolvePair) then does
// the exact overlap test and impulse response on those few candidates. This
// turns the O(n^2) all-pairs test into roughly O(n) for evenly spread scenes.
class SpatialGrid {
public:
    // Buckets each particle index into the cell covering its position. Cell size
    // must be >= the largest possible collision distance (sum of two radii) so
    // that testing only the 3x3 neighbourhood cannot miss a real collision.
    void build(const std::vector<Particle>& particles, float cellSize,
               const Vec2& bounds);

    // Calls fn(i, j) once for every candidate pair. Each unordered pair is
    // produced exactly once (no duplicate checks).
    template <typename PairFn>
    void forEachCandidatePair(PairFn&& fn) const {
        // Look only "forward" to 4 of the 8 neighbours, so each adjacent cell
        // pairing is visited once. Together with same-cell pairs this covers
        // every nearby pair exactly once.
        static const int forward[4][2] = {{1, 0}, {1, 1}, {0, 1}, {-1, 1}};

        for (int gy = 0; gy < rows_; ++gy) {
            for (int gx = 0; gx < cols_; ++gx) {
                const std::vector<int>& cell = cells_[index(gx, gy)];

                // Pairs within the same cell.
                for (std::size_t a = 0; a < cell.size(); ++a)
                    for (std::size_t b = a + 1; b < cell.size(); ++b)
                        fn(cell[a], cell[b]);

                // Pairs between this cell and its forward-neighbour cells.
                for (const auto& d : forward) {
                    int nx = gx + d[0];
                    int ny = gy + d[1];
                    if (nx < 0 || nx >= cols_ || ny < 0 || ny >= rows_) continue;
                    const std::vector<int>& other = cells_[index(nx, ny)];
                    for (int i : cell)
                        for (int j : other)
                            fn(i, j);
                }
            }
        }
    }

private:
    int cols_ = 0;
    int rows_ = 0;
    std::vector<std::vector<int>> cells_; // cells_[gy*cols_+gx] = particle indices

    int index(int gx, int gy) const { return gy * cols_ + gx; }
};
