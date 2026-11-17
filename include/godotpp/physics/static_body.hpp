#ifndef GODOTPP_STATIC_BODY_HPP
#define GODOTPP_STATIC_BODY_HPP

#include "godotpp/physics/physics_body.hpp"

namespace godot {

// StaticBody - a simple body that doesn't move under physics simulation (Godot
// 3.x: scene/3d/static_body.h). Useful for floors and walls. It is never
// simulated (is_dynamic() == false) but still participates in collision as a
// solid object.
//
// Godot properties: constant_linear_velocity / constant_angular_velocity set
// the body's velocity each physics step (applied by the server), plus the
// inherited friction / bounce.
class StaticBody : public PhysicsBody {
public:
    StaticBody() = default;
    virtual ~StaticBody() = default;

    String get_class_name() const override { return "StaticBody"; }

    // The body's linear velocity set each physics step (Godot default 0).
    void set_constant_linear_velocity(const Vector3& p_velocity) {
        constant_linear_velocity = p_velocity;
    }
    Vector3 get_constant_linear_velocity() const { return constant_linear_velocity; }

    // The body's angular velocity set each physics step (Godot default 0).
    void set_constant_angular_velocity(const Vector3& p_velocity) {
        constant_angular_velocity = p_velocity;
    }
    Vector3 get_constant_angular_velocity() const { return constant_angular_velocity; }

protected:
    Vector3 constant_linear_velocity{Vector3::ZERO};
    Vector3 constant_angular_velocity{Vector3::ZERO};
};

} // namespace godot

#endif // GODOTPP_STATIC_BODY_HPP
