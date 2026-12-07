// Emscripten/WebAssembly bridge for the physics engine.
//
// The physics core (World, Particle, CollisionResolver, ...) is completely
// SFML-free, so it compiles to WASM untouched. This file is the thin layer that
// the browser talks to: a single global World, the mouse-drag logic ported from
// the native Input.cpp, and a handful of extern "C" functions the JavaScript
// front-end calls each frame. Rendering and the HUD live in index.html.

#include <emscripten/emscripten.h>
#include <vector>
#include <cstddef>

#include "../World.hpp"
#include "../Particle.hpp"
#include "../Material.hpp"
#include "../ScenePresets.hpp"

namespace {

// --- Simulation + interaction state (mirrors App + Input) ------------------
World world;

Material selectedMaterial = Material::Rubber;
constexpr float kSpawnRadius = 15.0f;
constexpr float kMaxThrowSpeed = 2000.0f; // clamp flicks so throws stay on screen

// Drag state, ported verbatim from Input.cpp.
int  grabbedIndex = -1;
Vec2 lastDragPos{0.0f, 0.0f};
Vec2 throwVelocity{0.0f, 0.0f};

// Packed scratch buffers handed to JS. Kept as file-scope so their memory stays
// valid after the function returns and JS can read it via HEAPF32.
std::vector<float> particleScratch; // [x, y, radius, r, g, b] per particle
std::vector<float> springScratch;   // [x1, y1, x2, y2] per spring

} // namespace

extern "C" {

// ---------------------------------------------------------------------------
// Per-frame stepping
// ---------------------------------------------------------------------------
EMSCRIPTEN_KEEPALIVE
void sim_step(float dt) {
    world.update(dt);
}

// ---------------------------------------------------------------------------
// Mouse interaction (ported from Input::handleEvents / Input::update)
// ---------------------------------------------------------------------------

// Left-press: grab the particle under the cursor (if any) and freeze it, else
// spawn a new particle of the selected material. Returns the grabbed index, or
// -1 if nothing was grabbed (a spawn or empty click).
EMSCRIPTEN_KEEPALIVE
int sim_mouse_down(float x, float y) {
    Vec2 pos{x, y};
    int index = world.particleIndexAt(pos);
    if (index >= 0) {
        grabbedIndex = index;
        world.particles[index].fixed = true;
        lastDragPos = pos;
        throwVelocity = {0.0f, 0.0f};
        return index;
    }
    world.addParticle(Particle(pos, kSpawnRadius, selectedMaterial));
    return -1;
}

// Continuous drag: follow the cursor and estimate a (clamped) throw velocity
// from the cursor's motion this frame.
EMSCRIPTEN_KEEPALIVE
void sim_mouse_drag(float x, float y, float dt) {
    if (grabbedIndex < 0) return;
    if (grabbedIndex >= static_cast<int>(world.particles.size())) {
        grabbedIndex = -1;
        return;
    }

    Vec2 mouse{x, y};
    if (dt > 0.0f) {
        Vec2 velocity = (mouse - lastDragPos) / dt;
        float speed = velocity.length();
        if (speed > kMaxThrowSpeed) {
            velocity = velocity * (kMaxThrowSpeed / speed);
        }
        throwVelocity = velocity;
    }
    lastDragPos = mouse;

    Particle& p = world.particles[grabbedIndex];
    p.position = mouse;
    p.velocity = {0.0f, 0.0f};
}

// Left-release: un-freeze the grabbed particle and hurl it with the tracked
// cursor velocity.
EMSCRIPTEN_KEEPALIVE
void sim_mouse_up() {
    if (grabbedIndex < 0) return;
    if (grabbedIndex < static_cast<int>(world.particles.size())) {
        Particle& p = world.particles[grabbedIndex];
        p.fixed = false;
        p.velocity = throwVelocity;
    }
    grabbedIndex = -1;
}

// Right-click: radial explosion impulse.
EMSCRIPTEN_KEEPALIVE
void sim_explode(float x, float y) {
    world.explode(Vec2{x, y});
}

// ---------------------------------------------------------------------------
// Keyboard-equivalent commands (mirrors Input::handleEvents key cases)
// ---------------------------------------------------------------------------
EMSCRIPTEN_KEEPALIVE void sim_set_material(int m)   { selectedMaterial = static_cast<Material>(m); }
EMSCRIPTEN_KEEPALIVE int  sim_get_material()        { return static_cast<int>(selectedMaterial); }
EMSCRIPTEN_KEEPALIVE void sim_toggle_pause()        { world.togglePause(); }
EMSCRIPTEN_KEEPALIVE void sim_toggle_gravity()      { world.toggleGravity(); }
EMSCRIPTEN_KEEPALIVE void sim_toggle_grid()         { world.toggleSpatialGrid(); }
EMSCRIPTEN_KEEPALIVE void sim_spawn_burst()         { world.spawnBurst(); }
EMSCRIPTEN_KEEPALIVE void sim_create_pendulum(float x, float y) { world.createPendulum(Vec2{x, y}); }
EMSCRIPTEN_KEEPALIVE void sim_create_blob(float x, float y)     { world.createBlob(Vec2{x, y}); }
EMSCRIPTEN_KEEPALIVE void sim_clear_springs()       { world.clearSprings(); }

EMSCRIPTEN_KEEPALIVE
void sim_clear() {
    world.clear();
    grabbedIndex = -1;
}

// Scene presets F1-F5 (1..5). Any active drag target is now stale.
EMSCRIPTEN_KEEPALIVE
void sim_preset(int n) {
    switch (n) {
        case 1: ScenePresets::empty(world);              break;
        case 2: ScenePresets::pendulumDemo(world);       break;
        case 3: ScenePresets::blobDemo(world);           break;
        case 4: ScenePresets::collisionDemo(world);      break;
        case 5: ScenePresets::explosionPlayground(world); break;
        default: break;
    }
    grabbedIndex = -1;
}

// ---------------------------------------------------------------------------
// Read-only queries (for the HUD)
// ---------------------------------------------------------------------------
EMSCRIPTEN_KEEPALIVE int sim_particle_count()   { return static_cast<int>(world.getParticleCount()); }
EMSCRIPTEN_KEEPALIVE int sim_spring_count()      { return static_cast<int>(world.getSpringCount()); }
EMSCRIPTEN_KEEPALIVE int sim_collision_checks()  { return world.getCollisionChecks(); }
EMSCRIPTEN_KEEPALIVE int sim_is_paused()         { return world.isPaused() ? 1 : 0; }
EMSCRIPTEN_KEEPALIVE int sim_is_gravity_enabled(){ return world.isGravityEnabled() ? 1 : 0; }
EMSCRIPTEN_KEEPALIVE int sim_is_grid_enabled()   { return world.isSpatialGridEnabled() ? 1 : 0; }

// ---------------------------------------------------------------------------
// Render data. Each call repacks a scratch buffer and returns a pointer into
// the WASM heap; JS wraps it in a Float32Array. Call the *_count fn first so JS
// knows how many entries to read.
// ---------------------------------------------------------------------------
EMSCRIPTEN_KEEPALIVE
float* sim_particles_buffer() {
    particleScratch.clear();
    particleScratch.reserve(world.particles.size() * 6);
    for (const auto& p : world.particles) {
        particleScratch.push_back(p.position.x);
        particleScratch.push_back(p.position.y);
        particleScratch.push_back(p.radius);
        particleScratch.push_back(static_cast<float>(p.color.r));
        particleScratch.push_back(static_cast<float>(p.color.g));
        particleScratch.push_back(static_cast<float>(p.color.b));
    }
    return particleScratch.data();
}

EMSCRIPTEN_KEEPALIVE
float* sim_springs_buffer() {
    springScratch.clear();
    springScratch.reserve(world.springs.size() * 4);
    for (const auto& s : world.springs) {
        const Vec2& a = world.particles[s.a].position;
        const Vec2& b = world.particles[s.b].position;
        springScratch.push_back(a.x);
        springScratch.push_back(a.y);
        springScratch.push_back(b.x);
        springScratch.push_back(b.y);
    }
    return springScratch.data();
}

} // extern "C"
