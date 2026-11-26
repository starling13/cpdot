#include "godotpp/physics/collision_object.hpp"

namespace godot {

int CollisionObject::create_shape_owner() {
    if (!shape_owners.count(next_shape_owner)) {
        shape_owners[next_shape_owner] = ShapeOwner();
    }
    return next_shape_owner++;
}

bool CollisionObject::is_shape_owner(int p_owner) const {
    return shape_owners.count(p_owner) > 0;
}

void CollisionObject::shape_owner_add_shape(int p_owner, const Ref<Shape>& p_shape) {
    if (!is_shape_owner(p_owner) || p_shape.is_null()) {
        return;
    }
    shape_owners[p_owner].shapes.push_back(p_shape);
}

void CollisionObject::shape_owner_remove_shape(int p_owner, const Ref<Shape>& p_shape) {
    auto it = shape_owners.find(p_owner);
    if (it == shape_owners.end()) {
        return;
    }
    for (auto it_shape = it->second.shapes.begin(); it_shape != it->second.shapes.end();
         ++it_shape) {
        if (*it_shape == p_shape) {
            it->second.shapes.erase(it_shape);
            return;
        }
    }
}

Ref<Shape> CollisionObject::shape_owner_get_shape(int p_owner, int p_shape_id) const {
    auto it = shape_owners.find(p_owner);
    if (it == shape_owners.end()) {
        return Ref<Shape>();
    }
    auto& shapes = it->second.shapes;
    if (p_shape_id < 0 || static_cast<size_t>(p_shape_id) >= shapes.size()) {
        return Ref<Shape>();
    }
    return shapes[p_shape_id];
}

int CollisionObject::shape_owner_get_shape_count(int p_owner) const {
    auto it = shape_owners.find(p_owner);
    if (it == shape_owners.end()) {
        return 0;
    }
    return static_cast<int>(it->second.shapes.size());
}

void CollisionObject::shape_owner_set_transform(int p_owner, const Transform3D& p_transform) {
    auto it = shape_owners.find(p_owner);
    if (it == shape_owners.end()) {
        return;
    }
    it->second.transform = p_transform;
}

Transform3D CollisionObject::shape_owner_get_transform(int p_owner) const {
    auto it = shape_owners.find(p_owner);
    if (it == shape_owners.end()) {
        return Transform3D::identity();
    }
    return it->second.transform;
}

void CollisionObject::shape_owner_set_disabled(int p_owner, bool p_disabled) {
    auto it = shape_owners.find(p_owner);
    if (it == shape_owners.end()) {
        return;
    }
    it->second.disabled = p_disabled;
}

bool CollisionObject::is_shape_owner_disabled(int p_owner) const {
    auto it = shape_owners.find(p_owner);
    if (it == shape_owners.end()) {
        return false;
    }
    return it->second.disabled;
}

void CollisionObject::remove_shape_owner(int p_owner) {
    shape_owners.erase(p_owner);
}

void CollisionObject::shape_owner_clear_shapes(int p_owner) {
    auto it = shape_owners.find(p_owner);
    if (it == shape_owners.end()) {
        return;
    }
    it->second.shapes.clear();
}

std::vector<ShapeEntry> CollisionObject::get_shape_entries() const {
    std::vector<ShapeEntry> out;
    for (const auto& entry : shape_owners) {
        if (entry.second.disabled) {
            continue;
        }
        for (const Ref<Shape>& shape : entry.second.shapes) {
            if (!shape.is_null()) {
                ShapeEntry e;
                e.shape = shape;
                e.transform = entry.second.transform;
                out.push_back(e);
            }
        }
    }
    return out;
}

std::vector<Ref<Shape>> CollisionObject::get_shapes() const {
    std::vector<Ref<Shape>> out;
    for (const auto& entry : shape_owners) {
        if (entry.second.disabled) {
            continue;
        }
        for (const Ref<Shape>& shape : entry.second.shapes) {
            if (!shape.is_null()) {
                out.push_back(shape);
            }
        }
    }
    return out;
}

} // namespace godot
