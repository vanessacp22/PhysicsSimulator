#pragma once
#include <vector>
#include "Vec2.hpp"
#include "SpatialGrid.hpp"

class Particle;

// Detects and resolves particle-to-particle collisions using impulse-based
// response. The broad phase (which pairs to test) can run brute-force or via a
// SpatialGrid; the narrow phase (resolvePair) is identical either way, so
// collision behaviour is preserved regardless of the broad phase chosen.
class CollisionResolver {
public:
    // Resolves colliding pairs in place. When `useGrid` is true, candidate pairs
    // come from a uniform grid; otherwise every unique pair is tested (O(n^2)).
    void resolve(std::vector<Particle>& particles, bool useGrid,
                 const Vec2& bounds);

    // Number of narrow-phase pair tests performed in the last resolve() call.
    int lastCollisionChecks() const { return collisionChecks_; }

private:
    SpatialGrid grid_;
    int collisionChecks_ = 0;

    // Resolves a single overlapping pair: separates them and exchanges momentum.
    void resolvePair(Particle& a, Particle& b) const;
};
