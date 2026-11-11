#ifndef GODOTPP_RIGID_BODY_HPP
#define GODOTPP_RIGID_BODY_HPP

#include "godotpp/scene/spatial.hpp"
#include "godotpp/physics/shape.hpp"

namespace godot {

// RigidBody - a 3D rigid body node (Godot 3.x: scene/3d/rigid_body.h).
//
// The node owns the physics properties (mode, mass, shape); while it is in the
// tree the PhysicsServer singleton keeps its Bullet body in sync with them.
// Dynamic bodies get their transform driven by the simulation; kinematic and
// static bodies take their transform from this node's own set_position() /
// rotate_* calls - for those modes the node is the source of truth, as in Godot.
class RigidBody : public Spatial {
public:
    enum Mode {
        MODE_RIGID_BODY = 0, // dynamic body, simulated (gravity + contacts)
        MODE_KINEMATIC = 1,  // moved by user code each step; ignores mass/gravity
        MODE_STATIC = 2      // immovable; use for floors and walls
    };

    RigidBody();

    String get_class_name() const override { return "RigidBody"; }

    void set_mode(Mode p_mode);
    Mode get_mode() const { return mode; }

    // Mass in kg of the dynamic body (default 1.0). Ignored by kinematic and
    // static bodies, which always have zero mass.
    void set_mass(float p_mass) { mass = p_mass; }
    float get_mass() const { return mass; }

    // Collision shape resource (Godot property "shape"). May be null - a body
    // without a shape never collides with anything.
    void set_shape(const Ref<Shape>& p_shape);
    Ref<Shape> get_shape() const { return shape; }

protected:
    void _enter_tree() override;
    void _exit_tree() override;

private:
    Mode mode{MODE_RIGID_BODY};
    float mass{1.0f};
    Ref<Shape> shape;
};

} // namespace godot

#endif // GODOTPP_RIGID_BODY_HPP
