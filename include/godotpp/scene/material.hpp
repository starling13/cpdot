#ifndef GODOTPP_MATERIAL_HPP
#define GODOTPP_MATERIAL_HPP

#include "godotpp/scene/resource.hpp"
#include "godotpp/scene/texture.hpp"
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

    // Albedo texture (Godot's StandardMaterial3D 'albedo_texture'): sampled by
    // the renderer and multiplied into the albedo color. This is where an
    // imported MTL map_Kd image lives, so multi-material meshes render each
    // surface with its own texture.
    void set_albedo_texture(const Ref<Texture>& p_texture) { albedo_texture = p_texture; }
    Ref<Texture> get_albedo_texture() const { return albedo_texture; }

    // Metallic factor 0..1 (Godot's 'metallic'): 0 = dielectric, 1 = metal.
    // Metals dim their diffuse term and tint their specular highlight with the
    // albedo; dielectrics keep full diffuse and a whitish highlight.
    void set_metallic(float p_metallic) { metallic = p_metallic; }
    float get_metallic() const { return metallic; }

    // Roughness 0..1 (Godot's 'roughness'): 0 = mirror-smooth, 1 = rough.
    // Controls the sharpness of the specular highlight.
    void set_roughness(float p_roughness) { roughness = p_roughness; }
    float get_roughness() const { return roughness; }

    // Specular intensity 0..1 (Godot's 'metallic_specular'): strength of the highlight.
    void set_metallic_specular(float p_specular) { metallic_specular = p_specular; }
    float get_metallic_specular() const { return metallic_specular; }

    // Emissive color (Godot's 'emission'): self-illumination added on top of the
    // shaded result, so the surface glows regardless of lighting.
    void set_emissive(const Color& p_emissive) { emissive = p_emissive; }
    Color get_emissive() const { return emissive; }

    // Emission energy (Godot's 'emission_energy'): multiplies the emissive color.
    void set_emission_energy(float p_energy) { emission_energy = p_energy; }
    float get_emission_energy() const { return emission_energy; }

    // Whether emission is enabled (Godot's 'emission_enabled').
    void set_emission_enabled(bool p_enabled) { emission_enabled = p_enabled; }
    bool is_emission_enabled() const { return emission_enabled; }

    // Material flags (Godot's 'flags' property). The Flags enum values are bit
    // positions, so set_flag()/get_flag() operate on 1 << flag. Only the flags
    // the renderer understands are wired to the shader; the rest are stored but
    // currently have no effect.
    enum Flags {
        FLAG_UNSHADED = 0,
        FLAG_USE_VERTEX_LIGHTING = 1,
        FLAG_DISABLE_DEPTH_TEST = 2,
        FLAG_ALBEDO_FROM_VERTEX_COLOR = 3,
        FLAG_SRGB_VERTEX_COLOR = 4,
        FLAG_USE_POINT_SIZE = 5,
        FLAG_FIXED_SIZE = 6,
        FLAG_BILLBOARD_KEEP_SCALE = 7,
        FLAG_UV1_USE_TRIPLANAR = 8,
        FLAG_UV2_USE_TRIPLANAR = 9,
        FLAG_AO_ON_UV2 = 11,
        FLAG_EMISSION_ON_UV2 = 12,
        FLAG_USE_ALPHA_SCISSOR = 13,
        FLAG_TRIPLANAR_USE_WORLD = 10,
        FLAG_ALBEDO_TEXTURE_FORCE_SRGB = 14,
        FLAG_DONT_RECEIVE_SHADOWS = 15,
        FLAG_ENSURE_CORRECT_NORMALS = 16,
        FLAG_DISABLE_AMBIENT_LIGHT = 17,
        FLAG_USE_SHADOW_TO_OPACITY = 18,
        FLAG_ALBEDO_TEXTURE_SDF = 19,
        FLAG_MAX = 20
    };

    // Raw flags bitmask (Godot's 'flags').
    void set_flags(int p_flags) { flags = p_flags; }
    int get_flags() const { return flags; }

    // Set/clear a single flag (Godot's set_flag()/get_flag()).
    void set_flag(Flags p_flag, bool p_enable) {
        if (p_enable) flags |= (1 << p_flag);
        else flags &= ~(1 << p_flag);
    }
    bool get_flag(Flags p_flag) const { return (flags & (1 << p_flag)) != 0; }

protected:
    ~Material() override = default;

private:
    Color albedo{1.0f, 1.0f, 1.0f, 1.0f}; // Godot's default white
    Ref<Texture> albedo_texture;
    float metallic{0.0f};
    float roughness{1.0f};
    float metallic_specular{0.5f};
    Color emissive{0.0f, 0.0f, 0.0f, 1.0f}; // unlit (black)
    float emission_energy{1.0f};
    bool emission_enabled{false};
    int flags{0};
};

} // namespace godot

#endif // GODOTPP_MATERIAL_HPP
