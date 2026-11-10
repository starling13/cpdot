#include <iostream>
#include "godotpp/scene/spatial.hpp"
#include "godotpp/scene/mesh.hpp"
#include "godotpp/scene/primitive_mesh.hpp"
#include "godotpp/scene/mesh_instance.hpp"
#include "godotpp/containers/dictionary.hpp"

using namespace godot;

// Custom node that demonstrates callback overrides
class TestNode : public Node {
public:
    String get_class_name() const override { return "TestNode"; }
    
    void _enter_tree() override {
        std::cout << "TestNode [" << name.utf8() << "] entered tree" << std::endl;
    }
    
    void _exit_tree() override {
        std::cout << "TestNode [" << name.utf8() << "] exited tree" << std::endl;
    }
    
    void _ready() override {
        std::cout << "TestNode [" << name.utf8() << "] is ready" << std::endl;
    }
    
    void _process(float p_delta) override {
        std::cout << "TestNode [" << name.utf8() << "] processing, delta=" << p_delta << std::endl;
    }
};

// Custom spatial node
class TestSpatial : public Spatial {
public:
    String get_class_name() const override { return "TestSpatial"; }
    
    void _enter_tree() override {
        std::cout << "TestSpatial [" << name.utf8() << "] entered tree at " 
                  << get_position().x << ", " << get_position().y << ", " << get_position().z << std::endl;
    }
    
    void _process(float p_delta) override {
        // Rotate slowly
        rotate_y(p_delta * 0.1f);
    }
};

void test_math() {
    std::cout << "\n=== Testing Math ===" << std::endl;
    
    // Vector3
    Vector3 v1(1, 2, 3);
    Vector3 v2(4, 5, 6);
    std::cout << "v1 = (" << v1.x << ", " << v1.y << ", " << v1.z << ")" << std::endl;
    std::cout << "v1 + v2 = (" << (v1 + v2).x << ", " << (v1 + v2).y << ", " << (v1 + v2).z << ")" << std::endl;
    std::cout << "v1.length() = " << v1.length() << std::endl;
    std::cout << "v1.normalized() = (" << v1.normalized().x << ", " << v1.normalized().y << ", " << v1.normalized().z << ")" << std::endl;
    std::cout << "v1.dot(v2) = " << v1.dot(v2) << std::endl;
    std::cout << "v1.cross(v2) = (" << v1.cross(v2).x << ", " << v1.cross(v2).y << ", " << v1.cross(v2).z << ")" << std::endl;
    
    // Quaternion
    Quaternion q = Quaternion::from_euler(Vector3(0, PI / 2, 0));
    std::cout << "Quaternion from euler (0, 90deg, 0): (" << q.x << ", " << q.y << ", " << q.z << ", " << q.w << ")" << std::endl;
    
    // Transform3D
    Transform3D t = Transform3D::from_euler(Vector3(0, PI / 4, 0), Vector3(1, 0, 0));
    std::cout << "Transform origin: (" << t.origin.x << ", " << t.origin.y << ", " << t.origin.z << ")" << std::endl;
    
    // Transform a point
    Vector3 point(0, 0, 1);
    Vector3 transformed = t * point;
    std::cout << "Transformed point (0,0,1): (" << transformed.x << ", " << transformed.y << ", " << transformed.z << ")" << std::endl;
}

void test_containers() {
    std::cout << "\n=== Testing Containers ===" << std::endl;
    
    // List
    List<int> list;
    list.push_back(1);
    list.push_back(2);
    list.push_back(3);
    std::cout << "List: ";
    for (int v : list) std::cout << v << " ";
    std::cout << std::endl;
    
    // Set
    Set<int> set;
    set.insert(1);
    set.insert(2);
    set.insert(2); // Duplicate
    set.insert(3);
    std::cout << "Set size (should be 3): " << set.size() << std::endl;
    
    // Dictionary
    Dictionary<String, int> dict;
    dict.set("one", 1);
    dict.set("two", 2);
    dict.set("three", 3);
    std::cout << "Dictionary['two'] = " << dict.get("two", -1) << std::endl;
    std::cout << "Dictionary has 'two': " << (dict.has("two") ? "yes" : "no") << std::endl;
    
    // Variant
    Variant v1(true);
    Variant v2(42);
    Variant v3(3.14f);
    Variant v4("hello");
    Variant v5(Vector3(1, 2, 3));
    
    std::cout << "Variant bool: " << (v1.operator bool() ? "true" : "false") << std::endl;
    std::cout << "Variant int: " << v2.to_int() << std::endl;
    std::cout << "Variant string: " << v4.string().utf8() << std::endl;
}

void test_node_hierarchy() {
    std::cout << "\n=== Testing Node Hierarchy ===" << std::endl;
    
    // Create scene tree
    SceneTree* tree = SceneTree::get_singleton();
    
    // Create root node
    Node* root = new Node();
    root->set_name("Root");
    
    // Create child nodes
    TestNode* child1 = new TestNode();
    child1->set_name("Child1");
    
    TestNode* child2 = new TestNode();
    child2->set_name("Child2");
    
    // Create nested structure
    Node* grandchild = new Node();
    grandchild->set_name("Grandchild");
    child1->add_child(grandchild);
    
    root->add_child(child1);
    root->add_child(child2);
    
    // Set as root of scene tree
    tree->set_root(root);
    
    std::cout << "Root children count: " << root->get_child_count() << std::endl;
    std::cout << "Child1 parent: " << child1->get_parent()->get_name().utf8() << std::endl;
    std::cout << "Grandchild path: " << grandchild->get_path().string().utf8() << std::endl;
    
    // Find node
    Node* found = root->find_node("Child1/Grandchild");
    if (found) {
        std::cout << "Found node: " << found->get_name().utf8() << std::endl;
    }
    
    // Groups
    child1->add_to_group("important");
    child2->add_to_group("important");
    std::cout << "Child1 in group 'important': " << (child1->is_in_group("important") ? "yes" : "no") << std::endl;
    
    // Cleanup
    tree->set_root(nullptr);
    delete root;
}

void test_spatial_transform() {
    std::cout << "\n=== Testing Spatial Transform ===" << std::endl;
    
    SceneTree* tree = SceneTree::get_singleton();
    
    // Create world
    Spatial* world = new Spatial();
    world->set_name("World");
    
    // Create player
    TestSpatial* player = new TestSpatial();
    player->set_name("Player");
    player->set_position(Vector3(0, 1, 0));
    
    // Create enemy
    Spatial* enemy = new Spatial();
    enemy->set_name("Enemy");
    enemy->set_position(Vector3(5, 0, 5));
    enemy->look_at(Vector3(0, 0, 0)); // Look at origin
    
    world->add_child(player);
    world->add_child(enemy);
    
    tree->set_root(world);
    
    std::cout << "Player position: (" << player->get_position().x << ", " 
              << player->get_position().y << ", " << player->get_position().z << ")" << std::endl;
    std::cout << "Player global position: (" << player->get_global_position().x << ", " 
              << player->get_global_position().y << ", " << player->get_global_position().z << ")" << std::endl;
    
    // Move player
    player->translate(Vector3(1, 0, 0));
    std::cout << "After translate(1,0,0): (" << player->get_position().x << ", " 
              << player->get_position().y << ", " << player->get_position().z << ")" << std::endl;
    
    // Rotate player
    player->rotate_y(PI / 4); // 45 degrees
    std::cout << "After rotate_y(45deg): rotation=(" << player->get_rotation().x << ", " 
              << player->get_rotation().y << ", " << player->get_rotation().z << ")" << std::endl;
    
    // Look at
    player->look_at(enemy->get_position());
    std::cout << "After look_at(enemy): rotation=(" << player->get_rotation().x << ", " 
              << player->get_rotation().y << ", " << player->get_rotation().z << ")" << std::endl;
    
    // Transform inheritance
    Spatial* child = new Spatial();
    child->set_name("Child");
    child->set_position(Vector3(1, 0, 0));
    player->add_child(child);
    
    std::cout << "Child local position: (" << child->get_position().x << ", " 
              << child->get_position().y << ", " << child->get_position().z << ")" << std::endl;
    std::cout << "Child global position: (" << child->get_global_position().x << ", " 
              << child->get_global_position().y << ", " << child->get_global_position().z << ")" << std::endl;
    
    // Cleanup
    tree->set_root(nullptr);
    delete world;
}

void test_process_loop() {
    std::cout << "\n=== Testing Process Loop ===" << std::endl;
    
    SceneTree* tree = SceneTree::get_singleton();
    
    Spatial* root = new Spatial();
    root->set_name("Root");
    
    TestSpatial* rotator = new TestSpatial();
    rotator->set_name("Rotator");
    rotator->set_process(true);
    root->add_child(rotator);
    
    tree->set_root(root);
    
    // Simulate a few frames
    for (int i = 0; i < 3; ++i) {
        std::cout << "\n--- Frame " << i << " ---" << std::endl;
        tree->process(0.016f); // ~60 FPS
        
        // Print current rotation
        Vector3 rot = rotator->get_rotation();
        std::cout << "Current rotation (deg): (" 
                  << rot.x * RAD_TO_DEG << ", " 
                  << rot.y * RAD_TO_DEG << ", " 
                  << rot.z * RAD_TO_DEG << ")" << std::endl;
    }
    
    // Cleanup
    tree->set_root(nullptr);
    delete root;
}

void test_meshes() {
    std::cout << "\n=== Testing Meshes ===" << std::endl;

    SceneTree* tree = SceneTree::get_singleton();

    // Create world
    Spatial* world = new Spatial();
    world->set_name("World");

    // Create a box mesh and instance
    MeshInstance* box_instance = new MeshInstance();
    box_instance->set_name("Box");
    BoxMesh* box_mesh = new BoxMesh();
    box_mesh->set_size(Vector3(1, 1, 1));
    box_instance->set_mesh(box_mesh);
    box_instance->set_position(Vector3(0, 0.5, 0));
    world->add_child(box_instance);

    std::cout << "BoxMesh vertices: " << box_mesh->get_vertex_count() << std::endl;
    std::cout << "BoxMesh indices: " << box_mesh->get_index_count() << std::endl;
    std::cout << "Box position: (" << box_instance->get_position().x << ", "
              << box_instance->get_position().y << ", " << box_instance->get_position().z << ")" << std::endl;

    // Create a sphere mesh and instance
    MeshInstance* sphere_instance = new MeshInstance();
    sphere_instance->set_name("Sphere");
    SphereMesh* sphere_mesh = new SphereMesh();
    sphere_mesh->set_radius(0.5f);
    sphere_mesh->set_phi_segments(32);
    sphere_mesh->set_theta_segments(16);
    sphere_instance->set_mesh(sphere_mesh);
    sphere_instance->set_position(Vector3(2, 0.5, 0));
    world->add_child(sphere_instance);

    std::cout << "SphereMesh vertices: " << sphere_mesh->get_vertex_count() << std::endl;
    std::cout << "SphereMesh indices: " << sphere_mesh->get_index_count() << std::endl;

    // Create a plane mesh and instance
    MeshInstance* plane_instance = new MeshInstance();
    plane_instance->set_name("Ground");
    PlaneMesh* plane_mesh = new PlaneMesh();
    plane_mesh->set_size(Vector2(10, 10));
    plane_mesh->set_tessellation(Vector2(10, 10));
    plane_instance->set_mesh(plane_mesh);
    plane_instance->set_position(Vector3(0, 0, 0));
    world->add_child(plane_instance);

    std::cout << "PlaneMesh vertices: " << plane_mesh->get_vertex_count() << std::endl;
    std::cout << "PlaneMesh indices: " << plane_mesh->get_index_count() << std::endl;

    // Add to scene tree
    tree->set_root(world);

    std::cout << "World has " << world->get_child_count() << " children" << std::endl;

    // Cleanup
    tree->set_root(nullptr);
    delete world;
}

int main() {
    std::cout << "========================================" << std::endl;
    std::cout << "  GodotPP C++ Library - Demo Application" << std::endl;
    std::cout << "========================================" << std::endl;

    try {
        test_math();
        test_containers();
        test_node_hierarchy();
        test_spatial_transform();
        test_meshes();
        test_process_loop();

        std::cout << "\n========================================" << std::endl;
        std::cout << "  All tests completed successfully!" << std::endl;
        std::cout << "========================================" << std::endl;

        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
}
