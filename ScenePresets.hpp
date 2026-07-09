#pragma once

class World;

// Builds ready-made demo scenes. Each preset clears the world first and then
// composes existing World intent methods, keeping scene-building logic out of
// Input and out of World's core simulation code.
class ScenePresets {
public:
    static void empty(World& world);              // F1
    static void pendulumDemo(World& world);       // F2
    static void blobDemo(World& world);           // F3
    static void collisionDemo(World& world);      // F4
    static void explosionPlayground(World& world); // F5
};
