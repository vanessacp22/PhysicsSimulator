#!/usr/bin/env bash
# Builds the physics engine to WebAssembly for the browser.
#
# Prerequisite: the Emscripten SDK, activated in this shell:
#   source ~/emsdk/emsdk_env.sh
#
# Output: web/physics.js + web/physics.wasm, loaded by web/index.html.
set -euo pipefail

# Resolve paths relative to this script so it runs from anywhere.
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
SRC_DIR="$(dirname "$SCRIPT_DIR")"   # PhysicsSimulator/

# SFML-free physics core + the WASM bindings. (Renderer/Input/UIOverlay/App/
# main/SceneSerializer are intentionally excluded: they depend on SFML or the
# local filesystem.)
SOURCES=(
  "$SCRIPT_DIR/bindings.cpp"
  "$SRC_DIR/World.cpp"
  "$SRC_DIR/Particle.cpp"
  "$SRC_DIR/MaterialDatabase.cpp"
  "$SRC_DIR/Spring.cpp"
  "$SRC_DIR/SpringSystem.cpp"
  "$SRC_DIR/CollisionResolver.cpp"
  "$SRC_DIR/SpatialGrid.cpp"
  "$SRC_DIR/Explosion.cpp"
  "$SRC_DIR/ScenePresets.cpp"
)

# The C functions JS calls via cwrap/ccall. Keep in sync with bindings.cpp.
EXPORTS='["_sim_step","_sim_mouse_down","_sim_mouse_drag","_sim_mouse_up",'\
'"_sim_explode","_sim_set_material","_sim_get_material","_sim_toggle_pause",'\
'"_sim_toggle_gravity","_sim_toggle_grid","_sim_spawn_burst",'\
'"_sim_create_pendulum","_sim_create_blob","_sim_clear_springs","_sim_clear",'\
'"_sim_preset","_sim_particle_count","_sim_spring_count","_sim_collision_checks",'\
'"_sim_is_paused","_sim_is_gravity_enabled","_sim_is_grid_enabled",'\
'"_sim_particles_buffer","_sim_springs_buffer","_malloc","_free"]'

em++ "${SOURCES[@]}" \
  -std=c++17 -O3 \
  -I"$SRC_DIR" \
  -s MODULARIZE=1 \
  -s EXPORT_NAME=PhysicsModule \
  -s ALLOW_MEMORY_GROWTH=1 \
  -s "EXPORTED_FUNCTIONS=$EXPORTS" \
  -s "EXPORTED_RUNTIME_METHODS=['cwrap','ccall','HEAPF32']" \
  -o "$SCRIPT_DIR/physics.js"

echo "Built: $SCRIPT_DIR/physics.js (+ physics.wasm)"
