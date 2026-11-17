#include "godotpp/physics/kinematic_body.hpp"
#include "godotpp/physics/physics_server.hpp"

namespace godot {

void KinematicBody::set_axis_lock(int p_axis, bool p_lock) {
    if (p_axis >= 0 && p_axis < 3) axis_lock[p_axis] = p_lock;
}
bool KinematicBody::get_axis_lock(int p_axis) const {
    return (p_axis >= 0 && p_axis < 3) ? axis_lock[p_axis] : false;
}
void KinematicBody::set_move_lock(int p_axis, bool p_lock) {
    if (p_axis >= 0 && p_axis < 3) move_lock[p_axis] = p_lock;
}
bool KinematicBody::get_move_lock(int p_axis) const {
    return (p_axis >= 0 && p_axis < 3) ? move_lock[p_axis] : false;
}

// Translate the node by p_linear_velocity in world units and return the new
// global position. Kinematic bodies are node-driven, so this is a plain
// transform update; the server copies the node transform into the Bullet body
// on the next advance().
Vector3 KinematicBody::move_and_slide(const Vector3& p_linear_velocity,
                                     const Vector3& p_up, const Vector3& p_slide) {
    (void)p_up;
    (void)p_slide;
    translate(p_linear_velocity);
    return get_global_position();
}

Vector3 KinematicBody::move_and_slide_with_snap(const Vector3& p_linear_velocity,
                                                const Vector3& p_snap,
                                                const Vector3& p_up) {
    (void)p_snap;
    (void)p_up;
    return move_and_slide(p_linear_velocity);
}

Vector3 KinematicBody::move_and_collide(const Vector3& p_rel_vec,
                                        bool p_infinite_inertia,
                                        bool p_exclude_raycast) {
    (void)p_infinite_inertia;
    (void)p_exclude_raycast;
    translate(p_rel_vec);
    return get_global_position();
}

// Simplified contact queries: raycast a short segment from the body origin in
// the -Y, +Y, and horizontal directions and see if we hit something.
static inline bool kinematic_ray_hit(const Vector3& p_origin, const Vector3& p_dir,
                                    int p_mask, const PhysicsBody* p_body) {
    PhysicsServer* server = PhysicsServer::get_singleton();
    if (!server) {
        return false;
    }
    const float len = 0.02f;
    RaycastResult res = server->raycast(p_origin, p_origin + p_dir * len, p_mask, p_body);
    return res.hit;
}

bool KinematicBody::is_on_floor() const {
    return kinematic_ray_hit(get_global_position(), Vector3(0, -1, 0), 0xFFFFFFFF, this);
}

bool KinematicBody::is_on_ceiling() const {
    return kinematic_ray_hit(get_global_position(), Vector3(0, 1, 0), 0xFFFFFFFF, this);
}

bool KinematicBody::is_on_wall() const {
    const Vector3 gp = get_global_position();
    // Probe the four horizontal directions.
    bool hit = false;
    const Vector3 dirs[4] = {
        Vector3(1, 0, 0), Vector3(-1, 0, 0), Vector3(0, 0, 1), Vector3(0, 0, -1),
    };
    for (int i = 0; i < 4 && !hit; ++i) {
        hit = kinematic_ray_hit(gp, dirs[i], 0xFFFFFFFF, this);
    }
    return hit;
}

Vector3 KinematicBody::get_floor_normal() const {
    // A simple approximation: if we're on the floor, the normal is +Y.
    if (is_on_floor()) {
        return Vector3(0, 1, 0);
    }
    return Vector3::ZERO;
}

} // namespace godot
