#include "godotpp/physics/vehicle_body.hpp"
#include "godotpp/physics/physics_server.hpp"

#include <cmath>

namespace godot {

VehicleBody::VehicleBody() {
    set_process(true);
    set_physics_process(true);
}

void VehicleBody::add_wheel(WheelSetup* p_wheel) {
    if (!p_wheel) {
        return;
    }
    wheels.push_back(Ref<WheelSetup>(p_wheel));
    // Per-wheel overrides default to the body-level values, so the demo can
    // either set body.engine_force (and mark traction wheels) or override per
    // wheel with set_wheel_motor().
    wheel_brakes.push_back(brake);
    wheel_motors.push_back(engine_force);
    wheel_steers.push_back(steering);
    wheel_motor_set.push_back(false);
    wheel_visuals.push_back(nullptr);
    wheel_states.push_back(WheelState());
}

void VehicleBody::remove_wheel(WheelSetup* p_wheel) {
    for (size_t i = 0; i < wheels.size(); ++i) {
        if (wheels[i].get_ptr() == p_wheel) {
            wheels.erase(wheels.begin() + i);
            wheel_brakes.erase(wheel_brakes.begin() + i);
            wheel_motors.erase(wheel_motors.begin() + i);
            wheel_steers.erase(wheel_steers.begin() + i);
            wheel_motor_set.erase(wheel_motor_set.begin() + i);
            wheel_visuals.erase(wheel_visuals.begin() + i);
            wheel_states.erase(wheel_states.begin() + i);
            break;
        }
    }
}

WheelSetup* VehicleBody::get_wheel(int p_index) const {
    if (p_index < 0 || p_index >= static_cast<int>(wheels.size())) {
        return nullptr;
    }
    return wheels[p_index].get_ptr();
}

int VehicleBody::get_wheel_count() const { return static_cast<int>(wheels.size()); }

void VehicleBody::set_wheel_brake(int p_wheel, float p_brake) {
    if (p_wheel >= 0 && p_wheel < static_cast<int>(wheel_brakes.size())) {
        wheel_brakes[p_wheel] = p_brake;
    }
}

void VehicleBody::set_wheel_motor(int p_wheel, float p_motor) {
    if (p_wheel >= 0 && p_wheel < static_cast<int>(wheel_motors.size())) {
        wheel_motors[p_wheel] = p_motor;
        wheel_motor_set[p_wheel] = true;
    }
}

void VehicleBody::set_wheel_steer(int p_wheel, float p_steer) {
    if (p_wheel >= 0 && p_wheel < static_cast<int>(wheel_steers.size())) {
        wheel_steers[p_wheel] = p_steer;
    }
}

float VehicleBody::get_wheel_brake(int p_wheel) const {
    if (p_wheel >= 0 && p_wheel < static_cast<int>(wheel_brakes.size())) {
        return wheel_brakes[p_wheel];
    }
    return 0.0f;
}

float VehicleBody::get_wheel_motor(int p_wheel) const {
    if (p_wheel >= 0 && p_wheel < static_cast<int>(wheel_motors.size())) {
        return wheel_motors[p_wheel];
    }
    return 0.0f;
}

float VehicleBody::get_wheel_steer(int p_wheel) const {
    if (p_wheel >= 0 && p_wheel < static_cast<int>(wheel_steers.size())) {
        return wheel_steers[p_wheel];
    }
    return 0.0f;
}

void VehicleBody::set_wheel_visual(int p_wheel, Spatial* p_visual) {
    if (p_wheel >= 0 && p_wheel < static_cast<int>(wheel_visuals.size())) {
        wheel_visuals[p_wheel] = p_visual;
    }
}

Spatial* VehicleBody::get_wheel_visual(int p_wheel) const {
    if (p_wheel >= 0 && p_wheel < static_cast<int>(wheel_visuals.size())) {
        return wheel_visuals[p_wheel];
    }
    return nullptr;
}

void VehicleBody::_physics_process(float p_delta) {
    if (wheels.empty()) {
        return;
    }
    PhysicsServer* server = PhysicsServer::get_singleton();
    if (!server) {
        return;
    }

    const Transform3D gt = get_global_transform();
    const Vector3 up = Vector3::AXIS_Y;
    // Forward is the body's local -Z axis (Godot convention).
    const Vector3 forward = gt.basis * Vector3(0.0f, 0.0f, -1.0f);
    const Vector3 velocity = get_velocity();
    const float forward_speed = velocity.dot(forward);

    // Suspension: raycast each wheel down to the ground and apply a spring +
    // damper force along the ground normal. The spring pushes up when the
    // suspension is compressed (ground closer than the rest length); the
    // damper opposes the rate of change of the suspension length.
    for (size_t i = 0; i < wheels.size(); ++i) {
        WheelSetup* ws = wheels[i].get_ptr();
        if (!ws) {
            continue;
        }
        WheelState& st = wheel_states[i];

        const Vector3 hub = gt * ws->get_position();
        const Vector3 ray_origin = hub;
        const Vector3 ray_end = hub - up * k_raycast_length;
        const RaycastResult hit = server->raycast(ray_origin, ray_end, 0xFFFFFFFF, this);

        if (hit.hit) {
            const float ground_dist = (ray_origin - hit.position).length();
            const float rest = ws->get_suspension_rest_length();
            const float compression = rest - ground_dist; // > 0 when compressed
            const float spring_force = ws->get_suspension_stiffness() * compression;

            // Damping: -c * dL/dt opposes the suspension motion (pushes up while
            // compressing, resists while extending). It is only computed once the
            // suspension length has been measured at least once, otherwise the
            // first step would compute a huge dL/dt from the uninitialized length.
            float damp_force = 0.0f;
            if (st.initialized && p_delta > 1e-5f) {
                const float dLdt = (st.suspension_length - ground_dist) / p_delta;
                damp_force = ws->get_suspension_damping() * dLdt;
            }

            // damp_force is already -c * dL/dt (upward while compressing,
            // downward while extending), so it is added to the spring force.
            const float total_force = spring_force + damp_force;
            if (total_force > 0.0f) {
                server->apply_force(this, hit.normal * total_force);
            }

            st.in_contact = true;
            st.suspension_length = ground_dist;
            st.initialized = true;
        } else {
            st.in_contact = false;
        }
    }

    // Engine force: sum of the traction wheels' motors, applied forward (only
    // while at least one traction wheel is in contact). A wheel without an
    // explicit per-wheel override uses the body-level engine_force.
    float total_motor = 0.0f;
    bool any_traction_contact = false;
    for (size_t i = 0; i < wheels.size(); ++i) {
        WheelSetup* ws = wheels[i].get_ptr();
        if (ws && ws->is_used_as_traction() && wheel_states[i].in_contact) {
            const float motor = wheel_motor_set[i] ? wheel_motors[i] : engine_force;
            total_motor += motor;
            any_traction_contact = true;
        }
    }
    if (any_traction_contact && total_motor != 0.0f) {
        server->apply_force(this, forward * total_motor);
    }

    // Braking: a force opposing the velocity (only while any wheel is in
    // contact).
    bool any_contact = false;
    for (size_t i = 0; i < wheels.size(); ++i) {
        if (wheel_states[i].in_contact) {
            any_contact = true;
            break;
        }
    }
    if (any_contact && brake > 0.0f && velocity.length() > 1e-4f) {
        const Vector3 brake_force = -velocity.normalized() * (brake * k_brake_factor);
        server->apply_force(this, brake_force);
    }

    // Lateral grip: oppose the velocity component perpendicular to the forward
    // direction. The body is off the ground (no contact friction), so without
    // this the car would slide sideways when steering, like on ice. This does
    // not affect the longitudinal (forward) motion.
    const Vector3 lateral_vel = velocity - forward * forward_speed;
    if (lateral_vel.length() > 1e-4f) {
        server->apply_force(this, -lateral_vel * k_lateral_friction);
    }

    // Steering: a yaw torque proportional to the steering angle and the forward
    // speed (the car only turns when it is moving).
    if (std::abs(forward_speed) > 1e-4f && std::abs(steering) > 1e-4f) {
        const float yaw_torque = steering * forward_speed * k_steer_torque_factor;
        server->apply_torque(this, Vector3(0.0f, yaw_torque, 0.0f));
    }
}

void VehicleBody::_process(float p_delta) {
    (void)p_delta;
    // Update the wheel visual transforms: position at the hub, rotation by the
    // steering angle (front wheels turn, rear wheels stay straight).
    for (size_t i = 0; i < wheels.size(); ++i) {
        Spatial* visual = wheel_visuals[i];
        if (!visual) {
            continue;
        }
        WheelSetup* ws = wheels[i].get_ptr();
        if (!ws) {
            continue;
        }
        const float steer = ws->is_used_as_steering() ? wheel_steers[i] : 0.0f;
        visual->set_position(ws->get_position());
        visual->set_rotation(Vector3(0.0f, steer, 0.0f));
    }
}

} // namespace godot
