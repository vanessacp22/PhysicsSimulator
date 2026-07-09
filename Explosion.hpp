#pragma once
#include <vector>
#include "Vec2.hpp"

class Particle;

// Applies a one-shot radial impulse (an "explosion") to nearby particles.
// Stateless helper kept separate from World and Input so the blast behaviour
// can be tuned or reused without touching simulation or input code (mirrors
// the CollisionResolver design).
class Explosion {
public:
    // Pushes every particle within `radius` of `center` directly away from it.
    // The impulse magnitude falls off linearly to zero at the edge of the
    // radius, and is divided by mass so heavier particles move less.
    static void apply(std::vector<Particle>& particles, const Vec2& center,
                      float radius, float strength);
};
