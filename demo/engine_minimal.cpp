// Minimal example of the new Engine API: the application only builds a scene
// (a Node tree) and hands it to the Engine. The Engine owns the window,
// renderer, scene tree and physics server, and drives input, physics and
// rendering.
//
// Thread model is selectable:
//   engine.set_thread_model(Engine::SINGLE);       // render + physics, one thread
//   engine.set_thread_model(Engine::TWO_THREADS);  // render thread + physics thread
//
// The scene below is a small set of colored boxes on a floor, lit by a
// directional light and viewed by a static camera. Input is dispatched to the
// scene (SceneTree::dispatch_input -> Node::_input / _unhandled_input), so a
// node can react to keys without the app touching the loop.

#include <iostream>

#include "godotpp/engine.hpp"
#include "godotpp/render/sdl_window.hpp"
#include "godotpp/scene/node.hpp"
#include "godotpp/scene/spatial.hpp"
#include "godotpp/scene/camera.hpp"
#include "godotpp/scene/light.hpp"
#include "godotpp/scene/primitive_mesh.hpp"
#include "godotpp/scene/mesh_instance.hpp"
#include "godotpp/scene/material.hpp"

using namespace godot;

// A node that reacts to input: it logs key presses. Demonstrates that input
// is routed into the scene by the Engine (render loop), not the app.
class InputLogger : public Node {
public:
    void _input(const SDLWindow::InputState& p_input) override {
        if (p_input.key_w) {
            std::cout << "[input] W pressed" << std::endl;
        } else if (p_input.key_s) {
            std::cout << "[input] S pressed" << std::endl;
        } else if (p_input.key_d) {
            std::cout << "[input] D pressed" << std::endl;
        } else if (p_input.key_a) {
            std::cout << "[input] A pressed" << std::endl;
        }
    }
};

// Build the scene: a floor, a few colored boxes, a light and a camera.
static Node* build_scene() {
    Node* root = new Node();
    root->set_name("Scene");

    // Floor.
    Ref<BoxMesh> floor_mesh(new BoxMesh());
    floor_mesh->set_size(Vector3(10.0f, 0.5f, 10.0f));
    MeshInstance* floor = new MeshInstance();
    floor->set_name("Floor");
    floor->set_mesh(floor_mesh);
    Ref<Material> floor_mat(new Material());
    floor_mat->set_albedo(Color(0.3f, 0.3f, 0.4f, 1.0f));
    floor->set_surface_material(floor_mat);
    floor->set_position(Vector3(0.0f, 0.0f, 0.0f));
    root->add_child(floor);

    // A few colored boxes.
    const Color colors[4] = {
        Color(0.9f, 0.3f, 0.3f, 1.0f),
        Color(0.3f, 0.9f, 0.3f, 1.0f),
        Color(0.3f, 0.3f, 0.9f, 1.0f),
        Color(0.9f, 0.9f, 0.3f, 1.0f),
    };
    const Vector3 positions[4] = {
        Vector3(-3.0f, 0.75f, -3.0f),
        Vector3(3.0f, 0.75f, -3.0f),
        Vector3(-3.0f, 0.75f, 3.0f),
        Vector3(3.0f, 0.75f, 3.0f),
    };
    for (int i = 0; i < 4; ++i) {
        Ref<BoxMesh> m(new BoxMesh());
        m->set_size(Vector3(1.0f, 1.5f, 1.0f));
        MeshInstance* box = new MeshInstance();
        box->set_name("Box" + String::num_int64(i));
        box->set_mesh(m);
        Ref<Material> mat(new Material());
        mat->set_albedo(colors[i]);
        box->set_surface_material(mat);
        box->set_position(positions[i]);
        root->add_child(box);
    }

    // Light.
    DirectionalLight* sun = new DirectionalLight();
    sun->set_name("Sun");
    sun->set_light_color(Color(1.0f, 0.95f, 0.85f, 1.0f));
    sun->set_light_energy(1.0f);
    sun->set_rotation(Vector3(-0.9f, 0.2f, 0.0f));
    root->add_child(sun);

    // Camera.
    Camera* cam = new Camera();
    cam->set_name("Camera");
    cam->set_fov(60.0f);
    cam->set_position(Vector3(0.0f, 5.0f, 10.0f));
    // Negative pitch: in the right-handed convention +X rotation looks up, so
    // the camera at (0, 5, 10) must pitch down to see the scene.
    cam->set_rotation(Vector3(-0.6f, 0.0f, 0.0f));
    root->add_child(cam);

    // Input logger (demonstrates Engine -> scene input dispatch).
    InputLogger* logger = new InputLogger();
    logger->set_name("InputLogger");
    root->add_child(logger);

    return root;
}

int main() {
    std::cout << "=== GodotPP Engine minimal demo ===" << std::endl;

    Engine engine;
    engine.set_window_title("GodotPP - Engine");
    engine.set_window_size(800, 600);
    engine.set_render_fps(60);
    engine.set_physics_step(1.0f / 60.0f);
    // Thread model: SINGLE (render+physics in one thread) or TWO_THREADS
    // (separate physics thread). Change to TWO_THREADS to try the second model.
    engine.set_thread_model(Engine::SINGLE);

    engine.set_root(build_scene());
    engine.run();

    std::cout << "Bye." << std::endl;
    return 0;
}
