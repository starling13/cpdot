#ifndef GODOTPP_PRIMITIVE_MESH_HPP
#define GODOTPP_PRIMITIVE_MESH_HPP

#include "godotpp/scene/mesh.hpp"

namespace godot {

// BoxMesh - a simple box/cube mesh
class BoxMesh : public Mesh {
public:
    BoxMesh();
    ~BoxMesh() override = default;

    String get_class_name() const override { return "BoxMesh"; }

    // Size
    void set_size(const Vector3& p_size);
    Vector3 get_size() const { return size; }

    // Subdivisions (for more detail)
    void set_subdivisions(int p_subdivisions);
    int get_subdivisions() const { return subdivisions; }

    // Mesh interface
    int get_surface_count() const override { return 1; }
    size_t get_vertex_count() const override;
    size_t get_index_count() const override;

    // Access vertex data
    const std::vector<Vector3>& get_vertices() const override { return vertices; }
    const std::vector<Vector3>& get_normals() const override { return normals; }
    const std::vector<int>& get_indices() const override { return indices; }
    const std::vector<Vector2>& get_uvs() const override { return uvs; }

private:
    Vector3 size{1.0f, 1.0f, 1.0f};
    int subdivisions{1};

    std::vector<Vector3> vertices;
    std::vector<Vector3> normals;
    std::vector<int> indices;
    std::vector<Vector2> uvs;

    void _generate_mesh();
};

// SphereMesh - a sphere mesh (Godot 3.6: scene/resources/meshes/sphere_mesh.h)
class SphereMesh : public Mesh {
public:
    SphereMesh();
    ~SphereMesh() override = default;

    String get_class_name() const override { return "SphereMesh"; }

    // Radius of the sphere (Godot's 'radius', default 1.0)
    void set_radius(float p_radius);
    float get_radius() const { return radius; }

    // Full height of the sphere (Godot's 'height', default 2.0)
    void set_height(float p_height);
    float get_height() const { return height; }

    // If true, a hemisphere is created rather than a full sphere (Godot's
    // 'is_hemisphere', default false)
    void set_is_hemisphere(bool p_hemisphere);
    bool get_is_hemisphere() const { return is_hemisphere; }

    // Number of radial segments on the sphere (Godot's 'radial_segments',
    // default 64)
    void set_radial_segments(int p_segments);
    int get_radial_segments() const { return radial_segments; }

    // Number of segments along the height of the sphere (Godot's 'rings',
    // default 32)
    void set_rings(int p_rings);
    int get_rings() const { return rings; }

    // Mesh interface
    int get_surface_count() const override { return 1; }
    size_t get_vertex_count() const override;
    size_t get_index_count() const override;

    // Access vertex data
    const std::vector<Vector3>& get_vertices() const override { return vertices; }
    const std::vector<Vector3>& get_normals() const override { return normals; }
    const std::vector<int>& get_indices() const override { return indices; }
    const std::vector<Vector2>& get_uvs() const override { return uvs; }

private:
    float radius{1.0f};
    float height{2.0f};
    bool is_hemisphere{false};
    int radial_segments{64};
    int rings{32};

    std::vector<Vector3> vertices;
    std::vector<Vector3> normals;
    std::vector<int> indices;
    std::vector<Vector2> uvs;

    void _generate_mesh();
};

// PlaneMesh - a simple plane mesh (Godot 3.6: scene/resources/meshes/plane_mesh.h)
class PlaneMesh : public Mesh {
public:
    PlaneMesh();
    ~PlaneMesh() override = default;

    String get_class_name() const override { return "PlaneMesh"; }

    // Size (width and depth, height is always 0). Godot's default is (2, 2).
    void set_size(const Vector2& p_size);
    Vector2 get_size() const { return size; }

    // Subdivisions along the width (Godot's 'subdivide_width', default 0)
    void set_subdivide_width(int p_subdivisions);
    int get_subdivide_width() const { return subdivide_width; }

    // Subdivisions along the depth (Godot's 'subdivide_depth', default 0)
    void set_subdivide_depth(int p_subdivisions);
    int get_subdivide_depth() const { return subdivide_depth; }

    // Offset of the plane's center (Godot's 'center_offset', default (0, 0, 0))
    void set_center_offset(const Vector3& p_offset) { center_offset = p_offset; }
    Vector3 get_center_offset() const { return center_offset; }

    // Mesh interface
    int get_surface_count() const override { return 1; }
    size_t get_vertex_count() const override;
    size_t get_index_count() const override;

    // Access vertex data
    const std::vector<Vector3>& get_vertices() const override { return vertices; }
    const std::vector<Vector3>& get_normals() const override { return normals; }
    const std::vector<int>& get_indices() const override { return indices; }
    const std::vector<Vector2>& get_uvs() const override { return uvs; }

private:
    Vector2 size{2.0f, 2.0f};
    int subdivide_width{0};
    int subdivide_depth{0};
    Vector3 center_offset{Vector3::ZERO};

    std::vector<Vector3> vertices;
    std::vector<Vector3> normals;
    std::vector<int> indices;
    std::vector<Vector2> uvs;

    void _generate_mesh();
};

// CapsuleMesh - a capsule: cylindrical middle + hemispherical ends (Godot: CapsuleMesh)
class CapsuleMesh : public Mesh {
public:
    CapsuleMesh();
    ~CapsuleMesh() override = default;

    String get_class_name() const override { return "CapsuleMesh"; }

    // Height of the middle cylindrical part, without the hemispherical ends.
    // Total height is mid_height + 2 * radius.
    void set_mid_height(float p_value);
    float get_mid_height() const { return mid_height; }

    // Number of radial segments around the capsule
    void set_radial_segments(int p_segments);
    int get_radial_segments() const { return radial_segments; }

    // Radius of the capsule (and of its hemispherical ends)
    void set_radius(float p_value);
    float get_radius() const { return radius; }

    // Number of rings along the height of the capsule
    void set_rings(int p_rings);
    int get_rings() const { return rings; }

    // Mesh interface
    int get_surface_count() const override { return 1; }
    size_t get_vertex_count() const override;
    size_t get_index_count() const override;

    // Access vertex data
    const std::vector<Vector3>& get_vertices() const override { return vertices; }
    const std::vector<Vector3>& get_normals() const override { return normals; }
    const std::vector<int>& get_indices() const override { return indices; }
    const std::vector<Vector2>& get_uvs() const override { return uvs; }

private:
    float mid_height{1.0f};
    int radial_segments{64};
    float radius{1.0f};
    int rings{8};

    std::vector<Vector3> vertices;
    std::vector<Vector3> normals;
    std::vector<int> indices;
    std::vector<Vector2> uvs;

    void _generate_mesh();
};

// CylinderMesh - a cylinder (or cone when a radius is 0) (Godot: CylinderMesh)
class CylinderMesh : public Mesh {
public:
    CylinderMesh();
    ~CylinderMesh() override = default;

    String get_class_name() const override { return "CylinderMesh"; }

    // Bottom radius. If set to 0 the bottom cap is not generated (cone shape).
    void set_bottom_radius(float p_value);
    float get_bottom_radius() const { return bottom_radius; }

    // Full height of the cylinder
    void set_height(float p_value);
    float get_height() const { return height; }

    // Number of radial segments around the side wall
    void set_radial_segments(int p_segments);
    int get_radial_segments() const { return radial_segments; }

    // Number of edge rings along the height (geometry subdivision only)
    void set_rings(int p_rings);
    int get_rings() const { return rings; }

    // Top radius. If set to 0 the top cap is not generated (cone shape).
    void set_top_radius(float p_value);
    float get_top_radius() const { return top_radius; }

    // Mesh interface
    int get_surface_count() const override { return 1; }
    size_t get_vertex_count() const override;
    size_t get_index_count() const override;

    // Access vertex data
    const std::vector<Vector3>& get_vertices() const override { return vertices; }
    const std::vector<Vector3>& get_normals() const override { return normals; }
    const std::vector<int>& get_indices() const override { return indices; }
    const std::vector<Vector2>& get_uvs() const override { return uvs; }

private:
    float bottom_radius{1.0f};
    float height{2.0f};
    int radial_segments{64};
    int rings{4};
    float top_radius{1.0f};

    std::vector<Vector3> vertices;
    std::vector<Vector3> normals;
    std::vector<int> indices;
    std::vector<Vector2> uvs;

    void _generate_mesh();
};

// TorusMesh - a torus lying flat (hole along +Y) (Godot: TorusMesh)
class TorusMesh : public Mesh {
public:
    TorusMesh();
    ~TorusMesh() override = default;

    String get_class_name() const override { return "TorusMesh"; }

    // Inner radius of the torus
    void set_inner_radius(float p_value);
    float get_inner_radius() const { return inner_radius; }

    // Outer radius of the torus
    void set_outer_radius(float p_value);
    float get_outer_radius() const { return outer_radius; }

    // Number of edges each ring (the tube cross-section) is constructed of
    void set_ring_segments(int p_segments);
    int get_ring_segments() const { return ring_segments; }

    // Number of slices around the centerline circle
    void set_rings(int p_rings);
    int get_rings() const { return rings; }

    // Mesh interface
    int get_surface_count() const override { return 1; }
    size_t get_vertex_count() const override;
    size_t get_index_count() const override;

    // Access vertex data
    const std::vector<Vector3>& get_vertices() const override { return vertices; }
    const std::vector<Vector3>& get_normals() const override { return normals; }
    const std::vector<int>& get_indices() const override { return indices; }
    const std::vector<Vector2>& get_uvs() const override { return uvs; }

private:
    float inner_radius{0.5f};
    float outer_radius{1.0f};
    int ring_segments{32};
    int rings{64};

    std::vector<Vector3> vertices;
    std::vector<Vector3> normals;
    std::vector<int> indices;
    std::vector<Vector2> uvs;

    void _generate_mesh();
};

} // namespace godot

#endif // GODOTPP_PRIMITIVE_MESH_HPP
