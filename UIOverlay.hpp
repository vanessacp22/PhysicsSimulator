#pragma once
#include <SFML/Graphics.hpp>
#include <string>

#include "World.hpp"
#include "Input.hpp"
#include "Material.hpp"

// Draws the heads-up display (stats + material legend) in the top-left corner.
// Kept as its own layer, separate from Renderer (which draws the simulation)
// and World (which holds no rendering concerns at all).
class UIOverlay {
public:
    UIOverlay();

    // Draws the HUD onto `window`. Reads live state through const getters so it
    // never mutates the simulation. `fps` is supplied by the app's frame timer.
    void draw(sf::RenderWindow& window, const World& world,
              const Input& input, float fps);

private:
    sf::Font font_;
    bool fontLoaded_;

    // Small helper to draw a single line of text at a position.
    void drawText(sf::RenderWindow& window, const std::string& text,
                  float x, float y, unsigned size, sf::Color color);
};
