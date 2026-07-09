#pragma once
#include "Material.hpp"

// Single source of truth for per-material properties. Centralising the values
// here means tuning a material (e.g. making steel heavier) touches exactly one
// place instead of being scattered through the codebase.
class MaterialDatabase {
public:
    static const MaterialProperties& get(Material material);
};
