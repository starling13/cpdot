#ifndef GODOTPP_MESH_INSTANCE_HPP
#define GODOTPP_MESH_INSTANCE_HPP

#include "godotpp/scene/spatial.hpp"
#include "godotpp/scene/mesh.hpp"

namespace godot {

// MeshInstance - displays a mesh in 3D space
class MeshInstance : public Spatial {
public:
    MeshInstance();
    ~MeshInstance() override = default;

    String get_class_name() const override { return "MeshInstance"; }

    // Mesh management
    void set_mesh(Mesh* p_mesh);
    Mesh* get_mesh() const { return mesh; }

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

private:
    Mesh* mesh{nullptr};
    CastingMode cast_shadow{CASTING_SHADOWS_OMNI};
    bool receive_shadow{true};
};

} // namespace godot

#endif // GODOTPP_MESH_INSTANCE_HPP
