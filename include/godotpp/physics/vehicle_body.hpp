#ifndef GODOTPP_VEHICLE_BODY_HPP
#define GODOTPP_VEHICLE_BODY_HPP

#include "godotpp/physics/rigid_body.hpp"
#include "godotpp/physics/wheel_setup.hpp"
#include "godotpp/scene/spatial.hpp"

#include <vector>

namespace godot {

// VehicleBody - a dynamic body that simulates a car with wheels (Godot 3.6:
// scene/3d/vehicle_body_3d.h). It extends RigidBody; the node's transform is
// driven by the simulation (do not set it directly). The wheel suspension,
// engine force, braking and steering are computed in _physics_process using
// world-space raycasts against the ground (the standard raycast-vehicle
// approach).
//
// Add wheels with add_wheel() using a WheelSetup resource (which stores the
// wheel's local position and its suspension/wheel parameters). Associate a
// visual node (e.g. a MeshInstance) with each wheel via set_wheel_visual();
// the body updates that node's transform each frame to reflect steering and
// suspension.
//
// Note: the local Godot 3.6 docs only ship the deprecated 2D VehicleWheel, so
// this mirrors the 3D VehicleBody3D surface (brake / engine_force / steering /
// weight + per-wheel management) and is tuned for this engine's Bullet server.
class VehicleBody : public RigidBody {
public:
    VehicleBody();
    virtual ~VehicleBody() = default;

    String get_class_name() const override { return "VehicleBody"; }

    // Godot 3.6 properties.
    // Braking force applied to the vehicle (only while wheels are in contact).
    float get_brake() const { return brake; }
    void set_brake(float p_brake) { brake = p_brake; }
    // Engine force applied to the traction wheels (negative = reverse).
    float get_engine_force() const { return engine_force; }
    void set_engine_force(float p_engine_force) { engine_force = p_engine_force; }
    // Steering angle (radians); turns the vehicle when it is moving.
    float get_steering() const { return steering; }
    void set_steering(float p_steering) { steering = p_steering; }
    // Weight (N); mirrors Godot's default of 392.0 for a 40 kg body.
    float get_weight() const { return weight; }
    void set_weight(float p_weight) { weight = p_weight; }

    // Wheel management.
    void add_wheel(WheelSetup* p_wheel);
    void remove_wheel(WheelSetup* p_wheel);
    WheelSetup* get_wheel(int p_index) const;
    int get_wheel_count() const;

    // Per-wheel overrides (replace the body-level engine_force / brake / steering).
    void set_wheel_brake(int p_wheel, float p_brake);
    void set_wheel_motor(int p_wheel, float p_motor);
    void set_wheel_steer(int p_wheel, float p_steer);
    float get_wheel_brake(int p_wheel) const;
    float get_wheel_motor(int p_wheel) const;
    float get_wheel_steer(int p_wheel) const;

    // Associate a visual node (e.g. a MeshInstance) with a wheel; the body
    // updates its transform each frame to reflect steering and suspension.
    void set_wheel_visual(int p_wheel, Spatial* p_visual);
    Spatial* get_wheel_visual(int p_wheel) const;

    // Physics callbacks.
    void _physics_process(float p_delta) override;
    void _process(float p_delta) override;

protected:
    float brake{0.0f};
    float engine_force{0.0f};
    float steering{0.0f};
    float weight{392.0f};

    std::vector<Ref<WheelSetup>> wheels;
    std::vector<float> wheel_brakes;
    std::vector<float> wheel_motors;
    std::vector<float> wheel_steers;
    std::vector<bool> wheel_motor_set; // true if set_wheel_motor() overrode the body's engine_force
    std::vector<Spatial*> wheel_visuals;

    // Per-wheel runtime state (filled in _physics_process, read in _process).
    struct WheelState {
        bool in_contact{false};
        bool initialized{false};          // suspension_length measured at least once
        float suspension_length{0.0f};    // distance from hub to ground
        float wheel_angular_velocity{0.0f}; // rad/s, for visual spin
    };
    std::vector<WheelState> wheel_states;

    // Tunable simulation constants.
    static constexpr float k_raycast_length = 2.0f;    // how far to raycast down
    static constexpr float k_steer_torque_factor = 15.0f; // steering responsiveness
    static constexpr float k_brake_factor = 1.0f;      // brake force scale
    // Lateral grip: opposes the velocity component perpendicular to the forward
    // direction so the car doesn't slide sideways when steering (the body is off
    // the ground, so there is no contact friction to provide this).
    static constexpr float k_lateral_friction = 1000.0f;
};

} // namespace godot

#endif // GODOTPP_VEHICLE_BODY_HPP
