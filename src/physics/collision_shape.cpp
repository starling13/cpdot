#include "godotpp/physics/collision_shape.hpp"

namespace godot {

void CollisionShape::_enter_tree() {
    CollisionObject::_enter_tree();

    CollisionObject* parent = dynamic_cast<CollisionObject*>(get_parent());
    if (parent) {
        parent_owner_id = parent->create_shape_owner();
        parent->shape_owner_add_shape(parent_owner_id, shape);
        parent->shape_owner_set_transform(parent_owner_id, transform);
        parent->shape_owner_set_disabled(parent_owner_id, disabled);
    }
}

void CollisionShape::_exit_tree() {
    CollisionObject* parent = dynamic_cast<CollisionObject*>(get_parent());
    if (parent && parent_owner_id >= 0) {
        parent->shape_owner_clear_shapes(parent_owner_id);
        parent_owner_id = -1;
    }
    CollisionObject::_exit_tree();
}

} // namespace godot
