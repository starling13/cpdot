#ifndef GODOTPP_COLLISION_OBJECT_HPP
#define GODOTPP_COLLISION_OBJECT_HPP

#include "godotpp/scene/spatial.hpp"
#include "godotpp/physics/shape.hpp"

#include <map>
#include <vector>

namespace godot {

// ShapeEntry - a collision Shape resource together with its local transform
// (offset/rotation relative to the owning CollisionObject). Used by the
// physics server to build Bullet bodies (single shape or compound).
struct ShapeEntry {
    Ref<Shape> shape;
    Transform3D transform{Transform3D::identity()};
};

// CollisionObject - base class for physics objects (Godot 3.x:
// scene/3d/collision_object.h). Inherits from Spatial and carries the
// collision layer/mask plus the shape-owner machinery. RigidBody, StaticBody
// and KinematicBody all inherit from it (via PhysicsBody); CollisionShape is
// the node that holds an actual collision Shape resource.
class CollisionObject : public Spatial {
public:
    CollisionObject() = default;
    virtual ~CollisionObject() = default;

    String get_class_name() const override { return "CollisionObject"; }

    // Collision layer/mask (bit fields, Godot uses int with bit 0 = layer 1).
    // Default is layer 1 / mask 1, i.e. everything collides with everything.
    int get_collision_layer() const { return collision_layer; }
    void set_collision_layer(int p_layer) { collision_layer = p_layer; }
    int get_collision_mask() const { return collision_mask; }
    void set_collision_mask(int p_mask) { collision_mask = p_mask; }

    bool get_collision_layer_bit(int p_bit) const { return (collision_layer >> p_bit) & 1; }
    void set_collision_layer_bit(int p_bit, bool p_value) {
        if (p_value) collision_layer |= (1 << p_bit);
        else collision_layer &= ~(1 << p_bit);
    }
    bool get_collision_mask_bit(int p_bit) const { return (collision_mask >> p_bit) & 1; }
    void set_collision_mask_bit(int p_bit, bool p_value) {
        if (p_value) collision_mask |= (1 << p_bit);
        else collision_mask &= ~(1 << p_bit);
    }

    // Input ray pickability (Godot properties, kept for faithfulness).
    bool get_input_capture_on_drag() const { return input_capture_on_drag; }
    void set_input_capture_on_drag(bool p_value) { input_capture_on_drag = p_value; }
    bool get_input_ray_pickable() const { return input_ray_pickable; }
    void set_input_ray_pickable(bool p_value) { input_ray_pickable = p_value; }

    // Shape owners. A "shape owner" is a transform + a list of Shape resources
    // living at that local transform (Godot's shape_owner_* API, flattened).
    // create_shape_owner() hands out a unique id starting at 1.
    int create_shape_owner();
    bool is_shape_owner(int p_owner) const;
    void shape_owner_add_shape(int p_owner, const Ref<Shape>& p_shape);
    void shape_owner_remove_shape(int p_owner, const Ref<Shape>& p_shape);
    Ref<Shape> shape_owner_get_shape(int p_owner, int p_shape_id) const;
    int shape_owner_get_shape_count(int p_owner) const;
    void shape_owner_set_transform(int p_owner, const Transform3D& p_transform);
    Transform3D shape_owner_get_transform(int p_owner) const;
    void shape_owner_set_disabled(int p_owner, bool p_disabled);
    bool is_shape_owner_disabled(int p_owner) const;
    void shape_owner_clear_shapes(int p_owner);
    // Remove a shape owner entirely (CollisionShape::_exit_tree), so re-entering
    // the tree does not leak a stale entry.
    void remove_shape_owner(int p_owner);

    // Flat (shape, local_transform) pairs over every owner, in creation order.
    // This is what the physics server consumes to build Bullet bodies.
    std::vector<ShapeEntry> get_shape_entries() const;

    // Flat list of just the shape resources (convenience).
    std::vector<Ref<Shape>> get_shapes() const;

protected:
    int collision_layer{1};
    int collision_mask{1};
    bool input_capture_on_drag{false};
    bool input_ray_pickable{true};

private:
    struct ShapeOwner {
        Transform3D transform{Transform3D::identity()};
        std::vector<Ref<Shape>> shapes;
        bool disabled{false};
    };

    int next_shape_owner{1};
    std::map<int, ShapeOwner> shape_owners;
};

} // namespace godot

#endif // GODOTPP_COLLISION_OBJECT_HPP
