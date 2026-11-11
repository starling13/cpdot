#include "godotpp/scene/primitive_mesh.hpp"
#include <cmath>

namespace godot {

// ============================================================================
// BoxMesh
// ============================================================================

BoxMesh::BoxMesh() {
    _generate_mesh();
}

void BoxMesh::set_size(const Vector3& p_size) {
    size = p_size;
    _generate_mesh();
}

void BoxMesh::set_subdivisions(int p_subdivisions) {
    subdivisions = p_subdivisions;
    _generate_mesh();
}

size_t BoxMesh::get_vertex_count() const {
    return vertices.size();
}

size_t BoxMesh::get_index_count() const {
    return indices.size();
}

void BoxMesh::_generate_mesh() {
    vertices.clear();
    normals.clear();
    indices.clear();

    float hx = size.x * 0.5f;
    float hy = size.y * 0.5f;
    float hz = size.z * 0.5f;

    // Define the 6 faces of the box
    // Each face has 4 vertices and 2 triangles (6 indices)
    // Format: position, normal

    // Front face (+Z)
    vertices.push_back(Vector3(-hx, -hy, hz));
    vertices.push_back(Vector3(hx, -hy, hz));
    vertices.push_back(Vector3(hx, hy, hz));
    vertices.push_back(Vector3(-hx, hy, hz));
    for (int i = 0; i < 4; ++i) normals.push_back(Vector3(0, 0, 1));

    // Back face (-Z)
    vertices.push_back(Vector3(-hx, -hy, -hz));
    vertices.push_back(Vector3(-hx, hy, -hz));
    vertices.push_back(Vector3(hx, hy, -hz));
    vertices.push_back(Vector3(hx, -hy, -hz));
    for (int i = 0; i < 4; ++i) normals.push_back(Vector3(0, 0, -1));

    // Top face (+Y)
    vertices.push_back(Vector3(-hx, hy, -hz));
    vertices.push_back(Vector3(-hx, hy, hz));
    vertices.push_back(Vector3(hx, hy, hz));
    vertices.push_back(Vector3(hx, hy, -hz));
    for (int i = 0; i < 4; ++i) normals.push_back(Vector3(0, 1, 0));

    // Bottom face (-Y)
    vertices.push_back(Vector3(-hx, -hy, -hz));
    vertices.push_back(Vector3(hx, -hy, -hz));
    vertices.push_back(Vector3(hx, -hy, hz));
    vertices.push_back(Vector3(-hx, -hy, hz));
    for (int i = 0; i < 4; ++i) normals.push_back(Vector3(0, -1, 0));

    // Right face (+X)
    vertices.push_back(Vector3(hx, -hy, -hz));
    vertices.push_back(Vector3(hx, hy, -hz));
    vertices.push_back(Vector3(hx, hy, hz));
    vertices.push_back(Vector3(hx, -hy, hz));
    for (int i = 0; i < 4; ++i) normals.push_back(Vector3(1, 0, 0));

    // Left face (-X)
    vertices.push_back(Vector3(-hx, -hy, -hz));
    vertices.push_back(Vector3(-hx, -hy, hz));
    vertices.push_back(Vector3(-hx, hy, hz));
    vertices.push_back(Vector3(-hx, hy, -hz));
    for (int i = 0; i < 4; ++i) normals.push_back(Vector3(-1, 0, 0));

    // Generate indices for each face
    int base_idx = 0;
    for (int face = 0; face < 6; ++face) {
        // Two triangles per face
        indices.push_back(base_idx + 0);
        indices.push_back(base_idx + 1);
        indices.push_back(base_idx + 2);
        indices.push_back(base_idx + 0);
        indices.push_back(base_idx + 2);
        indices.push_back(base_idx + 3);
        base_idx += 4;
    }

    _bump_version();
}

// ============================================================================
// SphereMesh
// ============================================================================

SphereMesh::SphereMesh() {
    _generate_mesh();
}

void SphereMesh::set_radius(float p_radius) {
    radius = p_radius;
    _generate_mesh();
}

void SphereMesh::set_phi_segments(int p_segments) {
    phi_segments = p_segments;
    _generate_mesh();
}

void SphereMesh::set_theta_segments(int p_segments) {
    theta_segments = p_segments;
    _generate_mesh();
}

void SphereMesh::set_openness(float p_openness) {
    openness = p_openness;
    _generate_mesh();
}

size_t SphereMesh::get_vertex_count() const {
    return vertices.size();
}

size_t SphereMesh::get_index_count() const {
    return indices.size();
}

void SphereMesh::_generate_mesh() {
    vertices.clear();
    normals.clear();
    indices.clear();

    float y_start = std::cos(openness);
    float y_end = -1.0f;

    for (int iy = 0; iy <= theta_segments; ++iy) {
        float y = y_start + (y_end - y_start) * iy / static_cast<float>(theta_segments);
        float ring_radius = std::sqrt(1.0f - y * y);

        float theta = iy / static_cast<float>(theta_segments) * PI;

        for (int ix = 0; ix <= phi_segments; ++ix) {
            float phi = ix / static_cast<float>(phi_segments) * PI * 2;

            float x = std::cos(phi) * ring_radius;
            float z = std::sin(phi) * ring_radius;

            vertices.push_back(Vector3(x, y, z) * radius);
            normals.push_back(Vector3(x, y, z)); // Normal is the same as position for unit sphere
        }
    }

    // Generate indices
    for (int iy = 0; iy < theta_segments; ++iy) {
        for (int ix = 0; ix < phi_segments; ++ix) {
            int first = iy * (phi_segments + 1) + ix;
            int second = first + phi_segments + 1;

            // Two triangles per quad
            indices.push_back(first);
            indices.push_back(second);
            indices.push_back(first + 1);
            indices.push_back(first + 1);
            indices.push_back(second);
            indices.push_back(second + 1);
        }
    }

    _bump_version();
}

// ============================================================================
// PlaneMesh
// ============================================================================

PlaneMesh::PlaneMesh() {
    _generate_mesh();
}

void PlaneMesh::set_size(const Vector2& p_size) {
    size = p_size;
    _generate_mesh();
}

void PlaneMesh::set_tessellation(const Vector2& p_tessellation) {
    tessellation = p_tessellation;
    _generate_mesh();
}

size_t PlaneMesh::get_vertex_count() const {
    return vertices.size();
}

size_t PlaneMesh::get_index_count() const {
    return indices.size();
}

void PlaneMesh::_generate_mesh() {
    vertices.clear();
    normals.clear();
    indices.clear();

    float hw = size.x * 0.5f;
    float hd = size.y * 0.5f;

    int tw = static_cast<int>(tessellation.x) + 1;
    int td = static_cast<int>(tessellation.y) + 1;

    float step_w = size.x / tessellation.x;
    float step_d = size.y / tessellation.y;

    // Generate vertices
    for (int iy = 0; iy < td; ++iy) {
        for (int ix = 0; ix < tw; ++ix) {
            float x = -hw + ix * step_w;
            float z = -hd + iy * step_d;

            vertices.push_back(Vector3(x, 0, z));
            normals.push_back(Vector3(0, 1, 0)); // All normals point up (+Y)
        }
    }

    // Generate indices
    for (int iy = 0; iy < td - 1; ++iy) {
        for (int ix = 0; ix < tw - 1; ++ix) {
            int first = iy * tw + ix;
            int second = first + tw;

            // Two triangles per quad
            indices.push_back(first);
            indices.push_back(second);
            indices.push_back(first + 1);
            indices.push_back(first + 1);
            indices.push_back(second);
            indices.push_back(second + 1);
        }
    }

    _bump_version();
}

} // namespace godot
