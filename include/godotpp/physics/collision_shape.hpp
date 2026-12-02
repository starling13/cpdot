#ifndef GODOTPP_COLLISION_SHAPE_HPP
#define GODOTPP_COLLISION_SHAPE_HPP

#include "godotpp/scene/spatial.hpp"
#include "godotpp/physics/collision_object.hpp"

namespace godot {

// CollisionShape - a node that holds a collision Shape resource (Godot 3.x:
// scene/3d/collision_shape.h). Like in Godot 3.6 it inherits from Spatial (not
// CollisionObject). It is normally added as a child of a PhysicsBody
// (RigidBody / StaticBody / KinematicBody). While it is in the tree it registers
// itself as a shape owner of its CollisionObject parent, so the physics server
// picks up the shape automatically. The node's own transform is the shape's
// local offset/rotation relative to the body.
class CollisionShape : public Spatial {
public:
    CollisionShape() = default;
    virtual ~CollisionShape() = default;

    String get_class_name() const override { return "CollisionShape"; }

    // The collision shape resource (Godot property "shape").
    void set_shape(const Ref<Shape>& p_shape) { shape = p_shape; }
    Ref<Shape> get_shape() const { return shape; }

    // Whether this shape's collision is enabled (Godot property "disabled").
    void set_disabled(bool p_disabled) { disabled = p_disabled; }
    bool is_disabled() const { return disabled; }

protected:
    void _enter_tree() override;
    void _exit_tree() override;

private:
    Ref<Shape> shape;
    bool disabled{false};

    // The shape-owner id this node registered with its parent (or -1 if not
    // attached to a CollisionObject parent).
    int parent_owner_id{-1};
    // Parent captured at _enter_tree time: by the time _exit_tree runs, Node has
    // already cleared get_parent(), so it cannot be looked up there.
    CollisionObject* registered_parent_{nullptr};
};

} // namespace godot

#endif // GODOTPP_COLLISION_SHAPE_HPP
