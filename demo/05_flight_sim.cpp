// Demo 05 - a simple flight simulator.
//
// A KinematicBody is the plane, driven by the mouse (look) and the keyboard
// (throttle + strafe). The camera is a child of the plane, giving the first-
// person view (FPV). The plane's speed is adjustable: W/Up accelerates, S/Down
// decelerates, and the plane always flies forward at the current speed. A/D
// strafe sideways.
//
// The plane uses move_and_slide() so it collides with the buildings it flies
// through. The Engine owns the window, renderer, scene tree and physics server;
// this demo only builds the scene and hands it to the Engine. Input is
// dispatched into the scene by the Engine (Plane::_input).
//
// Controls: mouse to look, W/Up to accelerate, S/Down to decelerate, A/D to
// strafe, ESC or window close to quit.

#include <cmath>
#include <iostream>

#include "godotpp/engine.hpp"
#include "godotpp/render/sdl_window.hpp"
#include "godotpp/scene/node.hpp"
#include "godotpp/scene/camera.hpp"
#include "godotpp/scene/light.hpp"
#include "godotpp/scene/primitive_mesh.hpp"
#include "godotpp/scene/mesh_instance.hpp"
#include "godotpp/scene/material.hpp"
#include "godotpp/physics/kinematic_body.hpp"
#include "godotpp/physics/static_body.hpp"
#include "godotpp/physics/shape.hpp"
#include "godotpp/physics/collision_shape.hpp"

using namespace godot;

// A KinematicBody plane with a child camera (FPV). Driven by mouse look and
// keyboard throttle/strafe. The speed is adjustable (W/Up accelerates, S/Down
// decelerates); the plane always flies forward at the current speed.
class Plane : public KinematicBody {
public:
    Plane() { set_process(true); }

    String get_class_name() const override { return "Plane"; }

    // Input is dispatched into the scene by the Engine (Node::_input). Capture
    // the mouse deltas and the key state here; they are applied in _process.
    void _input(const SDLWindow::InputState& p_input) override {
        yaw_delta_ += p_input.mouse_dx;
        pitch_delta_ += p_input.mouse_dy;
        input_ = p_input;
    }

    void _process(float p_delta) override {
        // Mouse look (accumulated deltas applied once per frame). Positive yaw
        // turns left and positive pitch looks up, so mouse-right (dx > 0) must
        // decrease yaw and mouse-down (dy > 0) must decrease pitch.
        yaw_ -= yaw_delta_ * k_mouse_sens;
        pitch_ -= pitch_delta_ * k_mouse_sens;
        yaw_delta_ = 0.0f;
        pitch_delta_ = 0.0f;
        if (pitch_ < k_min_pitch) pitch_ = k_min_pitch;
        if (pitch_ > k_max_pitch) pitch_ = k_max_pitch;

        // Body rotation: pitch (local X) + yaw (local Y).
        set_rotation(Vector3(pitch_, yaw_, 0.0f));

        // Throttle: W/Up accelerates, S/Down decelerates. The speed is the
        // adjustable "throttle" of the plane.
        if (input_.key_w || input_.key_up) speed_ += k_accel * p_delta;
        if (input_.key_s || input_.key_down) speed_ -= k_accel * p_delta;
        if (speed_ < 0.0f) speed_ = 0.0f;
        if (speed_ > k_max_speed) speed_ = k_max_speed;

        // Movement: forward at the current speed, plus strafe.
        const Transform3D gt = get_global_transform();
        const Vector3 forward = gt.basis * Vector3(0.0f, 0.0f, -1.0f);
        const Vector3 strafe = gt.basis * Vector3(1.0f, 0.0f, 0.0f);

        Vector3 move = forward * speed_ * p_delta;
        if (input_.key_d || input_.key_right) move += strafe * k_strafe_speed * p_delta;
        if (input_.key_a || input_.key_left) move -= strafe * k_strafe_speed * p_delta;

        if (move.length() > 1e-6f) {
            move_and_slide(move);
        }
    }

private:
    static constexpr float k_max_speed = 20.0f;   // top speed (m/s)
    static constexpr float k_accel = 10.0f;        // throttle rate (m/s^2)
    static constexpr float k_strafe_speed = 8.0f;  // strafe speed (m/s)
    static constexpr float k_mouse_sens = 0.0025f;
    static constexpr float k_min_pitch = -1.5f;
    static constexpr float k_max_pitch = 1.5f;

    float yaw_{0.0f};
    float pitch_{0.0f};
    float yaw_delta_{0.0f};
    float pitch_delta_{0.0f};
    float speed_{0.0f};
    SDLWindow::InputState input_;
};

// Build the scene: a ground, a few buildings to fly through, lights, and the
// plane with its camera.
static Node* build_scene() {
    Node* root = new Node();
    root->set_name("Scene");

    // Ground (StaticBody) so the plane can't fly below it.
    StaticBody* ground_body = new StaticBody();
    ground_body->set_name("GroundBody");
    CollisionShape* ground_shape = new CollisionShape();
    Ref<BoxShape> ground_shape_res(new BoxShape());
    ground_shape_res->set_extents(Vector3(60.0f, 0.5f, 60.0f));
    ground_shape->set_shape(ground_shape_res);
    ground_shape->set_position(Vector3(0.0f, -0.5f, 0.0f)); // top of collider at y = 0
    ground_body->add_child(ground_shape);
    root->add_child(ground_body);

    // Visual ground (plane mesh).
    Ref<PlaneMesh> ground_mesh(new PlaneMesh());
    ground_mesh->set_size(Vector2(120.0f, 120.0f));
    MeshInstance* ground = new MeshInstance();
    ground->set_name("Ground");
    ground->set_mesh(ground_mesh);
    Ref<Material> ground_mat(new Material());
    ground_mat->set_albedo(Color(0.25f, 0.35f, 0.3f, 1.0f));
    ground->set_surface_material(ground_mat);
    ground->set_position(Vector3(0.0f, 0.0f, 0.0f));
    root->add_child(ground);

    // A row of buildings (StaticBody boxes) to fly through.
    const Vector3 building_positions[6] = {
        Vector3(-8.0f, 0.0f, -10.0f),
        Vector3(8.0f, 0.0f, -10.0f),
        Vector3(-8.0f, 0.0f, -25.0f),
        Vector3(8.0f, 0.0f, -25.0f),
        Vector3(-8.0f, 0.0f, -40.0f),
        Vector3(8.0f, 0.0f, -40.0f),
    };
    const float building_heights[6] = {10.0f, 14.0f, 12.0f, 16.0f, 11.0f, 15.0f};
    for (int i = 0; i < 6; ++i) {
        const float h = building_heights[i];
        StaticBody* building = new StaticBody();
        building->set_name("Building" + String::num_int64(i));
        CollisionShape* cs = new CollisionShape();
        Ref<BoxShape> shape(new BoxShape());
        shape->set_extents(Vector3(3.0f, h * 0.5f, 3.0f));
        cs->set_shape(shape);
        cs->set_position(Vector3(0.0f, h * 0.5f, 0.0f));
        building->add_child(cs);

        Ref<BoxMesh> m(new BoxMesh());
        m->set_size(Vector3(6.0f, h, 6.0f));
        MeshInstance* visual = new MeshInstance();
        visual->set_name("Visual");
        visual->set_mesh(m);
        Ref<Material> mat(new Material());
        mat->set_albedo(Color::from_hsv(i * 60.0f, 0.4f, 0.6f));
        visual->set_surface_material(mat);
        visual->set_position(Vector3(0.0f, h * 0.5f, 0.0f));
        building->add_child(visual);

        building->set_position(building_positions[i]);
        root->add_child(building);
    }

    // Lights.
    DirectionalLight* sun = new DirectionalLight();
    sun->set_name("Sun");
    sun->set_light_color(Color(1.0f, 0.95f, 0.85f, 1.0f));
    sun->set_light_energy(1.0f);
    sun->set_rotation(Vector3(-0.9f, 0.2f, 0.0f));
    sun->set_position(Vector3(0.0f, 20.0f, 0.0f));
    root->add_child(sun);

    OmniLight* omni = new OmniLight();
    omni->set_name("Omni");
    omni->set_light_color(Color(0.8f, 0.8f, 0.9f, 1.0f));
    omni->set_light_energy(0.6f);
    omni->set_omni_range(60.0f);
    omni->set_position(Vector3(0.0f, 10.0f, -20.0f));
    root->add_child(omni);

    // The plane (KinematicBody) with a child camera (FPV).
    Plane* plane = new Plane();
    plane->set_name("Plane");
    plane->set_position(Vector3(0.0f, 5.0f, 0.0f));
    root->add_child(plane);

    // Collision sphere (centered on the plane node).
    CollisionShape* plane_shape = new CollisionShape();
    plane_shape->set_name("Shape");
    Ref<SphereShape> cs(new SphereShape());
    cs->set_radius(0.5f);
    plane_shape->set_shape(cs);
    plane->add_child(plane_shape);

    // Camera: child of the plane for the first-person view.
    Camera* cam = new Camera();
    cam->set_name("Camera");
    cam->set_fov(75.0f);
    cam->set_position(Vector3(0.0f, 0.0f, 0.0f));
    plane->add_child(cam);

    return root;
}

int main() {
    std::cout << "=== GodotPP demo 05: flight simulator ===" << std::endl;

    Engine engine;
    engine.set_window_title("GodotPP - 05 flight sim");
    engine.set_window_size(1280, 720);
    engine.set_render_fps(60);
    engine.set_physics_step(1.0f / 60.0f);
    engine.set_thread_model(Engine::SINGLE);

    engine.set_root(build_scene());

    std::cout << "Mouse to look, W/Up accelerate, S/Down decelerate, A/D strafe, ESC to quit." << std::endl;

    engine.run();

    std::cout << "Bye." << std::endl;
    return 0;
}
