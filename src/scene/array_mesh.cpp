#include "godotpp/scene/array_mesh.hpp"

namespace godot {

namespace {
const std::vector<Vector3> EMPTY_VECTORS;
const std::vector<int> EMPTY_INDICES;
const std::vector<Vector2> EMPTY_UVS;
} // namespace

ArrayMesh::ArrayMesh() = default;

Error ArrayMesh::add_surface_from_arrays(PrimitiveType p_primitive, const SurfaceArrays& p_arrays,
                                         int p_compress_flags) {
    (void)p_compress_flags; // stored for API fidelity only - no GPU compression in this port

    if (p_arrays.vertices.empty()) {
        return ERR_INVALID_PARAMETER; // the vertex array is always required
    }

    const size_t n = p_arrays.vertices.size();
    if (!p_arrays.normals.empty() && p_arrays.normals.size() != n) return ERR_INVALID_PARAMETER;
    if (!p_arrays.colors.empty() && p_arrays.colors.size() != n) return ERR_INVALID_PARAMETER;
    if (!p_arrays.uvs.empty() && p_arrays.uvs.size() != n) return ERR_INVALID_PARAMETER;
    if (!p_arrays.uvs2.empty() && p_arrays.uvs2.size() != n) return ERR_INVALID_PARAMETER;

    // Grouped attributes: 4 floats per vertex, so a non-empty array must be
    // exactly 4 * n floats.
    auto grouped_ok = [n](const std::vector<float>& v) {
        return v.empty() || (v.size() % 4 == 0 && v.size() / 4 == n);
    };
    if (!grouped_ok(p_arrays.tangents)) return ERR_INVALID_PARAMETER;
    if (!grouped_ok(p_arrays.bones)) return ERR_INVALID_PARAMETER;
    if (!grouped_ok(p_arrays.weights)) return ERR_INVALID_PARAMETER;

    for (int idx : p_arrays.indices) {
        if (idx < 0 || static_cast<size_t>(idx) >= n) {
            return ERR_INVALID_PARAMETER; // no index may go beyond the vertex array size
        }
    }

    Surface surface;
    surface.primitive = p_primitive;
    surface.vertices = p_arrays.vertices;
    surface.normals = p_arrays.normals;
    surface.tangents = p_arrays.tangents;
    surface.colors = p_arrays.colors;
    surface.uvs = p_arrays.uvs;
    surface.uvs2 = p_arrays.uvs2;
    surface.bones = p_arrays.bones;
    surface.weights = p_arrays.weights;
    surface.indices = p_arrays.indices;

    int format = ARRAY_FORMAT_VERTEX;
    if (!surface.normals.empty()) format |= ARRAY_FORMAT_NORMAL;
    if (!surface.tangents.empty()) format |= ARRAY_FORMAT_TANGENT;
    if (!surface.colors.empty()) format |= ARRAY_FORMAT_COLOR;
    if (!surface.uvs.empty()) format |= ARRAY_FORMAT_TEX_UV;
    if (!surface.uvs2.empty()) format |= ARRAY_FORMAT_TEX_UV2;
    if (!surface.bones.empty()) format |= ARRAY_FORMAT_BONES;
    if (!surface.weights.empty()) format |= ARRAY_FORMAT_WEIGHTS;
    if (!surface.indices.empty()) format |= ARRAY_FORMAT_INDEX;
    surface.format_mask = format;

    surfaces.push_back(std::move(surface));
    _bump_version();
    return OK;
}

void ArrayMesh::clear_surfaces() {
    if (surfaces.empty()) return;
    surfaces.clear();
    _bump_version();
}

int ArrayMesh::surface_get_array_index_len(int p_surf_idx) const {
    if (!in_range(p_surf_idx, surfaces.size())) return 0;
    return static_cast<int>(surfaces[p_surf_idx].indices.size());
}

int ArrayMesh::surface_get_array_len(int p_surf_idx) const {
    if (!in_range(p_surf_idx, surfaces.size())) return 0;
    return static_cast<int>(surfaces[p_surf_idx].vertices.size());
}

int ArrayMesh::surface_get_format(int p_surf_idx) const {
    if (!in_range(p_surf_idx, surfaces.size())) return 0;
    return surfaces[p_surf_idx].format_mask;
}

String ArrayMesh::surface_get_name(int p_surf_idx) const {
    if (!in_range(p_surf_idx, surfaces.size())) return String();
    return surfaces[p_surf_idx].name;
}

ArrayMesh::PrimitiveType ArrayMesh::surface_get_primitive_type(int p_surf_idx) const {
    if (!in_range(p_surf_idx, surfaces.size())) return PRIMITIVE_TRIANGLES;
    return surfaces[p_surf_idx].primitive;
}

void ArrayMesh::surface_set_name(int p_surf_idx, const String& p_name) {
    if (in_range(p_surf_idx, surfaces.size())) {
        surfaces[p_surf_idx].name = p_name;
    }
}

int ArrayMesh::surface_find_by_name(const String& p_name) const {
    for (size_t i = 0; i < surfaces.size(); ++i) {
        if (surfaces[i].name == p_name) return static_cast<int>(i);
    }
    return -1;
}

void ArrayMesh::surface_remove(int p_surf_idx) {
    if (!in_range(p_surf_idx, surfaces.size())) return;
    surfaces.erase(surfaces.begin() + p_surf_idx);
    _bump_version();
}

Ref<Material> ArrayMesh::surface_get_material(int p_surface) const {
    if (!in_range(p_surface, surfaces.size())) return Ref<Material>();
    return surfaces[p_surface].material;
}

void ArrayMesh::surface_set_material(int p_surface, const Ref<Material>& p_material) {
    if (in_range(p_surface, surfaces.size())) {
        surfaces[p_surface].material = p_material;
    }
}

void ArrayMesh::add_blend_shape(const String& p_name) {
    blend_shape_names.push_back(p_name);
}

void ArrayMesh::clear_blend_shapes() {
    blend_shape_names.clear();
}

int ArrayMesh::get_blend_shape_count() const {
    return static_cast<int>(blend_shape_names.size());
}

String ArrayMesh::get_blend_shape_name(int p_index) const {
    if (!in_range(p_index, blend_shape_names.size())) return String();
    return blend_shape_names[p_index];
}

void ArrayMesh::set_blend_shape_name(int p_index, const String& p_name) {
    if (in_range(p_index, blend_shape_names.size())) {
        blend_shape_names[p_index] = p_name;
    }
}

size_t ArrayMesh::get_vertex_count() const {
    return surfaces.empty() ? 0 : surfaces[0].vertices.size();
}

size_t ArrayMesh::get_index_count() const {
    return surfaces.empty() ? 0 : surfaces[0].indices.size();
}

const std::vector<Vector3>& ArrayMesh::get_vertices() const {
    if (surfaces.empty()) return EMPTY_VECTORS;
    return surfaces[0].vertices;
}

const std::vector<Vector3>& ArrayMesh::get_normals() const {
    if (surfaces.empty()) return EMPTY_VECTORS;
    return surfaces[0].normals;
}

const std::vector<int>& ArrayMesh::get_indices() const {
    if (surfaces.empty()) return EMPTY_INDICES;
    return surfaces[0].indices;
}

const std::vector<Vector2>& ArrayMesh::get_uvs() const {
    if (surfaces.empty()) return EMPTY_UVS;
    return surfaces[0].uvs;
}

const std::vector<Vector3>& ArrayMesh::get_surface_vertices(int p_surface) const {
    if (!in_range(p_surface, surfaces.size())) return EMPTY_VECTORS;
    return surfaces[p_surface].vertices;
}

const std::vector<Vector3>& ArrayMesh::get_surface_normals(int p_surface) const {
    if (!in_range(p_surface, surfaces.size())) return EMPTY_VECTORS;
    return surfaces[p_surface].normals;
}

const std::vector<int>& ArrayMesh::get_surface_indices(int p_surface) const {
    if (!in_range(p_surface, surfaces.size())) return EMPTY_INDICES;
    return surfaces[p_surface].indices;
}

const std::vector<Vector2>& ArrayMesh::get_surface_uvs(int p_surface) const {
    if (!in_range(p_surface, surfaces.size())) return EMPTY_UVS;
    return surfaces[p_surface].uvs;
}

AABB ArrayMesh::get_aabb() const {
    AABB aabb;
    bool first = true;
    for (const Surface& surface : surfaces) {
        if (surface.vertices.empty()) continue;
        Vector3 min_corner = surface.vertices[0];
        Vector3 max_corner = surface.vertices[0];
        for (const Vector3& v : surface.vertices) {
            min_corner = min_corner.min(v);
            max_corner = max_corner.max(v);
        }
        if (first) {
            aabb = AABB(min_corner, max_corner - min_corner);
            first = false;
        } else {
            aabb = aabb.merge(AABB(min_corner, max_corner - min_corner));
        }
    }
    return aabb;
}

} // namespace godot
