#include "CollisionResolver.hpp"
#include "Particle.hpp"

#include <algorithm>
#include <cmath>

namespace {
// Broad-phase cell size. Must be >= the largest possible collision distance
// (two max-radius particles: 2 * 18 = 36), so the 3x3 neighbourhood search
// cannot miss a real collision. Tune alongside the largest particle radius.
constexpr float kCellSize = 40.0f;
}

void CollisionResolver::resolve(std::vector<Particle>& particles, bool useGrid,
                                const Vec2& bounds) {
    collisionChecks_ = 0;

    if (useGrid) {
        // Broad phase: bucket particles into a uniform grid, then only test
        // pairs sharing a cell or in adjacent cells. Narrow phase (resolvePair)
        // is unchanged, so results match the brute-force path.
        grid_.build(particles, kCellSize, bounds);
        grid_.forEachCandidatePair([&](int i, int j) {
            ++collisionChecks_;
            resolvePair(particles[i], particles[j]);
        });
    } else {
        // Brute-force broad phase: every unique pair (O(n^2)).
        for (std::size_t i = 0; i < particles.size(); ++i) {
            for (std::size_t j = i + 1; j < particles.size(); ++j) {
                ++collisionChecks_;
                resolvePair(particles[i], particles[j]);
            }
        }
    }
}

void CollisionResolver::resolvePair(Particle& a, Particle& b) const {
    // Vector from A's center to B's center.
    Vec2 delta = b.position - a.position;
    float distanceSq = delta.lengthSquared();
    float radiusSum = a.radius + b.radius;

    // No overlap -> no collision. Compare squared values to avoid a sqrt.
    if (distanceSq >= radiusSum * radiusSum) return;

    float distance = std::sqrt(distanceSq);

    // Collision normal points from A to B. If the centers coincide exactly
    // (distance == 0) the direction is undefined, so pick an arbitrary axis to
    // avoid dividing by zero.
    Vec2 normal = (distance > 1e-6f) ? delta / distance : Vec2{1.0f, 0.0f};
    float penetration = radiusSum - distance;

    float invMassA = a.inverseMass();
    float invMassB = b.inverseMass();
    float invMassSum = invMassA + invMassB;
    if (invMassSum == 0.0f) return; // both immovable (infinite mass)

    // --- Positional correction ------------------------------------------
    // Push the particles apart so they stop overlapping. The shift is split by
    // inverse mass (the lighter particle moves more). `slop` permits a tiny
    // residual overlap and `percent` corrects only a fraction per frame; both
    // damp the positional feedback loop that otherwise causes visible jitter.
    const float slop = 0.01f;
    const float percent = 0.8f;
    float correctionMagnitude = std::max(penetration - slop, 0.0f) / invMassSum * percent;
    Vec2 correction = normal * correctionMagnitude;
    a.position -= correction * invMassA;
    b.position += correction * invMassB;

    // --- Normal impulse (bounce) ----------------------------------------
    Vec2 relativeVelocity = b.velocity - a.velocity;
    float velocityAlongNormal = relativeVelocity.dot(normal);

    // If they are already moving apart, resolving would inject energy. Skip.
    if (velocityAlongNormal > 0.0f) return;

    // Combined restitution: the bounce is limited by the *less* bouncy material
    // (a steel ball landing on rubber bounces like steel, not rubber).
    float restitution = std::min(a.restitution, b.restitution);

    // Impulse magnitude from the 1D elastic-collision equation along the normal,
    // scaled by (1 + e). Dividing by the summed inverse mass conserves momentum
    // and automatically weights the response by each particle's mass.
    float j = -(1.0f + restitution) * velocityAlongNormal / invMassSum;
    Vec2 normalImpulse = normal * j;
    a.velocity -= normalImpulse * invMassA;
    b.velocity += normalImpulse * invMassB;

    // --- Tangential impulse (friction) ----------------------------------
    // Recompute relative velocity after the bounce and strip out its normal
    // component to isolate the sliding (tangential) direction.
    relativeVelocity = b.velocity - a.velocity;
    Vec2 tangent = relativeVelocity - normal * relativeVelocity.dot(normal);
    if (tangent.lengthSquared() < 1e-8f) return; // no sliding, nothing to do
    tangent = tangent.normalized();

    // Friction impulse that would fully stop the tangential slide.
    float jt = -relativeVelocity.dot(tangent) / invMassSum;

    // Coulomb's law: static/kinetic friction is capped at mu * |normal impulse|.
    // `j` is positive here, so mu * j is the clamp bound.
    float mu = (a.friction + b.friction) * 0.5f;
    jt = std::clamp(jt, -mu * j, mu * j);

    Vec2 frictionImpulse = tangent * jt;
    a.velocity -= frictionImpulse * invMassA;
    b.velocity += frictionImpulse * invMassB;
}
