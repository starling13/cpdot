// GodotPP interactive demo.
//
// Shows the scene/mesh stack through a replaceable rendering backend (SDL2 +
// OpenGL, GL3/GL2) with real per-object lighting and texture sampling, and the
// Godot-faithful physics hierarchy (StaticBody / RigidBody / KinematicBody,
// CollisionShape nodes, and the Bullet-backed PhysicsServer).

#include <chrono>
#include <iostream>
#include <unistd.h>

#include "godotpp/render/sdl_window.hpp"
#include "godotpp/render/renderer.hpp"
#include "godotpp/scene/viewport.hpp"
#include "godotpp/scene/camera.hpp"
#include "godotpp/scene/light.hpp"
#include "godotpp/scene/image.hpp"
#include "godotpp/scene/texture.hpp"
#include "godotpp/scene/primitive_mesh.hpp"
#include "godotpp/scene/mesh_instance.hpp"
#include "godotpp/scene/lod.hpp"
#include "godotpp/physics/rigid_body.hpp"
#include "godotpp/physics/static_body.hpp"
#include "godotpp/physics/kinematic_body.hpp"
#include "godotpp/physics/shape.hpp"
#include "godotpp/physics/collision_shape.hpp"
#include "godotpp/physics/physics_server.hpp"

using namespace godot;

static long long now_ms() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::steady_clock::now().time_since_epoch()).count();
}

// A Spatial whose children slowly orbit around the Y axis
class SpinGroup : public Spatial {
public:
    SpinGroup() {
        set_process(true);
    }

    String get_class_name() const override { return "SpinGroup"; }

    void _process(float p_delta) override {
        rotate_y(p_delta * 0.4f);
    }

private:
};

// A KinematicBody that orbits the origin on a horizontal circle (user-driven,
// demonstrating move_and_slide / is_on_floor). It hovers above the floor so the
// is_on_floor() query returns false while it moves.
class OrbitKinematic : public KinematicBody {
public:
    OrbitKinematic() {
        set_process(true);
    }

    String get_class_name() const override { return "OrbitKinematic"; }

    void _process(float p_delta) override {
        time_ += p_delta;
        // Keep the body at a fixed height above the floor and move it along a
        // circle in the XZ plane. move_and_slide() translates the node (the
        // source of truth for a kinematic body); the PhysicsServer copies the
        // new transform into the Bullet body on the next advance().
        const float r = 6.0f;
        Vector3 new_pos(std::cos(time_ * 0.8f) * r, 3.5f, std::sin(time_ * 0.8f) * r);
        move_and_slide(new_pos - get_global_position());
    }

private:
    float time_{0.0f};
};

static MeshInstance* make_mesh_instance(const String& p_name, const Ref<Mesh>& p_mesh,
                                        const Color& p_color, const Ref<Texture>& p_texture = Ref<Texture>()) {
    MeshInstance* instance = new MeshInstance();
    instance->set_name(p_name);
    instance->set_mesh(p_mesh); // the instance keeps its own reference to the resource

    Ref<Material> material(new Material());
    material->set_albedo(p_color);
    instance->set_surface_material(material);
    if (!p_texture.is_null()) {
        instance->set_texture(p_texture);
    }
    return instance;
}

// A checkerboard texture (programmatic, no file loading).
static Ref<Texture> make_checkerboard(int p_size) {
    Ref<Image> image(new Image());
    image->create(p_size, p_size);
    const int half = p_size / 2;
    for (int y = 0; y < p_size; ++y) {
        for (int x = 0; x < p_size; ++x) {
            bool dark = ((x / half) + (y / half)) % 2 == 0;
            image->set_pixel(x, y, dark ? Color(0.15f, 0.2f, 0.25f, 1.0f)
                                        : Color(0.55f, 0.6f, 0.65f, 1.0f));
        }
    }
    Ref<ImageTexture> tex(new ImageTexture());
    tex->create_from_image(image);
    return tex;
}

// A simple radial-gradient texture (programmatic).
static Ref<Texture> make_radial_gradient(int p_size) {
    Ref<Image> image(new Image());
    image->create(p_size, p_size);
    float cx = p_size * 0.5f, cy = p_size * 0.5f;
    for (int y = 0; y < p_size; ++y) {
        for (int x = 0; x < p_size; ++x) {
            float d = std::sqrt((x - cx) * (x - cx) + (y - cy) * (y - cy));
            float t = std::min(d / (p_size * 0.5f), 1.0f);
            float r = 0.8f * (1.0f - t) + 0.2f;
            float g = 0.3f * (1.0f - t);
            float b = 0.5f * (1.0f - t) + 0.1f;
            image->set_pixel(x, y, Color(r, g, b, 1.0f));
        }
    }
    Ref<ImageTexture> tex(new ImageTexture());
    tex->create_from_image(image);
    return tex;
}

static void build_scene(Viewport* p_root, Camera** p_camera_out) {
    // Ground: a StaticBody (floor) with a CollisionShape child, textured with a
    // checkerboard. The collider lives on its own node (Godot-style).
    StaticBody* floor_body = new StaticBody();
    floor_body->set_name("FloorBody");
    CollisionShape* floor_shape = new CollisionShape();
    Ref<BoxShape> floor_shape_res(new BoxShape());
    floor_shape_res->set_extents(Vector3(15.0f, 0.5f, 15.0f)); // full 30 x 1 x 30
    floor_shape->set_shape(floor_shape_res);
    floor_shape->set_position(Vector3(0.0f, -0.5f, 0.0f)); // top of collider at y = 0
    floor_body->add_child(floor_shape);
    p_root->add_child(floor_body);

    // Visual floor mesh (textured checkerboard), matching the collider's top.
    Ref<PlaneMesh> floor_mesh(new PlaneMesh());
    floor_mesh->set_size(Vector2(30.0f, 30.0f));
    floor_mesh->set_subdivide_width(8);
    floor_mesh->set_subdivide_depth(8);
    MeshInstance* floor = make_mesh_instance("Floor", floor_mesh, Color(1.0f, 1.0f, 1.0f, 1.0f),
                                              make_checkerboard(256));
    p_root->add_child(floor);

    // A row of colored dynamic boxes (RigidBody) with CollisionShape children.
    // They drop from staggered heights and settle on the static floor.
    for (int i = -3; i <= 3; ++i) {
        float t = (static_cast<float>(i + 3) / 6.0f);
        Ref<BoxMesh> box_mesh(new BoxMesh());
        box_mesh->set_size(Vector3(1.0f, 0.5f + 2.0f * std::sin(t * PI), 1.0f));

        RigidBody* box = new RigidBody();
        box->set_name("Box" + String::num_int64(i));
        box->set_mass(1.0f);

        Vector3 size = box_mesh->get_size();
        Ref<BoxShape> body_shape(new BoxShape());
        body_shape->set_extents(Vector3(size.x * 0.5f, size.y * 0.5f, size.z * 0.5f));
        CollisionShape* box_cs = new CollisionShape();
        box_cs->set_shape(body_shape);
        box->add_child(box_cs);

        MeshInstance* visual = make_mesh_instance("Visual", box_mesh, Color::from_hsv(i * 72.0f, 0.55f, 0.9f));
        box->add_child(visual);

        int dist_from_center = i < 0 ? -i : i;
        float drop_y = size.y * 0.5f + 2.5f + dist_from_center * 0.7f;
        box->set_position(Vector3(static_cast<float>(i) * 1.6f, drop_y, -4.0f));
        p_root->add_child(box);
    }

    // Orbiting satellites (boxes + spheres) around the center
    SpinGroup* spin = new SpinGroup();
    spin->set_name("Spin");
    for (int i = 0; i < 3; ++i) {
        float angle = static_cast<float>(i) * TAU / 3.0f;

        Ref<Mesh> satellite_mesh;
        if (i == 1) {
            Ref<SphereMesh> sphere(new SphereMesh());
            sphere->set_radius(0.9f);
            sphere->set_height(1.8f); // height = 2 * radius => true sphere
            satellite_mesh = sphere;
        } else {
            Ref<BoxMesh> box(new BoxMesh());
            box->set_size(Vector3(1.2f, 1.2f, 1.2f));
            satellite_mesh = box;
        }

        MeshInstance* satellite = make_mesh_instance("Satellite" + String::num_int64(i), satellite_mesh,
                                                     Color::from_hsv(i * 120.0f + 30.0f, 0.7f, 0.95f));
        satellite->set_position(Vector3(std::cos(angle) * 5.5f, 2.2f + i * 0.8f, std::sin(angle) * 5.5f));
        spin->add_child(satellite);
    }
    p_root->add_child(spin);

    // The three parametric meshes: cylinder, capsule and torus on a row
    Ref<CylinderMesh> cylinder(new CylinderMesh());
    MeshInstance* cyl_inst = make_mesh_instance("Cylinder", cylinder, Color::from_hsv(40.0f, 0.6f, 0.9f));
    cyl_inst->set_position(Vector3(-4.5f, cylinder->get_height() * 0.5f, 5.0f));
    p_root->add_child(cyl_inst);

    Ref<CapsuleMesh> capsule(new CapsuleMesh());
    MeshInstance* cap_inst = make_mesh_instance("Capsule", capsule, Color::from_hsv(120.0f, 0.5f, 0.9f));
    float capsule_total = capsule->get_mid_height() + 2.0f * capsule->get_radius();
    cap_inst->set_position(Vector3(0.0f, capsule_total * 0.5f, 5.0f));
    p_root->add_child(cap_inst);

    Ref<TorusMesh> torus(new TorusMesh());
    MeshInstance* tor_inst = make_mesh_instance("Torus", torus, Color::from_hsv(280.0f, 0.55f, 0.9f));
    float tube_radius = (torus->get_outer_radius() - torus->get_inner_radius()) * 0.5f;
    tor_inst->set_position(Vector3(4.5f, tube_radius, 5.0f));
    p_root->add_child(tor_inst);

    // LOD demo: high-detail sphere close up, a plain box far away.
    LOD* lod = new LOD();
    lod->set_name("LOD");

    Ref<SphereMesh> lod_hi_mesh(new SphereMesh());
    lod_hi_mesh->set_radius(1.0f);
    lod_hi_mesh->set_height(2.0f); // height = 2 * radius => true sphere
    lod_hi_mesh->set_radial_segments(32);
    lod_hi_mesh->set_rings(16);
    MeshInstance* lod_hi = make_mesh_instance("LODHighest", lod_hi_mesh, Color::from_hsv(330.0f, 0.5f, 0.9f));
    lod_hi->set_lod_range(12.0f);

    Ref<BoxMesh> lod_lo_mesh(new BoxMesh());
    lod_lo_mesh->set_size(Vector3(2.0f, 2.0f, 2.0f));
    MeshInstance* lod_lo = make_mesh_instance("LODLowest", lod_lo_mesh, Color::from_hsv(95.0f, 0.45f, 0.85f));
    lod_lo->set_lod_range(100.0f);

    lod->add_child(lod_hi);
    lod->add_child(lod_lo);
    lod->set_position(Vector3(9.5f, 1.2f, 5.0f));
    p_root->add_child(lod);

    // A hero sphere with a radial-gradient texture.
    Ref<SphereMesh> hero_mesh(new SphereMesh());
    hero_mesh->set_radius(1.4f);
    hero_mesh->set_height(2.8f); // height = 2 * radius => true sphere
    hero_mesh->set_radial_segments(32);
    hero_mesh->set_rings(16);
    MeshInstance* hero = make_mesh_instance("Hero", hero_mesh, Color(1.0f, 1.0f, 1.0f, 1.0f),
                                             make_radial_gradient(256));
    hero->set_position(Vector3(0.0f, 1.4f, 0.0f));
    p_root->add_child(hero);

    // A KinematicBody that orbits (user-driven, demonstrates move_and_slide).
    OrbitKinematic* orbiter = new OrbitKinematic();
    orbiter->set_name("Orbiter");
    Ref<SphereMesh> orb_mesh(new SphereMesh());
    orb_mesh->set_radius(0.8f);
    orb_mesh->set_height(1.6f); // height = 2 * radius => true sphere
    orb_mesh->set_radial_segments(24);
    orb_mesh->set_rings(12);
    MeshInstance* orb_vis = make_mesh_instance("Visual", orb_mesh, Color::from_hsv(20.0f, 0.8f, 0.95f));
    orbiter->add_child(orb_vis);
    orbiter->set_position(Vector3(6.0f, 3.5f, 0.0f));
    p_root->add_child(orbiter);

    // Lights:
    //  1. DirectionalLight - "sun" (parallel rays, world-space direction).
    //  2. OmniLight - point light near the hero sphere.
    //  3. Spotlight - cone light from above the parametric-mesh row.
    DirectionalLight* sun = new DirectionalLight();
    sun->set_name("Sun");
    sun->set_light_color(Color(1.0f, 0.95f, 0.85f, 1.0f));
    sun->set_light_energy(1.0f);
    // Point the light's emit direction down-and-toward-the-scene: rotate so
    // local -Z points down and slightly forward.
    sun->set_rotation(Vector3(-0.9f, 0.2f, 0.0f));
    sun->set_position(Vector3(0.0f, 20.0f, 0.0f));
    p_root->add_child(sun);

    OmniLight* omni = new OmniLight();
    omni->set_name("Omni");
    omni->set_light_color(Color(1.0f, 0.6f, 0.3f, 1.0f));
    omni->set_light_energy(1.2f);
    omni->set_omni_range(8.0f);
    omni->set_position(Vector3(0.0f, 2.5f, 0.0f));
    p_root->add_child(omni);

    Spotlight* spot = new Spotlight();
    spot->set_name("Spot");
    spot->set_light_color(Color(0.5f, 0.8f, 1.0f, 1.0f));
    spot->set_light_energy(1.5f);
    spot->set_spot_angle(60.0f);
    spot->set_spot_range(12.0f);
    spot->set_position(Vector3(0.0f, 8.0f, 5.0f));
    // Aim the cone downward at the parametric-mesh row (local -Z points down).
    spot->set_rotation(Vector3(-PI * 0.5f, 0.0f, 0.0f));
    p_root->add_child(spot);

    // Camera is a direct child of the root viewport (local space == world space)
    Camera* camera = new Camera();
    camera->set_name("Camera");
    camera->set_fov(70.0f);
    *p_camera_out = camera;
    p_root->add_child(camera);
}

int main() {
    std::cout << "=== GodotPP Demo (physics + lighting + textures) ===" << std::endl;

    SDLWindow window;
    if (!window.create("GodotPP - replaceable renderer demo", 1280, 720)) {
        std::cerr << "Failed to create a window with an OpenGL context." << std::endl;
        return 1;
    }

    std::cout << "GL context : " << window.get_gl_version_string().utf8() << std::endl;
    std::cout << "GL renderer: " << window.get_gl_renderer_string().utf8() << std::endl;

    // The replaceable part: pick the backend for whatever context we actually got
    std::unique_ptr<Renderer> renderer = Renderer::create(window.get_gl_major_version(),
                                                         window.get_gl_minor_version());
    std::cout << "Backend    : " << renderer->get_name() << std::endl;

    SceneTree tree; // local (non-singleton) scene; its destructor frees the root subtree
    Viewport* root_viewport = new Viewport();
    root_viewport->set_name("RootViewport");
    tree.set_root(root_viewport); // caller keeps ownership, as with all set_root() use in this project

    root_viewport->attach_renderer(std::move(renderer));
    Error err = root_viewport->initialize_rendering(window.get_width(), window.get_height());
    if (err != OK) {
        std::cerr << "Renderer initialization failed: " << error_string(err) << std::endl;
        return 1;
    }

    Camera* camera = nullptr;
    build_scene(root_viewport, &camera);

    std::cout << "Drag with the mouse to orbit, ESC or window close to quit." << std::endl;

    // Orbit state (spherical coordinates around a target point)
    const Vector3 target(0.0f, 1.5f, 0.0f);
    float yaw = 0.9f;
    float pitch = -0.42f;
    const float distance = 16.0f;

    bool running = true;
    long long last_ms = now_ms();

    while (running) {
        long long now = now_ms();
        float dt = static_cast<float>(now - last_ms) / 1000.0f;
        last_ms = now;
        if (dt > 0.1f) dt = 0.1f;

        SDLWindow::InputState input = window.poll_events();
        if (input.quit) {
            running = false;
        }

        // Orbit controls: left mouse drag
        if (input.mouse_dx != 0.0f || input.mouse_dy != 0.0f) {
            yaw += input.mouse_dx * 0.008f;
            pitch -= input.mouse_dy * 0.008f;
            if (pitch < -1.45f) pitch = -1.45f;
            if (pitch > -0.05f) pitch = -0.05f;
        }

        // Place the camera on the orbit sphere and aim it at the target
        float cos_pitch = std::cos(pitch);
        Vector3 position(target.x + std::sin(yaw) * cos_pitch * distance,
                         target.y + std::sin(pitch) * -distance,
                         target.z + std::cos(yaw) * cos_pitch * distance);
        camera->set_position(position);
        camera->look_at(target);

        // Godot frame order: input -> physics (fixed 1/60 s steps, with an
        // accumulator inside the server) -> process -> render. Runs before
        // rendering so a frame draws the just-simulated positions.
        PhysicsServer::get_singleton()->advance_stepped(dt, [&](float step) {
            tree.physics_process(step);
        });

        tree.process(dt);

        if (input.width > 0 && input.height > 0) {
            root_viewport->update_viewport_size(input.width, input.height);
        }

        root_viewport->render_frame();
        window.swap_buffers();

        // Cap at ~60 fps to keep CPU usage sane on fast machines
        long long frame_time = now_ms() - now;
        if (frame_time < 16) {
            usleep(static_cast<useconds_t>((16 - frame_time) * 1000));
        }
    }

    tree.set_root(nullptr); // detach: bodies unregister during _exit_tree
    delete root_viewport;   // frees the whole scene subtree + releases mesh/material refs

    PhysicsServer::get_singleton()->shutdown(); // release the Bullet world

    window.destroy();
    std::cout << "Bye." << std::endl;
    return 0;
}
