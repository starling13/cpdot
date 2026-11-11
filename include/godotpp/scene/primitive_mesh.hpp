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

private:
    Vector3 size{1.0f, 1.0f, 1.0f};
    int subdivisions{1};

    std::vector<Vector3> vertices;
    std::vector<Vector3> normals;
    std::vector<int> indices;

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

private:
    float radius{1.0f};
    int phi_segments{16};
    int theta_segments{8};
    float openness{PI * 2}; // Full sphere

    std::vector<Vector3> vertices;
    std::vector<Vector3> normals;
    std::vector<int> indices;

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

private:
    Vector2 size{1.0f, 1.0f};
    Vector2 tessellation{1, 1};

    std::vector<Vector3> vertices;
    std::vector<Vector3> normals;
    std::vector<int> indices;

    void _generate_mesh();
};

} // namespace godot

#endif // GODOTPP_PRIMITIVE_MESH_HPP
