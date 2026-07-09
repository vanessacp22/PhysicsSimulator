#pragma once
#include <SFML/Graphics.hpp>
#include "World.hpp"

class Renderer {
private:
    sf::RenderWindow& window;

public:
    Renderer(sf::RenderWindow& win);

    // Draws the particle layer. When `trailsEnabled` is true, the previous
    // frame is faded rather than cleared so movers leave a tail. Does not
    // present the frame (App composites the HUD and calls display()).
    void draw(const World& world, bool trailsEnabled);
};