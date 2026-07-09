#pragma once
#include <vector>

class Particle;
struct Spring;

// Applies every spring's forces to the particle set. A thin coordinator kept
// parallel to CollisionResolver so World::update reads as a clear pipeline, and
// so future structures (cloth grids) have a natural place to build/apply springs.
class SpringSystem {
public:
    static void applyForces(std::vector<Particle>& particles,
                            const std::vector<Spring>& springs);
};
