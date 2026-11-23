#ifndef GODOTPP_LIGHT_HPP
#define GODOTPP_LIGHT_HPP

#include "godotpp/scene/spatial.hpp"
#include "godotpp/core/color.hpp"
#include "godotpp/core/math.hpp"

namespace godot {

// LightInfo - a lightweight, renderer-oriented description of one light.
// The scene side (Light and its subclasses) converts itself into this; the
// renderer stores the array and feeds it to the fragment shader.
struct LightInfo {
    int type{0};            // 0 = directional, 1 = omni, 2 = spotlight
    Vector3 position{};     // world-space origin (omni/spot only)
    Vector3 direction{};    // world-space: directional = direction TOWARD the light
                            // (the shading "L" vector); spotlight = cone axis
    Color color{};          // light_color * light_energy
    float range{0.0f};      // omni/spot range in world units (0 = infinite)
    float cos_angle{1.0f};  // spotlight cos(half-angle); 1.0 = no cone
};

// Light - abstract base class for all light nodes (Godot 3.x:
// scene/3d/light.h). Inherits from Spatial so a light has a world position and
// a direction (its local -Z axis). It carries the common light parameters and
// provides a world-space emit direction. Concrete lights (DirectionalLight,
// OmniLight, Spotlight) override to_light_info() to fill in their type and
// range/angle.
class Light : public Spatial {
public:
    Light() = default;
    virtual ~Light() = default;

    String get_class_name() const override { return "Light"; }

    // World-space direction the light emits along (local -Z transformed to
    // world). For directional lights this is the direction light travels; the
    // shading "toward the light" vector is its negation.
    Vector3 get_world_emit_direction() const {
        Transform3D gt = get_global_transform();
        // Local -Z axis transformed to world space.
        return -(gt.basis * Vector3::AXIS_Z);
    }

    // World-space origin.
    Vector3 get_world_position() const { return get_global_position(); }

    // Convert this light into a renderer LightInfo (type + parameters).
    virtual LightInfo to_light_info() const = 0;

protected:
    // Common light parameters (Godot defaults).
    bool editor_only{false};
    int light_bake_mode{0}; // 0 disabled, 1 bake, 2 dynamic
    Color light_color{1.0f, 1.0f, 1.0f, 1.0f};
    int light_cull_mask{static_cast<int>(0xFFFFFFFF)};
    float light_energy{1.0f};
    float light_indirect_energy{1.0f};
    bool light_negative{false};
    float light_size{0.0f};
    float light_specular{0.5f};
    float shadow_bias{0.15f};
    Color shadow_color{0.0f, 0.0f, 0.0f, 1.0f};
    float shadow_contact{0.0f};
    bool shadow_enabled{false};
    bool shadow_reverse_cull_face{false};

    // Accessors for the common parameters.
public:
    Color get_light_color() const { return light_color; }
    void set_light_color(const Color& p_color) { light_color = p_color; }
    float get_light_energy() const { return light_energy; }
    void set_light_energy(float p_energy) { light_energy = p_energy; }
    int get_light_bake_mode() const { return light_bake_mode; }
    void set_light_bake_mode(int p_mode) { light_bake_mode = p_mode; }
    int get_light_cull_mask() const { return light_cull_mask; }
    void set_light_cull_mask(int p_mask) { light_cull_mask = p_mask; }
    float get_light_size() const { return light_size; }
    void set_light_size(float p_size) { light_size = p_size; }
    float get_light_specular() const { return light_specular; }
    void set_light_specular(float p_specular) { light_specular = p_specular; }
    bool is_shadow_enabled() const { return shadow_enabled; }
    void set_shadow_enabled(bool p_enabled) { shadow_enabled = p_enabled; }
    float get_shadow_bias() const { return shadow_bias; }
    void set_shadow_bias(float p_bias) { shadow_bias = p_bias; }
    Color get_shadow_color() const { return shadow_color; }
    void set_shadow_color(const Color& p_color) { shadow_color = p_color; }
};

// DirectionalLight - an infinite parallel-ray light (sun/moon). (Godot 3.x:
// scene/3d/directional_light.h). The world-space origin is ignored; only the
// direction (basis) matters.
class DirectionalLight : public Light {
public:
    DirectionalLight() = default;
    virtual ~DirectionalLight() = default;

    String get_class_name() const override { return "DirectionalLight"; }

    LightInfo to_light_info() const override {
        LightInfo info;
        info.type = 0; // directional
        info.color = light_color * light_energy;
        // Direction toward the light = opposite of the emit direction.
        info.direction = -get_world_emit_direction();
        info.range = 0.0f;
        info.cos_angle = 1.0f;
        return info;
    }
};

// OmniLight - an omnidirectional point light with distance attenuation.
// (Godot 3.x: scene/3d/omni_light.h).
class OmniLight : public Light {
public:
    OmniLight() = default;
    virtual ~OmniLight() = default;

    String get_class_name() const override { return "OmniLight"; }

    // Distance attenuation exponent (Godot default 1.0).
    float get_omni_attenuation() const { return omni_attenuation; }
    void set_omni_attenuation(float p_attenuation) { omni_attenuation = p_attenuation; }
    // Light range in world units (Godot default 5.0).
    float get_omni_range() const { return omni_range; }
    void set_omni_range(float p_range) { omni_range = p_range; }

    LightInfo to_light_info() const override {
        LightInfo info;
        info.type = 1; // omni
        info.position = get_world_position();
        info.color = light_color * light_energy;
        info.range = omni_range;
        info.cos_angle = 1.0f;
        return info;
    }

protected:
    float omni_attenuation{1.0f};
    float omni_range{5.0f};
};

// Spotlight - a cone-shaped light. (Godot 3.x: scene/3d/spotlight.h).
class Spotlight : public Light {
public:
    Spotlight() = default;
    virtual ~Spotlight() = default;

    String get_class_name() const override { return "Spotlight"; }

    // Cone half-angle in degrees (Godot default 45.0).
    float get_spot_angle() const { return spot_angle; }
    void set_spot_angle(float p_angle) { spot_angle = p_angle; }
    // Cone edge attenuation (Godot default 1.0).
    float get_spot_angle_attenuation() const { return spot_angle_attenuation; }
    void set_spot_angle_attenuation(float p_value) { spot_angle_attenuation = p_value; }
    // Distance attenuation exponent (Godot default 1.0).
    float get_spot_attenuation() const { return spot_attenuation; }
    void set_spot_attenuation(float p_value) { spot_attenuation = p_value; }
    // Light range in world units (Godot default 5.0).
    float get_spot_range() const { return spot_range; }
    void set_spot_range(float p_range) { spot_range = p_range; }

    LightInfo to_light_info() const override {
        LightInfo info;
        info.type = 2; // spotlight
        info.position = get_world_position();
        info.direction = get_world_emit_direction(); // cone axis
        info.color = light_color * light_energy;
        info.range = spot_range;
        info.cos_angle = std::cos(spot_angle * DEG_TO_RAD * 0.5f);
        return info;
    }

protected:
    float spot_angle{45.0f};
    float spot_angle_attenuation{1.0f};
    float spot_attenuation{1.0f};
    float spot_range{5.0f};
};

} // namespace godot

#endif // GODOTPP_LIGHT_HPP
