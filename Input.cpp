#include "Input.hpp"
#include "SceneSerializer.hpp"
#include "ScenePresets.hpp"

#include <iostream>

namespace {
constexpr float kSpawnRadius = 15.0f;
constexpr float kMaxThrowSpeed = 2000.0f; // clamp flicks so throws stay on screen
constexpr const char* kScenePath = "scene.save"; // default save/load file
}

Input::Input(sf::RenderWindow& win) : window(win) {}

Vec2 Input::mousePosition() const {
    sf::Vector2i p = sf::Mouse::getPosition(window);
    return Vec2{static_cast<float>(p.x), static_cast<float>(p.y)};
}

void Input::handleEvents(World& world) {
    sf::Event event;

    while (window.pollEvent(event)) {
        if (event.type == sf::Event::Closed) {
            window.close();
        }
        // --- Keyboard --------------------------------------------------
        else if (event.type == sf::Event::KeyPressed) {
            switch (event.key.code) {
                // Material selection (affects future spawns only).
                case sf::Keyboard::Num1: selectedMaterial = Material::Rubber; break;
                case sf::Keyboard::Num2: selectedMaterial = Material::Steel;  break;
                case sf::Keyboard::Num3: selectedMaterial = Material::Ice;    break;
                case sf::Keyboard::Num4: selectedMaterial = Material::Sand;   break;
                // Simulation controls (delegate to World's intent methods).
                case sf::Keyboard::Space: world.togglePause();   break;
                case sf::Keyboard::G:     world.toggleGravity(); break;
                case sf::Keyboard::R:     world.spawnBurst();    break;
                case sf::Keyboard::C:
                    world.clear();
                    grabbedIndex = -1; // any drag target is now gone
                    break;
                // Spring structures (built at the current cursor position).
                case sf::Keyboard::P: world.createPendulum(mousePosition()); break;
                case sf::Keyboard::B: world.createBlob(mousePosition());     break;
                case sf::Keyboard::K: world.clearSprings();                  break;
                // View toggle (Input-owned).
                case sf::Keyboard::T:     trailsEnabled = !trailsEnabled; break;
                // Performance toggle.
                case sf::Keyboard::X:     world.toggleSpatialGrid(); break;
                // Save / load the current scene.
                case sf::Keyboard::S:
                    std::cout << (SceneSerializer::save(world, kScenePath)
                                      ? "[Scene] saved to " : "[Scene] save FAILED: ")
                              << kScenePath << "\n";
                    break;
                case sf::Keyboard::L:
                    if (SceneSerializer::load(world, kScenePath)) {
                        grabbedIndex = -1; // any drag target is now stale
                        std::cout << "[Scene] loaded from " << kScenePath << "\n";
                    } else {
                        std::cout << "[Scene] load FAILED: " << kScenePath << "\n";
                    }
                    break;
                // Scene presets (F1-F5). Any active drag target is now invalid.
                case sf::Keyboard::F1: ScenePresets::empty(world);              grabbedIndex = -1; break;
                case sf::Keyboard::F2: ScenePresets::pendulumDemo(world);       grabbedIndex = -1; break;
                case sf::Keyboard::F3: ScenePresets::blobDemo(world);           grabbedIndex = -1; break;
                case sf::Keyboard::F4: ScenePresets::collisionDemo(world);      grabbedIndex = -1; break;
                case sf::Keyboard::F5: ScenePresets::explosionPlayground(world); grabbedIndex = -1; break;
                default: break;
            }
        }
        // --- Mouse press ----------------------------------------------
        else if (event.type == sf::Event::MouseButtonPressed) {
            Vec2 pos{static_cast<float>(event.mouseButton.x),
                     static_cast<float>(event.mouseButton.y)};

            if (event.mouseButton.button == sf::Mouse::Left) {
                int index = world.particleIndexAt(pos);
                if (index >= 0) {
                    // Grab an existing particle: freeze it so physics won't
                    // fight the drag, and start tracking cursor movement.
                    grabbedIndex = index;
                    world.particles[index].fixed = true;
                    lastDragPos = pos;
                    throwVelocity = {0.0f, 0.0f};
                } else {
                    // Empty space: spawn using the selected material.
                    world.addParticle(Particle(pos, kSpawnRadius, selectedMaterial));
                }
            } else if (event.mouseButton.button == sf::Mouse::Right) {
                world.explode(pos);
            }
        }
        // --- Mouse release --------------------------------------------
        else if (event.type == sf::Event::MouseButtonReleased) {
            if (event.mouseButton.button == sf::Mouse::Left && grabbedIndex >= 0) {
                // Release: un-freeze and hurl the particle with the tracked
                // cursor velocity.
                Particle& p = world.particles[grabbedIndex];
                p.fixed = false;
                p.velocity = throwVelocity;
                grabbedIndex = -1;
            }
        }
    }
}

void Input::update(World& world, float dt) {
    if (grabbedIndex < 0) return;

    // Defensive: if the grabbed particle vanished (e.g. cleared), stop dragging.
    if (grabbedIndex >= static_cast<int>(world.particles.size())) {
        grabbedIndex = -1;
        return;
    }

    Vec2 mouse = mousePosition();
    Particle& p = world.particles[grabbedIndex];

    // Estimate throw velocity from cursor motion (pixels/second), clamped so a
    // fast flick can't launch the particle absurdly far.
    if (dt > 0.0f) {
        Vec2 velocity = (mouse - lastDragPos) / dt;
        float speed = velocity.length();
        if (speed > kMaxThrowSpeed) {
            velocity = velocity * (kMaxThrowSpeed / speed);
        }
        throwVelocity = velocity;
    }
    lastDragPos = mouse;

    // Follow the cursor. Held velocity stays zero; the throw is applied on
    // release. The particle is `fixed`, so world physics won't override this.
    p.position = mouse;
    p.velocity = {0.0f, 0.0f};
}
