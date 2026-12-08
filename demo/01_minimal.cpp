// Demo 01 - the minimal example.
//
// This is the simplest possible GodotPP application: it creates an Engine,
// runs it, and lets the user close the window (or press ESC) to quit. There is
// no scene, no physics and no input handling - the Engine owns the window,
// renderer, scene tree and physics server and drives the frame loop on its own.
//
// This is the "hello world" of the Engine API: everything you need to run a
// GodotPP app is
//
//     Engine engine;
//     engine.set_window_title("...");
//     engine.set_window_size(w, h);
//     engine.run();
//
// The window is closed by the window manager (X11 close button) or the ESC key.

#include <iostream>

#include "godotpp/engine.hpp"

using namespace godot;

int main() {
    std::cout << "=== GodotPP demo 01: minimal (engine init + close) ===" << std::endl;

    Engine engine;
    engine.set_window_title("GodotPP - 01 minimal");
    engine.set_window_size(800, 600);
    engine.set_render_fps(60);
    engine.set_physics_step(1.0f / 60.0f);
    engine.set_thread_model(Engine::SINGLE);

    // No scene: the Engine runs with an empty root. Close the window or press
    // ESC to quit.
    engine.run();

    std::cout << "Bye." << std::endl;
    return 0;
}
