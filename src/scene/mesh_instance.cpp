#include "godotpp/scene/mesh_instance.hpp"

namespace godot {

MeshInstance::MeshInstance() : mesh(nullptr) {
}

void MeshInstance::set_mesh(Mesh* p_mesh) {
    mesh = p_mesh;
}

void MeshInstance::set_cast_shadow(CastingMode p_mode) {
    cast_shadow = p_mode;
}

void MeshInstance::set_receive_shadow(bool p_enabled) {
    receive_shadow = p_enabled;
}

} // namespace godot
