#pragma once
#include <SFML/Graphics.hpp>
#include "World.hpp"
#include "Material.hpp"
#include "Vec2.hpp"

class Input {
private:
    sf::RenderWindow& window;

    // Material assigned to particles spawned from now on. Changing it never
    // affects particles already in the world.
    Material selectedMaterial = Material::Rubber;

    // View preference (not simulation state): rendered by Renderer, read by HUD.
    bool trailsEnabled = false;

    // --- Drag state ------------------------------------------------------
    int grabbedIndex = -1;      // index into World::particles, or -1 if not dragging
    Vec2 lastDragPos{0.0f, 0.0f};   // previous cursor position (for throw velocity)
    Vec2 throwVelocity{0.0f, 0.0f}; // velocity imparted to the particle on release

    // Current cursor position in window pixel coordinates.
    Vec2 mousePosition() const;

public:
    Input(sf::RenderWindow& win);

    // Discrete events: clicks, key presses, right-click explosions.
    void handleEvents(World& world);

    // Continuous per-frame interaction: drags the grabbed particle.
    void update(World& world, float dt);

    // --- Read-only accessors (for the HUD) ------------------------------
    Material getSelectedMaterial() const { return selectedMaterial; }
    bool areTrailsEnabled() const { return trailsEnabled; }
};
