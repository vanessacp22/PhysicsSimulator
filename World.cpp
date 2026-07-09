#include "World.hpp"
#include "Explosion.hpp"
#include "SpringSystem.hpp"

#include <algorithm>
#include <cmath>

namespace {
// --- Integration / stability ---------------------------------------------
constexpr int   kSubsteps     = 4;      // physics steps per frame (stiff-spring stability)
constexpr float kMaxDeltaTime = 0.033f; // clamp dt so a hitch can't inject a huge step

// --- Explosion tuning -----------------------------------------------------
constexpr float kExplosionRadius = 160.0f;
constexpr float kExplosionForce  = 350000.0f; // impulse; divided by mass per particle

// --- Random burst tuning --------------------------------------------------
constexpr int   kBurstCount   = 15;
constexpr float kBurstSpeed   = 250.0f;
constexpr float kBurstRadius  = 15.0f;
constexpr float kBurstTopBand = 0.4f;

// --- Spring tuning --------------------------------------------------------
// Particle mass = density * pi * r^2 (hundreds..thousands), so spring constants
// are scaled to match. Each stiffness below is chosen so the static stretch
// under gravity (mg/k) stays small; damping is a light fraction of critical.
constexpr float kPendulumLength    = 150.0f;  // rest length of the pendulum rod
constexpr float kAnchorRadius      = 8.0f;
constexpr float kBobRadius         = 18.0f;
constexpr float kPendulumStiffness = 70000.0f; // ~15px static stretch for the bob
constexpr float kPendulumDamping   = 1500.0f;  // ~0.1 of critical: swings, then settles

constexpr int   kBlobCols          = 3;
constexpr int   kBlobRows          = 3;
constexpr float kBlobSpacing       = 40.0f;    // neighbour rest length
constexpr float kBlobParticleRadius = 12.0f;
constexpr float kBlobStiffness     = 40000.0f;
constexpr float kBlobDamping       = 800.0f;
}

World::World()
    : gravity{0.0f, 980.0f}, bounds{800.0f, 600.0f},
      rng(std::random_device{}()) {}

void World::addParticle(const Particle& particle) {
    particles.push_back(particle);
}

void World::update(float dt) {
    collisionChecksThisFrame = 0;

    // Paused: freeze the simulation entirely (dragging still works because that
    // is driven from Input, not here).
    if (paused) return;

    // Clamp dt so a hitch or long pause can't inject a huge, unstable step.
    dt = std::min(dt, kMaxDeltaTime);

    // Substepping: several smaller steps per frame keep stiff springs stable
    // without changing the visible time scale.
    const float subDt = dt / kSubsteps;
    for (int step = 0; step < kSubsteps; ++step) {
        stepSimulation(subDt);
    }
}

void World::stepSimulation(float dt) {
    // Explicit, ordered physics pipeline:
    // 1. Global forces (gravity).
    if (gravityEnabled) {
        for (auto& p : particles) p.applyForce(gravity * p.mass);
    }
    // 2. Spring forces.
    SpringSystem::applyForces(particles, springs);
    // 3. Integrate motion (also clears each particle's force accumulator).
    for (auto& p : particles) p.update(dt);
    // 4. Particle-to-particle collisions (broad phase optionally grid-accelerated).
    collisionResolver.resolve(particles, useSpatialGrid, bounds);
    collisionChecksThisFrame += collisionResolver.lastCollisionChecks();
    // 5. Wall collisions.
    handleWallCollisions();
}

void World::clear() {
    // Springs reference particles by index, so they must go too or they would
    // dangle onto the wrong (or missing) particles.
    particles.clear();
    springs.clear();
}

void World::togglePause() {
    paused = !paused;
}

void World::toggleGravity() {
    gravityEnabled = !gravityEnabled;
}

void World::setGravityEnabled(bool enabled) {
    gravityEnabled = enabled;
}

void World::toggleSpatialGrid() {
    useSpatialGrid = !useSpatialGrid;
}

void World::explode(const Vec2& center) {
    Explosion::apply(particles, center, kExplosionRadius, kExplosionForce);
}

void World::spawnBurst() {
    std::uniform_real_distribution<float> xDist(kBurstRadius, bounds.x - kBurstRadius);
    std::uniform_real_distribution<float> yDist(kBurstRadius, bounds.y * kBurstTopBand);
    std::uniform_real_distribution<float> velDist(-kBurstSpeed, kBurstSpeed);
    std::uniform_int_distribution<int>    matDist(0, 3); // Rubber..Sand

    for (int i = 0; i < kBurstCount; ++i) {
        Vec2 pos{xDist(rng), yDist(rng)};
        Particle p(pos, kBurstRadius, static_cast<Material>(matDist(rng)));
        p.velocity = {velDist(rng), velDist(rng)};
        particles.push_back(p);
    }
}

void World::addSpring(int a, int b, float restLength, float stiffness, float damping) {
    springs.push_back(Spring{a, b, restLength, stiffness, damping});
}

void World::createPendulum(const Vec2& anchorPos) {
    // Fixed anchor at the given position. Being fixed, it ignores gravity,
    // springs, explosions and collisions but is still drawn.
    int anchorIndex = static_cast<int>(particles.size());
    Particle anchor(anchorPos, kAnchorRadius, Material::Steel);
    anchor.fixed = true;
    particles.push_back(anchor);

    // Hanging bob placed exactly one rest-length below, so the spring starts at
    // zero stretch (no creation impulse). Gravity then swings it.
    int bobIndex = anchorIndex + 1;
    Vec2 bobPos = anchorPos + Vec2{0.0f, kPendulumLength};
    particles.push_back(Particle(bobPos, kBobRadius, Material::Rubber));

    addSpring(anchorIndex, bobIndex, kPendulumLength,
              kPendulumStiffness, kPendulumDamping);
}

void World::createBlob(const Vec2& topLeft) {
    int startIndex = static_cast<int>(particles.size());

    // Lay out a grid of particles at the spring rest spacing (zero initial
    // stretch), so the blob relaxes into its shape instead of exploding.
    for (int row = 0; row < kBlobRows; ++row) {
        for (int col = 0; col < kBlobCols; ++col) {
            Vec2 offset{col * kBlobSpacing, row * kBlobSpacing};
            particles.push_back(
                Particle(topLeft + offset, kBlobParticleRadius, Material::Rubber));
        }
    }

    auto indexOf = [&](int row, int col) {
        return startIndex + row * kBlobCols + col;
    };

    // Connect right, down, and both diagonals. The diagonal springs give the
    // blob shear resistance, so it wobbles like jelly instead of shearing flat.
    const float diagonal = kBlobSpacing * std::sqrt(2.0f);
    for (int row = 0; row < kBlobRows; ++row) {
        for (int col = 0; col < kBlobCols; ++col) {
            if (col + 1 < kBlobCols)
                addSpring(indexOf(row, col), indexOf(row, col + 1),
                          kBlobSpacing, kBlobStiffness, kBlobDamping);
            if (row + 1 < kBlobRows)
                addSpring(indexOf(row, col), indexOf(row + 1, col),
                          kBlobSpacing, kBlobStiffness, kBlobDamping);
            if (row + 1 < kBlobRows && col + 1 < kBlobCols)
                addSpring(indexOf(row, col), indexOf(row + 1, col + 1),
                          diagonal, kBlobStiffness, kBlobDamping);
            if (row + 1 < kBlobRows && col - 1 >= 0)
                addSpring(indexOf(row, col), indexOf(row + 1, col - 1),
                          diagonal, kBlobStiffness, kBlobDamping);
        }
    }
}

void World::clearSprings() {
    springs.clear();
}

int World::particleIndexAt(const Vec2& point) const {
    // Iterate back-to-front so we grab the particle drawn on top (last drawn).
    for (int i = static_cast<int>(particles.size()) - 1; i >= 0; --i) {
        Vec2 offset = point - particles[i].position;
        float radius = particles[i].radius;
        if (offset.lengthSquared() <= radius * radius) {
            return i;
        }
    }
    return -1;
}

void World::handleWallCollisions() {
    for (auto& p : particles) {
        if (p.fixed) continue; // anchors and grabbed particles are not clamped

        // On each boundary: clamp the position back inside and reflect the
        // relevant velocity component, scaling by the particle's own restitution
        // so bouncy materials keep more energy than dead ones.
        if (p.position.x - p.radius < 0.0f) {
            p.position.x = p.radius;
            p.velocity.x = -p.velocity.x * p.restitution;
        }
        if (p.position.x + p.radius > bounds.x) {
            p.position.x = bounds.x - p.radius;
            p.velocity.x = -p.velocity.x * p.restitution;
        }
        if (p.position.y - p.radius < 0.0f) {
            p.position.y = p.radius;
            p.velocity.y = -p.velocity.y * p.restitution;
        }
        if (p.position.y + p.radius > bounds.y) {
            p.position.y = bounds.y - p.radius;
            p.velocity.y = -p.velocity.y * p.restitution;
        }
    }
}
