// VehicleBody tests (raycast-vehicle simulation over the PhysicsServer).
//
// Deterministic: the world is stepped in exact 1/60 s fixed steps. The VehicleBody
// applies its suspension / engine / brake / steering forces in _physics_process,
// so the steps are run through the SceneTree (advance_stepped with a
// physics_process callback) exactly like the Engine does.

#include <iostream>
#include <cmath>

#include "godotpp/physics/shape.hpp"
#include "godotpp/physics/rigid_body.hpp"
#include "godotpp/physics/static_body.hpp"
#include "godotpp/physics/vehicle_body.hpp"
#include "godotpp/physics/wheel_setup.hpp"
#include "godotpp/physics/collision_shape.hpp"
#include "godotpp/physics/physics_server.hpp"
#include "godotpp/scene/viewport.hpp"

using namespace godot;

#define APPROX_EQ(a, b, eps) (std::abs((a) - (b)) < (eps))

static PhysicsServer* server() {
    return PhysicsServer::get_singleton();
}

// Run exactly n fixed steps, running the tree's _physics_process after each one
// (so the VehicleBody's suspension / engine / steering forces are applied).
static void run_steps(SceneTree* p_tree, int p_n) {
    for (int i = 0; i < p_n; ++i) {
        server()->advance_stepped(server()->get_fixed_step(), [&](float step) {
            p_tree->physics_process(step);
        });
    }
}

// A static floor whose top surface sits exactly at y = 0.
static StaticBody* make_floor(Viewport* p_root) {
    StaticBody* floor = new StaticBody();
    floor->set_name("Floor");
    Ref<BoxShape> shape(new BoxShape());
    shape->set_extents(Vector3(10.0f, 0.5f, 10.0f)); // full size 20 x 1 x 20
    floor->set_shape(shape);
    floor->set_position(Vector3(0.0f, -0.5f, 0.0f));
    p_root->add_child(floor);
    return floor;
}

// A VehicleBody with four wheels, tuned for this engine (same values as demo 06).
// p_body_height is the body collision shape's Y half-extent. 0.5 (default) keeps
// the body touching the ground (contact friction); 0.3 lifts it off the ground so
// the suspension is the only support (the demo's configuration).
static VehicleBody* make_car(Viewport* p_root, float p_body_height = 0.5f) {
    VehicleBody* car = new VehicleBody();
    car->set_name("Car");
    car->set_mass(40.0f);
    car->set_position(Vector3(0.0f, 0.5f, 0.0f));

    CollisionShape* body_shape = new CollisionShape();
    body_shape->set_name("BodyShape");
    Ref<BoxShape> body_shape_res(new BoxShape());
    body_shape_res->set_extents(Vector3(1.0f, p_body_height, 2.0f));
    body_shape->set_shape(body_shape_res);
    car->add_child(body_shape);

    const Vector3 wheel_positions[4] = {
        Vector3(-1.0f, 0.0f, 1.5f),
        Vector3(1.0f, 0.0f, 1.5f),
        Vector3(-1.0f, 0.0f, -1.5f),
        Vector3(1.0f, 0.0f, -1.5f),
    };
    for (int i = 0; i < 4; ++i) {
        WheelSetup* wheel = new WheelSetup();
        wheel->set_position(wheel_positions[i]);
        wheel->set_wheel_radius(0.5f);
        wheel->set_wheel_width(0.4f);
        wheel->set_wheel_friction(1.0f);
        wheel->set_suspension_rest_length(0.5f);
        wheel->set_suspension_stiffness(3000.0f);
        wheel->set_suspension_damping(300.0f);
        wheel->set_use_as_traction(true);
        wheel->set_use_as_steering(i < 2);
        car->add_wheel(wheel);
    }

    p_root->add_child(car);
    return car;
}

void test_vehicle_body_rests_on_floor() {
    std::cout << "Test: VehicleBody rests on the floor (suspension + body support)" << std::endl;

    SceneTree* tree = SceneTree::get_singleton();
    Viewport* vp = new Viewport();
    tree->set_root(vp);
    make_floor(vp);

    VehicleBody* car = make_car(vp);

    // Let the car settle for two seconds.
    run_steps(tree, 120);

    Vector3 p = car->get_global_position();
    // The body origin should be near y = 0.5 (it sinks a little under the
    // suspension compression, but stays well above the floor).
    if (!APPROX_EQ(p.y, 0.5f, 0.15f)) {
        std::cerr << "FAIL: car must rest on the floor near y=0.5, got y=" << p.y << std::endl;
        tree->set_root(nullptr);
        delete vp;
        exit(1);
    }
    // It must not have fallen through the floor.
    if (p.y < 0.1f) {
        std::cerr << "FAIL: car fell through the floor, got y=" << p.y << std::endl;
        tree->set_root(nullptr);
        delete vp;
        exit(1);
    }

    tree->set_root(nullptr);
    delete vp;
    std::cout << "PASS" << std::endl;
}

void test_vehicle_body_engine_force_drives() {
    std::cout << "Test: VehicleBody engine force drives the car forward" << std::endl;

    SceneTree* tree = SceneTree::get_singleton();
    Viewport* vp = new Viewport();
    tree->set_root(vp);
    make_floor(vp);

    VehicleBody* car = make_car(vp);

    // Apply engine force and run for one second. The car faces -Z, so it should
    // move in -Z.
    car->set_engine_force(60.0f);
    run_steps(tree, 60);

    Vector3 p = car->get_global_position();
    if (p.z > -1.0f) {
        std::cerr << "FAIL: car must move forward (-Z) under engine force, got z=" << p.z << std::endl;
        tree->set_root(nullptr);
        delete vp;
        exit(1);
    }
    // It must stay on the floor while driving.
    if (!APPROX_EQ(p.y, 0.5f, 0.2f)) {
        std::cerr << "FAIL: car must stay on the floor while driving, got y=" << p.y << std::endl;
        tree->set_root(nullptr);
        delete vp;
        exit(1);
    }

    tree->set_root(nullptr);
    delete vp;
    std::cout << "PASS" << std::endl;
}

void test_vehicle_body_brake_slows() {
    std::cout << "Test: VehicleBody brake slows the car" << std::endl;

    SceneTree* tree = SceneTree::get_singleton();
    Viewport* vp = new Viewport();
    tree->set_root(vp);
    make_floor(vp);

    VehicleBody* car = make_car(vp);

    // Accelerate for one second, then brake for one second.
    car->set_engine_force(60.0f);
    run_steps(tree, 60);
    const float z_after_accel = car->get_global_position().z;

    car->set_engine_force(0.0f);
    car->set_brake(120.0f);
    run_steps(tree, 60);
    const float z_after_brake = car->get_global_position().z;

    // The car must have moved while accelerating, and the brake must have
    // reduced the distance covered in the second second (it slowed down).
    if (z_after_accel > -1.0f) {
        std::cerr << "FAIL: car must move under engine force, got z=" << z_after_accel << std::endl;
        tree->set_root(nullptr);
        delete vp;
        exit(1);
    }
    const float dist_accel = -z_after_accel;
    const float dist_brake = z_after_accel - z_after_brake;
    if (dist_brake >= dist_accel) {
        std::cerr << "FAIL: brake must slow the car (second-second distance " << dist_brake
                  << " must be less than first-second distance " << dist_accel << ")" << std::endl;
        tree->set_root(nullptr);
        delete vp;
        exit(1);
    }

    tree->set_root(nullptr);
    delete vp;
    std::cout << "PASS" << std::endl;
}

void test_vehicle_body_steering_turns() {
    std::cout << "Test: VehicleBody steering turns the car" << std::endl;

    SceneTree* tree = SceneTree::get_singleton();
    Viewport* vp = new Viewport();
    tree->set_root(vp);
    make_floor(vp);

    VehicleBody* car = make_car(vp);

    // Drive forward and steer, then check the car's yaw changed.
    car->set_engine_force(60.0f);
    car->set_steering(0.5f);
    run_steps(tree, 120);

    Vector3 rot = car->get_global_rotation();
    // The car started facing -Z (yaw = 0). After steering while moving, the yaw
    // must have changed noticeably.
    if (std::abs(rot.y) < 0.2f) {
        std::cerr << "FAIL: car must turn under steering, got yaw=" << rot.y << std::endl;
        tree->set_root(nullptr);
        delete vp;
        exit(1);
    }

    tree->set_root(nullptr);
    delete vp;
    std::cout << "PASS" << std::endl;
}

void test_vehicle_body_lateral_grip() {
    std::cout << "Test: VehicleBody has lateral grip (no ice-sliding)" << std::endl;

    SceneTree* tree = SceneTree::get_singleton();
    Viewport* vp = new Viewport();
    tree->set_root(vp);
    make_floor(vp);

    // Body off the ground (0.3), so there is no contact friction: the lateral
    // grip must come from the VehicleBody's lateral friction, otherwise the car
    // slides sideways like on ice.
    VehicleBody* car = make_car(vp, 0.3f);

    // Build up forward speed, then steer while moving.
    car->set_engine_force(120.0f);
    run_steps(tree, 60);
    car->set_steering(0.5f);
    run_steps(tree, 30);

    // The velocity should be mostly in the forward direction (no lateral slide).
    const Transform3D gt = car->get_global_transform();
    const Vector3 forward = gt.basis * Vector3(0.0f, 0.0f, -1.0f);
    const Vector3 velocity = car->get_velocity();
    const float forward_speed = velocity.dot(forward);
    const float lateral_speed = (velocity - forward * forward_speed).length();
    std::cout << "  forward_speed=" << forward_speed
              << " lateral_speed=" << lateral_speed << std::endl;
    if (lateral_speed > 1.0f) {
        std::cerr << "FAIL: car is sliding sideways (lateral_speed=" << lateral_speed
                  << ")" << std::endl;
        tree->set_root(nullptr);
        delete vp;
        exit(1);
    }

    tree->set_root(nullptr);
    delete vp;
    std::cout << "PASS" << std::endl;
}

int main() {
    test_vehicle_body_rests_on_floor();
    test_vehicle_body_engine_force_drives();
    test_vehicle_body_brake_slows();
    test_vehicle_body_steering_turns();
    test_vehicle_body_lateral_grip();
    std::cout << "All vehicle body tests passed." << std::endl;
    return 0;
}
