#include <iostream>
#include <cmath>
#include <algorithm>
#include "godotpp/scene/primitive_mesh.hpp"
#include "godotpp/scene/mesh_instance.hpp"

using namespace godot;

#define APPROX_EQ(a, b, eps) (std::abs((a) - (b)) < (eps))

void test_box_mesh() {
    std::cout << "Test: BoxMesh creation" << std::endl;

    BoxMesh* box = new BoxMesh();

    // Default size should be (1, 1, 1)
    Vector3 size = box->get_size();
    if (!APPROX_EQ(size.x, 1, 0.001f) || 
        !APPROX_EQ(size.y, 1, 0.001f) || 
        !APPROX_EQ(size.z, 1, 0.001f)) {
        std::cerr << "FAIL: Default box size incorrect" << std::endl;
        delete box;
        exit(1);
    }

    // A box has 6 faces * 4 vertices = 24 vertices
    if (box->get_vertex_count() != 24) {
        std::cerr << "FAIL: BoxMesh vertex count incorrect: " << box->get_vertex_count() << std::endl;
        delete box;
        exit(1);
    }

    // A box has 6 faces * 6 indices = 36 indices
    if (box->get_index_count() != 36) {
        std::cerr << "FAIL: BoxMesh index count incorrect: " << box->get_index_count() << std::endl;
        delete box;
        exit(1);
    }

    // Test custom size
    box->set_size(Vector3(2, 3, 4));
    size = box->get_size();
    if (!APPROX_EQ(size.x, 2, 0.001f) || 
        !APPROX_EQ(size.y, 3, 0.001f) || 
        !APPROX_EQ(size.z, 4, 0.001f)) {
        std::cerr << "FAIL: BoxMesh size not set correctly" << std::endl;
        delete box;
        exit(1);
    }

    delete box;
    std::cout << "PASS" << std::endl;
}

void test_sphere_mesh() {
    std::cout << "Test: SphereMesh creation" << std::endl;

    SphereMesh* sphere = new SphereMesh();

    // Default radius should be 1
    if (!APPROX_EQ(sphere->get_radius(), 1, 0.001f)) {
        std::cerr << "FAIL: Default sphere radius incorrect" << std::endl;
        delete sphere;
        exit(1);
    }

    // Default segments (Godot 3.6 defaults)
    if (sphere->get_radial_segments() != 64) {
        std::cerr << "FAIL: Default radial segments incorrect" << std::endl;
        delete sphere;
        exit(1);
    }

    if (sphere->get_rings() != 32) {
        std::cerr << "FAIL: Default rings incorrect" << std::endl;
        delete sphere;
        exit(1);
    }

    // Default height (Godot 3.6)
    if (!APPROX_EQ(sphere->get_height(), 2.0f, 0.001f)) {
        std::cerr << "FAIL: Default sphere height incorrect" << std::endl;
        delete sphere;
        exit(1);
    }

    // Not a hemisphere by default
    if (sphere->get_is_hemisphere()) {
        std::cerr << "FAIL: Sphere should not be a hemisphere by default" << std::endl;
        delete sphere;
        exit(1);
    }

    // Should have vertices and indices
    if (sphere->get_vertex_count() == 0) {
        std::cerr << "FAIL: SphereMesh has no vertices" << std::endl;
        delete sphere;
        exit(1);
    }

    if (sphere->get_index_count() == 0) {
        std::cerr << "FAIL: SphereMesh has no indices" << std::endl;
        delete sphere;
        exit(1);
    }

    // Geometry check: every vertex lies on the sphere surface (distance from
    // origin == radius) and the bounding box spans +/- radius.
    const std::vector<Vector3>& verts = sphere->get_vertices();
    float max_dev = 0.0f;
    float min_x = 1e9f, max_x = -1e9f, min_y = 1e9f, max_y = -1e9f, min_z = 1e9f, max_z = -1e9f;
    for (const Vector3& v : verts) {
        float r = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
        max_dev = std::max(max_dev, std::abs(r - 1.0f));
        min_x = std::min(min_x, v.x); max_x = std::max(max_x, v.x);
        min_y = std::min(min_y, v.y); max_y = std::max(max_y, v.y);
        min_z = std::min(min_z, v.z); max_z = std::max(max_z, v.z);
    }
    if (!APPROX_EQ(max_dev, 0.0f, 0.01f)) {
        std::cerr << "FAIL: Sphere vertex off the surface: " << max_dev << std::endl;
        delete sphere;
        exit(1);
    }
    if (!APPROX_EQ(min_x, -1.0f, 0.01f) || !APPROX_EQ(max_x, 1.0f, 0.01f) ||
        !APPROX_EQ(min_y, -1.0f, 0.01f) || !APPROX_EQ(max_y, 1.0f, 0.01f) ||
        !APPROX_EQ(min_z, -1.0f, 0.01f) || !APPROX_EQ(max_z, 1.0f, 0.01f)) {
        std::cerr << "FAIL: Sphere bounding box incorrect" << std::endl;
        delete sphere;
        exit(1);
    }

    // Hemisphere: base at y=0, top at y=height, still on the unit sphere.
    sphere->set_is_hemisphere(true);
    sphere->set_height(1.0f);
    const std::vector<Vector3>& hverts = sphere->get_vertices();
    float hmin_y = 1e9f, hmax_y = -1e9f;
    for (const Vector3& v : hverts) {
        hmin_y = std::min(hmin_y, v.y); hmax_y = std::max(hmax_y, v.y);
    }
    if (!APPROX_EQ(hmin_y, 0.0f, 0.01f) || !APPROX_EQ(hmax_y, 1.0f, 0.01f)) {
        std::cerr << "FAIL: Hemisphere y range incorrect: [" << hmin_y << ", " << hmax_y << "]" << std::endl;
        delete sphere;
        exit(1);
    }

    // Test custom radius
    sphere->set_radius(2.5f);
    if (!APPROX_EQ(sphere->get_radius(), 2.5f, 0.001f)) {
        std::cerr << "FAIL: SphereMesh radius not set correctly" << std::endl;
        delete sphere;
        exit(1);
    }

    delete sphere;
    std::cout << "PASS" << std::endl;
}

void test_plane_mesh() {
    std::cout << "Test: PlaneMesh creation" << std::endl;

    PlaneMesh* plane = new PlaneMesh();

    // Default size should be (2, 2) (Godot 3.6)
    Vector2 size = plane->get_size();
    if (!APPROX_EQ(size.x, 2, 0.001f) ||
        !APPROX_EQ(size.y, 2, 0.001f)) {
        std::cerr << "FAIL: Default plane size incorrect" << std::endl;
        delete plane;
        exit(1);
    }

    // Default subdivisions are 0 (Godot 3.6)
    if (plane->get_subdivide_width() != 0 || plane->get_subdivide_depth() != 0) {
        std::cerr << "FAIL: Default plane subdivisions incorrect" << std::endl;
        delete plane;
        exit(1);
    }

    // Should have vertices and indices
    if (plane->get_vertex_count() == 0) {
        std::cerr << "FAIL: PlaneMesh has no vertices" << std::endl;
        delete plane;
        exit(1);
    }

    if (plane->get_index_count() == 0) {
        std::cerr << "FAIL: PlaneMesh has no indices" << std::endl;
        delete plane;
        exit(1);
    }

    // Test custom size
    plane->set_size(Vector2(10, 5));
    size = plane->get_size();
    if (!APPROX_EQ(size.x, 10, 0.001f) || 
        !APPROX_EQ(size.y, 5, 0.001f)) {
        std::cerr << "FAIL: PlaneMesh size not set correctly" << std::endl;
        delete plane;
        exit(1);
    }

    delete plane;
    std::cout << "PASS" << std::endl;
}

static bool indices_in_bounds(const std::vector<int>& p_indices, size_t p_vertex_count) {
    for (int idx : p_indices) {
        if (idx < 0 || static_cast<size_t>(idx) >= p_vertex_count) {
            return false;
        }
    }
    return true;
}

void test_capsule_mesh() {
    std::cout << "Test: CapsuleMesh creation" << std::endl;

    CapsuleMesh* capsule = new CapsuleMesh();

    // Godot 3.6 defaults
    if (!APPROX_EQ(capsule->get_mid_height(), 1, 0.001f) ||
        !APPROX_EQ(capsule->get_radius(), 1, 0.001f)) {
        std::cerr << "FAIL: Default capsule mid_height/radius incorrect" << std::endl;
        delete capsule;
        exit(1);
    }
    if (capsule->get_radial_segments() != 64 || capsule->get_rings() != 8) {
        std::cerr << "FAIL: Default capsule segments incorrect" << std::endl;
        delete capsule;
        exit(1);
    }

    // Vertex grid: (rings + 1) rows x (radial_segments + 1) columns
    size_t expected_vertices =
            static_cast<size_t>(capsule->get_rings() + 1) *
            static_cast<size_t>(capsule->get_radial_segments() + 1);
    if (capsule->get_vertex_count() != expected_vertices) {
        std::cerr << "FAIL: CapsuleMesh vertex count incorrect: "
                  << capsule->get_vertex_count() << " != " << expected_vertices << std::endl;
        delete capsule;
        exit(1);
    }

    // Index count: rings * radial_segments quads, 6 indices each
    size_t expected_indices = static_cast<size_t>(capsule->get_rings()) *
                              static_cast<size_t>(capsule->get_radial_segments()) * 6;
    if (capsule->get_index_count() != expected_indices) {
        std::cerr << "FAIL: CapsuleMesh index count incorrect" << std::endl;
        delete capsule;
        exit(1);
    }

    // Total height == mid_height + 2 * radius (Godot's documented formula)
    const std::vector<Vector3>& verts = capsule->get_vertices();
    float min_y = verts[0].y, max_y = verts[0].y;
    for (const Vector3& v : verts) {
        if (v.y < min_y) min_y = v.y;
        if (v.y > max_y) max_y = v.y;
    }
    if (!APPROX_EQ(max_y - min_y, 3.0f, 0.01f)) {
        std::cerr << "FAIL: Capsule total height incorrect: " << (max_y - min_y) << std::endl;
        delete capsule;
        exit(1);
    }

    // Normals must be unit length everywhere
    const std::vector<Vector3>& norms = capsule->get_normals();
    for (const Vector3& n : norms) {
        float len = std::sqrt(n.x * n.x + n.y * n.y + n.z * n.z);
        if (!APPROX_EQ(len, 1.0f, 0.01f)) {
            std::cerr << "FAIL: Capsule normal not unit length: " << len << std::endl;
            delete capsule;
            exit(1);
        }
    }

    if (!indices_in_bounds(capsule->get_indices(), capsule->get_vertex_count())) {
        std::cerr << "FAIL: CapsuleMesh has out-of-range indices" << std::endl;
        delete capsule;
        exit(1);
    }

    // A setter must regenerate the geometry and bump the data version
    uint32_t version_before = capsule->get_version();
    capsule->set_mid_height(2.0f);
    if (capsule->get_version() == version_before) {
        std::cerr << "FAIL: CapsuleMesh set_mid_height did not regenerate" << std::endl;
        delete capsule;
        exit(1);
    }

    delete capsule;
    std::cout << "PASS" << std::endl;
}

void test_cylinder_mesh() {
    std::cout << "Test: CylinderMesh creation" << std::endl;

    CylinderMesh* cyl = new CylinderMesh();

    // Godot 3.6 defaults
    if (!APPROX_EQ(cyl->get_bottom_radius(), 1, 0.001f) ||
        !APPROX_EQ(cyl->get_top_radius(), 1, 0.001f) ||
        !APPROX_EQ(cyl->get_height(), 2, 0.001f)) {
        std::cerr << "FAIL: Default cylinder radii/height incorrect" << std::endl;
        delete cyl;
        exit(1);
    }
    if (cyl->get_radial_segments() != 64 || cyl->get_rings() != 4) {
        std::cerr << "FAIL: Default cylinder segments incorrect" << std::endl;
        delete cyl;
        exit(1);
    }

    // Vertices: wall (rings+1)*(radial+1) + two caps of (1 center + radial rim)
    size_t expected_vertices = static_cast<size_t>(cyl->get_rings() + 1) *
                                    static_cast<size_t>(cyl->get_radial_segments() + 1) +
                               2 * static_cast<size_t>(cyl->get_radial_segments() + 1);
    if (cyl->get_vertex_count() != expected_vertices) {
        std::cerr << "FAIL: CylinderMesh vertex count incorrect: "
                  << cyl->get_vertex_count() << " != " << expected_vertices << std::endl;
        delete cyl;
        exit(1);
    }

    // Indices: wall quads + two fan caps (radial_segments triangles each)
    size_t expected_indices = static_cast<size_t>(cyl->get_rings()) *
                                       static_cast<size_t>(cyl->get_radial_segments()) * 6 +
                              2 * static_cast<size_t>(cyl->get_radial_segments()) * 3;
    if (cyl->get_index_count() != expected_indices) {
        std::cerr << "FAIL: CylinderMesh index count incorrect" << std::endl;
        delete cyl;
        exit(1);
    }

    // Straight cylinder: every vertex lies on the unit wall (r == 1), except
    // for the two cap centers which sit on the axis at y = +/- height/2.
    const std::vector<Vector3>& verts = cyl->get_vertices();
    float half_height = cyl->get_height() * 0.5f;
    for (const Vector3& v : verts) {
        float r_horiz = std::sqrt(v.x * v.x + v.z * v.z);
        bool on_wall = APPROX_EQ(r_horiz, 1.0f, 0.01f);
        bool cap_center = APPROX_EQ(v.x, 0, 0.001f) && APPROX_EQ(v.z, 0, 0.001f) &&
                          (APPROX_EQ(v.y, half_height, 0.01f) ||
                           APPROX_EQ(v.y, -half_height, 0.01f));
        if (!on_wall && !cap_center) {
            std::cerr << "FAIL: Cylinder vertex off the unit wall: " << r_horiz << std::endl;
            delete cyl;
            exit(1);
        }
    }

    if (!indices_in_bounds(cyl->get_indices(), cyl->get_vertex_count())) {
        std::cerr << "FAIL: CylinderMesh has out-of-range indices" << std::endl;
        delete cyl;
        exit(1);
    }

    // Cone mode: a zero top radius drops the top cap (Godot-documented)
    size_t vertices_with_caps = cyl->get_vertex_count();
    size_t indices_with_caps = cyl->get_index_count();
    cyl->set_top_radius(0.0f);
    if (cyl->get_vertex_count() != vertices_with_caps - static_cast<size_t>(cyl->get_radial_segments() + 1)) {
        std::cerr << "FAIL: Cone mode must drop exactly the top cap" << std::endl;
        delete cyl;
        exit(1);
    }
    if (cyl->get_index_count() != indices_with_caps - static_cast<size_t>(cyl->get_radial_segments()) * 3) {
        std::cerr << "FAIL: Cone mode must drop exactly the top cap indices" << std::endl;
        delete cyl;
        exit(1);
    }

    delete cyl;
    std::cout << "PASS" << std::endl;
}

void test_torus_mesh() {
    std::cout << "Test: TorusMesh creation" << std::endl;

    TorusMesh* torus = new TorusMesh();

    // Godot 3.6 defaults
    if (!APPROX_EQ(torus->get_inner_radius(), 0.5f, 0.001f) ||
        !APPROX_EQ(torus->get_outer_radius(), 1, 0.001f)) {
        std::cerr << "FAIL: Default torus radii incorrect" << std::endl;
        delete torus;
        exit(1);
    }
    if (torus->get_ring_segments() != 32 || torus->get_rings() != 64) {
        std::cerr << "FAIL: Default torus segments incorrect" << std::endl;
        delete torus;
        exit(1);
    }

    // Vertex grid: (rings + 1) slices x (ring_segments + 1) around the tube
    size_t expected_vertices = static_cast<size_t>(torus->get_rings() + 1) *
                               static_cast<size_t>(torus->get_ring_segments() + 1);
    if (torus->get_vertex_count() != expected_vertices) {
        std::cerr << "FAIL: TorusMesh vertex count incorrect: "
                  << torus->get_vertex_count() << " != " << expected_vertices << std::endl;
        delete torus;
        exit(1);
    }

    size_t expected_indices = static_cast<size_t>(torus->get_rings()) *
                              static_cast<size_t>(torus->get_ring_segments()) * 6;
    if (torus->get_index_count() != expected_indices) {
        std::cerr << "FAIL: TorusMesh index count incorrect" << std::endl;
        delete torus;
        exit(1);
    }

    // Geometry bounds: horizontal distance from the Y axis stays within
    // [inner_radius, outer_radius]; y stays within +/- tube radius.
    const std::vector<Vector3>& verts = torus->get_vertices();
    float min_r = 1e9f, max_r = -1e9f, max_abs_y = 0.0f;
    for (const Vector3& v : verts) {
        float r_horiz = std::sqrt(v.x * v.x + v.z * v.z);
        if (r_horiz < min_r) min_r = r_horiz;
        if (r_horiz > max_r) max_r = r_horiz;
        if (std::abs(v.y) > max_abs_y) max_abs_y = std::abs(v.y);
    }
    float tube_radius = (torus->get_outer_radius() - torus->get_inner_radius()) * 0.5f;
    if (!APPROX_EQ(max_r, torus->get_outer_radius(), 0.01f) ||
        !APPROX_EQ(min_r, torus->get_inner_radius(), 0.01f) ||
        !APPROX_EQ(max_abs_y, tube_radius, 0.01f)) {
        std::cerr << "FAIL: Torus bounds incorrect: r[" << min_r << ", " << max_r
                  << "] y+/-" << max_abs_y << std::endl;
        delete torus;
        exit(1);
    }

    if (!indices_in_bounds(torus->get_indices(), torus->get_vertex_count())) {
        std::cerr << "FAIL: TorusMesh has out-of-range indices" << std::endl;
        delete torus;
        exit(1);
    }

    // A setter must regenerate the geometry and bump the data version
    uint32_t version_before = torus->get_version();
    torus->set_outer_radius(2.0f);
    if (torus->get_version() == version_before) {
        std::cerr << "FAIL: TorusMesh set_outer_radius did not regenerate" << std::endl;
        delete torus;
        exit(1);
    }

    delete torus;
    std::cout << "PASS" << std::endl;
}

void test_mesh_instance() {
    std::cout << "Test: MeshInstance" << std::endl;

    MeshInstance* mi = new MeshInstance();

    // Default mesh should be nullptr
    if (!mi->get_mesh().is_null()) {
        std::cerr << "FAIL: Default mesh should be null" << std::endl;
        delete mi;
        exit(1);
    }

    // Set a mesh - the instance must hold its own reference (Godot's Ref<Mesh>)
    BoxMesh* box_raw = new BoxMesh();
    Ref<Mesh> local_box(box_raw);
    mi->set_mesh(local_box);

    if (!(mi->get_mesh() == box_raw)) {
        std::cerr << "FAIL: Mesh not set correctly" << std::endl;
        delete mi;
        exit(1);
    }

    // Both the local ref and the instance hold references
    if (local_box.get_reference_count() != 2) {
        std::cerr << "FAIL: Expected reference count 2, got "
                  << local_box.get_reference_count() << std::endl;
        delete mi;
        exit(1);
    }

    // Test shadow casting
    mi->set_cast_shadow(MeshInstance::CASTING_SHADOWS_DISABLED);
    if (mi->get_cast_shadow() != MeshInstance::CASTING_SHADOWS_DISABLED) {
        std::cerr << "FAIL: Shadow casting mode not set correctly" << std::endl;
        delete mi;
        exit(1);
    }

    // Test shadow receiving
    mi->set_receive_shadow(false);
    if (mi->has_receive_shadow()) {
        std::cerr << "FAIL: Shadow receiving not set correctly" << std::endl;
        delete mi;
        exit(1);
    }

    // Surface material override is optional and defaults to null
    if (!mi->get_surface_material().is_null()) {
        std::cerr << "FAIL: Default surface material should be null" << std::endl;
        delete mi;
        exit(1);
    }
    Ref<Material> mat_raw(new Material());
    mat_raw->set_albedo(Color::RED);
    mi->set_surface_material(mat_raw);
    if (!(mi->get_surface_material() == mat_raw.get_ptr()) ||
        !(mi->get_surface_material()->get_albedo() == Color::RED)) {
        std::cerr << "FAIL: Surface material not set correctly" << std::endl;
        delete mi;
        exit(1);
    }

    // Dropping an extra ref must NOT free the mesh -
    // the instance keeps it alive (and frees it when the instance is deleted)
    {
        Ref<Mesh> gone(box_raw);
    }
    if (mi->get_mesh().is_null()) {
        std::cerr << "FAIL: MeshInstance must keep its mesh alive" << std::endl;
        delete mi;
        exit(1);
    }

    // Deleting the instance releases the last references (mesh + material freed)
    delete mi;
    std::cout << "PASS" << std::endl;
}

void test_mesh_in_scene_tree() {
    std::cout << "Test: Mesh in scene tree" << std::endl;

    SceneTree* tree = SceneTree::get_singleton();

    MeshInstance* root = new MeshInstance();
    root->set_name("RootMesh");

    Ref<BoxMesh> box(new BoxMesh());
    box->set_size(Vector3(1, 2, 1));
    root->set_mesh(box); // instance takes its own reference

    // Add to scene tree
    tree->set_root(root);

    // Set position and rotation
    root->set_position(Vector3(5, 0, 0));
    root->rotate_y(PI / 4);

    // Verify transform
    Vector3 pos = root->get_position();
    if (!APPROX_EQ(pos.x, 5, 0.001f)) {
        std::cerr << "FAIL: MeshInstance position not set correctly" << std::endl;
        tree->set_root(nullptr);
        delete root;
        exit(1);
    }

    // Verify mesh is still accessible (and it is the same resource)
    if (!(root->get_mesh() == box.get_ptr())) {
        std::cerr << "FAIL: Mesh lost after adding to scene tree" << std::endl;
        tree->set_root(nullptr);
        delete root;
        exit(1);
    }

    tree->set_root(nullptr);
    delete root; // releases the instance's ref; 'box' keeps it alive until scope end
    std::cout << "PASS" << std::endl;
}

// Check that a mesh's UV list matches its vertex count and (optionally) that
// every UV lies within [0,1] (with a small tolerance for float noise).
static bool uvs_match_vertices_and_in_range(const Mesh* p_mesh, bool p_check_range) {
    const std::vector<Vector2>& uvs = p_mesh->get_uvs();
    if (uvs.size() != p_mesh->get_vertex_count()) {
        std::cerr << "FAIL: UV count (" << uvs.size() << ") != vertex count ("
                  << p_mesh->get_vertex_count() << ") for "
                  << p_mesh->get_class_name().utf8() << std::endl;
        return false;
    }
    if (p_check_range) {
        for (const Vector2& uv : uvs) {
            if (uv.x < -0.001f || uv.x > 1.001f || uv.y < -0.001f || uv.y > 1.001f) {
                std::cerr << "FAIL: UV out of [0,1] in " << p_mesh->get_class_name().utf8()
                          << ": (" << uv.x << ", " << uv.y << ")" << std::endl;
                return false;
            }
        }
    }
    return true;
}

void test_mesh_uvs() {
    std::cout << "Test: Mesh UV coordinates" << std::endl;

    // Box: 24 UVs; every UV sits on a [0,1] face corner (each face is a full
    // [0,1] square), so x and y are exactly 0 or 1.
    BoxMesh* box = new BoxMesh();
    if (!uvs_match_vertices_and_in_range(box, true)) {
        delete box;
        exit(1);
    }
    const std::vector<Vector2>& box_uvs = box->get_uvs();
    for (const Vector2& uv : box_uvs) {
        if (!(uv.x == 0.0f || uv.x == 1.0f) || !(uv.y == 0.0f || uv.y == 1.0f)) {
            std::cerr << "FAIL: BoxMesh UV not on a face corner: ("
                      << uv.x << ", " << uv.y << ")" << std::endl;
            delete box;
            exit(1);
        }
    }
    delete box;

    // Sphere: u wraps the pole [0,1], v runs pole-to-pole [0,1]; count == vertices.
    SphereMesh* sphere = new SphereMesh();
    if (!uvs_match_vertices_and_in_range(sphere, true)) {
        delete sphere;
        exit(1);
    }
    delete sphere;

    // Plane: u/v in [0,1], count == vertices.
    PlaneMesh* plane = new PlaneMesh();
    if (!uvs_match_vertices_and_in_range(plane, true)) {
        delete plane;
        exit(1);
    }
    delete plane;

    // Capsule: u/v in [0,1], count == vertices.
    CapsuleMesh* capsule = new CapsuleMesh();
    if (!uvs_match_vertices_and_in_range(capsule, true)) {
        delete capsule;
        exit(1);
    }
    delete capsule;

    // Cylinder: count == vertices, in [0,1]. Each of the two caps uses polar
    // UVs with a center exactly at (0.5, 0.5); verify both cap centers are
    // present (>= 2, since a wall vertex can also land on that point).
    CylinderMesh* cyl = new CylinderMesh();
    if (!uvs_match_vertices_and_in_range(cyl, true)) {
        delete cyl;
        exit(1);
    }
    const std::vector<Vector2>& cyl_uvs = cyl->get_uvs();
    int centers = 0;
    for (const Vector2& uv : cyl_uvs) {
        if (APPROX_EQ(uv.x, 0.5f, 0.001f) && APPROX_EQ(uv.y, 0.5f, 0.001f)) {
            ++centers;
        }
    }
    if (centers < 2) {
        std::cerr << "FAIL: CylinderMesh must have at least 2 cap centers at (0.5, 0.5), got "
                  << centers << std::endl;
        delete cyl;
        exit(1);
    }
    delete cyl;

    // Torus: u/v in [0,1], count == vertices.
    TorusMesh* torus = new TorusMesh();
    if (!uvs_match_vertices_and_in_range(torus, true)) {
        delete torus;
        exit(1);
    }
    delete torus;

    std::cout << "PASS" << std::endl;
}

int main() {
    std::cout << "=== GodotPP Mesh Tests ===" << std::endl;
    std::cout << std::endl;

    test_box_mesh();
    test_sphere_mesh();
    test_plane_mesh();
    test_capsule_mesh();
    test_cylinder_mesh();
    test_torus_mesh();
    test_mesh_instance();
    test_mesh_in_scene_tree();
    test_mesh_uvs();

    std::cout << std::endl;
    std::cout << "All tests passed!" << std::endl;

    return 0;
}
