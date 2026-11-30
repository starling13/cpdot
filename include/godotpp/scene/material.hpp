#ifndef GODOTPP_MATERIAL_HPP
#define GODOTPP_MATERIAL_HPP

#include "godotpp/scene/resource.hpp"
#include "godotpp/core/color.hpp"

namespace godot {

// Material - base class for all materials (Godot: scene/resources/material.h).
// A simplified StandardMaterial3D: an albedo color plus metallic / roughness /
// specular / emissive factors that the renderer's shader uses for shading.
class Material : public Resource {
public:
    Material() = default;

    String get_class_name() const override { return "Material"; }

    // Surface base color (Godot's 'albedo_color')
    void set_albedo(const Color& p_albedo) { albedo = p_albedo; }
    Color get_albedo() const { return albedo; }

    // Metallic factor 0..1 (Godot's 'metallic'): 0 = dielectric, 1 = metal.
    // Metals dim their diffuse term and tint their specular highlight with the
    // albedo; dielectrics keep full diffuse and a whitish highlight.
    void set_metallic(float p_metallic) { metallic = p_metallic; }
    float get_metallic() const { return metallic; }

    // Roughness 0..1 (Godot's 'roughness'): 0 = mirror-smooth, 1 = rough.
    // Controls the sharpness of the specular highlight.
    void set_roughness(float p_roughness) { roughness = p_roughness; }
    float get_roughness() const { return roughness; }

    // Specular intensity 0..1 (Godot's 'specular'): strength of the highlight.
    void set_specular(float p_specular) { specular = p_specular; }
    float get_specular() const { return specular; }

    // Emissive color (Godot's 'emissive_color'): self-illumination added on top
    // of the shaded result, so the surface glows regardless of lighting.
    void set_emissive(const Color& p_emissive) { emissive = p_emissive; }
    Color get_emissive() const { return emissive; }

protected:
    ~Material() override = default;

private:
    Color albedo{0.5f, 0.5f, 0.5f, 1.0f}; // Godot's default gray
    float metallic{0.0f};
    float roughness{1.0f};
    float specular{0.5f};
    Color emissive{0.0f, 0.0f, 0.0f, 1.0f}; // unlit (black)
};

} // namespace godot

#endif // GODOTPP_MATERIAL_HPP
