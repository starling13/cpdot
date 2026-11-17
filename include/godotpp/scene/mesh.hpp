#ifndef GODOTPP_MESH_HPP
#define GODOTPP_MESH_HPP

#include "godotpp/scene/resource.hpp"
#include "godotpp/core/math.hpp"
#include "godotpp/containers/string.hpp"
#include "godotpp/containers/list.hpp"
#include <vector>
#include <cstdint>

namespace godot {

// Mesh - base class for all mesh types (Godot: scene/resources/mesh.h)
class Mesh : public Resource {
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
    ~Mesh() override = default;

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

    // Vertex data (for debugging/inspection, and for CPU-side renderers).
    // PrimitiveMesh subclasses override with their generated geometry.
    virtual size_t get_vertex_count() const { return 0; }
    virtual size_t get_index_count() const { return 0; }
    virtual const std::vector<Vector3>& get_vertices() const;
    virtual const std::vector<Vector3>& get_normals() const;
    virtual const std::vector<int>& get_indices() const;
    // UV coordinates (one Vector2 per vertex, in [0,1]); empty when the mesh
    // has no texture coordinates (the renderer then samples at (0.5, 0.5)).
    virtual const std::vector<Vector2>& get_uvs() const;

    // Data version - bumped whenever the geometry changes so renderers can
    // invalidate their GPU-side cache (Godot's mesh caching works this way)
    uint32_t get_version() const { return version; }

protected:
    void _bump_version() { ++version; }

private:
    uint32_t version{0};
};

} // namespace godot

#endif // GODOTPP_MESH_HPP
