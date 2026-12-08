#ifndef GODOTPP_WHEEL_SETUP_HPP
#define GODOTPP_WHEEL_SETUP_HPP

#include "godotpp/scene/resource.hpp"
#include "godotpp/core/math.hpp"
#include "godotpp/core/color.hpp"

namespace godot {

// WheelSetup - the per-wheel configuration of a VehicleBody (Godot 3.6:
// scene/3d/wheel_setup.h). A WheelSetup is a Resource, so a single setup can be
// shared by several wheels. The wheel's local position (offset from the
// VehicleBody origin) is stored here; the VehicleBody uses it to raycast the
// ground and to place the wheel's visual node.
//
// Note: the local Godot 3.6 docs only ship the deprecated 2D VehicleWheel;
// this mirrors the 3D WheelSetup surface (suspension + wheel parameters) with
// use_as_traction / use_as_steering convenience flags so the demo can mark
// which wheels drive and which steer.
class WheelSetup : public Resource {
public:
    WheelSetup() = default;
    ~WheelSetup() override = default;

    String get_class_name() const override { return "WheelSetup"; }

    // Local position of the wheel relative to the VehicleBody origin.
    void set_position(const Vector3& p_position) { position = p_position; }
    const Vector3& get_position() const { return position; }

    // Suspension spring (Godot 3.6 defaults).
    // Stiffness: how strongly the spring resists compression/extension.
    void set_suspension_stiffness(float p_value) { suspension_stiffness = p_value; }
    float get_suspension_stiffness() const { return suspension_stiffness; }
    // Damping of the spring (0 = no damping, keeps bouncing; ~0.3-0.5 for a car).
    void set_suspension_damping(float p_value) { suspension_damping = p_value; }
    float get_suspension_damping() const { return suspension_damping; }
    // Rest length of the suspension (distance from the wheel hub to the body).
    void set_suspension_rest_length(float p_value) { suspension_rest_length = p_value; }
    float get_suspension_rest_length() const { return suspension_rest_length; }
    // Preload: the force the spring applies at rest length (pre-compresses it).
    void set_suspension_preload(float p_value) { suspension_preload = p_value; }
    float get_suspension_preload() const { return suspension_preload; }
    // Extra damping applied while the spring is compressed.
    void set_suspension_compression(float p_value) { suspension_compression = p_value; }
    float get_suspension_compression() const { return suspension_compression; }
    // Extra damping applied while the spring is relaxing.
    void set_suspension_decompression(float p_value) { suspension_decompression = p_value; }
    float get_suspension_decompression() const { return suspension_decompression; }

    // Wheel geometry (Godot 3.6 defaults).
    // Wheel radius.
    void set_wheel_radius(float p_value) { wheel_radius = p_value; }
    float get_wheel_radius() const { return wheel_radius; }
    // Wheel width (visual / friction contact width).
    void set_wheel_width(float p_value) { wheel_width = p_value; }
    float get_wheel_width() const { return wheel_width; }
    // Wheel grip (combined with the surface friction). 0 = no grip.
    void set_wheel_friction(float p_value) { wheel_friction = p_value; }
    float get_wheel_friction() const { return wheel_friction; }
    // Wheel color (used for the visual mesh when the demo builds one).
    void set_wheel_color(const Color& p_color) { wheel_color = p_color; }
    Color get_wheel_color() const { return wheel_color; }

    // Whether this wheel transfers engine force to the ground (drives).
    void set_use_as_traction(bool p_value) { use_as_traction = p_value; }
    bool is_used_as_traction() const { return use_as_traction; }
    // Whether this wheel turns when the vehicle steers.
    void set_use_as_steering(bool p_value) { use_as_steering = p_value; }
    bool is_used_as_steering() const { return use_as_steering; }

protected:
    Vector3 position{Vector3::ZERO};

    float suspension_stiffness{5.88f};
    float suspension_damping{0.83f};
    float suspension_rest_length{0.15f};
    float suspension_preload{0.0f};
    float suspension_compression{0.0f};
    float suspension_decompression{0.0f};

    float wheel_radius{0.5f};
    float wheel_width{0.2f};
    float wheel_friction{1.0f};
    Color wheel_color{Color(1.0f, 1.0f, 1.0f, 1.0f)};

    bool use_as_traction{false};
    bool use_as_steering{false};
};

} // namespace godot

#endif // GODOTPP_WHEEL_SETUP_HPP
