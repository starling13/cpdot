#include "godotpp/physics/physics_body.hpp"
#include "godotpp/physics/collision_shape.hpp"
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
    // CollisionShape children are the live source of their shapes and local
    // transforms: a moved/rotated/re-shape-d child updates its collider on the
    // next advance() without re-entering the tree (the shape-owner entries kept
    // by _enter_tree remain for API fidelity but are not what the server reads).
    for (const Node* child : get_children()) {
        const CollisionShape* cs = dynamic_cast<const CollisionShape*>(child);
        if (!cs || cs->is_disabled() || cs->get_shape().is_null()) {
            continue;
        }
        ShapeEntry e;
        e.shape = cs->get_shape();
        e.transform = cs->get_transform();
        out.push_back(e);
    }
    return out;
}

} // namespace godot
