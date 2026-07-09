#pragma once
#include <cstdint>

// The set of materials a particle can be made of. Keep this the *only* place
// materials are enumerated; property values live in MaterialDatabase.
enum class Material {
    Rubber,
    Steel,
    Ice,
    Sand
};

// Deliberately render-library agnostic (not sf::Color) so the physics layer
// never depends on SFML. Renderer converts this to sf::Color at draw time.
struct Color {
    std::uint8_t r, g, b;
};

// Physical + visual traits shared by every particle of a given material.
struct MaterialProperties {
    float density;      // mass per unit area; mass = density * (pi * r^2)
    float restitution;  // bounciness, 0 (dead) .. 1 (perfectly elastic)
    float friction;     // tangential grip, 0 (frictionless) .. 1 (very grippy)
    Color color;        // display color
};
