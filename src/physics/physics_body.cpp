#include "godotpp/physics/physics_body.hpp"
#include "godotpp/physics/physics_server.hpp"

namespace godot {

void PhysicsBody::_enter_tree() {
    CollisionObject::_enter_tree();
    PhysicsServer::get_singleton()->register_body(this);
}

void PhysicsBody::_exit_tree() {
    PhysicsServer::get_singleton()->unregister_body(this);
    CollisionObject::_exit_tree();
}

std::vector<ShapeEntry> PhysicsBody::collect_shapes() const {
    std::vector<ShapeEntry> out;
    if (!primary_shape.is_null()) {
        ShapeEntry e;
        e.shape = primary_shape;
        e.transform = Transform3D::identity();
        out.push_back(e);
    }
    auto owners = get_shape_entries();
    out.insert(out.end(), owners.begin(), owners.end());
    return out;
}

} // namespace godot
