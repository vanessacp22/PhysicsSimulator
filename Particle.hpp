#pragma once
#include "Vec2.hpp"
#include "Material.hpp"

class Particle {
public:
    Vec2 position;
    Vec2 velocity;
    Vec2 acceleration;

    float mass;
    float radius;
    bool fixed;

    // Physical + visual traits copied from the assigned material at
    // construction, so the rest of the engine reads them directly off the
    // particle without querying the database every frame.
    Material material;
    float restitution;
    float friction;
    Color color;

    // Builds a particle whose mass, restitution, friction and color are all
    // derived from `material` (see MaterialDatabase).
    Particle(Vec2 position, float radius, Material material);

    void applyForce(const Vec2& force);
    void update(float dt);

    // Inverse mass, i.e. 1/mass. Fixed particles report 0 so collision math
    // treats them as having infinite mass (immovable).
    float inverseMass() const;
};
