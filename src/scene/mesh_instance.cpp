#include "godotpp/scene/mesh_instance.hpp"

namespace godot {

MeshInstance::MeshInstance() : mesh(nullptr), surface_material_override(nullptr),
                               texture(nullptr) {
}

void MeshInstance::set_mesh(const Ref<Mesh>& p_mesh) {
    mesh = p_mesh;
}

void MeshInstance::set_surface_material(const Ref<Material>& p_material) {
    surface_material_override = p_material;
}

void MeshInstance::set_texture(const Ref<Texture>& p_texture) {
    texture = p_texture;
}

void MeshInstance::set_cast_shadow(CastingMode p_mode) {
    cast_shadow = p_mode;
}

void MeshInstance::set_receive_shadow(bool p_enabled) {
    receive_shadow = p_enabled;
}

} // namespace godot
