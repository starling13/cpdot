// Physics layer tests (PhysicsServer over Bullet, RigidBody nodes).
//
// Everything here is deterministic: the world is stepped in exact 1/60 s fixed
// steps (one advance() call per step), no randomness anywhere. The settle tests
// double as the empirical check for the Basis<->btMatrix3x3 conversion - a box
// dropped with an initial yaw must land at its expected height without x/z drift
// and keep that exact orientation, which a transposed/handedness-broken matrix
// would not do.

#include <iostream>
#include <cmath>

#include "godotpp/physics/shape.hpp"
#include "godotpp/physics/rigid_body.hpp"
#include "godotpp/physics/physics_server.hpp"
#include "godotpp/scene/viewport.hpp"

using namespace godot;

#define APPROX_EQ(a, b, eps) (std::abs((a) - (b)) < (eps))

static PhysicsServer* server() {
    return PhysicsServer::get_singleton();
}

// Run exactly n fixed steps (n * 1/60 s of simulated time).
static void run_steps(int p_n) {
    for (int i = 0; i < p_n; ++i) {
        server()->advance(server()->get_fixed_step());
    }
}

// A static floor whose top surface sits exactly at y = 0.
static RigidBody* make_floor(Viewport* p_root) {
    RigidBody* floor = new RigidBody();
    floor->set_name("Floor");
    floor->set_mode(RigidBody::MODE_STATIC);

    Ref<BoxShape> shape(new BoxShape());
    shape->set_extents(Vector3(10.0f, 0.5f, 10.0f)); // full size 20 x 1 x 20
    floor->set_shape(shape);
    floor->set_position(Vector3(0.0f, -0.5f, 0.0f));

    p_root->add_child(floor);
    return floor;
}

void test_shape_defaults() {
    std::cout << "Test: Shape resources (Godot 3.6 property defaults)" << std::endl;

    BoxShape* box = new BoxShape();
    // Godot: Vector3 extents = Vector3(1, 1, 1) - half extents of a 2x2x2 box.
    if (!APPROX_EQ(box->get_extents().x, 1.0f, 0.001f) ||
        !APPROX_EQ(box->get_extents().y, 1.0f, 0.001f) ||
        !APPROX_EQ(box->get_extents().z, 1.0f, 0.001f)) {
        std::cerr << "FAIL: BoxShape default extents must be (1, 1, 1)" << std::endl;
        delete box;
        exit(1);
    }
    box->set_extents(Vector3(2.0f, 3.0f, 4.0f));
    if (!APPROX_EQ(box->get_extents().y, 3.0f, 0.001f)) {
        std::cerr << "FAIL: BoxShape set_extents didn't work" << std::endl;
        delete box;
        exit(1);
    }
    if (box->get_class_name() != String("BoxShape")) {
        std::cerr << "FAIL: BoxShape class name incorrect" << std::endl;
        delete box;
        exit(1);
    }

    SphereShape* sphere = new SphereShape();
    // Godot: float radius = 1.0
    if (!APPROX_EQ(sphere->get_radius(), 1.0f, 0.001f)) {
        std::cerr << "FAIL: SphereShape default radius must be 1.0" << std::endl;
        delete sphere;
        exit(1);
    }
    if (sphere->get_class_name() != String("SphereShape")) {
        std::cerr << "FAIL: SphereShape class name incorrect" << std::endl;
        delete sphere;
        exit(1);
    }

    CapsuleShape* capsule = new CapsuleShape();
    // Godot: float height = 1.0, float radius = 1.0
    if (!APPROX_EQ(capsule->get_height(), 1.0f, 0.001f) ||
        !APPROX_EQ(capsule->get_radius(), 1.0f, 0.001f)) {
        std::cerr << "FAIL: CapsuleShape defaults must be height=1.0 radius=1.0" << std::endl;
        delete capsule;
        exit(1);
    }
    if (capsule->get_class_name() != String("CapsuleShape")) {
        std::cerr << "FAIL: CapsuleShape class name incorrect" << std::endl;
        delete capsule;
        exit(1);
    }

    delete box;
    delete sphere;
    delete capsule;
    std::cout << "PASS" << std::endl;
}

void test_rigidbody_defaults() {
    std::cout << "Test: RigidBody defaults and properties" << std::endl;

    RigidBody* body = new RigidBody();
    if (body->get_mode() != RigidBody::MODE_RIGID_BODY ||
        !APPROX_EQ(body->get_mass(), 1.0f, 0.001f) ||
        !body->get_shape().is_null()) {
        std::cerr << "FAIL: RigidBody defaults must be dynamic mode, mass 1.0, no shape" << std::endl;
        delete body;
        exit(1);
    }
    if (body->get_class_name() != String("RigidBody")) {
        std::cerr << "FAIL: RigidBody class name incorrect" << std::endl;
        delete body;
        exit(1);
    }

    body->set_mode(RigidBody::MODE_KINEMATIC);
    if (body->get_mode() != RigidBody::MODE_KINEMATIC) {
        std::cerr << "FAIL: set_mode didn't work" << std::endl;
        delete body;
        exit(1);
    }
    body->set_mass(3.5f);
    if (!APPROX_EQ(body->get_mass(), 3.5f, 0.001f)) {
        std::cerr << "FAIL: set_mass didn't work" << std::endl;
        delete body;
        exit(1);
    }

    Ref<SphereShape> shape(new SphereShape());
    body->set_shape(shape);
    if (body->get_shape() != shape) {
        std::cerr << "FAIL: set_shape didn't work" << std::endl;
        delete body;
        exit(1);
    }

    // The Godot 3.x mode values are 0/1/2 in this order.
    if (RigidBody::MODE_RIGID_BODY != 0 || RigidBody::MODE_KINEMATIC != 1 ||
        RigidBody::MODE_STATIC != 2) {
        std::cerr << "FAIL: Mode enum values must match Godot (0, 1, 2)" << std::endl;
        delete body;
        exit(1);
    }

    delete body;
    std::cout << "PASS" << std::endl;
}

void test_static_body_ignores_gravity() {
    std::cout << "Test: Static body ignores gravity" << std::endl;

    SceneTree* tree = SceneTree::get_singleton();
    Viewport* vp = new Viewport();
    tree->set_root(vp);
    make_floor(vp);

    RigidBody* rock = new RigidBody();
    rock->set_name("Rock");
    rock->set_mode(RigidBody::MODE_STATIC);
    Ref<SphereShape> shape(new SphereShape());
    shape->set_radius(1.0f);
    rock->set_shape(shape);
    rock->set_position(Vector3(3.0f, 5.0f, 2.0f));
    vp->add_child(rock);

    // Two full seconds of simulation: a dynamic body would fall ~9.8 m in that time.
    run_steps(120);

    Vector3 p = rock->get_global_position();
    if (!APPROX_EQ(p.x, 3.0f, 0.001f) || !APPROX_EQ(p.y, 5.0f, 0.001f) ||
        !APPROX_EQ(p.z, 2.0f, 0.001f)) {
        std::cerr << "FAIL: static body must not move under gravity, got (" << p.x << ", "
                  << p.y << ", " << p.z << ")" << std::endl;
        tree->set_root(nullptr);
        delete vp;
        exit(1);
    }

    tree->set_root(nullptr);
    delete vp;
    std::cout << "PASS" << std::endl;
}

void test_kinematic_body_ignores_gravity() {
    std::cout << "Test: Kinematic body ignores gravity, node is source of truth" << std::endl;

    SceneTree* tree = SceneTree::get_singleton();
    Viewport* vp = new Viewport();
    tree->set_root(vp);
    make_floor(vp);

    RigidBody* mover = new RigidBody();
    mover->set_name("Mover");
    mover->set_mode(RigidBody::MODE_KINEMATIC);
    Ref<SphereShape> shape(new SphereShape());
    shape->set_radius(0.5f);
    mover->set_shape(shape);
    mover->set_position(Vector3(0.0f, 5.0f, 0.0f));
    vp->add_child(mover);

    run_steps(60); // a dynamic body would have fallen ~1.4 m by now
    Vector3 p = mover->get_global_position();
    if (!APPROX_EQ(p.y, 5.0f, 0.001f)) {
        std::cerr << "FAIL: kinematic body must not fall under gravity, got y=" << p.y << std::endl;
        tree->set_root(nullptr);
        delete vp;
        exit(1);
    }

    // Moving the node moves the physics body (node -> world sync), and it keeps
    // exactly where we put it.
    mover->set_position(Vector3(1.0f, 3.0f, -2.0f));
    run_steps(60);
    p = mover->get_global_position();
    if (!APPROX_EQ(p.x, 1.0f, 0.001f) || !APPROX_EQ(p.y, 3.0f, 0.001f) ||
        !APPROX_EQ(p.z, -2.0f, 0.001f)) {
        std::cerr << "FAIL: kinematic body must stay where the node puts it, got ("
                  << p.x << ", " << p.y << ", " << p.z << ")" << std::endl;
        tree->set_root(nullptr);
        delete vp;
        exit(1);
    }

    tree->set_root(nullptr);
    delete vp;
    std::cout << "PASS" << std::endl;
}

void test_dynamic_sphere_falls_and_settles() {
    std::cout << "Test: Dynamic sphere falls and settles on the floor" << std::endl;

    SceneTree* tree = SceneTree::get_singleton();
    Viewport* vp = new Viewport();
    tree->set_root(vp);
    make_floor(vp); // top surface at y = 0

    RigidBody* ball = new RigidBody();
    ball->set_name("Ball");
    ball->set_mode(RigidBody::MODE_RIGID_BODY);
    ball->set_mass(1.0f);
    Ref<SphereShape> shape(new SphereShape());
    shape->set_radius(0.5f); // resting center must be at y = 0.5
    ball->set_shape(shape);
    ball->set_position(Vector3(0.0f, 5.0f, 0.0f));
    vp->add_child(ball);

    // After half a second of free fall from h=4.5 m the drop is ~1.2 m:
    // the body must have clearly started falling (gravity is working).
    run_steps(30);
    float y_half = ball->get_global_position().y;
    if (y_half > 4.5f) {
        std::cerr << "FAIL: sphere must fall under gravity, still at y=" << y_half
                  << " after 0.5 s" << std::endl;
        tree->set_root(nullptr);
        delete vp;
        exit(1);
    }

    // Six full seconds is plenty to settle (bounces damp out quickly).
    run_steps(330);
    Vector3 p = ball->get_global_position();
    if (!APPROX_EQ(p.y, 0.5f, 0.1f)) {
        std::cerr << "FAIL: sphere must rest on the floor at y=0.5, got y=" << p.y << std::endl;
        tree->set_root(nullptr);
        delete vp;
        exit(1);
    }
    // No horizontal forces exist - any x/z motion would mean a broken transform
    // conversion (handedness/transpose) or phantom contact tangents.
    if (!(std::abs(p.x) < 0.05f && std::abs(p.z) < 0.05f)) {
        std::cerr << "FAIL: settled sphere must not drift horizontally, got x=" << p.x
                  << " z=" << p.z << std::endl;
        tree->set_root(nullptr);
        delete vp;
        exit(1);
    }

    tree->set_root(nullptr);
    delete vp;
    std::cout << "PASS" << std::endl;
}

void test_dynamic_box_keeps_orientation_without_drift() {
    std::cout << "Test: Dynamic box with initial yaw settles without drift, keeps orientation" << std::endl;

    SceneTree* tree = SceneTree::get_singleton();
    Viewport* vp = new Viewport();
    tree->set_root(vp);
    make_floor(vp);

    RigidBody* box_body = new RigidBody();
    box_body->set_name("Box");
    box_body->set_mode(RigidBody::MODE_RIGID_BODY);
    box_body->set_mass(1.0f);
    Ref<BoxShape> shape(new BoxShape());
    shape->set_extents(Vector3(0.5f, 0.5f, 0.5f)); // resting center at y = 0.5
    box_body->set_shape(shape);

    const float yaw = PI / 3.0f; // 60 degrees around Y
    box_body->set_rotation(Vector3(0.0f, yaw, 0.0f));
    box_body->set_position(Vector3(2.0f, 3.0f, -1.0f));
    vp->add_child(box_body);

    run_steps(60 * 4); // four seconds: fall + settle

    Vector3 p = box_body->get_global_position();
    if (!APPROX_EQ(p.y, 0.5f, 0.1f)) {
        std::cerr << "FAIL: box must rest on the floor at y=0.5, got y=" << p.y << std::endl;
        tree->set_root(nullptr);
        delete vp;
        exit(1);
    }
    if (!APPROX_EQ(p.x, 2.0f, 0.05f) || !APPROX_EQ(p.z, -1.0f, 0.05f)) {
        std::cerr << "FAIL: box must not drift horizontally, got (" << p.x << ", " << p.z << ")"
                  << std::endl;
        tree->set_root(nullptr);
        delete vp;
        exit(1);
    }

    // A flat face on a flat floor with no tangential forces exerts no net torque:
    // the 60-degree yaw must survive the round-trip through Bullet untouched.
    // This is the empirical handedness check for the Basis<->btMatrix3x3 mapping.
    const Transform3D t = box_body->get_transform();
    const float c = std::cos(yaw);
    const float s = std::sin(yaw);
    if (!APPROX_EQ(t.basis.rows[0].x, c, 0.01f) || !APPROX_EQ(t.basis.rows[0].y, 0.0f, 0.01f) ||
        !APPROX_EQ(t.basis.rows[0].z, -s, 0.01f)) {
        std::cerr << "FAIL: box orientation must keep its yaw after settling" << std::endl;
        tree->set_root(nullptr);
        delete vp;
        exit(1);
    }

    tree->set_root(nullptr);
    delete vp;
    std::cout << "PASS" << std::endl;
}

void test_mode_change_takes_effect() {
    std::cout << "Test: Changing mode from static to dynamic rebuilds the body" << std::endl;

    SceneTree* tree = SceneTree::get_singleton();
    Viewport* vp = new Viewport();
    tree->set_root(vp);
    make_floor(vp);

    RigidBody* flipper = new RigidBody();
    flipper->set_name("Flipper");
    flipper->set_mode(RigidBody::MODE_STATIC);
    Ref<SphereShape> shape(new SphereShape());
    shape->set_radius(0.5f);
    flipper->set_shape(shape);
    flipper->set_position(Vector3(0.0f, 2.0f, 0.0f));
    vp->add_child(flipper);

    run_steps(30); // still static: must not have moved
    if (!APPROX_EQ(flipper->get_global_position().y, 2.0f, 0.001f)) {
        std::cerr << "FAIL: body in static mode must stay put before the switch" << std::endl;
        tree->set_root(nullptr);
        delete vp;
        exit(1);
    }

    // Switch to dynamic while in the tree: the server must rebuild the Bullet
    // body (zero mass -> real mass + inertia) on its next advance.
    flipper->set_mode(RigidBody::MODE_RIGID_BODY);
    run_steps(30 * 4); // two seconds: fall from 2 m and settle at y = 0.5

    Vector3 p = flipper->get_global_position();
    if (!APPROX_EQ(p.y, 0.5f, 0.1f)) {
        std::cerr << "FAIL: body must start falling after switching to dynamic mode, got y="
                  << p.y << std::endl;
        tree->set_root(nullptr);
        delete vp;
        exit(1);
    }

    tree->set_root(nullptr);
    delete vp;
    std::cout << "PASS" << std::endl;
}

void test_server_basics() {
    std::cout << "Test: PhysicsServer fixed step and no-op advance" << std::endl;

    if (!APPROX_EQ(server()->get_fixed_step(), 1.0f / 60.0f, 0.0001f)) {
        std::cerr << "FAIL: fixed physics step must be 1/60 s" << std::endl;
        exit(1);
    }
    if (!APPROX_EQ(server()->get_gravity().y, -9.8f, 0.001f)) {
        std::cerr << "FAIL: default gravity must be (0, -9.8, 0)" << std::endl;
        exit(1);
    }

    // Non-positive deltas are a no-op and must not crash an empty server.
    server()->advance(0.0f);
    server()->advance(-0.5f);

    server()->set_gravity(Vector3(0.0f, -20.0f, 0.0f));
    if (!APPROX_EQ(server()->get_gravity().y, -20.0f, 0.001f)) {
        std::cerr << "FAIL: set_gravity didn't work" << std::endl;
        exit(1);
    }
    server()->set_gravity(Vector3(0.0f, -9.8f, 0.0f)); // restore the standard gravity

    std::cout << "PASS" << std::endl;
}

int main() {
    std::cout << "=== GodotPP Physics Tests ===" << std::endl;
    std::cout << std::endl;

    test_shape_defaults();
    test_rigidbody_defaults();
    test_server_basics();
    test_static_body_ignores_gravity();
    test_kinematic_body_ignores_gravity();
    test_dynamic_sphere_falls_and_settles();
    test_dynamic_box_keeps_orientation_without_drift();
    test_mode_change_takes_effect();

    // Release the Bullet world and any leftover bodies before exiting.
    server()->shutdown();

    std::cout << std::endl;
    std::cout << "All tests passed!" << std::endl;
    return 0;
}
