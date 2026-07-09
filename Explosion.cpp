#include "Explosion.hpp"
#include "Particle.hpp"
#include <cmath>

void Explosion::apply(std::vector<Particle>& particles, const Vec2& center,
                      float radius, float strength) {
    const float radiusSq = radius * radius;

    for (auto& p : particles) {
        Vec2 offset = p.position - center;
        float distanceSq = offset.lengthSquared();
        if (distanceSq > radiusSq) continue; // outside the blast

        float distance = std::sqrt(distanceSq);

        // Direction pointing away from the blast center. A particle sitting
        // exactly on the center has no defined direction, so nudge it upward.
        Vec2 direction = (distance > 1e-6f) ? offset / distance : Vec2{0.0f, -1.0f};

        // Linear falloff: full strength at the center, zero at the edge.
        float falloff = 1.0f - distance / radius;

        // Treat `strength` as an impulse (mass * velocity). Dividing by mass
        // (via inverseMass) yields the velocity change, so heavy particles are
        // shoved less than light ones. Fixed particles (invMass 0) are ignored.
        Vec2 impulse = direction * (strength * falloff);
        p.velocity += impulse * p.inverseMass();
    }
}
