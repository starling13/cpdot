#ifndef GODOTPP_MESH_INSTANCE_HPP
#define GODOTPP_MESH_INSTANCE_HPP

#include "godotpp/scene/spatial.hpp"
#include "godotpp/scene/mesh.hpp"
#include "godotpp/scene/material.hpp"
#include "godotpp/scene/texture.hpp"

namespace godot {

// MeshInstance - displays a mesh in 3D space (Godot: scene/3d/mesh_instance.h)
class MeshInstance : public Spatial {
public:
    MeshInstance();
    ~MeshInstance() override = default;

    String get_class_name() const override { return "MeshInstance"; }

    // Mesh management - holds a reference, Godot-style (Ref<Mesh>)
    void set_mesh(const Ref<Mesh>& p_mesh);
    Ref<Mesh> get_mesh() const { return mesh; }

    // Surface material override (Godot's 'surface_material_override',
    // simplified to a single slot)
    void set_surface_material(const Ref<Material>& p_material);
    Ref<Material> get_surface_material() const { return surface_material_override; }

    // Texture (Godot's 'texture', simplified to a single slot). When set, the
    // renderer samples it and multiplies the material albedo by the texel color.
    void set_texture(const Ref<Texture>& p_texture);
    Ref<Texture> get_texture() const { return texture; }

    // Casting (for future physics integration)
    enum CastingMode {
        CASTING_SHADOWS_DISABLED = 0,
        CASTING_SHADOWS_OMNI = 1,
        CASTING_SHADOWS_DIRECTIONAL = 2
    };

    void set_cast_shadow(CastingMode p_mode);
    CastingMode get_cast_shadow() const { return cast_shadow; }

    void set_receive_shadow(bool p_enabled);
    bool has_receive_shadow() const { return receive_shadow; }

    // Whether software skinning transforms the vertex normals (Godot's
    // 'software_skinning_transform_normals', default true).
    void set_software_skinning_transform_normals(bool p_enabled) {
        software_skinning_transform_normals = p_enabled;
    }
    bool is_software_skinning_transform_normals() const {
        return software_skinning_transform_normals;
    }

private:
    Ref<Mesh> mesh;
    Ref<Material> surface_material_override;
    Ref<Texture> texture;
    CastingMode cast_shadow{CASTING_SHADOWS_OMNI};
    bool receive_shadow{true};
    bool software_skinning_transform_normals{true};
};

} // namespace godot

#endif // GODOTPP_MESH_INSTANCE_HPP
