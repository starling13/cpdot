#ifndef GODOTPP_MATERIAL_HPP
#define GODOTPP_MATERIAL_HPP

#include "godotpp/scene/resource.hpp"
#include "godotpp/core/color.hpp"

namespace godot {

// Material - base class for all materials (Godot: scene/resources/material.h)
// Simplified to a single albedo color; the renderer uses it as surface tint.
class Material : public Resource {
public:
    Material() = default;

    String get_class_name() const override { return "Material"; }

    // Surface base color (Godot's 'albedo_color')
    void set_albedo(const Color& p_albedo) { albedo = p_albedo; }
    Color get_albedo() const { return albedo; }

protected:
    ~Material() override = default;

private:
    Color albedo{0.5f, 0.5f, 0.5f, 1.0f}; // Godot's default gray
};

} // namespace godot

#endif // GODOTPP_MATERIAL_HPP
