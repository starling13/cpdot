#include "godotpp/scene/mesh.hpp"

namespace godot {

// Mesh implementation - mostly empty as it's a base class.
// Most functionality is in derived classes (PrimitiveMesh, ArrayMesh).

namespace {
const std::vector<Vector3> EMPTY_VECTORS;
const std::vector<int> EMPTY_INDICES;
const std::vector<Vector2> EMPTY_UVS;

AABB compute_aabb(const std::vector<Vector3>& p_vertices) {
    if (p_vertices.empty()) {
        return AABB();
    }
    Vector3 min_corner = p_vertices[0];
    Vector3 max_corner = p_vertices[0];
    for (const Vector3& v : p_vertices) {
        min_corner = min_corner.min(v);
        max_corner = max_corner.max(v);
    }
    return AABB(min_corner, max_corner - min_corner);
}
} // namespace

const std::vector<Vector3>& Mesh::get_vertices() const { return EMPTY_VECTORS; }
const std::vector<Vector3>& Mesh::get_normals() const { return EMPTY_VECTORS; }
const std::vector<int>& Mesh::get_indices() const { return EMPTY_INDICES; }
const std::vector<Vector2>& Mesh::get_uvs() const { return EMPTY_UVS; }

// Per-surface defaults: surface 0 maps onto the flat accessors (which every
// single-surface mesh type overrides); anything else is empty.
const std::vector<Vector3>& Mesh::get_surface_vertices(int p_surface) const {
    if (p_surface == 0 && get_surface_count() > 0) return get_vertices();
    return EMPTY_VECTORS;
}

const std::vector<Vector3>& Mesh::get_surface_normals(int p_surface) const {
    if (p_surface == 0 && get_surface_count() > 0) return get_normals();
    return EMPTY_VECTORS;
}

const std::vector<int>& Mesh::get_surface_indices(int p_surface) const {
    if (p_surface == 0 && get_surface_count() > 0) return get_indices();
    return EMPTY_INDICES;
}

const std::vector<Vector2>& Mesh::get_surface_uvs(int p_surface) const {
    if (p_surface == 0 && get_surface_count() > 0) return get_uvs();
    return EMPTY_UVS;
}

AABB Mesh::get_aabb() const {
    return compute_aabb(get_vertices());
}

} // namespace godot
