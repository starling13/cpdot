// GodotPP OBJ import demo.
//
// Imports the i15 biplane hull (test_data/i15.obj + i15.mtl + SPAIN1.png) with
// ObjLoader into an ArrayMesh and renders it: the per-surface material and
// albedo texture come from the MTL/PNG import, not from the MeshInstance -
// demonstrating the full OBJ/MTL -> ArrayMesh -> renderer path.

#include <chrono>
#include <cstdio>
#include <iostream>
#include <unistd.h>

#include "godotpp/io/obj_loader.hpp"
#include "godotpp/render/sdl_window.hpp"
#include "godotpp/render/renderer.hpp"
#include "godotpp/scene/viewport.hpp"
#include "godotpp/scene/camera.hpp"
#include "godotpp/scene/light.hpp"
#include "godotpp/scene/primitive_mesh.hpp"
#include "godotpp/scene/mesh_instance.hpp"

using namespace godot;

static long long now_ms() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::steady_clock::now().time_since_epoch()).count();
}

// A Spatial whose children slowly orbit around the Y axis (shows the imported
// texture and lighting from every side).
class SpinGroup : public Spatial {
public:
    SpinGroup() { set_process(true); }

    String get_class_name() const override { return "SpinGroup"; }

    void _process(float p_delta) override { rotate_y(p_delta * 0.4f); }
};

// Finds the test model: argv[1] wins, otherwise try the usual run locations
// (source root and build directory).
static String find_model_path(int argc, char** argv) {
    if (argc > 1) return String(argv[1]);
    const char* candidates[] = { "test_data/i15.obj", "../test_data/i15.obj" };
    for (const char* path : candidates) {
        FILE* f = std::fopen(path, "rb");
        if (f) {
            std::fclose(f);
            return String(path);
        }
    }
    return String("test_data/i15.obj"); // will fail with a clear error below
}

int main(int argc, char** argv) {
    std::cout << "=== GodotPP OBJ import demo (i15 biplane hull) ===" << std::endl;

    const String model_path = find_model_path(argc, argv);
    Ref<ArrayMesh> hull;
    Error err = ObjLoader::load(model_path, hull);
    if (err != OK || hull.is_null()) {
        std::cerr << "Failed to import '" << model_path.utf8() << "': " << error_string(err) << std::endl;
        return 1;
    }

    // Report what the importer produced.
    AABB aabb = hull->get_aabb();
    std::cout << "Model      : " << model_path.utf8() << std::endl;
    std::cout << "Surfaces   : " << hull->get_surface_count() << std::endl;
    for (int i = 0; i < hull->get_surface_count(); ++i) {
        Ref<Material> mat = hull->surface_get_material(i);
        const ImageTexture* img_tex = nullptr;
        if (mat.get_ptr()) {
            const Texture* tex = mat->get_albedo_texture().get_ptr();
            img_tex = dynamic_cast<const ImageTexture*>(tex);
        }
        std::cout << "  [" << i << "] '" << hull->surface_get_name(i).utf8() << "' vertices="
                  << hull->surface_get_array_len(i) << " indices=" << hull->surface_get_array_index_len(i);
        if (mat.get_ptr()) {
            std::cout << " albedo=(" << mat->get_albedo().r << "," << mat->get_albedo().g << ","
                      << mat->get_albedo().b << ") roughness=" << mat->get_roughness();
            if (img_tex) {
                const Image* img = img_tex->get_image().get_ptr();
                std::cout << " texture=" << img->get_width() << "x" << img->get_height();
            }
        }
        std::cout << std::endl;
    }
    std::cout << "AABB       : pos=(" << aabb.position.x << "," << aabb.position.y << "," << aabb.position.z
              << ") size=(" << aabb.size.x << "," << aabb.size.y << "," << aabb.size.z << ")" << std::endl;

    SDLWindow window;
    if (!window.create("GodotPP - OBJ import (i15 biplane hull)", 1280, 720)) {
        std::cerr << "Failed to create a window with an OpenGL context." << std::endl;
        return 1;
    }

    std::cout << "GL renderer: " << window.get_gl_renderer_string().utf8() << std::endl;
    std::unique_ptr<Renderer> renderer = Renderer::create(window.get_gl_major_version(),
                                                         window.get_gl_minor_version());
    std::cout << "Backend    : " << renderer->get_name() << std::endl;

    SceneTree tree;
    Viewport* root_viewport = new Viewport();
    root_viewport->set_name("RootViewport");
    tree.set_root(root_viewport); // caller keeps ownership (project convention)

    root_viewport->attach_renderer(std::move(renderer));
    if (root_viewport->initialize_rendering(window.get_width(), window.get_height()) != OK) {
        std::cerr << "Renderer initialization failed." << std::endl;
        return 1;
    }

    // Ground: a plain plane with a programmatic checkerboard (no file needed).
    Ref<Image> floor_image(new Image());
    floor_image->create(256, 256);
    const int half = 128;
    for (int y = 0; y < 256; ++y) {
        for (int x = 0; x < 256; ++x) {
            bool dark = ((x / half) + (y / half)) % 2 == 0;
            floor_image->set_pixel(x, y, dark ? Color(0.18f, 0.22f, 0.26f, 1.0f)
                                              : Color(0.5f, 0.54f, 0.58f, 1.0f));
        }
    }
    Ref<ImageTexture> floor_texture(new ImageTexture());
    floor_texture->create_from_image(floor_image);

    Ref<PlaneMesh> floor_mesh(new PlaneMesh());
    floor_mesh->set_size(Vector2(30.0f, 30.0f));
    MeshInstance* floor = new MeshInstance();
    floor->set_name("Floor");
    floor->set_mesh(floor_mesh);
    Ref<Material> floor_material(new Material());
    floor_material->set_albedo(Color(1.0f, 1.0f, 1.0f, 1.0f));
    floor->set_surface_material(floor_material);
    floor->set_texture(floor_texture);
    root_viewport->add_child(floor);

    // The imported hull: NO instance-level material or texture - the surface's
    // own MTL material + SPAIN1.png albedo texture drive its appearance.
    SpinGroup* spin = new SpinGroup();
    spin->set_name("Spin");
    MeshInstance* plane_instance = new MeshInstance();
    plane_instance->set_name("BiplaneHull");
    plane_instance->set_mesh(hull); // the instance keeps its own reference
    // Center the hull on the origin (its AABB center is off-axis) and rest it
    // above the floor: offset = desired world position of the center - local center.
    Vector3 center = aabb.get_center();
    plane_instance->set_position(Vector3(0, 1.2f, 0) - center);
    spin->add_child(plane_instance);
    root_viewport->add_child(spin);

    // Lights: sun (directional) + a warm omni near the model.
    DirectionalLight* sun = new DirectionalLight();
    sun->set_name("Sun");
    sun->set_light_color(Color(1.0f, 0.95f, 0.85f, 1.0f));
    sun->set_light_energy(1.0f);
    sun->set_rotation(Vector3(-0.9f, 0.2f, 0.0f));
    sun->set_position(Vector3(0.0f, 20.0f, 0.0f));
    root_viewport->add_child(sun);

    OmniLight* omni = new OmniLight();
    omni->set_name("Omni");
    omni->set_light_color(Color(1.0f, 0.6f, 0.3f, 1.0f));
    omni->set_light_energy(1.2f);
    omni->set_omni_range(8.0f);
    omni->set_position(Vector3(0.0f, 2.5f, 0.0f));
    root_viewport->add_child(omni);

    Camera* camera = new Camera();
    camera->set_name("Camera");
    camera->set_fov(70.0f);
    root_viewport->add_child(camera);

    std::cout << "Drag with the mouse to orbit, ESC or window close to quit." << std::endl;

    // Orbit state around the (centered) hull.
    const Vector3 target(0.0f, 1.2f, 0.0f);
    float yaw = 0.9f;
    float pitch = -0.35f;
    const float distance = 8.0f;

    bool running = true;
    long long last_ms = now_ms();

    while (running) {
        long long now = now_ms();
        float dt = static_cast<float>(now - last_ms) / 1000.0f;
        last_ms = now;
        if (dt > 0.1f) dt = 0.1f;

        SDLWindow::InputState input = window.poll_events();
        if (input.quit) running = false;

        if (input.mouse_dx != 0.0f || input.mouse_dy != 0.0f) {
            yaw += input.mouse_dx * 0.008f;
            pitch -= input.mouse_dy * 0.008f;
            if (pitch < -1.45f) pitch = -1.45f;
            if (pitch > -0.05f) pitch = -0.05f;
        }

        float cos_pitch = std::cos(pitch);
        Vector3 position(target.x + std::sin(yaw) * cos_pitch * distance,
                         target.y + std::sin(pitch) * -distance,
                         target.z + std::cos(yaw) * cos_pitch * distance);
        camera->set_position(position);
        camera->look_at(target);

        tree.process(dt);

        if (input.width > 0 && input.height > 0) {
            root_viewport->update_viewport_size(input.width, input.height);
        }

        root_viewport->render_frame();
        window.swap_buffers();

        long long frame_time = now_ms() - now;
        if (frame_time < 16) usleep(static_cast<useconds_t>((16 - frame_time) * 1000));
    }

    tree.set_root(nullptr);
    delete root_viewport; // frees the scene subtree + releases mesh/material refs
    window.destroy();
    std::cout << "Bye." << std::endl;
    return 0;
}
