#include "godotpp/physics/physics_server.hpp"
#include "godotpp/physics/rigid_body.hpp"
#include "godotpp/physics/static_body.hpp"
#include "godotpp/physics/kinematic_body.hpp"

// Bullet's umbrella header: LinearMath + Collision + Dynamics (world, bodies,
// shapes, broadphase). The only file in the project that sees Bullet types.
// (The umbrella already pulls in the collision shapes, including the compound
// shape used below.)
#include <bullet/btBulletDynamicsCommon.h>

#include <algorithm>
#include <cmath>

namespace godot {

struct PhysicsServer::BodyState {
    PhysicsBody* node{nullptr};
    btRigidBody* body{nullptr};

    // Parameters used to build `body`; advance() rebuilds the body when any of
    // them diverge from the node's current properties.
    bool built_dynamic{false};
    float built_mass{-1.0f};
    std::vector<ShapeEntry> built_shapes;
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
    // Bullet's matrix is row-major like ours; copy the rows straight through.
    const btMatrix3x3& m = p_xf.getBasis();
    Basis basis;
    basis.rows[0] = Vector3(m.getRow(0).getX(), m.getRow(0).getY(), m.getRow(0).getZ());
    basis.rows[1] = Vector3(m.getRow(1).getX(), m.getRow(1).getY(), m.getRow(1).getZ());
    basis.rows[2] = Vector3(m.getRow(2).getX(), m.getRow(2).getY(), m.getRow(2).getZ());
    const btVector3 o = p_xf.getOrigin();
    return Transform3D(basis, Vector3(o.getX(), o.getY(), o.getZ()));
}

// ---------------------------------------------------------------------------
// Shape conversion (our Shape resources -> Bullet shapes)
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

// Build a Bullet collision shape from a list of (shape, local_transform) entries.
// A single shape at the identity transform is used directly (fast path); anything
// else is wrapped in a compound shape with each shape offset by its transform.
static btCollisionShape* build_body_shape(const std::vector<ShapeEntry>& p_entries) {
    if (p_entries.empty()) {
        return nullptr;
    }
    if (p_entries.size() == 1) {
        const Shape* shape = p_entries[0].shape.get_ptr();
        if (!shape) {
            return nullptr;
        }
        if (p_entries[0].transform == Transform3D::identity()) {
            return make_collision_shape(shape);
        }
    }
    // Compound (multiple shapes, or a single offset shape).
    // Bullet 3.24+ names the class btCompoundShape (the old btCompoundCollisionShape
    // name was dropped) and exposes addChildShape (not addShape).
    btCompoundShape* compound = new btCompoundShape();
    for (const auto& e : p_entries) {
        const Shape* shape = e.shape.get_ptr();
        if (!shape) {
            continue;
        }
        btCollisionShape* s = make_collision_shape(shape);
        if (s) {
            compound->addChildShape(to_bullet_transform(e.transform), s);
        }
    }
    return compound;
}

// Does the current set of shapes differ from the stored (built) set?
static bool shapes_changed(const std::vector<ShapeEntry>& p_built,
                           const std::vector<ShapeEntry>& p_current) {
    if (p_built.size() != p_current.size()) {
        return true;
    }
    for (size_t i = 0; i < p_current.size(); ++i) {
        if (p_built[i].shape.get_ptr() != p_current[i].shape.get_ptr()) {
            return true;
        }
        // A moved/rotated CollisionShape changes the shape's local offset.
        if (!(p_built[i].transform.origin == p_current[i].transform.origin)) {
            return true;
        }
    }
    return false;
}

// ---------------------------------------------------------------------------
// Body (re)creation
// ---------------------------------------------------------------------------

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
    p_s.built_dynamic = false;
    p_s.built_mass = -1.0f;
    p_s.built_shapes.clear();
}

void PhysicsServer::create_body(BodyState& p_s, btDiscreteDynamicsWorld* p_world) {
    PhysicsBody* node = p_s.node;
    p_s.built_dynamic = node->is_dynamic();
    p_s.built_mass = node->is_dynamic() ? std::max(node->get_mass(), 0.0f) : 0.0f;

    auto entries = node->collect_shapes();
    p_s.built_shapes = entries;

    btCollisionShape* shape = build_body_shape(entries);
    btVector3 inertia(0, 0, 0);
    if (shape && p_s.built_mass > 0.0f) {
        shape->calculateLocalInertia(p_s.built_mass, inertia);
    }

    // No motion state: the server drives every transform explicitly (push for
    // kinematic/static nodes, pull back after each step for dynamic ones).
    p_s.body = new btRigidBody(p_s.built_mass, nullptr, shape, inertia);
    if (!p_s.built_dynamic) {
        // Static and kinematic bodies are not simulated (immovable / user-driven).
        // CF_KINEMATIC_OBJECT forces them out of the solver.
        p_s.body->setCollisionFlags(btCollisionObject::CF_KINEMATIC_OBJECT);
    }
    // Dynamic bodies keep Bullet's default flags; with non-zero mass they are
    // simulated (gravity + contacts drive their transform).
    // Rebuilds preserve the node's current position/orientation.
    p_s.body->setWorldTransform(to_bullet_transform(node->get_global_transform()));

    // Filter group = the body's collision layer; mask = its collision mask.
    // This drives both the simulation (layer-based collision) and the raycast
    // (a ray with mask M hits bodies whose layer is in M).
    p_world->addRigidBody(p_s.body, node->get_collision_layer(), node->get_collision_mask());
}

// ---------------------------------------------------------------------------
// Per-step synchronization
// ---------------------------------------------------------------------------

void PhysicsServer::sync_node_to_body(BodyState& p_s) {
    // Only kinematic and static bodies take their transform from the node;
    // dynamic transforms are owned by the simulation.
    if (!p_s.body || p_s.node->is_dynamic()) {
        return;
    }
    p_s.body->setWorldTransform(to_bullet_transform(p_s.node->get_global_transform()));
}

void PhysicsServer::sync_body_to_node(BodyState& p_s) {
    if (!p_s.body || !p_s.node->is_dynamic()) {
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

void PhysicsServer::set_fixed_step(float p_dt) {
    if (p_dt > 0.0f) {
        fixed_step_ = p_dt;
    }
}

void PhysicsServer::advance(float p_frame_dt) {
    advance_stepped(p_frame_dt, nullptr);
}

int PhysicsServer::advance_stepped(float p_frame_dt, const std::function<void(float)>& p_on_step) {
    // NaN or non-positive deltas are a no-op.
    if (!(p_frame_dt > 0.0f)) {
        return 0;
    }
    ensure_world();

    accumulator += p_frame_dt;
    const float max_catchup = fixed_step_ * MAX_STEPS_PER_FRAME;
    if (accumulator > max_catchup) {
        accumulator = max_catchup; // a long frame drops time instead of spiraling
    }

    // Pick up property changes (dynamic-ness/mass/shape) since the last advance,
    // once per frame rather than per physics step.
    for (auto& s : bodies) {
        const bool expected_dynamic = s.node->is_dynamic();
        const float expected_mass = expected_dynamic ? s.node->get_mass() : 0.0f;
        auto current_shapes = s.node->collect_shapes();
        const bool changed = s.body == nullptr ||
                             s.built_dynamic != expected_dynamic ||
                             std::abs(s.built_mass - expected_mass) > 1e-6f ||
                             shapes_changed(s.built_shapes, current_shapes);
        if (changed) {
            free_body(s, world);
            create_body(s, world);
        }
    }

    int steps = 0;
    while (accumulator >= fixed_step_) {
        for (auto& s : bodies) {
            sync_node_to_body(s);
        }
        world->stepSimulation(fixed_step_, 0);
        for (auto& s : bodies) {
            sync_body_to_node(s);
        }
        if (p_on_step) {
            p_on_step(fixed_step_);
        }
        accumulator -= fixed_step_;
        ++steps;
    }
    return steps;
}

RaycastResult PhysicsServer::raycast(const Vector3& p_from, const Vector3& p_to,
                                     int p_mask, const PhysicsBody* p_exclude) const {
    RaycastResult res;
    if (!world) {
        return res;
    }

    // Find the exclude body's Bullet object (skip it in the query).
    const btCollisionObject* exclude_obj = nullptr;
    if (p_exclude) {
        for (const auto& s : bodies) {
            if (s.node == p_exclude && s.body) {
                exclude_obj = s.body;
                break;
            }
        }
    }

    const btVector3 from(p_from.x, p_from.y, p_from.z);
    const btVector3 to(p_to.x, p_to.y, p_to.z);

    // Closest-hit callback that skips the excluded body. ClosestRayResultCallback
    // already tracks m_closestHitFraction / m_hitNormalWorld / m_hitPointWorld and
    // provides a non-virtual hasHit(); we only add the exclusion filter.
    struct RaycastCallback : public btCollisionWorld::ClosestRayResultCallback {
        const btCollisionObject* m_exclude;

        RaycastCallback(const btVector3& from, const btVector3& to,
                        const btCollisionObject* exclude, int p_mask)
            : ClosestRayResultCallback(from, to), m_exclude(exclude) {
            m_collisionFilterGroup = 1; // DefaultFilter
            m_collisionFilterMask = p_mask;
        }

        btScalar addSingleResult(btCollisionWorld::LocalRayResult& rayResult,
                                 bool normalInWorldSpace) override {
            // Skip the excluded body (the kinematic body querying itself).
            if (m_exclude && rayResult.m_collisionObject == m_exclude) {
                return m_closestHitFraction;
            }
            return ClosestRayResultCallback::addSingleResult(rayResult, normalInWorldSpace);
        }
    } callback(from, to, exclude_obj, p_mask);

    world->rayTest(from, to, callback);

    if (callback.hasHit()) {
        res.hit = true;
        res.position = Vector3(callback.m_hitPointWorld.getX(),
                               callback.m_hitPointWorld.getY(),
                               callback.m_hitPointWorld.getZ());
        res.normal = Vector3(callback.m_hitNormalWorld.getX(),
                             callback.m_hitNormalWorld.getY(),
                             callback.m_hitNormalWorld.getZ());
        res.distance = static_cast<float>(callback.m_closestHitFraction *
                                         (p_to - p_from).length());
    }
    return res;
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

void PhysicsServer::register_body(PhysicsBody* p_node) {
    for (auto& s : bodies) {
        if (s.node == p_node) { // already registered - idempotent
            return;
        }
    }
    BodyState s;
    s.node = p_node;
    bodies.push_back(s);
}

void PhysicsServer::unregister_body(PhysicsBody* p_node) {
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
