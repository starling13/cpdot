#ifndef GODOTPP_MESH_HPP
#define GODOTPP_MESH_HPP

#include "godotpp/scene/material.hpp"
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

    // Primitive types (Godot 3.6 values: scene/resources/mesh.h)
    enum PrimitiveType {
        PRIMITIVE_POINTS = 0,
        PRIMITIVE_LINES = 1,
        PRIMITIVE_LINE_STRIP = 2,
        PRIMITIVE_LINE_LOOP = 3,
        PRIMITIVE_TRIANGLES = 4,
        PRIMITIVE_TRIANGLE_STRIP = 5,
        PRIMITIVE_TRIANGLE_FAN = 6
    };

    // Array format bits (Godot 3.6 Mesh::ArrayFormat): which arrays a surface
    // holds. Used by ArrayMesh::surface_get_format().
    enum ArrayFormat {
        ARRAY_FORMAT_VERTEX = 1,
        ARRAY_FORMAT_NORMAL = 2,
        ARRAY_FORMAT_TANGENT = 4,
        ARRAY_FORMAT_COLOR = 8,
        ARRAY_FORMAT_TEX_UV = 16,
        ARRAY_FORMAT_TEX_UV2 = 32,
        ARRAY_FORMAT_BONES = 64,
        ARRAY_FORMAT_WEIGHTS = 128,
        ARRAY_FORMAT_INDEX = 256
    };

    // Compression / storage flags (Godot 3.6 Mesh::ArrayCompress values), passed
    // to ArrayMesh::add_surface_from_arrays(). Stored per surface for API
    // fidelity; this port performs no GPU-side compression.
    enum ArrayCompress {
        ARRAY_COMPRESS_NONE = 0,
        ARRAY_COMPRESS_VERTEX = 512,
        ARRAY_COMPRESS_NORMAL = 1024,
        ARRAY_COMPRESS_TANGENT = 2048,
        ARRAY_COMPRESS_COLOR = 4096,
        ARRAY_COMPRESS_TEX_UV = 8192,
        ARRAY_COMPRESS_TEX_UV2 = 16384,
        ARRAY_COMPRESS_BONES = 32768,
        ARRAY_COMPRESS_WEIGHTS = 65536,
        ARRAY_COMPRESS_INDEX = 131072,
        ARRAY_FLAG_USE_2D_VERTICES = 262144,
        ARRAY_FLAG_USE_16_BIT_BONES = 524288,
        ARRAY_FLAG_USE_OCTAHEDRAL_COMPRESSION = 2097152,
        ARRAY_FLAG_USE_VERTEX_CACHE_OPTIMIZATION = 4194304,
        // Godot's documented default (2194432): all compressions except vertices.
        ARRAY_COMPRESS_DEFAULT = ARRAY_COMPRESS_NORMAL | ARRAY_COMPRESS_TANGENT |
                                 ARRAY_COMPRESS_COLOR | ARRAY_COMPRESS_TEX_UV |
                                 ARRAY_COMPRESS_TEX_UV2 | ARRAY_COMPRESS_WEIGHTS |
                                 ARRAY_FLAG_USE_OCTAHEDRAL_COMPRESSION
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
    // These describe surface 0; multi-surface meshes (ArrayMesh) expose every
    // surface through the per-surface accessors below. PrimitiveMesh
    // subclasses override with their generated geometry.
    virtual size_t get_vertex_count() const { return 0; }
    virtual size_t get_index_count() const { return 0; }
    virtual const std::vector<Vector3>& get_vertices() const;
    virtual const std::vector<Vector3>& get_normals() const;
    virtual const std::vector<int>& get_indices() const;
    // UV coordinates (one Vector2 per vertex, in [0,1]); empty when the mesh
    // has no texture coordinates (the renderer then samples at (0.5, 0.5)).
    virtual const std::vector<Vector2>& get_uvs() const;

    // Per-surface geometry accessors used by the renderer to upload and draw
    // multi-surface meshes. The defaults delegate to the surface-0 flat
    // accessors, so single-surface mesh types need no changes. Out-of-range
    // indices return empty vectors.
    virtual const std::vector<Vector3>& get_surface_vertices(int p_surface) const;
    virtual const std::vector<Vector3>& get_surface_normals(int p_surface) const;
    virtual const std::vector<int>& get_surface_indices(int p_surface) const;
    virtual const std::vector<Vector2>& get_surface_uvs(int p_surface) const;

    // Per-surface material (Godot 3.6: Mesh::surface_get_material /
    // surface_set_material). The renderer draws each surface with its own
    // material when one is set, falling back to the MeshInstance's slots.
    // Only ArrayMesh stores per-surface materials in this port; single-
    // surface mesh types rely on MeshInstance::set_surface_material().
    virtual Ref<Material> surface_get_material(int p_surface) const { return Ref<Material>(); }
    virtual void surface_set_material(int p_surface, const Ref<Material>& p_material) { (void)p_surface; (void)p_material; }

    // Smallest AABB enclosing the mesh in local space (Godot 3.6:
    // Mesh::get_aabb). The base implementation measures surface 0's flat data;
    // ArrayMesh overrides to span all surfaces. Not affected by custom_aabb.
    virtual AABB get_aabb() const;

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
