#pragma once
#include <string>

class World;

// Saves/loads a scene (particles + springs + gravity flag) to a simple
// line-based text file. Kept entirely out of World so serialization format
// changes never touch simulation code. No external dependencies.
class SceneSerializer {
public:
    // Returns false if the file could not be written / read (or is malformed).
    static bool save(const World& world, const std::string& path);
    static bool load(World& world, const std::string& path);
};
