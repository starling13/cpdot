// Demo 02 - the minimal scene.
//
// Builds the simplest non-trivial scene: a floor (PlaneMesh), a ball
// (SphereMesh) and a light cone (Spotlight), viewed by a static camera. There
// is no physics and no input - the scene is static and just sits there, lit by
// the spotlight and a directional "sun".
//
// This demonstrates the scene-building API: creating meshes, materials, lights
// and a camera, and adding them to a Node tree that the Engine renders.

#include <iostream>

#include "godotpp/engine.hpp"
#include "godotpp/scene/node.hpp"
#include "godotpp/scene/camera.hpp"
#include "godotpp/scene/light.hpp"
#include "godotpp/scene/primitive_mesh.hpp"
#include "godotpp/scene/mesh_instance.hpp"
#include "godotpp/scene/material.hpp"

using namespace godot;

// Build the scene: a floor, a ball, a spotlight aimed at the ball, a sun, and
// a static camera.
static Node* build_scene() {
    Node* root = new Node();
    root->set_name("Scene");

    // Floor: a plane lying on the XZ plane at y = 0.
    Ref<PlaneMesh> floor_mesh(new PlaneMesh());
    floor_mesh->set_size(Vector2(20.0f, 20.0f));
    MeshInstance* floor = new MeshInstance();
    floor->set_name("Floor");
    floor->set_mesh(floor_mesh);
    Ref<Material> floor_mat(new Material());
    floor_mat->set_albedo(Color(0.35f, 0.4f, 0.45f, 1.0f));
    floor->set_surface_material(floor_mat);
    floor->set_position(Vector3(0.0f, 0.0f, 0.0f));
    root->add_child(floor);

    // Ball: a sphere resting on the floor (center at y = radius).
    Ref<SphereMesh> ball_mesh(new SphereMesh());
    ball_mesh->set_radius(1.0f);
    ball_mesh->set_height(2.0f); // height = 2 * radius => true sphere
    ball_mesh->set_radial_segments(32);
    ball_mesh->set_rings(16);
    MeshInstance* ball = new MeshInstance();
    ball->set_name("Ball");
    ball->set_mesh(ball_mesh);
    Ref<Material> ball_mat(new Material());
    ball_mat->set_albedo(Color(0.9f, 0.35f, 0.3f, 1.0f));
    ball_mat->set_roughness(0.4f);
    ball_mat->set_metallic(0.1f);
    ball->set_surface_material(ball_mat);
    ball->set_position(Vector3(0.0f, 1.0f, 0.0f));
    root->add_child(ball);

    // Light cone: a spotlight positioned above and behind the ball, aimed at it.
    Spotlight* spot = new Spotlight();
    spot->set_name("Spot");
    spot->set_light_color(Color(1.0f, 0.9f, 0.8f, 1.0f));
    spot->set_light_energy(1.5f);
    spot->set_spot_angle(60.0f);
    spot->set_spot_range(15.0f);
    spot->set_position(Vector3(0.0f, 6.0f, 4.0f));
    spot->look_at(Vector3(0.0f, 1.0f, 0.0f)); // aim the cone at the ball
    root->add_child(spot);

    // Sun: a directional light for general illumination.
    DirectionalLight* sun = new DirectionalLight();
    sun->set_name("Sun");
    sun->set_light_color(Color(1.0f, 0.95f, 0.85f, 1.0f));
    sun->set_light_energy(0.8f);
    sun->set_rotation(Vector3(-0.9f, 0.2f, 0.0f));
    sun->set_position(Vector3(0.0f, 20.0f, 0.0f));
    root->add_child(sun);

    // Camera: a static viewpoint looking at the ball.
    Camera* cam = new Camera();
    cam->set_name("Camera");
    cam->set_fov(70.0f);
    cam->set_position(Vector3(0.0f, 3.0f, 8.0f));
    cam->look_at(Vector3(0.0f, 1.0f, 0.0f));
    root->add_child(cam);

    return root;
}

int main() {
    std::cout << "=== GodotPP demo 02: minimal scene (plane, ball, spotlight) ===" << std::endl;

    Engine engine;
    engine.set_window_title("GodotPP - 02 minimal scene");
    engine.set_window_size(800, 600);
    engine.set_render_fps(60);
    engine.set_physics_step(1.0f / 60.0f);
    engine.set_thread_model(Engine::SINGLE);

    engine.set_root(build_scene());
    engine.run();

    std::cout << "Bye." << std::endl;
    return 0;
}
