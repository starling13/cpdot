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

    // Damping applied in place (no rebuild needed). This stripped Bullet build
    // has no per-body friction/restitution API, so only damping is tracked.
    float built_linear_damping{-1.0f};
    float built_angular_damping{-1.0f};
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
    const CylinderShape* cylinder = dynamic_cast<const CylinderShape*>(p_shape);
    if (cylinder) {
        // Bullet's btCylinderShape is Y-aligned and takes half extents; the
        // cylinder's half-extents are (radius, height/2, radius).
        return new btCylinderShape(btVector3(cylinder->get_radius(),
                                             cylinder->get_height() * 0.5f,
                                             cylinder->get_radius()));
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
        // A moved OR rotated CollisionShape changes the shape's local offset.
        if (!(p_built[i].transform == p_current[i].transform)) {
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

    apply_dynamics(p_s);
}

// Apply the node's dynamics properties to an existing Bullet body in place
// (no rebuild). This stripped Bullet build has no per-body friction or
// restitution API, so only damping can be applied; friction/bounce stay stored
// on the node. Constant velocities are injected per step instead (see
// advance_stepped).
void PhysicsServer::apply_dynamics(BodyState& p_s) {
    if (!p_s.body || !p_s.node->is_dynamic()) {
        return;
    }
    const RigidBody* rb = dynamic_cast<const RigidBody*>(p_s.node);
    const float lin = rb ? rb->get_linear_damping() : 0.0f;
    const float ang = rb ? rb->get_angular_damping() : 0.0f;
    p_s.body->setDamping(lin, ang);
    p_s.built_linear_damping = lin;
    p_s.built_angular_damping = ang;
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

    // Pick up property changes since the last advance, once per frame rather
    // than per physics step: dynamic-ness/mass/shape trigger a rebuild,
    // damping is applied in place.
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
        } else if (s.node->is_dynamic()) {
            const RigidBody* rb = dynamic_cast<const RigidBody*>(s.node);
            if (rb && (std::abs(rb->get_linear_damping() - s.built_linear_damping) > 1e-6f ||
                       std::abs(rb->get_angular_damping() - s.built_angular_damping) > 1e-6f)) {
                apply_dynamics(s);
            }
        }
    }

    int steps = 0;
    while (accumulator >= fixed_step_) {
        for (auto& s : bodies) {
            sync_node_to_body(s);
        }
        world->stepSimulation(fixed_step_, 0);
        // Constant velocities (Godot RigidBody property): re-injected after
        // every step so a body driven this way never comes to rest. This build
        // has no deactivation, so plain injection is sufficient.
        for (auto& s : bodies) {
            if (!s.body || !s.node->is_dynamic()) {
                continue;
            }
            const RigidBody* rb = dynamic_cast<const RigidBody*>(s.node);
            if (!rb) {
                continue;
            }
            const Vector3 cl = rb->get_constant_linear_velocity();
            const Vector3 ca = rb->get_constant_angular_velocity();
            if (cl != Vector3::ZERO) {
                s.body->setLinearVelocity(btVector3(cl.x, cl.y, cl.z));
            }
            if (ca != Vector3::ZERO) {
                s.body->setAngularVelocity(btVector3(ca.x, ca.y, ca.z));
            }
        }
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

KinematicMoveResult PhysicsServer::move_kinematic(PhysicsBody* p_node, const Vector3& p_motion) {
    KinematicMoveResult result;
    if (!world || !p_node) {
        return result;
    }

    BodyState* st = nullptr;
    for (auto& s : bodies) {
        if (s.node == p_node) {
            st = &s;
            break;
        }
    }
    // Unregistered, or no collision shape: nothing to collide against.
    if (!st || !st->body || !st->body->getCollisionShape()) {
        result.applied_motion = p_motion;
        return result;
    }

    btRigidBody* body = st->body;
    // Overlap beyond this blocks the motion (a body resting exactly on a
    // surface only "touches" within float noise and must not be blocked).
    const float k_block_eps = 1e-3f;
    // Within this of a surface counts as a contact for the node's state.
    const float k_touch_eps = 2e-3f;

    // True if the query body (at its current transform) overlaps anything by
    // more than k_block_eps. Verified on this Bullet build: contactTest skips
    // the query object itself, and works with a temporarily changed world
    // transform without any broadphase refresh.
    struct BlockingProbe : public btCollisionWorld::ContactResultCallback {
        const btRigidBody* self;
        float block_eps;
        bool blocking{false};

        BlockingProbe(const btRigidBody* p_self, float p_block_eps)
            : self(p_self), block_eps(p_block_eps) {}

        btScalar addSingleResult(btManifoldPoint& cp, const btCollisionObjectWrapper* w0, int, int,
                                 const btCollisionObjectWrapper* w1, int, int) override {
            // The query body is always one of the two bodies in a contact, so
            // there is no self-contact to skip; every callback invocation is a
            // genuine contact against another body.
            if (cp.getDistance() < -block_eps) {
                blocking = true;
            }
            return 1.f;
        }
    };

    // Collects surface contacts within k_touch_eps. Verified on this Bullet
    // build: colObj0 is always the query and m_normalWorldOnB points from the
    // obstacle toward it, i.e. away from the obstacle - exactly what the node's
    // floor/wall/ceiling state needs.
    struct ContactCollector : public btCollisionWorld::ContactResultCallback {
        const btRigidBody* self;
        float touch_eps;
        std::vector<KinematicContact>* out;

        ContactCollector(const btRigidBody* p_self, float p_touch_eps, std::vector<KinematicContact>* p_out)
            : self(p_self), touch_eps(p_touch_eps), out(p_out) {}

        btScalar addSingleResult(btManifoldPoint& cp, const btCollisionObjectWrapper* w0, int, int,
                                 const btCollisionObjectWrapper* w1, int, int) override {
            // The query body is always one of the two bodies in a contact, so
            // there is no self-contact to skip; every callback invocation is a
            // genuine contact against another body.
            if (cp.getDistance() >= touch_eps || out->size() >= 32) {
                return 1.f; // not close enough to count / bounded storage
            }
            KinematicContact c;
            // m_normalWorldOnB points from the obstacle toward the querying
            // body (verified on this build: a box resting on a floor gives
            // normal (0,1,0); a box against a right-hand wall gives (-1,0,0))
            // - exactly Godot's convention for floor/wall/ceiling state.
            c.normal = Vector3(cp.m_normalWorldOnB.getX(), cp.m_normalWorldOnB.getY(),
                               cp.m_normalWorldOnB.getZ());
            c.position = Vector3(cp.m_positionWorldOnA.getX(), cp.m_positionWorldOnA.getY(),
                                 cp.m_positionWorldOnA.getZ());
            out->push_back(c);
            return 1.f;
        }
    };

    std::vector<KinematicContact> contacts;

    // No motion: just refresh the contact state at the current pose (a body
    // standing on a surface keeps reporting it).
    if (p_motion.length() <= 1e-6f) {
        ContactCollector collector(body, k_touch_eps, &contacts);
        world->contactTest(body, collector);
        result.contacts.swap(contacts);
        return result;
    }

    const int max_slide_iters = 4;
    Vector3 applied = Vector3::ZERO;
    Vector3 remaining = p_motion;

    for (int iter = 0; iter < max_slide_iters && remaining.length() > 1e-6f; ++iter) {
        const btTransform start_xf = body->getWorldTransform();
        auto place_at = [&](float t) {
            body->setWorldTransform(btTransform(
                start_xf.getBasis(),
                start_xf.getOrigin() + btVector3(remaining.x * t, remaining.y * t, remaining.z * t)));
        };

        // Is the full motion clear? (Touching within tolerance does not block.)
        place_at(1.0f);
        {
            BlockingProbe probe(body, k_block_eps);
            world->contactTest(body, probe);
            if (!probe.blocking) {
                applied += remaining;
                ContactCollector collector(body, k_touch_eps, &contacts);
                world->contactTest(body, collector);
                break; // final position already set by place_at(1.0f)
            }
        }

        // Bisection: furthest t in [0, 1] without blocking overlap. The start
        // pose (t = 0) is assumed non-blocking - a body resting on a surface
        // only touches within tolerance.
        float lo = 0.0f, hi = 1.0f;
        const float span = remaining.length();
        for (int i = 0; i < 24 && (hi - lo) * span > span * 1e-4f; ++i) {
            const float mid = 0.5f * (lo + hi);
            place_at(mid);
            BlockingProbe probe(body, k_block_eps);
            world->contactTest(body, probe);
            if (probe.blocking) {
                hi = mid;
            } else {
                lo = mid;
            }
        }

        applied += remaining * lo;
        place_at(lo);
        std::vector<KinematicContact> iter_contacts;
        {
            ContactCollector collector(body, k_touch_eps, &iter_contacts);
            world->contactTest(body, collector);
        }
        contacts.insert(contacts.end(), iter_contacts.begin(), iter_contacts.end());

        // Slide: drop the into-surface component of whatever is left.
        Vector3 rest = remaining * (1.0f - lo);
        bool slid = false;
        for (const KinematicContact& c : iter_contacts) {
            const float d = rest.dot(c.normal);
            if (d < 0.0f) {
                rest -= c.normal * d;
                slid = true;
            }
        }
        remaining = slid ? rest : Vector3::ZERO;
    }

    result.applied_motion = applied;
    result.contacts.swap(contacts);
    return result;
}

void PhysicsServer::apply_force(PhysicsBody* p_node, const Vector3& p_force) {
    if (!world || !p_node || !p_node->is_dynamic()) {
        return;
    }
    for (auto& s : bodies) {
        if (s.node == p_node && s.body) {
            s.body->applyCentralForce(btVector3(p_force.x, p_force.y, p_force.z));
            break;
        }
    }
}

void PhysicsServer::apply_torque(PhysicsBody* p_node, const Vector3& p_torque) {
    if (!world || !p_node || !p_node->is_dynamic()) {
        return;
    }
    for (auto& s : bodies) {
        if (s.node == p_node && s.body) {
            s.body->applyTorque(btVector3(p_torque.x, p_torque.y, p_torque.z));
            break;
        }
    }
}

Vector3 PhysicsServer::get_linear_velocity(const PhysicsBody* p_node) const {
    Vector3 v{Vector3::ZERO};
    if (!world || !p_node) {
        return v;
    }
    for (const auto& s : bodies) {
        if (s.node == p_node && s.body) {
            const btVector3& lv = s.body->getLinearVelocity();
            v = Vector3(lv.getX(), lv.getY(), lv.getZ());
            break;
        }
    }
    return v;
}

void PhysicsServer::shutdown() {
    for (auto& s : bodies) {
        free_body(s, world); // removeRigidBody + delete; the body must leave the
                             // world before it is destroyed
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
