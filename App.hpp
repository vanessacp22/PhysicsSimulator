#pragma once
#include <SFML/Graphics.hpp>
#include "World.hpp"
#include "Renderer.hpp"
#include "Input.hpp"
#include "UIOverlay.hpp"

class App {
private:
    sf::RenderWindow window;
    World world;
    Renderer renderer;
    Input input;
    UIOverlay overlay;

public:
    App();
    void run();
};