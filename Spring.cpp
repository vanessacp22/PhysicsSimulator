#include "Spring.hpp"
#include "Particle.hpp"

void Spring::applyForce(std::vector<Particle>& particles) const {
    Particle& pa = particles[a];
    Particle& pb = particles[b];

    // Vector from A to B and its current length.
    Vec2 delta = pb.position - pa.position;
    float distance = delta.length();
    if (distance < 1e-6f) return; // coincident endpoints: direction undefined

    // Unit vector pointing along the spring, from A toward B.
    Vec2 direction = delta / distance;

    // Hooke's law: the restoring force is proportional to how far the spring is
    // stretched (or compressed) away from its rest length. Positive when
    // stretched, which pulls the endpoints back together.
    float displacement = distance - restLength;
    float springForce = stiffness * displacement;

    // Damping: oppose the rate at which the spring length is changing, i.e. the
    // component of the relative velocity along the spring axis. Without this the
    // spring would oscillate forever.
    Vec2 relativeVelocity = pb.velocity - pa.velocity;
    float dampingForce = damping * relativeVelocity.dot(direction);

    // Combine into a single axial force vector.
    Vec2 force = direction * (springForce + dampingForce);

    // Newton's third law: A is pulled toward B, B is pulled toward A.
    pa.applyForce(force);
    pb.applyForce(force * -1.0f);
}
