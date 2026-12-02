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
    uvs.clear();

    float hx = size.x * 0.5f;
    float hy = size.y * 0.5f;
    float hz = size.z * 0.5f;

    // Helper: push a vertex with position, normal and UV.
    auto add_vn = [&](const Vector3& p, const Vector3& n, const Vector2& uv) {
        vertices.push_back(p);
        normals.push_back(n);
        uvs.push_back(uv);
    };

    // Define the 6 faces of the box
    // Each face has 4 vertices and 2 triangles (6 indices)
    // Format: position, normal, uv (each face maps to a full [0,1] square)

    // Front face (+Z)
    add_vn(Vector3(-hx, -hy, hz), Vector3(0, 0, 1), Vector2(0, 0));
    add_vn(Vector3(hx, -hy, hz), Vector3(0, 0, 1), Vector2(1, 0));
    add_vn(Vector3(hx, hy, hz), Vector3(0, 0, 1), Vector2(1, 1));
    add_vn(Vector3(-hx, hy, hz), Vector3(0, 0, 1), Vector2(0, 1));

    // Back face (-Z)
    add_vn(Vector3(-hx, -hy, -hz), Vector3(0, 0, -1), Vector2(0, 0));
    add_vn(Vector3(-hx, hy, -hz), Vector3(0, 0, -1), Vector2(0, 1));
    add_vn(Vector3(hx, hy, -hz), Vector3(0, 0, -1), Vector2(1, 1));
    add_vn(Vector3(hx, -hy, -hz), Vector3(0, 0, -1), Vector2(1, 0));

    // Top face (+Y)
    add_vn(Vector3(-hx, hy, -hz), Vector3(0, 1, 0), Vector2(0, 0));
    add_vn(Vector3(-hx, hy, hz), Vector3(0, 1, 0), Vector2(0, 1));
    add_vn(Vector3(hx, hy, hz), Vector3(0, 1, 0), Vector2(1, 1));
    add_vn(Vector3(hx, hy, -hz), Vector3(0, 1, 0), Vector2(1, 0));

    // Bottom face (-Y)
    add_vn(Vector3(-hx, -hy, -hz), Vector3(0, -1, 0), Vector2(0, 0));
    add_vn(Vector3(hx, -hy, -hz), Vector3(0, -1, 0), Vector2(1, 0));
    add_vn(Vector3(hx, -hy, hz), Vector3(0, -1, 0), Vector2(1, 1));
    add_vn(Vector3(-hx, -hy, hz), Vector3(0, -1, 0), Vector2(0, 1));

    // Right face (+X)
    add_vn(Vector3(hx, -hy, -hz), Vector3(1, 0, 0), Vector2(0, 0));
    add_vn(Vector3(hx, hy, -hz), Vector3(1, 0, 0), Vector2(0, 1));
    add_vn(Vector3(hx, hy, hz), Vector3(1, 0, 0), Vector2(1, 1));
    add_vn(Vector3(hx, -hy, hz), Vector3(1, 0, 0), Vector2(1, 0));

    // Left face (-X)
    add_vn(Vector3(-hx, -hy, -hz), Vector3(-1, 0, 0), Vector2(0, 0));
    add_vn(Vector3(-hx, -hy, hz), Vector3(-1, 0, 0), Vector2(0, 1));
    add_vn(Vector3(-hx, hy, hz), Vector3(-1, 0, 0), Vector2(1, 1));
    add_vn(Vector3(-hx, hy, -hz), Vector3(-1, 0, 0), Vector2(1, 0));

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

void SphereMesh::set_height(float p_height) {
    height = p_height;
    _generate_mesh();
}

void SphereMesh::set_is_hemisphere(bool p_hemisphere) {
    is_hemisphere = p_hemisphere;
    _generate_mesh();
}

void SphereMesh::set_radial_segments(int p_segments) {
    radial_segments = p_segments;
    _generate_mesh();
}

void SphereMesh::set_rings(int p_rings) {
    rings = p_rings;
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
    uvs.clear();

    // The sphere's XZ radius is `radius`; the Y semi-axis is `height / 2` for a
    // full sphere (spanning -height/2..+height/2) and `height` for a hemisphere
    // (base at y=0, top at y=height). This matches Godot's convention that a
    // regular hemisphere has height == radius.
    float h = is_hemisphere ? height : height * 0.5f;
    float y_min = is_hemisphere ? 0.0f : -h;
    float y_max = h;
    float inv_h = (h > 0.0f) ? 1.0f / h : 0.0f;

    for (int iy = 0; iy <= rings; ++iy) {
        float y = y_min + (y_max - y_min) * iy / static_cast<float>(rings);
        float t = y * inv_h; // 0 at the base, 1 at the top
        float t2 = t * t;
        float ring_radius = radius * std::sqrt(t2 < 1.0f ? 1.0f - t2 : 0.0f);

        for (int ix = 0; ix <= radial_segments; ++ix) {
            float phi = ix / static_cast<float>(radial_segments) * PI * 2;

            float x = std::cos(phi) * ring_radius;
            float z = std::sin(phi) * ring_radius;

            vertices.push_back(Vector3(x, y, z));
            // Normal of the ellipsoid with semi-axes (radius, h, radius).
            float r2 = radius * radius;
            float h2 = h * h;
            Vector3 n(r2 > 0.0f ? x / r2 : 0.0f, h2 > 0.0f ? y / h2 : 0.0f,
                      r2 > 0.0f ? z / r2 : 0.0f);
            normals.push_back(n.normalized());
            // UV: u wraps around the pole (phi), v goes from base to top.
            uvs.push_back(Vector2(ix / static_cast<float>(radial_segments),
                                  iy / static_cast<float>(rings)));
        }
    }

    // Generate indices
    for (int iy = 0; iy < rings; ++iy) {
        for (int ix = 0; ix < radial_segments; ++ix) {
            int first = iy * (radial_segments + 1) + ix;
            int second = first + radial_segments + 1;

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

void PlaneMesh::set_subdivide_width(int p_subdivisions) {
    subdivide_width = p_subdivisions;
    _generate_mesh();
}

void PlaneMesh::set_subdivide_depth(int p_subdivisions) {
    subdivide_depth = p_subdivisions;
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
    uvs.clear();

    float hw = size.x * 0.5f;
    float hd = size.y * 0.5f;

    // A subdivision count of 0 means the base quad (1 segment), so the number
    // of segments is always at least 1 (no division by zero).
    int segments_w = subdivide_width + 1;
    int segments_d = subdivide_depth + 1;
    int tw = segments_w + 1;
    int td = segments_d + 1;

    float step_w = size.x / segments_w;
    float step_d = size.y / segments_d;

    // Generate vertices
    for (int iy = 0; iy < td; ++iy) {
        for (int ix = 0; ix < tw; ++ix) {
            float x = -hw + ix * step_w;
            float z = -hd + iy * step_d;

            vertices.push_back(
                    Vector3(x + center_offset.x, center_offset.y, z + center_offset.z));
            normals.push_back(Vector3(0, 1, 0)); // All normals point up (+Y)
            // UV: u across width, v across depth, mapped to [0,1].
            uvs.push_back(Vector2(ix / static_cast<float>(segments_w),
                                  iy / static_cast<float>(segments_d)));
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

// ============================================================================
// CapsuleMesh
// ============================================================================

CapsuleMesh::CapsuleMesh() {
    _generate_mesh();
}

void CapsuleMesh::set_mid_height(float p_value) {
    mid_height = p_value;
    _generate_mesh();
}

void CapsuleMesh::set_radial_segments(int p_segments) {
    radial_segments = p_segments;
    _generate_mesh();
}

void CapsuleMesh::set_radius(float p_value) {
    radius = p_value;
    _generate_mesh();
}

void CapsuleMesh::set_rings(int p_rings) {
    rings = p_rings;
    _generate_mesh();
}

size_t CapsuleMesh::get_vertex_count() const {
    return vertices.size();
}

size_t CapsuleMesh::get_index_count() const {
    return indices.size();
}

void CapsuleMesh::_generate_mesh() {
    vertices.clear();
    normals.clear();
    indices.clear();
    uvs.clear();

    // Surface of revolution around Y: hemispherical ends + cylindrical middle.
    // The `rings` latitude rows are spread uniformly along the total height,
    // as Godot documents it ("number of rings along the height").
    float half_mid = mid_height * 0.5f;
    float top_y = half_mid + radius;

    for (int iy = 0; iy <= rings; ++iy) {
        float y = -top_y + (2.0f * top_y) * iy / static_cast<float>(rings);

        // Cross-section radius at this height and the normal's Y component.
        // On a cap, |P - cap_center| == radius exactly, so the unit normal is
        // (cos(a)*row_radius/radius, +/-dy/radius, sin(a)*row_radius/radius)
        // with no extra normalization needed; in the middle dy <= 0 and it
        // reduces to a horizontal normal.
        float dy = std::abs(y) - half_mid;
        float row_radius;
        float ny;
        if (dy <= 0.0f) {
            row_radius = radius;
            ny = 0.0f;
        } else {
            float d2 = radius * radius - dy * dy;
            if (d2 < 0.0f) d2 = 0.0f;
            row_radius = std::sqrt(d2);
            ny = (y > 0.0f ? dy : -dy) / radius;
        }

        for (int ix = 0; ix <= radial_segments; ++ix) {
            float a = ix / static_cast<float>(radial_segments) * TAU;
            float c = std::cos(a), s = std::sin(a);

            vertices.push_back(Vector3(row_radius * c, y, row_radius * s));
            normals.push_back(
                    Vector3(c * (row_radius / radius), ny, s * (row_radius / radius)));
            // UV: u wraps around (a), v goes along the height (iy).
            uvs.push_back(Vector2(ix / static_cast<float>(radial_segments),
                                  iy / static_cast<float>(rings)));
        }
    }

    // Grid indices: same pattern as SphereMesh (pole rows degenerate to fans)
    for (int iy = 0; iy < rings; ++iy) {
        for (int ix = 0; ix < radial_segments; ++ix) {
            int first = iy * (radial_segments + 1) + ix;
            int second = first + radial_segments + 1;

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
// CylinderMesh
// ============================================================================

CylinderMesh::CylinderMesh() {
    _generate_mesh();
}

void CylinderMesh::set_bottom_radius(float p_value) {
    bottom_radius = p_value;
    _generate_mesh();
}

void CylinderMesh::set_height(float p_value) {
    height = p_value;
    _generate_mesh();
}

void CylinderMesh::set_radial_segments(int p_segments) {
    radial_segments = p_segments;
    _generate_mesh();
}

void CylinderMesh::set_rings(int p_rings) {
    rings = p_rings;
    _generate_mesh();
}

void CylinderMesh::set_top_radius(float p_value) {
    top_radius = p_value;
    _generate_mesh();
}

size_t CylinderMesh::get_vertex_count() const {
    return vertices.size();
}

size_t CylinderMesh::get_index_count() const {
    return indices.size();
}

void CylinderMesh::_generate_mesh() {
    vertices.clear();
    normals.clear();
    indices.clear();
    uvs.clear();

    float half_h = height * 0.5f;
    float slope = (top_radius - bottom_radius) / height; // dr/dy of the side wall

    // Side wall: rings+1 rows, radius interpolated bottom -> top (a cone when
    // one radius is zero). The outward normal tilts by exactly -dr/dy.
    for (int iy = 0; iy <= rings; ++iy) {
        float y = -half_h + height * static_cast<float>(iy) / static_cast<float>(rings);
        float r_row = bottom_radius + (top_radius - bottom_radius) *
                                       static_cast<float>(iy) / static_cast<float>(rings);

        for (int ix = 0; ix <= radial_segments; ++ix) {
            float a = ix / static_cast<float>(radial_segments) * TAU;
            float c = std::cos(a), s = std::sin(a);

            vertices.push_back(Vector3(r_row * c, y, r_row * s));
            float inv_len = 1.0f / std::sqrt(1.0f + slope * slope);
            normals.push_back(Vector3(c * inv_len, -slope * inv_len, s * inv_len));
            // UV: u wraps around (a), v goes along the height (iy).
            uvs.push_back(Vector2(ix / static_cast<float>(radial_segments),
                                  iy / static_cast<float>(rings)));
        }
    }

    // Wall indices (grid quads)
    for (int iy = 0; iy < rings; ++iy) {
        for (int ix = 0; ix < radial_segments; ++ix) {
            int first = iy * (radial_segments + 1) + ix;
            int second = first + radial_segments + 1;

            indices.push_back(first);
            indices.push_back(second);
            indices.push_back(first + 1);
            indices.push_back(first + 1);
            indices.push_back(second);
            indices.push_back(second + 1);
        }
    }

    // Top cap: fan from the center, front face pointing up. Skipped when the
    // top radius is zero (cone), as Godot documents it.
    if (top_radius > 0.0f) {
        int base = static_cast<int>(vertices.size());
        vertices.push_back(Vector3(0.0f, half_h, 0.0f));
        normals.push_back(Vector3(0.0f, 1.0f, 0.0f));
        uvs.push_back(Vector2(0.5f, 0.5f)); // cap center
        for (int ix = 0; ix < radial_segments; ++ix) {
            float a = ix / static_cast<float>(radial_segments) * TAU;
            vertices.push_back(
                    Vector3(top_radius * std::cos(a), half_h, top_radius * std::sin(a)));
            normals.push_back(Vector3(0.0f, 1.0f, 0.0f));
            // Polar UV: center (0.5,0.5), rim on the unit circle.
            uvs.push_back(Vector2(0.5f + 0.5f * std::cos(a), 0.5f + 0.5f * std::sin(a)));
        }
        for (int ix = 0; ix < radial_segments; ++ix) {
            int i0 = base + 1 + ix;
            int i1 = base + 1 + (ix + 1) % radial_segments; // wrap back to the first rim vertex
            indices.push_back(base);
            indices.push_back(i1);
            indices.push_back(i0);
        }
    }

    // Bottom cap: same fan, front face pointing down.
    if (bottom_radius > 0.0f) {
        int base = static_cast<int>(vertices.size());
        vertices.push_back(Vector3(0.0f, -half_h, 0.0f));
        normals.push_back(Vector3(0.0f, -1.0f, 0.0f));
        uvs.push_back(Vector2(0.5f, 0.5f)); // cap center
        for (int ix = 0; ix < radial_segments; ++ix) {
            float a = ix / static_cast<float>(radial_segments) * TAU;
            vertices.push_back(
                    Vector3(bottom_radius * std::cos(a), -half_h, bottom_radius * std::sin(a)));
            normals.push_back(Vector3(0.0f, -1.0f, 0.0f));
            // Polar UV: center (0.5,0.5), rim on the unit circle.
            uvs.push_back(Vector2(0.5f + 0.5f * std::cos(a), 0.5f + 0.5f * std::sin(a)));
        }
        for (int ix = 0; ix < radial_segments; ++ix) {
            int i0 = base + 1 + ix;
            int i1 = base + 1 + (ix + 1) % radial_segments; // wrap back to the first rim vertex
            indices.push_back(base);
            indices.push_back(i0);
            indices.push_back(i1);
        }
    }

    _bump_version();
}

// ============================================================================
// TorusMesh
// ============================================================================

TorusMesh::TorusMesh() {
    _generate_mesh();
}

void TorusMesh::set_inner_radius(float p_value) {
    inner_radius = p_value;
    _generate_mesh();
}

void TorusMesh::set_outer_radius(float p_value) {
    outer_radius = p_value;
    _generate_mesh();
}

void TorusMesh::set_ring_segments(int p_segments) {
    ring_segments = p_segments;
    _generate_mesh();
}

void TorusMesh::set_rings(int p_rings) {
    rings = p_rings;
    _generate_mesh();
}

size_t TorusMesh::get_vertex_count() const {
    return vertices.size();
}

size_t TorusMesh::get_index_count() const {
    return indices.size();
}

void TorusMesh::_generate_mesh() {
    vertices.clear();
    normals.clear();
    indices.clear();
    uvs.clear();

    // Donut lying flat: centerline circle of radius R in the XZ plane, tube
    // cross-section of radius r. Hole axis is +Y.
    float R = (outer_radius + inner_radius) * 0.5f;
    float r_tube = (outer_radius - inner_radius) * 0.5f;
    if (r_tube < 0.0f) {
        r_tube = 0.0f; // inner >= outer degenerates to a flat ring, not NaNs
    }

    for (int iu = 0; iu <= rings; ++iu) {
        float u = iu / static_cast<float>(rings) * TAU;   // around the centerline
        Vector3 dir(std::cos(u), 0.0f, std::sin(u));      // radial direction

        for (int iv = 0; iv <= ring_segments; ++iv) {
            float v = iv / static_cast<float>(ring_segments) * TAU; // around the tube
            Vector3 n(dir.x * std::cos(v), std::sin(v), dir.z * std::cos(v));

            vertices.push_back(Vector3(
                    dir.x * R + r_tube * n.x,
                    r_tube * n.y,
                    dir.z * R + r_tube * n.z));
            normals.push_back(n); // unit by construction
            // UV: u around the centerline, v around the tube.
            uvs.push_back(Vector2(iu / static_cast<float>(rings),
                                  iv / static_cast<float>(ring_segments)));
        }
    }

    // Grid indices: same pattern as SphereMesh (both directions wrap via the
    // duplicated seam rows)
    for (int iu = 0; iu < rings; ++iu) {
        for (int iv = 0; iv < ring_segments; ++iv) {
            int first = iu * (ring_segments + 1) + iv;
            int second = first + ring_segments + 1;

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
