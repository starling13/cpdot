#ifndef GODOTPP_RIGID_BODY_HPP
#define GODOTPP_RIGID_BODY_HPP

#include "godotpp/physics/physics_body.hpp"
#include "godotpp/physics/physics_server.hpp"

namespace godot {

// RigidBody - a dynamically simulated body (Godot 3.x: scene/3d/rigid_body.h).
//
// The node owns the physics properties (mass, friction, bounce, shape); while
// it is in the tree the PhysicsServer keeps its Bullet body in sync with them.
// Dynamic bodies get their transform driven by the simulation (gravity +
// contacts); the node is NOT the source of truth for them.
class RigidBody : public PhysicsBody {
public:
    RigidBody();
    virtual ~RigidBody() = default;

    String get_class_name() const override { return "RigidBody"; }

    // Mass in kg (default 1.0).
    void set_mass(float p_mass) { mass = p_mass; }
    float get_mass() const override { return mass; }

    // Simulated body (is_dynamic() == true).
    bool is_dynamic() const override { return true; }

    // Constant linear/angular velocity (Godot RigidBody properties).
    void set_constant_linear_velocity(const Vector3& p_velocity) {
        constant_linear_velocity = p_velocity;
    }
    Vector3 get_constant_linear_velocity() const { return constant_linear_velocity; }
    void set_constant_angular_velocity(const Vector3& p_velocity) {
        constant_angular_velocity = p_velocity;
    }
    Vector3 get_constant_angular_velocity() const { return constant_angular_velocity; }

    // Linear/angular damping (Godot RigidBody properties).
    void set_linear_damping(float p_damping) { linear_damping = p_damping; }
    float get_linear_damping() const { return linear_damping; }
    void set_angular_damping(float p_damping) { angular_damping = p_damping; }
    float get_angular_damping() const { return angular_damping; }

    // Linear velocity (world-space). (Godot: RigidBody::get_velocity)
    Vector3 get_velocity() const {
        return PhysicsServer::get_singleton()->get_linear_velocity(this);
    }

protected:
    float mass{1.0f};
    Vector3 constant_linear_velocity{Vector3::ZERO};
    Vector3 constant_angular_velocity{Vector3::ZERO};
    float linear_damping{0.0f};
    float angular_damping{0.0f};
};

} // namespace godot

#endif // GODOTPP_RIGID_BODY_HPP
