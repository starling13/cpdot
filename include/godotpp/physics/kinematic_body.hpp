#ifndef GODOTPP_KINEMATIC_BODY_HPP
#define GODOTPP_KINEMATIC_BODY_HPP

#include "godotpp/physics/physics_body.hpp"

namespace godot {

// KinematicBody - a special body meant to be user-controlled (Godot 3.x:
// scene/3d/kinematic_body.h). It is not affected by physics at all; to other
// bodies it behaves like a static body. The node's transform is the source of
// truth (the server copies it into the Bullet body each step).
//
// Movement helpers (move_and_slide, move_and_collide) translate the node and
// return the resulting global position; is_on_floor / is_on_wall / is_on_ceiling
// query the world via a raycast from the body.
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

    // Translate the node by p_linear_velocity (in world units) and return the
    // new global position. The node is the source of truth for kinematic bodies,
    // so this is a plain transform update (no full collision response).
    Vector3 move_and_slide(const Vector3& p_linear_velocity,
                           const Vector3& p_up = Vector3(0.0f, 0.0f, 0.0f),
                           const Vector3& p_slide = Vector3(0.0f, 0.0f, 0.0f));
    Vector3 move_and_slide_with_snap(const Vector3& p_linear_velocity,
                                     const Vector3& p_snap,
                                     const Vector3& p_up = Vector3(0.0f, 0.0f, 0.0f));
    Vector3 move_and_collide(const Vector3& p_rel_vec,
                             bool p_infinite_inertia = true,
                             bool p_exclude_raycast = false);

    // Simplified contact queries via world raycasts from the body origin.
    bool is_on_floor() const;
    bool is_on_wall() const;
    bool is_on_ceiling() const;
    Vector3 get_floor_normal() const;
    Vector3 get_floor_velocity() const { return Vector3::ZERO; }

protected:
    bool axis_lock[3]{false, false, false};
    bool move_lock[3]{false, false, false};
    float collision_safe_margin{0.001f};
};

} // namespace godot

#endif // GODOTPP_KINEMATIC_BODY_HPP
