#include <iostream>
#include <cstring>
#include "godotpp/render/renderer.hpp"
#include "godotpp/scene/viewport.hpp"
#include "godotpp/scene/camera.hpp"
#include "godotpp/scene/mesh_instance.hpp"
#include "godotpp/scene/primitive_mesh.hpp"

using namespace godot;

void test_backend_selection() {
    std::cout << "Test: Renderer factory selects backend by GL version" << std::endl;

    // Construction must not require a GL context (only initialize() does),
    // so this selection logic is safe to exercise headless.

    std::unique_ptr<Renderer> gl3 = Renderer::create(3, 3);
    if (!gl3 || std::strcmp(gl3->get_name(), "opengl3") != 0) {
        std::cerr << "FAIL: GL 3.x context must select the opengl3 backend" << std::endl;
        exit(1);
    }
    gl3.reset(); // destructor of an uninitialized renderer must be a no-op

    std::unique_ptr<Renderer> gl2 = Renderer::create(2, 1);
    if (!gl2 || std::strcmp(gl2->get_name(), "opengl2") != 0) {
        std::cerr << "FAIL: GL 2.x context must select the opengl2 backend" << std::endl;
        exit(1);
    }
    gl2.reset();

    // Any minor of the 2.x line maps to the same backend
    for (int minor = 0; minor <= 5; ++minor) {
        std::unique_ptr<Renderer> r = Renderer::create(2, minor);
        if (!r || std::strcmp(r->get_name(), "opengl2") != 0) {
            std::cerr << "FAIL: GL 2." << minor << " must select opengl2" << std::endl;
            exit(1);
        }
    }

    std::cout << "PASS" << std::endl;
}

void test_viewport_camera_discovery() {
    std::cout << "Test: Viewport camera discovery and override" << std::endl;

    SceneTree* tree = SceneTree::get_singleton();
    Viewport* vp = new Viewport();
    tree->set_root(vp); // caller keeps ownership (project convention)

    Node* branch_a = new Node();
    branch_a->set_name("BranchA");
    Camera* cam_a = new Camera();
    cam_a->set_name("CamA");
    vp->add_child(branch_a);
    branch_a->add_child(cam_a);

    Node* branch_b = new Node();
    branch_b->set_name("BranchB");
    Camera* cam_b = new Camera();
    cam_b->set_name("CamB");
    vp->add_child(branch_b);
    branch_b->add_child(cam_b);

    // Preorder in child order: CamA (under BranchA) must win over CamB
    if (vp->get_camera() != cam_a) {
        std::cerr << "FAIL: First camera in child order must be found" << std::endl;
        tree->set_root(nullptr);
        delete vp;
        exit(1);
    }

    // Explicit override takes precedence
    vp->set_camera(cam_b);
    if (vp->get_camera() != cam_b) {
        std::cerr << "FAIL: Explicit camera must take precedence" << std::endl;
        tree->set_root(nullptr);
        delete vp;
        exit(1);
    }

    tree->set_root(nullptr);
    delete vp; // frees the whole subtree (branches + cameras)
    std::cout << "PASS" << std::endl;
}

void test_render_frame_without_renderer() {
    std::cout << "Test: render_frame is a safe no-op without a renderer" << std::endl;

    Viewport vp;
    MeshInstance* mi = new MeshInstance();
    Ref<BoxMesh> box(new BoxMesh());
    mi->set_mesh(box);
    vp.add_child(mi);

    // No renderer attached: must not crash (and nothing is drawn)
    vp.render_frame();

    vp.remove_child(mi);
    delete mi;
    std::cout << "PASS" << std::endl;
}

int main() {
    std::cout << "=== GodotPP Renderer Tests ===" << std::endl;
    std::cout << std::endl;

    test_backend_selection();
    test_viewport_camera_discovery();
    test_render_frame_without_renderer();

    std::cout << std::endl;
    std::cout << "All tests passed!" << std::endl;

    return 0;
}
