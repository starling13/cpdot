#include "godotpp/scene/viewport.hpp"
#include "godotpp/render/renderer.hpp"
#include "godotpp/render/sdl_window.hpp"
#include "godotpp/physics/physics_server.hpp"
#include "godotpp/engine.hpp"

#include <chrono>
#include <iostream>
#include <unistd.h>

namespace godot {

static long long now_ms() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::steady_clock::now().time_since_epoch()).count();
}

Engine::~Engine() {
    if (physics_thread_.joinable()) {
        quit_ = true;
        physics_thread_.join();
    }
}

void Engine::render_loop(SDLWindow& p_window) {
    long long last_ms = now_ms();

    while (!quit_) {
        long long now = now_ms();
        float dt = static_cast<float>(now - last_ms) / 1000.0f;
        last_ms = now;
        if (dt > 0.1f) dt = 0.1f;

        // Input is polled and dispatched in the render loop (Godot-like:
        // input is a per-frame concern, routed to the scene, not the app).
        SDLWindow::InputState input = p_window.poll_events();
        if (input.quit) {
            quit_ = true;
            break;
        }
        scene_tree_.dispatch_input(input);

        // Scene process (node _process / _physics_process).
        scene_tree_.process(dt);

        // Physics: fixed step via the server's accumulator (single-threaded
        // mode) — in two-threaded mode the physics thread owns advance().
        if (thread_model_ == SINGLE) {
            {
                std::lock_guard<std::mutex> lock(scene_mutex_);
                PhysicsServer::get_singleton()->advance(dt);
            }
        }

        // Render (scene state read under the lock so a concurrent physics
        // thread in TWO_THREADS mode can't tear a frame).
        {
            std::lock_guard<std::mutex> lock(scene_mutex_);
            viewport_->render_frame();
        }
        p_window.swap_buffers();

        // Target frame rate.
        long long frame_time = now_ms() - now;
        const long long target_ms = 1000 / std::max(1, render_fps_);
        if (frame_time < target_ms) {
            usleep(static_cast<useconds_t>((target_ms - frame_time) * 1000));
        }
    }
}

void Engine::physics_loop() {
    long long last_ms = now_ms();
    const float step = std::max(physics_step_, 1.0f / 120.0f);
    const long long target_ms = static_cast<long long>(step * 1000.0);

    while (!quit_) {
        {
            std::lock_guard<std::mutex> lock(scene_mutex_);
            PhysicsServer::get_singleton()->advance(step);
        }

        long long now = now_ms();
        long long frame_time = now - last_ms;
        last_ms = now;
        if (frame_time < target_ms) {
            usleep(static_cast<useconds_t>((target_ms - frame_time) * 1000));
        }
    }
}

void Engine::run() {
    SDLWindow window;
    if (!window.create(window_title_, window_w_, window_h_)) {
        std::cerr << "Failed to create a window with an OpenGL context." << std::endl;
        return;
    }
    window_created_ = true;

    std::unique_ptr<Renderer> renderer = Renderer::create(
        window.get_gl_major_version(), window.get_gl_minor_version());
    if (!renderer) {
        std::cerr << "Failed to create a renderer." << std::endl;
        window.destroy();
        window_created_ = false;
        return;
    }

    viewport_ = new Viewport();
    viewport_->set_name("EngineViewport");
    scene_tree_.set_root(viewport_);

    viewport_->attach_renderer(std::move(renderer));
    Error err = viewport_->initialize_rendering(window.get_width(), window.get_height());
    if (err != OK) {
        std::cerr << "Renderer initialization failed: " << error_string(err) << std::endl;
        window.destroy();
        delete viewport_;
        viewport_ = nullptr;
        window_created_ = false;
        return;
    }

    if (root_) {
        viewport_->add_child(root_);
    }

    // Configurable fixed physics sub-step.
    PhysicsServer::get_singleton()->set_fixed_step(physics_step_);

    // Start the dedicated physics thread (two-threaded model only).
    if (thread_model_ == TWO_THREADS) {
        physics_thread_ = std::thread(&Engine::physics_loop, this);
    }

    render_loop(window);

    // Shutdown.
    if (thread_model_ == TWO_THREADS) {
        physics_thread_.join();
    }
    PhysicsServer::get_singleton()->shutdown();
    scene_tree_.set_root(nullptr);
    delete viewport_;
    viewport_ = nullptr;
    window.destroy();
    window_created_ = false;
}

} // namespace godot
