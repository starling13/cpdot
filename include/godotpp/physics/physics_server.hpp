#ifndef GODOTPP_PHYSICS_SERVER_HPP
#define GODOTPP_PHYSICS_SERVER_HPP

#include "godotpp/core/math.hpp"

#include <functional>
#include <list>
#include <vector>

// Forward declarations so this header stays free of Bullet includes (the public
// server API never leaks full backend types). This system's libbullet-dev
// declares its classes in the global namespace, so these must be too.
class btCollisionConfiguration;
class btDbvtBroadphase;
class btCollisionDispatcher;
class btSequentialImpulseConstraintSolver;
class btDiscreteDynamicsWorld;

namespace godot {

class PhysicsBody;

// RaycastResult - the outcome of a world-space raycast (Godot's
// RaycastResult, simplified to the fields the engine needs).
struct RaycastResult {
    bool hit{false};
    Vector3 position{Vector3::ZERO};   // world-space hit point
    Vector3 normal{Vector3::ZERO};     // world-space contact normal
    float distance{0.0f};              // distance from origin to hit point
    int object_id{-1};                 // index of the body hit (-1 = none)
};

// A single surface contact found during a kinematic move (world space).
struct KinematicContact {
    Vector3 normal{Vector3::ZERO};   // points away from the obstacle, toward the moving body
    Vector3 position{Vector3::ZERO}; // world-space contact point
};

// Result of PhysicsServer::move_kinematic().
struct KinematicMoveResult {
    Vector3 applied_motion{Vector3::ZERO}; // motion actually applied (<= requested)
    std::vector<KinematicContact> contacts; // surface contacts at the stop positions
};

// PhysicsServer - the physics backend singleton (Godot 3.x:
// servers/physics_server.h).
//
// Owns a Bullet btDiscreteDynamicsWorld. PhysicsBody nodes (RigidBody,
// StaticBody, KinematicBody) register when they enter the tree and unregister
// when they leave it; while registered, the server keeps each node's Bullet
// body in sync with its mass/shape properties (a changed property rebuilds the
// body on the next advance(), preserving its position).
//
// Call advance() once per frame with the real delta time: internally the world
// is stepped in fixed 1/60 s increments (accumulator), so results don't depend
// on the frame rate. Dynamic bodies are written back to their nodes after each
// step; for kinematic and static bodies the node's transform is copied into the
// body instead, matching Godot's behavior for those modes.
class PhysicsServer {
public:
    static PhysicsServer* get_singleton();

    ~PhysicsServer();

    PhysicsServer(const PhysicsServer&) = delete;
    PhysicsServer& operator=(const PhysicsServer&) = delete;

    // Advance the simulation by p_frame_dt seconds (clamped so a long frame can't
    // trigger an unbounded catch-up). A non-positive delta does nothing.
    void advance(float p_frame_dt);

    // Like advance(), but invokes p_on_step(fixed_step) once per fixed sub-step
    // actually executed, right after that sub-step's solver pass and body sync.
    // Lets callers interleave per-step work (e.g. node _physics_process
    // callbacks) between solver steps, Godot-style. Returns the number of
    // sub-steps run.
    int advance_stepped(float p_frame_dt, const std::function<void(float)>& p_on_step);

    // Gravity applied to dynamic bodies (Godot's standard gravity, m/s^2).
    void set_gravity(const Vector3& p_gravity);
    const Vector3& get_gravity() const { return gravity; }

    // Fixed physics sub-step (seconds). The accumulator in advance() steps the
    // world in fixed increments of this duration, independent of frame rate.
    void set_fixed_step(float p_dt);
    float get_fixed_step() const { return fixed_step_; }

    // Release the Bullet world and all its bodies. Safe to call repeatedly; the
    // server is unusable afterwards (re-advance recreates an empty world).
    void shutdown();

    // RigidBody lifecycle hooks - called by PhysicsBody::_enter_tree/_exit_tree,
    // not part of the app-facing API.
    void register_body(PhysicsBody* p_node);
    void unregister_body(PhysicsBody* p_node);

    // World-space raycast from p_from to p_to, excluding the body that owns
    // p_from (if it is a registered body). Used by KinematicBody's is_on_*
    // queries. p_mask filters which collision layers count as a hit (bit 0 =
    // layer 1).
    RaycastResult raycast(const Vector3& p_from, const Vector3& p_to,
                          int p_mask = 0xFFFFFFFF, const PhysicsBody* p_exclude = nullptr) const;

    // Move a registered kinematic body by p_motion (world-space translation),
    // resolving collisions against every other body in the world. This Bullet
    // build has no sweep API, so the motion is resolved with bisection over
    // discrete contactTest queries: find the furthest position along the
    // motion that does not overlap beyond a small tolerance, collect surface
    // contacts there (within a touch epsilon), then slide the remaining
    // motion tangent to the blocking normals for up to a few iterations. The
    // body's Bullet transform is left at the final position; the caller must
    // apply result.applied_motion to the node (the node is the source of truth
    // for kinematic bodies).
    KinematicMoveResult move_kinematic(PhysicsBody* p_node, const Vector3& p_motion);

    // Apply a central force to a dynamic body (world-space). The force is
    // integrated on the next fixed step (Godot: RigidBody::apply_force).
    void apply_force(PhysicsBody* p_node, const Vector3& p_force);
    // Apply a torque to a dynamic body (world-space). (Godot: RigidBody::apply_torque)
    void apply_torque(PhysicsBody* p_node, const Vector3& p_torque);
    // Linear velocity of a dynamic body (world-space). (Godot: RigidBody::get_velocity)
    Vector3 get_linear_velocity(const PhysicsBody* p_node) const;

private:
    PhysicsServer();

    struct BodyState; // defined in the .cpp so Bullet types stay private
    void ensure_world(); // creates the Bullet world on first use (lazy init)

    // Per-body backend helpers, defined in the .cpp where Bullet is visible.
    static void free_body(BodyState& p_s, btDiscreteDynamicsWorld* p_world);
    static void create_body(BodyState& p_s, btDiscreteDynamicsWorld* p_world);
    static void apply_dynamics(BodyState& p_s);
    static void sync_node_to_body(BodyState& p_s);
    static void sync_body_to_node(BodyState& p_s);

    static constexpr int MAX_STEPS_PER_FRAME = 5; // clamp catch-up to ~83 ms of simulation
    float fixed_step_ = 1.0f / 60.0f;

    Vector3 gravity{0.0f, -9.8f, 0.0f};
    float accumulator{0.0f};
    std::list<BodyState> bodies;

    btCollisionConfiguration* collision_config{nullptr};
    btDbvtBroadphase* broadphase{nullptr}; // passed to the world by pointer, owned here
    btCollisionDispatcher* dispatcher{nullptr};
    btSequentialImpulseConstraintSolver* solver{nullptr};
    btDiscreteDynamicsWorld* world{nullptr};
};

} // namespace godot

#endif // GODOTPP_PHYSICS_SERVER_HPP
