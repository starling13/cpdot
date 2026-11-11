#include "godotpp/physics/rigid_body.hpp"
#include "godotpp/physics/physics_server.hpp"

namespace godot {

RigidBody::RigidBody() {
}

void RigidBody::set_mode(Mode p_mode) {
    mode = p_mode; // the server picks the change up on its next advance()
}

void RigidBody::set_shape(const Ref<Shape>& p_shape) {
    shape = p_shape; // the server picks the change up on its next advance()
}

void RigidBody::_enter_tree() {
    Node::_enter_tree();
    PhysicsServer::get_singleton()->register_body(this);
}

void RigidBody::_exit_tree() {
    PhysicsServer::get_singleton()->unregister_body(this);
    Node::_exit_tree();
}

} // namespace godot
