#include "Renderer.hpp"

namespace {
// Lower alpha = longer, smoother trails; higher = shorter. 0 would never clear.
constexpr sf::Uint8 kTrailFadeAlpha = 45;
const sf::Color kSpringColor(170, 170, 180);
}

Renderer::Renderer(sf::RenderWindow& win) : window(win) {}

void Renderer::draw(const World& world, bool trailsEnabled) {
    if (trailsEnabled) {
        // Instead of clearing, lay a translucent black rectangle over the whole
        // window. Each frame dims the previous one, so moving particles leave a
        // fading trail while still-redrawn particles stay fully opaque.
        sf::Vector2u size = window.getSize();
        sf::RectangleShape fade(sf::Vector2f(static_cast<float>(size.x),
                                             static_cast<float>(size.y)));
        fade.setFillColor(sf::Color(0, 0, 0, kTrailFadeAlpha));
        window.draw(fade);
    } else {
        window.clear();
    }

    // Draw springs first so particles render on top of them. Each spring is a
    // single line between the current positions of its two endpoint particles.
    if (!world.springs.empty()) {
        sf::VertexArray lines(sf::Lines, world.springs.size() * 2);
        std::size_t v = 0;
        for (const auto& s : world.springs) {
            const Vec2& a = world.particles[s.a].position;
            const Vec2& b = world.particles[s.b].position;
            lines[v++] = sf::Vertex(sf::Vector2f(a.x, a.y), kSpringColor);
            lines[v++] = sf::Vertex(sf::Vector2f(b.x, b.y), kSpringColor);
        }
        window.draw(lines);
    }

    for (const auto& p : world.particles) {
        sf::CircleShape circle(p.radius);
        circle.setOrigin(p.radius, p.radius);
        circle.setPosition(p.position.x, p.position.y);
        // Convert the render-agnostic material color into an sf::Color here,
        // keeping SFML out of the physics layer.
        circle.setFillColor(sf::Color(p.color.r, p.color.g, p.color.b));

        window.draw(circle);
    }

    // Note: no window.display() here. App composites the UI layer on top and
    // owns the final present, so the HUD isn't wiped by an early display().
}