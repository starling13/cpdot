#include "godotpp/scene/mesh.hpp"

namespace godot {

// Mesh implementation - mostly empty as it's a base class.
// Most functionality is in derived classes (PrimitiveMesh, ...).

namespace {
const std::vector<Vector3> EMPTY_VECTORS;
const std::vector<int> EMPTY_INDICES;
const std::vector<Vector2> EMPTY_UVS;
} // namespace

const std::vector<Vector3>& Mesh::get_vertices() const { return EMPTY_VECTORS; }
const std::vector<Vector3>& Mesh::get_normals() const { return EMPTY_VECTORS; }
const std::vector<int>& Mesh::get_indices() const { return EMPTY_INDICES; }
const std::vector<Vector2>& Mesh::get_uvs() const { return EMPTY_UVS; }

} // namespace godot
