#include "godotpp/physics/collision_shape.hpp"

namespace godot {

void CollisionShape::_enter_tree() {
    CollisionObject::_enter_tree();

    // Capture the parent now: _remove_child clears get_parent() before the
    // EXIT_TREE notification, so it is not available in _exit_tree.
    registered_parent_ = dynamic_cast<CollisionObject*>(get_parent());
    if (registered_parent_) {
        parent_owner_id = registered_parent_->create_shape_owner();
        registered_parent_->shape_owner_add_shape(parent_owner_id, shape);
        registered_parent_->shape_owner_set_transform(parent_owner_id, transform);
        registered_parent_->shape_owner_set_disabled(parent_owner_id, disabled);
    } else {
        parent_owner_id = -1;
    }
}

void CollisionShape::_exit_tree() {
    if (registered_parent_ && parent_owner_id >= 0) {
        // Remove the owner entry entirely; clearing only its shapes would leak
        // a stale empty owner on every tree re-entry.
        registered_parent_->remove_shape_owner(parent_owner_id);
        parent_owner_id = -1;
    }
    registered_parent_ = nullptr;
    CollisionObject::_exit_tree();
}

} // namespace godot
