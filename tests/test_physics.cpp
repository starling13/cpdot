// Physics layer tests (PhysicsServer over Bullet, StaticBody/KinematicBody/
// RigidBody nodes and CollisionShape children).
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
#include "godotpp/physics/static_body.hpp"
#include "godotpp/physics/kinematic_body.hpp"
#include "godotpp/physics/collision_shape.hpp"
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

void test_body_defaults() {
    std::cout << "Test: Body defaults and class hierarchy" << std::endl;

    // RigidBody is always the simulated (dynamic) body.
    RigidBody* body = new RigidBody();
    if (!body->is_dynamic() ||
        !APPROX_EQ(body->get_mass(), 1.0f, 0.001f) ||
        !body->get_shape().is_null()) {
        std::cerr << "FAIL: RigidBody defaults must be dynamic, mass 1.0, no shape" << std::endl;
        delete body;
        exit(1);
    }
    if (body->get_class_name() != String("RigidBody")) {
        std::cerr << "FAIL: RigidBody class name incorrect" << std::endl;
        delete body;
        exit(1);
    }

    // StaticBody and KinematicBody are never simulated.
    StaticBody* static_body = new StaticBody();
    KinematicBody* kinematic = new KinematicBody();
    if (static_body->is_dynamic() || kinematic->is_dynamic()) {
        std::cerr << "FAIL: StaticBody and KinematicBody must not be dynamic" << std::endl;
        delete static_body;
        delete kinematic;
        exit(1);
    }
    if (static_body->get_class_name() != String("StaticBody") ||
        kinematic->get_class_name() != String("KinematicBody")) {
        std::cerr << "FAIL: StaticBody/KinematicBody class names incorrect" << std::endl;
        delete static_body;
        delete kinematic;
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

    delete body;
    delete static_body;
    delete kinematic;
    std::cout << "PASS" << std::endl;
}

void test_static_body_ignores_gravity() {
    std::cout << "Test: Static body ignores gravity" << std::endl;

    SceneTree* tree = SceneTree::get_singleton();
    Viewport* vp = new Viewport();
    tree->set_root(vp);
    make_floor(vp);

    StaticBody* rock = new StaticBody();
    rock->set_name("Rock");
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

    KinematicBody* mover = new KinematicBody();
    mover->set_name("Mover");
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
    // Right-handed Ry(yaw) has row 0 = (cos, 0, sin).
    const Transform3D t = box_body->get_transform();
    const float c = std::cos(yaw);
    const float s = std::sin(yaw);
    if (!APPROX_EQ(t.basis.rows[0].x, c, 0.01f) || !APPROX_EQ(t.basis.rows[0].y, 0.0f, 0.01f) ||
        !APPROX_EQ(t.basis.rows[0].z, s, 0.01f)) {
        std::cerr << "FAIL: box orientation must keep its yaw after settling" << std::endl;
        tree->set_root(nullptr);
        delete vp;
        exit(1);
    }

    tree->set_root(nullptr);
    delete vp;
    std::cout << "PASS" << std::endl;
}

void test_body_rebuild_on_shape_change() {
    std::cout << "Test: Changing the collision shape rebuilds the Bullet body" << std::endl;

    SceneTree* tree = SceneTree::get_singleton();
    Viewport* vp = new Viewport();
    tree->set_root(vp);
    make_floor(vp);

    RigidBody* flipper = new RigidBody();
    flipper->set_name("Flipper");
    flipper->set_mass(1.0f);
    Ref<SphereShape> shape(new SphereShape());
    shape->set_radius(0.5f); // resting center at y = 0.5
    flipper->set_shape(shape);
    flipper->set_position(Vector3(0.0f, 2.0f, 0.0f));
    vp->add_child(flipper);

    // Settle with the small shape.
    run_steps(30 * 4);
    if (!APPROX_EQ(flipper->get_global_position().y, 0.5f, 0.1f)) {
        std::cerr << "FAIL: body must settle at y=0.5 with radius 0.5, got y="
                  << flipper->get_global_position().y << std::endl;
        tree->set_root(nullptr);
        delete vp;
        exit(1);
    }

    // Swap in a larger shape: the server must rebuild the Bullet body with the
    // new shape (and recompute its inertia) on its next advance. The resting
    // center moves from y=0.5 to y=1.0.
    Ref<SphereShape> big_shape(new SphereShape());
    big_shape->set_radius(1.0f);
    flipper->set_shape(big_shape);
    flipper->set_position(Vector3(0.0f, 2.0f, 0.0f)); // reposition to fall cleanly
    run_steps(30 * 4); // two seconds: fall from 2 m and settle at y = 1.0

    Vector3 p = flipper->get_global_position();
    if (!APPROX_EQ(p.y, 1.0f, 0.1f)) {
        std::cerr << "FAIL: body must rest at y=1.0 after the shape change, got y=" << p.y << std::endl;
        tree->set_root(nullptr);
        delete vp;
        exit(1);
    }

    tree->set_root(nullptr);
    delete vp;
    std::cout << "PASS" << std::endl;
}

void test_collision_shape_node_offset() {
    std::cout << "Test: CollisionShape child node provides an offset collision shape" << std::endl;

    SceneTree* tree = SceneTree::get_singleton();
    Viewport* vp = new Viewport();
    tree->set_root(vp);

    // A StaticBody with NO primary shape, but a CollisionShape child holding a
    // sphere centered at (0, 1, 0). The collision surface's top is at y = 2.
    StaticBody* pillar = new StaticBody();
    pillar->set_name("Pillar");
    pillar->set_position(Vector3(0.0f, 0.0f, 0.0f));
    vp->add_child(pillar);

    CollisionShape* cs = new CollisionShape();
    cs->set_name("Top");
    Ref<SphereShape> shape(new SphereShape());
    shape->set_radius(1.0f);
    cs->set_shape(shape);
    cs->set_position(Vector3(0.0f, 1.0f, 0.0f)); // offset up by 1 -> top at y=2
    pillar->add_child(cs);

    // Drop a ball on top; it must rest with center at y = 2 + 0.5 = 2.5.
    RigidBody* ball = new RigidBody();
    ball->set_name("Ball");
    ball->set_mass(1.0f);
    Ref<SphereShape> ball_shape(new SphereShape());
    ball_shape->set_radius(0.5f);
    ball->set_shape(ball_shape);
    ball->set_position(Vector3(0.0f, 5.0f, 0.0f));
    vp->add_child(ball);

    run_steps(30 * 6); // settle

    Vector3 p = ball->get_global_position();
    if (!APPROX_EQ(p.y, 2.5f, 0.1f)) {
        std::cerr << "FAIL: ball must rest on the offset CollisionShape at y=2.5, got y="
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

void test_constant_linear_velocity() {
    std::cout << "Test: RigidBody constant_linear_velocity is applied to Bullet" << std::endl;

    SceneTree* tree = SceneTree::get_singleton();
    Viewport* vp = new Viewport();
    tree->set_root(vp);
    make_floor(vp); // top surface at y = 0

    RigidBody* slider = new RigidBody();
    slider->set_name("Slider");
    slider->set_mass(1.0f);
    Ref<BoxShape> shape(new BoxShape());
    shape->set_extents(Vector3(0.5f, 0.5f, 0.5f)); // resting center at y = 0.5
    slider->set_shape(shape);
    slider->set_position(Vector3(-2.0f, 0.5f, 0.0f));
    slider->set_constant_linear_velocity(Vector3(2.0f, 0.0f, 0.0f)); // 2 m/s along +X
    vp->add_child(slider);

    run_steps(60); // one second of simulated time

    Vector3 p = slider->get_global_position();
    if (!APPROX_EQ(p.x, 0.0f, 0.15f)) {
        std::cerr << "FAIL: constant_linear_velocity (2 m/s for 1 s) must move the body ~2 m, got x="
                  << p.x << " (started at -2)" << std::endl;
        tree->set_root(nullptr);
        delete vp;
        exit(1);
    }
    if (!APPROX_EQ(p.y, 0.5f, 0.1f)) {
        std::cerr << "FAIL: sliding body must stay on the floor at y=0.5, got y=" << p.y << std::endl;
        tree->set_root(nullptr);
        delete vp;
        exit(1);
    }

    tree->set_root(nullptr);
    delete vp;
    std::cout << "PASS" << std::endl;
}

void test_collision_shape_move_updates_collider() {
    std::cout << "Test: Moving a CollisionShape child updates its world transform" << std::endl;

    SceneTree* tree = SceneTree::get_singleton();
    Viewport* vp = new Viewport();
    tree->set_root(vp);
    make_floor(vp); // top surface at y = 0 (catches the ball after the slab moves)

    // A StaticBody with a CollisionShape child: a box slab, half extents
    // (1, 0.5, 1), centered at local (2, 1, 0) -> top surface at y = 1.5.
    StaticBody* platform = new StaticBody();
    platform->set_name("Platform");
    vp->add_child(platform);

    CollisionShape* cs = new CollisionShape();
    Ref<BoxShape> slab(new BoxShape());
    slab->set_extents(Vector3(1.0f, 0.5f, 1.0f));
    cs->set_shape(slab);
    cs->set_position(Vector3(2.0f, 1.0f, 0.0f)); // top surface at y = 1.5
    platform->add_child(cs);

    RigidBody* ball = new RigidBody();
    ball->set_name("Ball");
    ball->set_mass(1.0f);
    Ref<SphereShape> ball_shape(new SphereShape());
    ball_shape->set_radius(0.5f);
    ball->set_shape(ball_shape);
    ball->set_position(Vector3(2.0f, 4.0f, 0.0f)); // above the slab
    vp->add_child(ball);

    run_steps(30 * 6); // settle on the slab: center at y = 1.5 + 0.5 = 2.0
    if (!APPROX_EQ(ball->get_global_position().y, 2.0f, 0.1f)) {
        std::cerr << "FAIL: ball must rest on the slab at y=2.0, got y="
                  << ball->get_global_position().y << std::endl;
        tree->set_root(nullptr);
        delete vp;
        exit(1);
    }

    // Move the collider sideways (the ball is now above empty space). The server
    // must pick up the new world transform on its next advance and let the ball
    // fall to the floor at y = 0.5 - a stale origin-only comparison would not
    // catch this, and a non-live owner transform never would.
    cs->set_position(Vector3(8.0f, 1.0f, 0.0f));
    run_steps(30 * 6);

    Vector3 p = ball->get_global_position();
    if (!APPROX_EQ(p.y, 0.5f, 0.1f)) {
        std::cerr << "FAIL: after the CollisionShape moved away, the ball must fall to the floor at y=0.5, got y="
                  << p.y << std::endl;
        tree->set_root(nullptr);
        delete vp;
        exit(1);
    }

    tree->set_root(nullptr);
    delete vp;
    std::cout << "PASS" << std::endl;
}

void test_collision_shape_reentry_no_leak() {
    std::cout << "Test: CollisionShape tree re-entry does not leak a stale shape owner" << std::endl;

    SceneTree* tree = SceneTree::get_singleton();
    Viewport* vp = new Viewport();
    tree->set_root(vp);

    StaticBody* pillar = new StaticBody();
    pillar->set_name("Pillar");
    vp->add_child(pillar);

    CollisionShape* cs = new CollisionShape();
    Ref<SphereShape> shape(new SphereShape());
    shape->set_radius(1.0f);
    cs->set_shape(shape);
    pillar->add_child(cs); // _enter_tree: registers owner id 1

    if (pillar->get_shape_entries().size() != 1) {
        std::cerr << "FAIL: exactly one shape entry expected after first tree entry" << std::endl;
        tree->set_root(nullptr);
        delete vp;
        exit(1);
    }

    pillar->remove_child(cs); // _exit_tree: must remove the owner entirely
    pillar->add_child(cs);    // re-enter: registers a fresh owner (id 2)

    if (pillar->is_shape_owner(1)) {
        std::cerr << "FAIL: stale shape owner from before the tree exit must be removed" << std::endl;
        tree->set_root(nullptr);
        delete vp;
        exit(1);
    }
    if (pillar->get_shape_entries().size() != 1) {
        std::cerr << "FAIL: exactly one live shape entry expected after re-entry, got "
                  << pillar->get_shape_entries().size() << std::endl;
        tree->set_root(nullptr);
        delete vp;
        exit(1);
    }

    tree->set_root(nullptr);
    delete vp;
    std::cout << "PASS" << std::endl;
}

void test_move_and_slide_collision() {
    std::cout << "Test: move_and_slide resolves collisions and slides along surfaces" << std::endl;

    SceneTree* tree = SceneTree::get_singleton();
    Viewport* vp = new Viewport();
    tree->set_root(vp);
    make_floor(vp); // top surface at y = 0

    // A wall whose inner face is at x = 2.5 (half extents (0.5, 2, 10) centered
    // at (3, 2, 0)).
    StaticBody* wall = new StaticBody();
    wall->set_name("Wall");
    Ref<BoxShape> wall_shape(new BoxShape());
    wall_shape->set_extents(Vector3(0.5f, 2.0f, 10.0f));
    wall->set_shape(wall_shape);
    wall->set_position(Vector3(3.0f, 2.0f, 0.0f));
    vp->add_child(wall);

    // A kinematic box resting exactly on the floor (bottom face at y = 0).
    KinematicBody* kb = new KinematicBody();
    kb->set_name("Kb");
    Ref<BoxShape> kb_shape(new BoxShape());
    kb_shape->set_extents(Vector3(0.5f, 0.5f, 0.5f)); // max center x at the wall: 2.0
    kb->set_shape(kb_shape);
    kb->set_position(Vector3(0.0f, 0.5f, 0.0f));
    vp->add_child(kb);

    run_steps(1); // create the Bullet bodies (registration happens on enter-tree)

    // Two free frames: the front face reaches exactly the wall at center x = 2.
    kb->move_and_slide(Vector3(1.0f, 0.0f, 0.0f));
    kb->move_and_slide(Vector3(1.0f, 0.0f, 0.0f));
    Vector3 p = kb->get_global_position();
    if (!APPROX_EQ(p.x, 2.0f, 0.05f)) {
        std::cerr << "FAIL: box must stop with its front face at the wall (center x=2), got x="
                  << p.x << std::endl;
        tree->set_root(nullptr);
        delete vp;
        exit(1);
    }
    if (!kb->is_on_floor()) {
        std::cerr << "FAIL: box resting on the floor must report is_on_floor" << std::endl;
        tree->set_root(nullptr);
        delete vp;
        exit(1);
    }

    // Fully blocked by the wall: no motion, wall contact reported.
    kb->move_and_slide(Vector3(1.0f, 0.0f, 0.0f));
    p = kb->get_global_position();
    if (p.x > 2.5f) {
        std::cerr << "FAIL: box must not pass through the wall, got x=" << p.x << std::endl;
        tree->set_root(nullptr);
        delete vp;
        exit(1);
    }
    if (!APPROX_EQ(p.x, 2.0f, 0.05f)) {
        std::cerr << "FAIL: fully blocked motion must not move the body, got x=" << p.x << std::endl;
        tree->set_root(nullptr);
        delete vp;
        exit(1);
    }
    if (!kb->is_on_wall()) {
        std::cerr << "FAIL: contact with the wall must report is_on_wall" << std::endl;
        tree->set_root(nullptr);
        delete vp;
        exit(1);
    }

    // Blocked in x, free in z: the body must slide along the wall.
    kb->move_and_slide(Vector3(1.0f, 0.0f, 2.0f));
    p = kb->get_global_position();
    if (!APPROX_EQ(p.z, 2.0f, 0.05f)) {
        std::cerr << "FAIL: must slide the full unblocked component along the wall, got z="
                  << p.z << std::endl;
        tree->set_root(nullptr);
        delete vp;
        exit(1);
    }
    if (p.x > 2.5f) {
        std::cerr << "FAIL: sliding must not push the body through the wall, got x=" << p.x << std::endl;
        tree->set_root(nullptr);
        delete vp;
        exit(1);
    }

    tree->set_root(nullptr);
    delete vp;
    std::cout << "PASS" << std::endl;
}

int main() {
    std::cout << "=== GodotPP Physics Tests ===" << std::endl;
    std::cout << std::endl;

    test_shape_defaults();
    test_body_defaults();
    test_server_basics();
    test_static_body_ignores_gravity();
    test_kinematic_body_ignores_gravity();
    test_dynamic_sphere_falls_and_settles();
    test_dynamic_box_keeps_orientation_without_drift();
    test_body_rebuild_on_shape_change();
    test_collision_shape_node_offset();
    test_constant_linear_velocity();
    test_collision_shape_move_updates_collider();
    test_collision_shape_reentry_no_leak();
    test_move_and_slide_collision();

    // Release the Bullet world and any leftover bodies before exiting.
    server()->shutdown();

    std::cout << std::endl;
    std::cout << "All tests passed!" << std::endl;
    return 0;
}
