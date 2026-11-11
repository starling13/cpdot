#include <iostream>
#include <cmath>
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

    // Default segments
    if (sphere->get_phi_segments() != 16) {
        std::cerr << "FAIL: Default phi segments incorrect" << std::endl;
        delete sphere;
        exit(1);
    }

    if (sphere->get_theta_segments() != 8) {
        std::cerr << "FAIL: Default theta segments incorrect" << std::endl;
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

    // Default size should be (1, 1)
    Vector2 size = plane->get_size();
    if (!APPROX_EQ(size.x, 1, 0.001f) || 
        !APPROX_EQ(size.y, 1, 0.001f)) {
        std::cerr << "FAIL: Default plane size incorrect" << std::endl;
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

int main() {
    std::cout << "=== GodotPP Mesh Tests ===" << std::endl;
    std::cout << std::endl;

    test_box_mesh();
    test_sphere_mesh();
    test_plane_mesh();
    test_mesh_instance();
    test_mesh_in_scene_tree();

    std::cout << std::endl;
    std::cout << "All tests passed!" << std::endl;

    return 0;
}
