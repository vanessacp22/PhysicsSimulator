#include "App.hpp"

App::App()
    : window(sf::VideoMode(800, 600), "Physics Simulator"),
      world(),
      renderer(window),
      input(window) {}

void App::run() {
    sf::Clock clock;
    float fps = 0.0f;

    while (window.isOpen()) {
        float dt = clock.restart().asSeconds();

        // Exponentially smoothed FPS so the HUD number doesn't flicker.
        if (dt > 0.0f) {
            float instantaneous = 1.0f / dt;
            fps = (fps == 0.0f) ? instantaneous : fps * 0.9f + instantaneous * 0.1f;
        }

        input.handleEvents(world);   // discrete: clicks, keys, explosions
        input.update(world, dt);     // continuous: drag the grabbed particle
        world.update(dt);            // advance the simulation

        // Composite the frame: particle layer, then HUD, then present.
        renderer.draw(world, input.areTrailsEnabled());
        overlay.draw(window, world, input, fps);
        window.display();
    }
}