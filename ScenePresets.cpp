#include "ScenePresets.hpp"
#include "World.hpp"
#include "Particle.hpp"
#include "Material.hpp"

namespace {
constexpr float kDemoRadius = 15.0f;

// Adds a particle of `material` at `pos` moving at `velocity`.
void addMoving(World& world, const Vec2& pos, const Vec2& velocity,
               float radius, Material material) {
    Particle p(pos, radius, material);
    p.velocity = velocity;
    world.addParticle(p);
}
}

void ScenePresets::empty(World& world) {
    world.clear();
}

void ScenePresets::pendulumDemo(World& world) {
    world.clear();
    // A row of pendulums swinging from the top edge.
    world.createPendulum({200.0f, 70.0f});
    world.createPendulum({400.0f, 70.0f});
    world.createPendulum({600.0f, 70.0f});
}

void ScenePresets::blobDemo(World& world) {
    world.clear();
    // Two jelly blobs dropped side by side so they wobble and jostle.
    world.createBlob({260.0f, 120.0f});
    world.createBlob({440.0f, 120.0f});
}

void ScenePresets::collisionDemo(World& world) {
    world.clear();
    // Two facing columns launched toward each other for head-on collisions.
    const float speed = 220.0f;
    for (int i = 0; i < 5; ++i) {
        float y = 150.0f + i * 60.0f;
        addMoving(world, {120.0f, y}, { speed, 0.0f}, kDemoRadius, Material::Steel);
        addMoving(world, {680.0f, y}, {-speed, 0.0f}, kDemoRadius, Material::Rubber);
    }
}

void ScenePresets::explosionPlayground(World& world) {
    world.clear();
    // A dense packed block near the floor, ready to be blown apart with RMB.
    const int cols = 12;
    const int rows = 5;
    const float spacing = 2.0f * kDemoRadius;
    const float startX = 400.0f - (cols - 1) * spacing * 0.5f;
    const float startY = 560.0f - (rows - 1) * spacing;

    for (int row = 0; row < rows; ++row) {
        for (int col = 0; col < cols; ++col) {
            Vec2 pos{startX + col * spacing, startY + row * spacing};
            Material material = static_cast<Material>((row + col) % 4);
            world.addParticle(Particle(pos, kDemoRadius, material));
        }
    }
}
