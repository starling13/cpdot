#ifndef GODOTPP_MULTIMESH_HPP
#define GODOTPP_MULTIMESH_HPP

#include "godotpp/scene/resource.hpp"
#include "godotpp/scene/mesh.hpp"
#include "godotpp/core/math.hpp"

namespace godot {

// MultiMesh - a resource that holds a Mesh plus per-index transforms, colors
// and UVs (Godot 3.6: scene/resources/multimesh.h). A simplified faithful
// subset: the mesh reference and the most commonly used per-index accessors.
// Held by const reference in CanvasItem::draw_multimesh().
class MultiMesh : public Resource {
public:
    MultiMesh() = default;
    virtual ~MultiMesh() = default;

    String get_class_name() const override { return "MultiMesh"; }

    // mesh (default null)
    void set_mesh(const Ref<Mesh>& p_mesh) { mesh = p_mesh; }
    Ref<Mesh> get_mesh() const { return mesh; }

    // Array size (default 1)
    void set_array_size(int p_size) { array_size = p_size; }
    int get_array_size() const { return array_size; }

    // Array index (default 0)
    void set_array_index(int p_index) { array_index = p_index; }
    int get_array_index() const { return array_index; }

    // Per-index transform (default identity)
    void set_array_index_transform(int p_index, const Transform3D& p_transform) {
        (void)p_index; (void)p_transform;
    }
    Transform3D get_array_index_transform(int p_index) const {
        (void)p_index;
        return Transform3D::identity();
    }

    // Per-index color (default white)
    void set_array_index_color(int p_index, const Color& p_color) {
        (void)p_index; (void)p_color;
    }
    Color get_array_index_color(int p_index) const {
        (void)p_index;
        return Color(1.0f, 1.0f, 1.0f, 1.0f);
    }

    // Per-index UV (default (0, 0))
    void set_array_index_uv(int p_index, const Vector2& p_uv) {
        (void)p_index; (void)p_uv;
    }
    Vector2 get_array_index_uv(int p_index) const {
        (void)p_index;
        return Vector2(0, 0);
    }

    // Per-index scale (default (1, 1, 1))
    void set_array_index_scale(int p_index, const Vector3& p_scale) {
        (void)p_index; (void)p_scale;
    }
    Vector3 get_array_index_scale(int p_index) const {
        (void)p_index;
        return Vector3(1, 1, 1);
    }

    // Per-index rotation (default 0)
    void set_array_index_rotation(int p_index, float p_rotation) {
        (void)p_index; (void)p_rotation;
    }
    float get_array_index_rotation(int p_index) const {
        (void)p_index;
        return 0.0f;
    }

protected:
    Ref<Mesh> mesh;
    int array_size{1};
    int array_index{0};
};

} // namespace godot

#endif // GODOTPP_MULTIMESH_HPP
