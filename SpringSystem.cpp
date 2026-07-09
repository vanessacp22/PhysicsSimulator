#include "SpringSystem.hpp"
#include "Spring.hpp"
#include "Particle.hpp"

void SpringSystem::applyForces(std::vector<Particle>& particles,
                               const std::vector<Spring>& springs) {
    for (const Spring& spring : springs) {
        spring.applyForce(particles);
    }
}
