#pragma once
#include <vector>
#include "Vec2.hpp"

class Particle;

// A damped spring (Hooke's law) connecting two particles by index. Holds only
// data plus the force math; it never touches rendering. Indices (not pointers)
// are used so the particle vector can grow without invalidating springs, and so
// future structures (e.g. cloth grids) can describe connectivity as plain data.
struct Spring {
    int a;              // index of particle A in World::particles
    int b;              // index of particle B
    float restLength;   // natural length the spring relaxes toward
    float stiffness;    // k in F = -k * displacement (higher = more rigid)
    float damping;      // resists relative motion along the spring axis

    // Applies equal-and-opposite spring + damping forces to particles a and b.
    // Fixed particles ignore the force (Particle::applyForce early-returns), so
    // anchors stay put automatically.
    void applyForce(std::vector<Particle>& particles) const;
};
