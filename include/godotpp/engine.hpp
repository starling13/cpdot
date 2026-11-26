#ifndef GODOTPP_ENGINE_HPP
#define GODOTPP_ENGINE_HPP

#include "godotpp/scene/node.hpp"
#include "godotpp/core/error.hpp"
#include <memory>
#include <thread>
#include <mutex>
#include <atomic>

namespace godot {

// Forward declarations (full types only needed in the .cpp).
class Viewport;
class SDLWindow;

// Engine - owns the window, renderer, scene tree, and physics server, and runs
// the application loop. Application code only builds a scene (a Node tree) and
// hands it to the Engine; the Engine drives input, physics and rendering.
//
// Thread model (Godot-like, selectable):
//   SINGLE      - one thread; input -> physics (fixed steps) -> process ->
//                 render, all in one frame loop.
//   TWO_THREADS - a render thread (input + draw, at render_fps) and a separate
//                 physics thread (fixed step). Scene state is mutex-protected.
class Engine {
public:
    enum ThreadModel {
        SINGLE = 0,
        TWO_THREADS = 1,
    };

    // Registers this engine's tree as the active one for
    // SceneTree::get_singleton() (cleared in the destructor).
    Engine();
    ~Engine();

    // Scene
    void set_root(Node* p_root) { root_ = p_root; }
    Node* get_root() const { return root_; }

    // The SceneTree this engine drives. While the engine is alive it is also
    // what SceneTree::get_singleton() returns (registered in the constructor).
    SceneTree* get_scene_tree() { return &scene_tree_; }

    // One frame of fixed-step physics, Godot order: advance the server by p_dt
    // and run _physics_process(step) after each solver sub-step. Returns the
    // number of fixed steps executed. Used by both thread models; static so it
    // can be exercised without a window (tests).
    static int pump_physics(SceneTree& p_tree, float p_dt);

    // Window
    void set_window_title(const String& p_title) { window_title_ = p_title; }
    void set_window_size(int p_w, int p_h) { window_w_ = p_w; window_h_ = p_h; }

    // Physics (fixed step, seconds)
    void set_physics_step(float p_dt) { physics_step_ = p_dt; }

    // Rendering (target frame rate)
    void set_render_fps(int p_fps) { render_fps_ = p_fps; }

    // Threading
    void set_thread_model(ThreadModel p_model) { thread_model_ = p_model; }
    ThreadModel get_thread_model() const { return thread_model_; }

    // Run the engine; blocks until the window is closed.
    void run();

private:
    void render_loop(SDLWindow& p_window);
    void physics_loop();

    // Owned resources
    // (SDLWindow + Renderer are created in run(); SceneTree/Viewport are
    //  always alive for the lifetime of the Engine.)
    SceneTree scene_tree_;
    Viewport* viewport_{nullptr};
    Node* root_{nullptr};

    // Config
    String window_title_{"GodotPP"};
    int window_w_{1280};
    int window_h_{720};
    float physics_step_{1.0f / 60.0f};
    int render_fps_{60};
    ThreadModel thread_model_ = SINGLE;

    // Shared runtime state
    std::atomic<bool> quit_{false};
    std::mutex scene_mutex_;
    std::thread physics_thread_;

    // The window/renderer are owned by run(); they are created on the render
    // thread (main thread) and destroyed on shutdown.
    bool window_created_{false};
};

} // namespace godot

#endif // GODOTPP_ENGINE_HPP
