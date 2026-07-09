#include "UIOverlay.hpp"
#include "MaterialDatabase.hpp"

#include <array>
#include <cmath>
#include <iostream>

namespace {

// Human-readable name for a material (a UI concern, so it lives here).
std::string materialName(Material material) {
    switch (material) {
        case Material::Rubber: return "Rubber";
        case Material::Steel:  return "Steel";
        case Material::Ice:    return "Ice";
        case Material::Sand:   return "Sand";
    }
    return "Unknown";
}

// Font candidates in preference order. macOS ships these; the first that loads
// wins. Kept as a list so the HUD degrades gracefully rather than assuming one
// hardcoded path exists.
const std::array<const char*, 4> kFontCandidates = {
    "/System/Library/Fonts/Supplemental/Arial.ttf",
    "/System/Library/Fonts/Helvetica.ttc",
    "/Library/Fonts/Arial.ttf",
    "/System/Library/Fonts/SFNSMono.ttf",
};

constexpr float kMargin = 10.0f;   // top-left inset
constexpr float kLineHeight = 20.0f;
constexpr unsigned kTextSize = 15;
constexpr float kSwatchSize = 12.0f;

const sf::Color kWhite(240, 240, 240);
const sf::Color kDim(150, 150, 150);

} // namespace

UIOverlay::UIOverlay() : fontLoaded_(false) {
    for (const char* path : kFontCandidates) {
        if (font_.loadFromFile(path)) {
            fontLoaded_ = true;
            break;
        }
    }
    if (!fontLoaded_) {
        // Non-fatal: the sim still runs, just without a HUD.
        std::cerr << "[UIOverlay] No system font could be loaded; "
                     "HUD text disabled.\n";
    }
}

void UIOverlay::drawText(sf::RenderWindow& window, const std::string& text,
                         float x, float y, unsigned size, sf::Color color) {
    sf::Text label;
    label.setFont(font_);
    label.setString(text);
    label.setCharacterSize(size);
    label.setFillColor(color);
    label.setPosition(x, y);
    window.draw(label);
}

void UIOverlay::draw(sf::RenderWindow& window, const World& world,
                     const Input& input, float fps) {
    // If no font is available, skip the HUD entirely (graceful degradation).
    if (!fontLoaded_) return;

    const Material selected = input.getSelectedMaterial();
    float x = kMargin;
    float y = kMargin;

    // --- Live stats -----------------------------------------------------
    drawText(window, "FPS: " + std::to_string(static_cast<int>(std::lround(fps))),
             x, y, kTextSize, kWhite);
    y += kLineHeight;

    drawText(window, "Particles: " + std::to_string(world.getParticleCount()),
             x, y, kTextSize, kWhite);
    y += kLineHeight;

    drawText(window, "Springs: " + std::to_string(world.getSpringCount()),
             x, y, kTextSize, kWhite);
    y += kLineHeight;

    drawText(window, "Checks: " + std::to_string(world.getCollisionChecks()),
             x, y, kTextSize, kWhite);
    y += kLineHeight;

    drawText(window, std::string("Grid: ") +
                     (world.isSpatialGridEnabled() ? "ON" : "off"),
             x, y, kTextSize, world.isSpatialGridEnabled() ? kWhite : kDim);
    y += kLineHeight;

    drawText(window, std::string("Paused: ") + (world.isPaused() ? "YES" : "no"),
             x, y, kTextSize, world.isPaused() ? kWhite : kDim);
    y += kLineHeight;

    drawText(window, std::string("Gravity: ") +
                     (world.isGravityEnabled() ? "ON" : "OFF"),
             x, y, kTextSize, kWhite);
    y += kLineHeight;

    drawText(window, std::string("Trails: ") +
                     (input.areTrailsEnabled() ? "ON" : "off"),
             x, y, kTextSize, input.areTrailsEnabled() ? kWhite : kDim);
    y += kLineHeight;

    drawText(window, "Material: " + materialName(selected),
             x, y, kTextSize, kWhite);
    y += kLineHeight * 1.5f; // small gap before the legend

    // --- Material legend ------------------------------------------------
    drawText(window, "Materials:", x, y, kTextSize - 1, kDim);
    y += kLineHeight;

    const std::array<Material, 4> materials = {
        Material::Rubber, Material::Steel, Material::Ice, Material::Sand};

    for (std::size_t i = 0; i < materials.size(); ++i) {
        const Material m = materials[i];
        const bool isSelected = (m == selected);

        // Color swatch. The selected material gets a white outline so it reads
        // as "active" at a glance.
        const Color c = MaterialDatabase::get(m).color;
        sf::RectangleShape swatch({kSwatchSize, kSwatchSize});
        swatch.setPosition(x, y + 2.0f);
        swatch.setFillColor(sf::Color(c.r, c.g, c.b));
        if (isSelected) {
            swatch.setOutlineThickness(2.0f);
            swatch.setOutlineColor(kWhite);
        }
        window.draw(swatch);

        // Label, e.g. "Rubber [1]". Selected row is brightened; others dimmed.
        const std::string label =
            materialName(m) + " [" + std::to_string(i + 1) + "]";
        drawText(window, label, x + kSwatchSize + 8.0f, y,
                 kTextSize - 1, isSelected ? kWhite : kDim);

        y += kLineHeight;
    }

    // --- Controls summary ----------------------------------------------
    y += kLineHeight * 0.5f;
    drawText(window, "Controls:", x, y, kTextSize - 1, kDim);
    y += kLineHeight;

    const std::array<const char*, 10> controlLines = {
        "LMB: drag / spawn",
        "RMB: explosion",
        "Space: pause   G: gravity",
        "C: clear   R: burst",
        "T: trails   1-4: material",
        "P: pendulum   B: blob",
        "K: clear springs   X: grid",
        "S: save   L: load",
        "F1-F5: presets",
        "(empty/pend/blob/collide/boom)",
    };
    for (const char* line : controlLines) {
        drawText(window, line, x, y, kTextSize - 2, kDim);
        y += kLineHeight - 3.0f;
    }
}
