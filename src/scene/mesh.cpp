#include "godotpp/scene/mesh.hpp"

namespace godot {

// Mesh implementation - mostly empty as it's a base class.
// Most functionality is in derived classes (PrimitiveMesh, ...).

namespace {
const std::vector<Vector3> EMPTY_VECTORS;
const std::vector<int> EMPTY_INDICES;
} // namespace

const std::vector<Vector3>& Mesh::get_vertices() const { return EMPTY_VECTORS; }
const std::vector<Vector3>& Mesh::get_normals() const { return EMPTY_VECTORS; }
const std::vector<int>& Mesh::get_indices() const { return EMPTY_INDICES; }

} // namespace godot
