#ifndef GODOTPP_MESH_HPP
#define GODOTPP_MESH_HPP

#include "godotpp/core/refcounted.hpp"
#include "godotpp/core/math.hpp"
#include "godotpp/containers/string.hpp"
#include "godotpp/containers/list.hpp"
#include <vector>

namespace godot {

// Mesh - base class for all mesh types
class Mesh : public RefCounted {
public:
    // Surface format flags
    enum SurfaceFormat {
        SURFACE_FORMAT_VS = 0,
        SURFACE_FORMAT_GS = 1,
        SURFACE_FORMAT_INS = 2
    };

    // Primitive types
    enum PrimitiveType {
        PRIMITIVE_TRIANGLES = 0,
        PRIMITIVE_LINES = 1,
        PRIMITIVE_POINTS = 2
    };

    // Vertex attributes
    enum VertexAttribute {
        VERTEX_POSITION = 0,
        VERTEX_NORMAL = 1,
        VERTEX_TEX_UV = 2,
        VERTEX_COLOR = 3
    };

    // Constructors
    Mesh() = default;
    virtual ~Mesh() = default;

    // Get class name
    String get_class_name() const override { return "Mesh"; }

    // Surface management
    virtual int get_surface_count() const { return 0; }
    virtual void clear_surfaces() {}

    // Primitive type
    virtual PrimitiveType get_primitive_type() const { return PRIMITIVE_TRIANGLES; }

    // AABB
    virtual void update_surface_aabb(int p_surface = 0) {}
    virtual Transform3D get_surface_transform(int p_surface = 0) const { return Transform3D::identity(); }
    virtual void set_surface_transform(int p_surface, const Transform3D& p_transform) {}

    // Vertex data (for debugging/inspection)
    virtual size_t get_vertex_count() const { return 0; }
    virtual size_t get_index_count() const { return 0; }
};

} // namespace godot

#endif // GODOTPP_MESH_HPP
