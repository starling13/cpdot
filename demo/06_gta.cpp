// Demo 06 - a simple GTA-style game.
//
// A 3D city (box buildings on a road grid) viewed from a top-down 3D
// perspective camera that follows the player's car. The car is a VehicleBody
// (a RigidBody) with four wheels, simulated with the raycast-vehicle system:
// each wheel raycasts the ground, the suspension springs/dampers support the
// body, the engine force drives the traction wheels, the brake slows the car
// and the steering turns it.
//
// The Engine owns the window, renderer, scene tree and physics server; this
// demo only builds the scene and hands it to the Engine. Input is dispatched
// into the scene by the Engine (CarController::_input).
//
// Controls: W/Up to accelerate, S/Down to brake, A/D to steer, ESC or window
// close to quit.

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
#include "godotpp/scene/image.hpp"
#include "godotpp/scene/texture.hpp"
#include "godotpp/physics/vehicle_body.hpp"
#include "godotpp/physics/wheel_setup.hpp"
#include "godotpp/physics/static_body.hpp"
#include "godotpp/physics/shape.hpp"
#include "godotpp/physics/collision_shape.hpp"

using namespace godot;

// Drives the car from keyboard input: throttle (W/S), brake (S) and steering
// (A/D). It runs its _physics_process before the VehicleBody's (it is added to
// the root first) so the engine force / brake / steering are set before the
// vehicle simulates them in the same step.
class CarController : public Node {
public:
    CarController() { set_physics_process(true); }

    String get_class_name() const override { return "CarController"; }

    void set_vehicle(VehicleBody* p_vehicle) { vehicle = p_vehicle; }

    void _input(const SDLWindow::InputState& p_input) override {
        input_ = p_input;
    }

    void _physics_process(float p_delta) override {
        (void)p_delta;
        // Throttle and brake.
        if (input_.key_w || input_.key_up) {
            vehicle->set_engine_force(k_engine_force);
            vehicle->set_brake(0.0f);
        } else if (input_.key_s || input_.key_down) {
            vehicle->set_engine_force(0.0f);
            vehicle->set_brake(k_brake);
        } else {
            vehicle->set_engine_force(0.0f);
            vehicle->set_brake(0.0f);
        }
        // Steering. A positive steering angle produces a positive yaw torque,
        // which turns the car left (it faces -Z). So A/Left = +steer, D/Right =
        // -steer.
        float steer = 0.0f;
        if (input_.key_a || input_.key_left) steer = k_max_steer;
        if (input_.key_d || input_.key_right) steer = -k_max_steer;
        vehicle->set_steering(steer);
    }

private:
    VehicleBody* vehicle{nullptr};
    static constexpr float k_engine_force = 120.0f; // per traction wheel
    static constexpr float k_brake = 180.0f;
    static constexpr float k_max_steer = 0.5f;      // radians
    SDLWindow::InputState input_;
};

// A top-down 3D perspective camera that follows the car from above and behind,
// looking down at it. The offset is fixed (no speed dependence and no lerp), so
// the camera never zooms as the car accelerates or slows.
class CameraFollower : public Node {
public:
    CameraFollower() { set_process(true); }

    String get_class_name() const override { return "CameraFollower"; }

    void set_target(Spatial* p_target) { target = p_target; }
    void set_camera(Camera* p_cam) { camera = p_cam; }

    void _process(float p_delta) override {
        (void)p_delta;
        if (!target || !camera) {
            return;
        }
        const Vector3 target_pos = target->get_global_position();
        // Fixed offset straight above the car (only Y > 0). No lerp: the camera
        // tracks the car exactly, which avoids the zoom you get when a lagging
        // camera catches up as the car slows. The car rotates in place under the
        // fixed top-down view (GTA 1/2/Advance style).
        camera->set_position(target_pos + Vector3(0.0f, 16.0f, 0.0f));
        camera->look_at(target_pos);
    }

private:
    Spatial* target{nullptr};
    Camera* camera{nullptr};
};

// A simple building facade: a grid of dark windows on a lighter wall (grayscale;
// the material albedo tints it). The texture is multiplied by the albedo in the
// renderer, so a grayscale facade + colored albedo gives a tinted building with
// window detail.
static Ref<Texture> make_building_texture(int p_size) {
    Ref<Image> image(new Image());
    image->create(p_size, p_size);
    const int cols = 6;
    const int rows = 8;
    const int cw = p_size / cols;
    const int ch = p_size / rows;
    for (int y = 0; y < p_size; ++y) {
        for (int x = 0; x < p_size; ++x) {
            const int cx = x / cw;
            const int cy = y / ch;
            const int lx = x % cw;
            const int ly = y % ch;
            // Windows occupy the middle of each cell.
            const bool in_window = (lx > cw * 0.25 && lx < cw * 0.75) &&
                                   (ly > ch * 0.25 && ly < ch * 0.75);
            float v = in_window ? 0.18f : 1.0f;
            // Slight per-cell variation so each facade isn't perfectly uniform.
            v *= 0.92f + 0.08f * ((cx * 7 + cy * 13) % 5) / 4.0f;
            image->set_pixel(x, y, Color(v, v, v, 1.0f));
        }
    }
    Ref<ImageTexture> tex(new ImageTexture());
    tex->create_from_image(image);
    return tex;
}

// Build the scene: the city (roads + buildings), lights, the car (VehicleBody
// with wheels), and the top-down camera.
static Node* build_scene() {
    Node* root = new Node();
    root->set_name("Scene");

    // ---- City: a road grid with box buildings in the blocks ----
    // The ground is the road surface (a large dark plane). Buildings are boxes
    // placed in a grid, leaving 4-unit-wide roads between them.
    Ref<PlaneMesh> road_mesh(new PlaneMesh());
    road_mesh->set_size(Vector2(100.0f, 100.0f));
    MeshInstance* road = new MeshInstance();
    road->set_name("Road");
    road->set_mesh(road_mesh);
    Ref<Material> road_mat(new Material());
    road_mat->set_albedo(Color(0.15f, 0.16f, 0.18f, 1.0f));
    road->set_surface_material(road_mat);
    road->set_position(Vector3(0.0f, 0.0f, 0.0f));
    root->add_child(road);

    // Ground collider (StaticBody) so the car can't fall through.
    StaticBody* ground_body = new StaticBody();
    ground_body->set_name("GroundBody");
    CollisionShape* ground_shape = new CollisionShape();
    Ref<BoxShape> ground_shape_res(new BoxShape());
    ground_shape_res->set_extents(Vector3(50.0f, 0.5f, 50.0f));
    ground_shape->set_shape(ground_shape_res);
    ground_shape->set_position(Vector3(0.0f, -0.5f, 0.0f)); // top at y = 0
    ground_body->add_child(ground_shape);
    root->add_child(ground_body);

    // Buildings in a 6x6 grid. Cell size 12 (8 building + 4 road), centered.
    // The road plane and ground collider (100 x 100) cover the grid, which spans
    // -30..30 on each axis, leaving road on every side.
    const int grid_size = 6;
    const float cell = 12.0f;
    const float building_size = 8.0f;
    const Ref<Texture> facade = make_building_texture(64);
    for (int i = 0; i < grid_size; ++i) {
        for (int j = 0; j < grid_size; ++j) {
            const float x = (i - (grid_size - 1) * 0.5f) * cell;
            const float z = (j - (grid_size - 1) * 0.5f) * cell;
            const float h = 6.0f + 8.0f * ((i * 7 + j * 13) % 5) / 4.0f; // varied heights
            StaticBody* building = new StaticBody();
            building->set_name("Building" + String::num_int64(i * grid_size + j));
            CollisionShape* cs = new CollisionShape();
            Ref<BoxShape> shape(new BoxShape());
            shape->set_extents(Vector3(building_size * 0.5f, h * 0.5f, building_size * 0.5f));
            cs->set_shape(shape);
            cs->set_position(Vector3(0.0f, h * 0.5f, 0.0f));
            building->add_child(cs);

            Ref<BoxMesh> m(new BoxMesh());
            m->set_size(Vector3(building_size, h, building_size));
            MeshInstance* visual = new MeshInstance();
            visual->set_name("Visual");
            visual->set_mesh(m);
            Ref<Material> mat(new Material());
            mat->set_albedo(Color::from_hsv((i * 40 + j * 25) % 360, 0.35f, 0.55f));
            mat->set_albedo_texture(facade);
            visual->set_surface_material(mat);
            visual->set_position(Vector3(0.0f, h * 0.5f, 0.0f));
            building->add_child(visual);

            building->set_position(Vector3(x, 0.0f, z));
            root->add_child(building);
        }
    }

    // ---- Lights ----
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
    omni->set_light_energy(0.5f);
    omni->set_omni_range(80.0f);
    omni->set_position(Vector3(0.0f, 15.0f, 0.0f));
    root->add_child(omni);

    // ---- The car (VehicleBody with four wheels) ----
    VehicleBody* car = new VehicleBody();
    car->set_name("Car");
    car->set_mass(40.0f);
    car->set_position(Vector3(0.0f, 0.5f, 0.0f)); // body origin at the car center

    // Body collision shape (centered on the body origin). It is narrower than
    // the visual so its bottom stays above the ground: only the wheels touch the
    // ground (via the suspension raycasts), so there is no body-ground friction
    // to cancel the engine force. If the body touched the ground, Bullet's
    // contact friction (~0.6 * weight) would nearly balance the drive force and
    // the car would feel "lazy".
    CollisionShape* body_shape = new CollisionShape();
    body_shape->set_name("BodyShape");
    Ref<BoxShape> body_shape_res(new BoxShape());
    body_shape_res->set_extents(Vector3(1.0f, 0.3f, 2.0f));
    body_shape->set_shape(body_shape_res);
    car->add_child(body_shape);

    // Body visual (the car).
    Ref<BoxMesh> car_mesh(new BoxMesh());
    car_mesh->set_size(Vector3(2.0f, 1.0f, 4.0f));
    MeshInstance* car_visual = new MeshInstance();
    car_visual->set_name("CarVisual");
    car_visual->set_mesh(car_mesh);
    Ref<Material> car_mat(new Material());
    car_mat->set_albedo(Color(0.8f, 0.2f, 0.2f, 1.0f));
    car_mat->set_metallic(0.3f);
    car_mat->set_roughness(0.5f);
    car_visual->set_surface_material(car_mat);
    car_visual->set_position(Vector3(0.0f, 0.0f, 0.0f));
    car->add_child(car_visual);

    // Four wheels (front-left, front-right, rear-left, rear-right). The hub is
    // at the same height as the body origin (y = 0.5); the wheel radius is 0.5
    // so the tire bottom rests on the ground (y = 0). The suspension rest
    // length equals the wheel radius.
    const Vector3 wheel_positions[4] = {
        Vector3(-1.0f, 0.0f, 1.5f),  // front-left
        Vector3(1.0f, 0.0f, 1.5f),   // front-right
        Vector3(-1.0f, 0.0f, -1.5f), // rear-left
        Vector3(1.0f, 0.0f, -1.5f),  // rear-right
    };
    const bool steering[4] = {true, true, false, false};
    for (int i = 0; i < 4; ++i) {
        WheelSetup* wheel = new WheelSetup();
        wheel->set_position(wheel_positions[i]);
        wheel->set_wheel_radius(0.5f);
        wheel->set_wheel_width(0.4f);
        wheel->set_wheel_friction(1.0f);
        wheel->set_suspension_rest_length(0.5f);
        // Tuned for this engine's Newton units (Godot's 5.88 / 0.83 defaults are
        // in different units and would not support a 40 kg body).
        wheel->set_suspension_stiffness(3000.0f);
        wheel->set_suspension_damping(300.0f);
        wheel->set_use_as_traction(true);
        wheel->set_use_as_steering(steering[i]);

        car->add_wheel(wheel);

        // Wheel visual (a box that reads as a tire).
        Ref<BoxMesh> wheel_mesh(new BoxMesh());
        wheel_mesh->set_size(Vector3(0.4f, 1.0f, 0.6f));
        MeshInstance* wheel_visual = new MeshInstance();
        wheel_visual->set_name("Wheel" + String::num_int64(i));
        wheel_visual->set_mesh(wheel_mesh);
        Ref<Material> wheel_mat(new Material());
        wheel_mat->set_albedo(Color(0.05f, 0.05f, 0.05f, 1.0f));
        wheel_visual->set_surface_material(wheel_mat);
        car->add_child(wheel_visual);
        car->set_wheel_visual(i, wheel_visual);
    }

    // ---- Camera (top-down 3D perspective, follows the car) ----
    Camera* cam = new Camera();
    cam->set_name("Camera");
    cam->set_fov(60.0f);
    cam->set_position(Vector3(0.0f, 16.0f, 12.0f));
    root->add_child(cam);

    CameraFollower* follower = new CameraFollower();
    follower->set_name("CameraFollower");
    follower->set_target(car);
    follower->set_camera(cam);
    root->add_child(follower);

    // ---- Controller (added before the car so it runs first in _physics_process) ----
    CarController* controller = new CarController();
    controller->set_name("CarController");
    controller->set_vehicle(car);
    root->add_child(controller);

    // Add the car after the controller so the controller's _physics_process
    // runs before the vehicle's (engine force / brake / steering are set before
    // they are used in the same step).
    root->add_child(car);

    return root;
}

int main() {
    std::cout << "=== GodotPP demo 06: GTA-style game ===" << std::endl;

    Engine engine;
    engine.set_window_title("GodotPP - 06 GTA-style");
    engine.set_window_size(1280, 720);
    engine.set_render_fps(60);
    engine.set_physics_step(1.0f / 60.0f);
    engine.set_thread_model(Engine::SINGLE);

    engine.set_root(build_scene());

    std::cout << "W/Up accelerate, S/Down brake, A/D steer, ESC to quit." << std::endl;

    engine.run();

    std::cout << "Bye." << std::endl;
    return 0;
}
