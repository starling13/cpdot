#include "godotpp/physics/physics_server.hpp"
#include "godotpp/physics/rigid_body.hpp"

// Bullet's umbrella header: LinearMath + Collision + Dynamics (world, bodies,
// shapes, broadphase). The only file in the project that sees Bullet types.
#include <bullet/btBulletDynamicsCommon.h>

#include <algorithm>
#include <cmath>

namespace godot {

struct PhysicsServer::BodyState {
    RigidBody* node{nullptr};
    btRigidBody* body{nullptr};

    // Parameters used to build `body`; advance() rebuilds the body when any of
    // them diverges from the node's current properties.
    int built_mode{-1};
    float built_mass{-1.0f};
    Ref<Shape> built_shape;
};

// ---------------------------------------------------------------------------
// Transform conversion (our math <-> Bullet)
// ---------------------------------------------------------------------------

static btTransform to_bullet_transform(const Transform3D& p_t) {
    const Basis& b = p_t.basis;
    // Our Basis stores the rotation matrix as rows (rows[0..2]); this Bullet build
    // fills m_el[i] from the i-th triple of arguments, and getRow(i) returns
    // m_el[i] - so passing the rows straight through yields the same matrix.
    const btMatrix3x3 basis(
        b.rows[0].x, b.rows[0].y, b.rows[0].z,
        b.rows[1].x, b.rows[1].y, b.rows[1].z,
        b.rows[2].x, b.rows[2].y, b.rows[2].z);
    return btTransform(basis, btVector3(p_t.origin.x, p_t.origin.y, p_t.origin.z));
}

static Transform3D from_bullet_transform(const btTransform& p_xf) {
    const btMatrix3x3& m = p_xf.getBasis();
    Basis basis(
        Vector3(m.getRow(0).getX(), m.getRow(0).getY(), m.getRow(0).getZ()),
        Vector3(m.getRow(1).getX(), m.getRow(1).getY(), m.getRow(1).getZ()),
        Vector3(m.getRow(2).getX(), m.getRow(2).getY(), m.getRow(2).getZ()));
    const btVector3 o = p_xf.getOrigin();
    return Transform3D(basis, Vector3(o.getX(), o.getY(), o.getZ()));
}

// ---------------------------------------------------------------------------
// Body (re)creation
// ---------------------------------------------------------------------------

static btCollisionShape* make_collision_shape(const Shape* p_shape) {
    if (!p_shape) {
        return nullptr;
    }
    const BoxShape* box = dynamic_cast<const BoxShape*>(p_shape);
    if (box) {
        // Godot's BoxShape.extents are HALF extents - exactly what Bullet expects.
        Vector3 e = box->get_extents();
        return new btBoxShape(btVector3(e.x, e.y, e.z));
    }
    const SphereShape* sphere = dynamic_cast<const SphereShape*>(p_shape);
    if (sphere) {
        return new btSphereShape(sphere->get_radius());
    }
    const CapsuleShape* capsule = dynamic_cast<const CapsuleShape*>(p_shape);
    if (capsule) {
        // Bullet's capRadius is HALF the cylindrical section length; Godot's height
        // is the full middle-section length, hence height * 0.5 (Godot's own
        // Bullet server makes this exact call).
        return new btCapsuleShape(capsule->get_radius(), capsule->get_height() * 0.5f);
    }
    return nullptr; // unknown shape type: the body simply has no collision shape
}

static float mass_for_mode(const RigidBody* p_node) {
    if (p_node->get_mode() == RigidBody::MODE_RIGID_BODY) {
        return std::max(p_node->get_mass(), 0.0f); // negative masses are meaningless; clamp like Godot
    }
    return 0.0f; // kinematic and static bodies always have zero mass in Bullet
}

void PhysicsServer::free_body(BodyState& p_s, btDiscreteDynamicsWorld* p_world) {
    if (!p_s.body) {
        return;
    }
    if (p_world) {
        p_world->removeRigidBody(p_s.body);
    }
    // btRigidBody takes ownership of the collision shape it was built with.
    delete p_s.body;
    p_s.body = nullptr;
}

void PhysicsServer::create_body(BodyState& p_s, btDiscreteDynamicsWorld* p_world) {
    RigidBody* node = p_s.node;
    p_s.built_shape = node->get_shape(); // snapshot what we're building from
    const float m = mass_for_mode(node);

    const Shape* shape_res = p_s.built_shape.is_null() ? nullptr : &(*p_s.built_shape);
    btCollisionShape* shape = make_collision_shape(shape_res);
    btVector3 inertia(0, 0, 0);
    if (shape && m > 0.0f) {
        shape->calculateLocalInertia(m, inertia);
    }

    // No motion state: the server drives every transform explicitly (push for
    // kinematic/static nodes, pull back after each step for dynamic ones).
    p_s.body = new btRigidBody(m, nullptr, shape, inertia);
    if (node->get_mode() == RigidBody::MODE_KINEMATIC) {
        p_s.body->setCollisionFlags(btCollisionObject::CF_KINEMATIC_OBJECT);
    }
    // Rebuilds preserve the node's current position/orientation.
    p_s.body->setWorldTransform(to_bullet_transform(node->get_global_transform()));

    p_s.built_mode = node->get_mode();
    p_s.built_mass = m;

    if (p_world) {
        p_world->addRigidBody(p_s.body);
    }
}

// ---------------------------------------------------------------------------
// Per-step synchronization
// ---------------------------------------------------------------------------

void PhysicsServer::sync_node_to_body(BodyState& p_s) {
    // Only kinematic and static bodies take their transform from the node;
    // dynamic transforms are owned by the simulation.
    if (!p_s.body || p_s.node->get_mode() == RigidBody::MODE_RIGID_BODY) {
        return;
    }
    p_s.body->setWorldTransform(to_bullet_transform(p_s.node->get_global_transform()));
}

void PhysicsServer::sync_body_to_node(BodyState& p_s) {
    if (!p_s.body || p_s.node->get_mode() != RigidBody::MODE_RIGID_BODY) {
        return;
    }
    p_s.node->set_global_transform(from_bullet_transform(p_s.body->getWorldTransform()));
}

// ---------------------------------------------------------------------------
// PhysicsServer
// ---------------------------------------------------------------------------

PhysicsServer* PhysicsServer::get_singleton() {
    // Project convention (see SceneTree): the singleton is intentionally never deleted.
    static PhysicsServer* instance = nullptr;
    if (!instance) {
        instance = new PhysicsServer();
    }
    return instance;
}

PhysicsServer::PhysicsServer() {
}

PhysicsServer::~PhysicsServer() {
    shutdown();
}

void PhysicsServer::ensure_world() {
    if (world) {
        return;
    }
    collision_config = new btDefaultCollisionConfiguration();
    broadphase = new btDbvtBroadphase(); // owned by the server; the world only borrows it
    dispatcher = new btCollisionDispatcher(collision_config);
    solver = new btSequentialImpulseConstraintSolver();
    world = new btDiscreteDynamicsWorld(dispatcher, broadphase, solver, collision_config);
    world->setGravity(btVector3(gravity.x, gravity.y, gravity.z));
}

void PhysicsServer::set_gravity(const Vector3& p_gravity) {
    gravity = p_gravity;
    if (world) {
        world->setGravity(btVector3(p_gravity.x, p_gravity.y, p_gravity.z));
    }
}

void PhysicsServer::advance(float p_frame_dt) {
    // NaN or non-positive deltas are a no-op.
    if (!(p_frame_dt > 0.0f)) {
        return;
    }
    ensure_world();

    accumulator += p_frame_dt;
    const float max_catchup = FIXED_STEP_DT * MAX_STEPS_PER_FRAME;
    if (accumulator > max_catchup) {
        accumulator = max_catchup; // a long frame drops time instead of spiraling
    }

    // Pick up property changes (mode/mass/shape) since the last advance, once per
    // frame rather than per physics step.
    for (auto& s : bodies) {
        const float expected_mass = mass_for_mode(s.node);
        const bool changed = s.body == nullptr ||
                             s.built_mode != static_cast<int>(s.node->get_mode()) ||
                             std::abs(s.built_mass - expected_mass) > 1e-6f ||
                             s.built_shape != s.node->get_shape();
        if (changed) {
            free_body(s, world);
            create_body(s, world);
        }
    }

    while (accumulator >= FIXED_STEP_DT) {
        for (auto& s : bodies) {
            sync_node_to_body(s);
        }
        world->stepSimulation(FIXED_STEP_DT, 0);
        for (auto& s : bodies) {
            sync_body_to_node(s);
        }
        accumulator -= FIXED_STEP_DT;
    }
}

void PhysicsServer::shutdown() {
    for (auto& s : bodies) {
        delete s.body; // btRigidBody frees its collision shape with it
        s.body = nullptr;
    }
    bodies.clear();
    // Teardown in reverse creation order; the world does not own any of these.
    if (world) {
        delete world;
        world = nullptr;
    }
    if (solver) {
        delete solver;
        solver = nullptr;
    }
    if (dispatcher) {
        delete dispatcher;
        dispatcher = nullptr;
    }
    if (broadphase) {
        delete broadphase;
        broadphase = nullptr;
    }
    if (collision_config) {
        delete collision_config;
        collision_config = nullptr;
    }
}

void PhysicsServer::register_body(RigidBody* p_node) {
    for (auto& s : bodies) {
        if (s.node == p_node) { // already registered - idempotent
            return;
        }
    }
    BodyState s;
    s.node = p_node;
    bodies.push_back(s);
}

void PhysicsServer::unregister_body(RigidBody* p_node) {
    for (auto it = bodies.begin(); it != bodies.end();) {
        if ((*it).node == p_node) {
            free_body((*it), world);
            it = bodies.erase(it);
        } else {
            ++it;
        }
    }
}

} // namespace godot
