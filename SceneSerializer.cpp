#include "SceneSerializer.hpp"
#include "World.hpp"
#include "Particle.hpp"
#include "Spring.hpp"
#include "Material.hpp"

#include <fstream>
#include <sstream>
#include <vector>

// File format (v1), whitespace-separated, one record per line:
//
//   # PhysicsSandbox scene v1        <- comment line (ignored)
//   gravity <0|1>
//   particles <count>
//   <x> <y> <vx> <vy> <radius> <materialInt> <fixedInt>   x count
//   springs <count>
//   <a> <b> <restLength> <stiffness> <damping>            x count

bool SceneSerializer::save(const World& world, const std::string& path) {
    std::ofstream out(path);
    if (!out) return false;

    out << "# PhysicsSandbox scene v1\n";
    out << "gravity " << (world.isGravityEnabled() ? 1 : 0) << "\n";

    out << "particles " << world.particles.size() << "\n";
    for (const Particle& p : world.particles) {
        out << p.position.x << ' ' << p.position.y << ' '
            << p.velocity.x << ' ' << p.velocity.y << ' '
            << p.radius << ' ' << static_cast<int>(p.material) << ' '
            << (p.fixed ? 1 : 0) << "\n";
    }

    out << "springs " << world.springs.size() << "\n";
    for (const Spring& s : world.springs) {
        out << s.a << ' ' << s.b << ' ' << s.restLength << ' '
            << s.stiffness << ' ' << s.damping << "\n";
    }

    return static_cast<bool>(out);
}

bool SceneSerializer::load(World& world, const std::string& path) {
    std::ifstream in(path);
    if (!in) return false;

    std::vector<Particle> particles;
    std::vector<Spring> springs;
    bool gravity = true;

    std::string line;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;

        std::istringstream header(line);
        std::string key;
        header >> key;

        if (key == "gravity") {
            int g = 1;
            header >> g;
            gravity = (g != 0);
        } else if (key == "particles") {
            int count = 0;
            header >> count;
            for (int i = 0; i < count && std::getline(in, line); ++i) {
                std::istringstream ss(line);
                float x, y, vx, vy, r;
                int material, fixed;
                if (!(ss >> x >> y >> vx >> vy >> r >> material >> fixed)) continue;
                // Rebuild through the material constructor so mass/restitution/
                // friction/color are recomputed, then restore dynamic state.
                Particle p({x, y}, r, static_cast<Material>(material));
                p.velocity = {vx, vy};
                p.fixed = (fixed != 0);
                particles.push_back(p);
            }
        } else if (key == "springs") {
            int count = 0;
            header >> count;
            for (int i = 0; i < count && std::getline(in, line); ++i) {
                std::istringstream ss(line);
                int a, b;
                float restLength, stiffness, damping;
                if (!(ss >> a >> b >> restLength >> stiffness >> damping)) continue;
                springs.push_back(Spring{a, b, restLength, stiffness, damping});
            }
        }
    }

    // Drop springs referencing out-of-range particles, so a corrupt/edited file
    // can never crash the simulation with a bad index.
    const int n = static_cast<int>(particles.size());
    std::vector<Spring> validSprings;
    validSprings.reserve(springs.size());
    for (const Spring& s : springs) {
        if (s.a >= 0 && s.a < n && s.b >= 0 && s.b < n) validSprings.push_back(s);
    }

    // Commit the loaded scene.
    world.particles = std::move(particles);
    world.springs = std::move(validSprings);
    world.setGravityEnabled(gravity);
    return true;
}
