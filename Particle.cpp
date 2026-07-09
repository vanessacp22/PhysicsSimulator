#include "Particle.hpp"
#include "MaterialDatabase.hpp"

namespace {
constexpr float kPi = 3.14159265f;
}

Particle::Particle(Vec2 position, float radius, Material material)
    : position(position), velocity{0, 0}, acceleration{0, 0},
      radius(radius), fixed(false), material(material) {
    const MaterialProperties& props = MaterialDatabase::get(material);

    // Mass scales with the particle's area (pi * r^2), so a denser material or
    // a larger radius yields a heavier particle. This makes momentum exchange
    // in collisions behave intuitively (steel shoves rubber aside).
    mass = props.density * kPi * radius * radius;
    restitution = props.restitution;
    friction = props.friction;
    color = props.color;
}

void Particle::applyForce(const Vec2& force) {
    if (fixed) return;
    acceleration += force / mass;
}

void Particle::update(float dt) {
    if (fixed) return;

    // Semi-implicit (symplectic) Euler: integrate velocity first, then use the
    // updated velocity for position. More stable than explicit Euler for the
    // spring/gravity forces typical of a physics sandbox.
    velocity += acceleration * dt;
    position += velocity * dt;

    acceleration = {0, 0};
}

float Particle::inverseMass() const {
    return (fixed || mass <= 0.0f) ? 0.0f : 1.0f / mass;
}
