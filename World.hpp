#pragma once
#include <vector>
#include <random>
#include <cstddef>
#include "Vec2.hpp"
#include "Particle.hpp"
#include "Spring.hpp"
#include "CollisionResolver.hpp"

class World {
public:
    std::vector<Particle> particles;
    std::vector<Spring> springs;
    Vec2 gravity;
    Vec2 bounds; // simulation area size in pixels (matches the window)

    World();

    void addParticle(const Particle& particle);
    void update(float dt);

    // --- Sandbox controls (user intent; keeps physics out of Input) ------
    void clear();          // removes all particles AND springs
    void togglePause();
    void toggleGravity();
    void setGravityEnabled(bool enabled); // used by scene loading
    void toggleSpatialGrid();
    void explode(const Vec2& center); // radial impulse using internal constants
    void spawnBurst();                // scatter of random particles

    // --- Spring structures ----------------------------------------------
    void createPendulum(const Vec2& anchorPos); // fixed anchor + hanging bob
    void createBlob(const Vec2& topLeft);       // jelly-like grid of springs
    void clearSprings();                        // remove springs, keep particles

    // --- Read-only queries (used by HUD and hit-testing) -----------------
    std::size_t getParticleCount() const { return particles.size(); }
    std::size_t getSpringCount() const { return springs.size(); }
    bool isGravityEnabled() const { return gravityEnabled; }
    bool isPaused() const { return paused; }
    bool isSpatialGridEnabled() const { return useSpatialGrid; }
    int getCollisionChecks() const { return collisionChecksThisFrame; }

    // Index of the topmost particle whose disc contains `point`, or -1 if none.
    int particleIndexAt(const Vec2& point) const;

private:
    CollisionResolver collisionResolver;
    std::mt19937 rng; // for spawnBurst; a member (not a global) so it's seeded once

    bool paused = false;
    bool gravityEnabled = true;
    bool useSpatialGrid = true;
    int collisionChecksThisFrame = 0;

    // One ordered physics step over `dt` (called once per substep).
    void stepSimulation(float dt);
    void handleWallCollisions();

    // Small helper so scene builders stay readable.
    void addSpring(int a, int b, float restLength, float stiffness, float damping);
};
