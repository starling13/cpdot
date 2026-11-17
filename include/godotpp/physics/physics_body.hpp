#ifndef GODOTPP_PHYSICS_BODY_HPP
#define GODOTPP_PHYSICS_BODY_HPP

#include "godotpp/physics/collision_object.hpp"

namespace godot {

// PhysicsBody - base class for all physics bodies (Godot 3.x:
// scene/3d/physics_body.h). Inherits from CollisionObject. RigidBody, StaticBody
// and KinematicBody all inherit from it.
//
// A PhysicsBody carries collision shapes in two ways (both are consumed by the
// PhysicsServer):
//   1. A "primary" shape, set via set_shape()/get_shape(), which lives at the
//      body's local origin (identity transform). This is the convenience API
//      used by the existing code.
//   2. CollisionShape child nodes, each registering itself as a shape owner
//      with its own local transform.
//
// The virtual is_dynamic()/get_mass() let the server distinguish a simulated
// (dynamic) body from a kinematic or static one without knowing the concrete
// class.
class PhysicsBody : public CollisionObject {
public:
    PhysicsBody() = default;
    virtual ~PhysicsBody() = default;

    String get_class_name() const override { return "PhysicsBody"; }

    // True for RigidBody (simulated), false for StaticBody / KinematicBody.
    virtual bool is_dynamic() const { return false; }

    // Mass (kg) of a dynamic body. Ignored for kinematic/static (always 0 in
    // Bullet). Overridden by RigidBody.
    virtual float get_mass() const { return 0.0f; }

    // Primary shape convenience (identity local transform).
    void set_shape(const Ref<Shape>& p_shape) { primary_shape = p_shape; }
    Ref<Shape> get_shape() const { return primary_shape; }
    void clear_shape() { primary_shape.clear(); }

    // Shared friction/bounce (Godot properties present on RigidBody & StaticBody).
    float get_friction() const { return friction; }
    void set_friction(float p_friction) { friction = p_friction; }
    float get_bounce() const { return bounce; }
    void set_bounce(float p_bounce) { bounce = p_bounce; }

    // All collision shapes with their local transforms: the primary shape (if
    // set) plus every CollisionShape child's shape, in registration order.
    std::vector<ShapeEntry> collect_shapes() const;

protected:
    void _enter_tree() override;
    void _exit_tree() override;

    Ref<Shape> primary_shape;
    float friction{0.5f};
    float bounce{0.0f};
};

} // namespace godot

#endif // GODOTPP_PHYSICS_BODY_HPP
