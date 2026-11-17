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

// SphereMesh - a sphere mesh
class SphereMesh : public Mesh {
public:
    SphereMesh();
    ~SphereMesh() override = default;

    String get_class_name() const override { return "SphereMesh"; }

    // Radius
    void set_radius(float p_radius);
    float get_radius() const { return radius; }

    // Segments (horizontal and vertical)
    void set_phi_segments(int p_segments);
    int get_phi_segments() const { return phi_segments; }

    void set_theta_segments(int p_segments);
    int get_theta_segments() const { return theta_segments; }

    // Openness (0 to PI*2, PI*2 = full sphere)
    void set_openness(float p_openness);
    float get_openness() const { return openness; }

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
    int phi_segments{16};
    int theta_segments{8};
    float openness{PI * 2}; // Full sphere

    std::vector<Vector3> vertices;
    std::vector<Vector3> normals;
    std::vector<int> indices;
    std::vector<Vector2> uvs;

    void _generate_mesh();
};

// PlaneMesh - a simple plane mesh
class PlaneMesh : public Mesh {
public:
    PlaneMesh();
    ~PlaneMesh() override = default;

    String get_class_name() const override { return "PlaneMesh"; }

    // Size (width and depth, height is always 0)
    void set_size(const Vector2& p_size);
    Vector2 get_size() const { return size; }

    // Tessellation (segments)
    void set_tessellation(const Vector2& p_tessellation);
    Vector2 get_tessellation() const { return tessellation; }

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
    Vector2 size{1.0f, 1.0f};
    Vector2 tessellation{1, 1};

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
