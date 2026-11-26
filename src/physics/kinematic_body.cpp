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

// Zero out the locked components of a motion vector (axis_lock and move_lock).
static Vector3 apply_motion_locks(const KinematicBody* p_body, const Vector3& p_v) {
    Vector3 v = p_v;
    for (int i = 0; i < 3; ++i) {
        if (p_body->get_axis_lock(i) || p_body->get_move_lock(i)) {
            if (i == 0) v.x = 0.0f;
            else if (i == 1) v.y = 0.0f;
            else v.z = 0.0f;
        }
    }
    return v;
}

Vector3 KinematicBody::move_and_slide(const Vector3& p_linear_velocity,
                                     const Vector3& p_up, const Vector3& p_slide) {
    (void)p_up;
    (void)p_slide;
    const Vector3 motion = apply_motion_locks(this, p_linear_velocity);

    // The server sweeps the Bullet body against every other body and returns
    // the resolved motion plus surface contacts.
    KinematicMoveResult res = PhysicsServer::get_singleton()->move_kinematic(this, motion);

    // The node is the source of truth for kinematic bodies: apply the resolved
    // motion (the server already moved the Bullet body to match).
    translate(res.applied_motion);
    update_contact_state(res.contacts);
    return get_global_position();
}

Vector3 KinematicBody::move_and_slide_with_snap(const Vector3& p_linear_velocity,
                                                const Vector3& p_snap,
                                                const Vector3& p_up) {
    (void)p_snap; // accepted for API fidelity; no gravity snapping in this engine
    return move_and_slide(p_linear_velocity, p_up);
}

Vector3 KinematicBody::move_and_collide(const Vector3& p_rel_vec,
                                        bool p_infinite_inertia,
                                        bool p_exclude_raycast) {
    (void)p_infinite_inertia;
    (void)p_exclude_raycast;
    const Vector3 motion = apply_motion_locks(this, p_rel_vec);

    KinematicMoveResult res = PhysicsServer::get_singleton()->move_kinematic(this, motion);
    translate(res.applied_motion);
    update_contact_state(res.contacts);
    return get_global_position();
}

// Summarize the contacts of a move into floor/wall/ceiling state. A contact
// normal within 45 degrees of vertical counts as floor (pointing up) or
// ceiling (pointing down); anything else is a wall.
void KinematicBody::update_contact_state(const std::vector<KinematicContact>& p_contacts) {
    contact_count = static_cast<int>(p_contacts.size());
    on_floor_ = false;
    on_wall_ = false;
    on_ceiling_ = false;
    floor_normal_ = Vector3::ZERO;

    const float cos45 = 0.7071f;
    for (const KinematicContact& c : p_contacts) {
        if (c.normal.y > cos45) {
            on_floor_ = true;
            if (c.normal.y > floor_normal_.y) {
                floor_normal_ = c.normal;
            }
        } else if (c.normal.y < -cos45) {
            on_ceiling_ = true;
        } else {
            on_wall_ = true;
        }
    }
}

} // namespace godot
