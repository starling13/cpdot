#ifndef GODOTPP_KINEMATIC_BODY_HPP
#define GODOTPP_KINEMATIC_BODY_HPP

#include "godotpp/physics/physics_body.hpp"
#include "godotpp/physics/physics_server.hpp"

namespace godot {

// KinematicBody - a special body meant to be user-controlled (Godot 3.x:
// scene/3d/kinematic_body.h). It is not affected by physics at all; to other
// bodies it behaves like a static body. The node's transform is the source of
// truth (the server copies it into the Bullet body each step).
//
// move_and_slide() resolves collisions against every other body in the world
// (sweep + slide, via PhysicsServer::move_kinematic) and returns the resulting
// global position. The contact state from the last move drives is_on_floor /
// is_on_wall / is_on_ceiling / get_floor_normal - like Godot, these report the
// outcome of the most recent movement, not a fresh world probe.
class KinematicBody : public PhysicsBody {
public:
    KinematicBody() = default;
    virtual ~KinematicBody() = default;

    String get_class_name() const override { return "KinematicBody"; }

    // Motion axis locks (Godot: axis_lock_x/y/z, move_lock_x/y/z).
    void set_axis_lock(int p_axis, bool p_lock);
    bool get_axis_lock(int p_axis) const;
    void set_move_lock(int p_axis, bool p_lock);
    bool get_move_lock(int p_axis) const;

    // Collision safe margin (Godot: collision/safe_margin, default 0.001).
    float get_collision_safe_margin() const { return collision_safe_margin; }
    void set_collision_safe_margin(float p_margin) { collision_safe_margin = p_margin; }

    // Move the node by p_linear_velocity (world units), resolving collisions
    // against every other body in the world; returns the new global position.
    // Locked axes contribute zero motion. The node is the source of truth for
    // kinematic bodies, so the resolved motion is applied to it directly.
    Vector3 move_and_slide(const Vector3& p_linear_velocity,
                           const Vector3& p_up = Vector3(0.0f, 0.0f, 0.0f),
                           const Vector3& p_slide = Vector3(0.0f, 0.0f, 0.0f));
    // Same as move_and_slide; the snap vector is accepted for API fidelity but
    // not used (no gravity-driven snapping in this engine).
    Vector3 move_and_slide_with_snap(const Vector3& p_linear_velocity,
                                     const Vector3& p_snap,
                                     const Vector3& p_up = Vector3(0.0f, 0.0f, 0.0f));
    // Single collision-resolved move (no extra slide iterations beyond what the
    // server performs); returns the new global position.
    Vector3 move_and_collide(const Vector3& p_rel_vec,
                             bool p_infinite_inertia = true,
                             bool p_exclude_raycast = false);

    // Contact state from the last move_and_slide (Godot keeps this on the body).
    int get_contact_count() const { return contact_count; }
    bool is_on_floor() const { return on_floor_; }
    bool is_on_wall() const { return on_wall_; }
    bool is_on_ceiling() const { return on_ceiling_; }
    Vector3 get_floor_normal() const { return floor_normal_; }
    Vector3 get_floor_velocity() const { return Vector3::ZERO; }

protected:
    bool axis_lock[3]{false, false, false};
    bool move_lock[3]{false, false, false};
    float collision_safe_margin{0.001f};

    // Contact state filled by the last move_and_slide.
    int contact_count{0};
    bool on_floor_{false};
    bool on_wall_{false};
    bool on_ceiling_{false};
    Vector3 floor_normal_{Vector3::ZERO};

private:
    void update_contact_state(const std::vector<KinematicContact>& p_contacts);
};

} // namespace godot

#endif // GODOTPP_KINEMATIC_BODY_HPP
