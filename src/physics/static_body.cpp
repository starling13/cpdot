#include "godotpp/physics/static_body.hpp"

namespace godot {

// StaticBody - no extra logic: it is a non-dynamic PhysicsBody. The server
// treats it as a zero-mass body that the node drives (set_position / rotate_*
// are the source of truth), exactly like Godot's StaticBody.
// (The class is a marker; all behaviour lives in the shared PhysicsBody base
// and the PhysicsServer.)

} // namespace godot
