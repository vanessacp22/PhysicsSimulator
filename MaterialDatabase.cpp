#include "MaterialDatabase.hpp"
#include <array>
#include <cstddef>

const MaterialProperties& MaterialDatabase::get(Material material) {
    // Indexed by the Material enum's underlying value, so the row order here
    // must match the enum declaration order.
    static const std::array<MaterialProperties, 4> table = {{
        //          density  restitution  friction  color (r, g, b)
        /* Rubber */ { 1.0f,   0.85f,       0.60f,    {220,  60,  60} },
        /* Steel  */ { 4.0f,   0.35f,       0.40f,    {180, 180, 190} },
        /* Ice    */ { 0.9f,   0.50f,       0.02f,    {150, 220, 255} },
        /* Sand   */ { 1.6f,   0.10f,       0.90f,    {225, 200, 120} },
    }};
    return table[static_cast<std::size_t>(material)];
}
