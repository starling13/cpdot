// First-person navigation demo for GodotPP.
//
// A KinematicBody with a CapsuleShape is the player, driven by the mouse (look)
// and WASD/arrows (move, Shift to sprint). A Camera child gives the first-person
// view with mouse pitch. The player walks on a box floor inside a walled room
// full of primitive objects, lit by a directional sun and an omni fill light.
//
// Controls: WASD / arrow keys to move, mouse to look, Shift to sprint,
// ESC or window close to quit.

#include <chrono>
#include <iostream>
#include <cmath>
#include <cstdint>
#include <unistd.h>
#include <string>

#include "godotpp/render/sdl_window.hpp"
#include "godotpp/render/renderer.hpp"
#include "godotpp/scene/viewport.hpp"
#include "godotpp/scene/camera.hpp"
#include "godotpp/scene/light.hpp"
#include "godotpp/scene/image.hpp"
#include "godotpp/scene/texture.hpp"
#include "godotpp/scene/primitive_mesh.hpp"
#include "godotpp/scene/mesh_instance.hpp"
#include "godotpp/physics/kinematic_body.hpp"
#include "godotpp/physics/static_body.hpp"
#include "godotpp/physics/rigid_body.hpp"
#include "godotpp/physics/shape.hpp"
#include "godotpp/physics/collision_shape.hpp"
#include "godotpp/physics/physics_server.hpp"

using namespace godot;

static long long now_ms() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::steady_clock::now().time_since_epoch()).count();
}

// ---------------------------------------------------------------------------
// Programmatic textures (the engine's Image has no file decoder, so all textures
// are synthesized here. The demo/fps/textures/ folder holds any downloaded
// reference images.)
// ---------------------------------------------------------------------------
static Ref<Texture> make_checkerboard(int p_size) {
    Ref<Image> image(new Image());
    image->create(p_size, p_size);
    const int half = p_size / 2;
    for (int y = 0; y < p_size; ++y) {
        for (int x = 0; x < p_size; ++x) {
            bool dark = ((x / half) + (y / half)) % 2 == 0;
            image->set_pixel(x, y, dark ? Color(0.12f, 0.16f, 0.20f, 1.0f)
                                        : Color(0.50f, 0.55f, 0.62f, 1.0f));
        }
    }
    Ref<ImageTexture> tex(new ImageTexture());
    tex->create_from_image(image);
    return tex;
}

// Vertical wood planks with a subtle grain.
static Ref<Texture> make_wood(int p_size) {
    Ref<Image> image(new Image());
    image->create(p_size, p_size);
    const int plank_w = std::max(1, p_size / 8);
    for (int y = 0; y < p_size; ++y) {
        for (int x = 0; x < p_size; ++x) {
            int plank = x / plank_w;
            float base = (plank % 2 == 0) ? 0.30f : 0.42f;
            float grain = 0.06f * std::sin(x * 0.35f + y * 0.05f);
            float v = base + grain;
            image->set_pixel(x, y, Color(v, v * 0.72f, v * 0.42f, 1.0f));
        }
    }
    Ref<ImageTexture> tex(new ImageTexture());
    tex->create_from_image(image);
    return tex;
}

// Deterministic speckle (concrete / stone look).
static Ref<Texture> make_noise(int p_size) {
    Ref<Image> image(new Image());
    image->create(p_size, p_size);
    auto hash = [](int x, int y) -> float {
        uint32_t h = 2166136261u ^ (uint32_t)x * 0x9e3779b9u ^ (uint32_t)y * 0x85ebca6bu;
        h ^= h >> 13; h *= 0xc2b2ae35u; h ^= h >> 16;
        h ^= h >> 7; h *= 0x2b794395u; h ^= h >> 15;
        return (float)(h & 0xff) / 255.0f;
    };
    for (int y = 0; y < p_size; ++y) {
        for (int x = 0; x < p_size; ++x) {
            float n = hash(x, y);
            float v = 0.32f + 0.38f * n;
            image->set_pixel(x, y, Color(v, v * 0.95f, v * 0.90f, 1.0f));
        }
    }
    Ref<ImageTexture> tex(new ImageTexture());
    tex->create_from_image(image);
    return tex;
}

static Ref<Texture> make_radial_gradient(int p_size) {
    Ref<Image> image(new Image());
    image->create(p_size, p_size);
    float cx = p_size * 0.5f, cy = p_size * 0.5f;
    for (int y = 0; y < p_size; ++y) {
        for (int x = 0; x < p_size; ++x) {
            float d = std::sqrt((x - cx) * (x - cx) + (y - cy) * (y - cy));
            float t = std::min(d / (p_size * 0.5f), 1.0f);
            float r = 0.85f * (1.0f - t) + 0.2f;
            float g = 0.3f * (1.0f - t);
            float b = 0.5f * (1.0f - t) + 0.1f;
            image->set_pixel(x, y, Color(r, g, b, 1.0f));
        }
    }
    Ref<ImageTexture> tex(new ImageTexture());
    tex->create_from_image(image);
    return tex;
}

// Build a material with the standard PBR factors (albedo + metallic / roughness /
// specular / emissive). Defaults mirror the Material class (dielectric, rough,
// moderate specular, unlit).
static Ref<Material> make_material(const Color& p_albedo, float p_metallic = 0.0f,
                                   float p_roughness = 1.0f, float p_specular = 0.5f,
                                   const Color& p_emissive = Color(0.0f, 0.0f, 0.0f, 1.0f)) {
    Ref<Material> material(new Material());
    material->set_albedo(p_albedo);
    material->set_metallic(p_metallic);
    material->set_roughness(p_roughness);
    material->set_metallic_specular(p_specular);
    material->set_emissive(p_emissive);
    return material;
}

static MeshInstance* make_mesh_instance(const String& p_name, const Ref<Mesh>& p_mesh,
                                        const Ref<Material>& p_material,
                                        const Ref<Texture>& p_texture = Ref<Texture>()) {
    MeshInstance* instance = new MeshInstance();
    instance->set_name(p_name);
    instance->set_mesh(p_mesh);

    instance->set_surface_material(p_material);
    if (!p_texture.is_null()) {
        instance->set_texture(p_texture);
    }
    return instance;
}

// A dynamic RigidBody wrapping a mesh, with a BoxShape collider sized to the
// mesh's bounding box (the box is centered on the body node, as is the mesh).
static RigidBody* make_rigid_object(Viewport* p_root, const String& p_name,
                                    const Ref<Mesh>& p_mesh, const Ref<Material>& p_material,
                                    const Vector3& p_bbox_half, const Vector3& p_pos,
                                    const Ref<Texture>& p_texture = Ref<Texture>()) {
    RigidBody* body = new RigidBody();
    body->set_name(p_name);
    body->set_mass(1.0f);

    CollisionShape* cs = new CollisionShape();
    cs->set_name("Shape");
    Ref<BoxShape> shape(new BoxShape());
    shape->set_extents(p_bbox_half);
    cs->set_shape(shape);
    body->add_child(cs);

    MeshInstance* inst = make_mesh_instance("Visual", p_mesh, p_material, p_texture);
    body->add_child(inst);

    p_root->add_child(body);
    body->set_position(p_pos);
    return body;
}

// ---------------------------------------------------------------------------
// Player: a KinematicBody capsule driven by mouse look + WASD.
// ---------------------------------------------------------------------------
class Player : public KinematicBody {
public:
    Player() { set_process(true); }
    String get_class_name() const override { return "Player"; }

    void set_mouse_delta(float p_dx, float p_dy) {
        yaw_delta_ += p_dx;
        pitch_delta_ += p_dy;
    }
    void set_input(const SDLWindow::InputState& p_in) { input_ = p_in; }
    void set_camera(Camera* p_cam) { camera = p_cam; }
    Camera* get_camera() const { return camera; }

    void _process(float p_delta) override {
        // Mouse look (accumulated deltas applied once per frame). In the
        // right-handed convention positive yaw turns left and positive pitch
        // looks up, so mouse-right (dx > 0) must decrease yaw.
        yaw_ -= yaw_delta_ * k_mouse_sens;
        pitch_ -= pitch_delta_ * k_mouse_sens;
        yaw_delta_ = 0.0f;
        pitch_delta_ = 0.0f;
        if (pitch_ < k_min_pitch) pitch_ = k_min_pitch;
        if (pitch_ > k_max_pitch) pitch_ = k_max_pitch;

        // Player yaw (world rotation around Y); camera pitch (local X).
        set_rotation(Vector3(0.0f, yaw_, 0.0f));
        if (camera) {
            camera->set_rotation(Vector3(pitch_, 0.0f, 0.0f));
        }

        // WASD / arrow movement.
        float fwd = 0.0f, strafe = 0.0f;
        if (input_.key_w || input_.key_up) fwd += 1.0f;
        if (input_.key_s || input_.key_down) fwd -= 1.0f;
        if (input_.key_d || input_.key_right) strafe += 1.0f;
        if (input_.key_a || input_.key_left) strafe -= 1.0f;

        if (fwd != 0.0f || strafe != 0.0f) {
            Vector3 local(strafe, 0.0f, -fwd); // forward = -Z in local frame
            local = local.normalized();
            float sp = input_.key_shift ? k_sprint_speed : k_walk_speed;
            Vector3 world_dir = get_global_transform().basis * local;

            // move_and_slide() resolves collisions against the room and the
            // objects (sweep + slide), so no manual raycast is needed.
            move_and_slide(world_dir * sp * p_delta);
        }

        // Keep standing on the floor (kinematic body => fixed height, no gravity).
        Vector3 p = get_position();
        set_position(Vector3(p.x, k_player_height, p.z));
    }

private:
    static constexpr float k_walk_speed = 1.5f;
    static constexpr float k_sprint_speed = 3.0f;
    static constexpr float k_mouse_sens = 0.0025f;
    static constexpr float k_min_pitch = -1.4f;
    static constexpr float k_max_pitch = 1.4f;
    // Capsule center height (bottom at y=0). The camera sits just above the
    // capsule top so the first-person view looks out, not into the body.
    static constexpr float k_player_height = 0.7f;

    Camera* camera{nullptr};
    SDLWindow::InputState input_;
    float yaw_{0.0f};
    float pitch_{0.0f};
    float yaw_delta_{0.0f};
    float pitch_delta_{0.0f};
};

// ---------------------------------------------------------------------------
// Scene construction
// ---------------------------------------------------------------------------
static void build_scene(Viewport* p_root, Player* p_player) {
    // ---- Room: one StaticBody with a CollisionShape child per surface ----
    StaticBody* room = new StaticBody();
    room->set_name("Room");
    p_root->add_child(room);

    auto add_wall_shape = [&](const String& p_name, const Vector3& p_pos,
                              const Vector3& p_extents) {
        CollisionShape* cs = new CollisionShape();
        cs->set_name(p_name);
        Ref<BoxShape> shape(new BoxShape());
        shape->set_extents(p_extents);
        cs->set_shape(shape);
        cs->set_position(p_pos);
        room->add_child(cs);
    };

    // Floor (top at y=0), ceiling (bottom at y=6), four walls (y 0..6).
    add_wall_shape("Floor", Vector3(0.0f, -0.5f, 0.0f), Vector3(15.0f, 0.5f, 15.0f));
    add_wall_shape("Ceiling", Vector3(0.0f, 6.5f, 0.0f), Vector3(15.0f, 0.5f, 15.0f));
    add_wall_shape("WallX+", Vector3(15.0f, 3.0f, 0.0f), Vector3(0.5f, 6.0f, 15.0f));
    add_wall_shape("WallX-", Vector3(-15.0f, 3.0f, 0.0f), Vector3(0.5f, 6.0f, 15.0f));
    add_wall_shape("WallZ+", Vector3(0.0f, 3.0f, 15.0f), Vector3(15.0f, 6.0f, 0.5f));
    add_wall_shape("WallZ-", Vector3(0.0f, 3.0f, -15.0f), Vector3(15.0f, 6.0f, 0.5f));

    // ---- Visual room ----
    // Room surfaces are dielectric and rough; the textures carry the color, so
    // the albedo is white and only the specular factor is tuned.
    const Ref<Material> room_material = make_material(Color(1.0f, 1.0f, 1.0f, 1.0f), 0.0f, 1.0f, 0.3f);

    // Textured floor (checkerboard) at y=0.
    Ref<PlaneMesh> floor_mesh(new PlaneMesh());
    floor_mesh->set_size(Vector2(30.0f, 30.0f));
    floor_mesh->set_subdivide_width(16);
    floor_mesh->set_subdivide_depth(16);
    MeshInstance* floor = make_mesh_instance("Floor", floor_mesh, room_material,
                                              make_checkerboard(256));
    p_root->add_child(floor);

    // Wooden walls (BoxMesh), textured.
    const Ref<Texture> wood = make_wood(256);
    auto add_wall = [&](const String& p_name, const Vector3& p_pos, const Vector3& p_size) {
        Ref<BoxMesh> m(new BoxMesh());
        m->set_size(p_size);
        MeshInstance* w = make_mesh_instance(p_name, m, room_material, wood);
        w->set_position(p_pos);
        p_root->add_child(w);
    };
    add_wall("WallX+", Vector3(15.0f, 3.0f, 0.0f), Vector3(1.0f, 6.0f, 30.0f));
    add_wall("WallX-", Vector3(-15.0f, 3.0f, 0.0f), Vector3(1.0f, 6.0f, 30.0f));
    add_wall("WallZ+", Vector3(0.0f, 3.0f, 15.0f), Vector3(30.0f, 6.0f, 1.0f));
    add_wall("WallZ-", Vector3(0.0f, 3.0f, -15.0f), Vector3(30.0f, 6.0f, 1.0f));
    // Concrete ceiling.
    Ref<BoxMesh> ceil_mesh(new BoxMesh());
    ceil_mesh->set_size(Vector3(30.0f, 1.0f, 30.0f));
    MeshInstance* ceil = make_mesh_instance("Ceiling", ceil_mesh, room_material,
                                             make_noise(256));
    ceil->set_position(Vector3(0.0f, 6.5f, 0.0f));
    p_root->add_child(ceil);

    // ---- Primitive objects (RigidBody with bounding-box colliders) ----
    // Each object is a dynamic RigidBody; its BoxShape collider matches the
    // mesh's bounding box (centered on the body node, as is the mesh). They
    // are dropped from obj_drop_y and settle on the floor.
    const float obj_drop_y = 2.5f;
    const Vector3 obj_positions[6] = {
        Vector3(-10.0f, obj_drop_y, -10.0f),
        Vector3(10.0f, obj_drop_y, 10.0f),
        Vector3(-6.0f, obj_drop_y, 6.0f),
        Vector3(6.0f, obj_drop_y, -6.0f),
        Vector3(0.0f, obj_drop_y, -12.0f),
        Vector3(0.0f, obj_drop_y, 12.0f),
    };
    const Color obj_colors[6] = {
        Color::from_hsv(20.0f, 0.7f, 0.9f),
        Color::from_hsv(80.0f, 0.6f, 0.9f),
        Color::from_hsv(150.0f, 0.7f, 0.9f),
        Color::from_hsv(220.0f, 0.7f, 0.9f),
        Color::from_hsv(290.0f, 0.6f, 0.9f),
        Color(1.0f, 1.0f, 1.0f, 1.0f),
    };

    // Each object uses a different combination of the PBR factors so the
    // metallic / roughness / emissive differences are visible at a glance.
    // 0: box — dielectric, rough (matte)
    {
        Ref<BoxMesh> m(new BoxMesh());
        m->set_size(Vector3(1.0f, 1.0f, 1.0f));
        make_rigid_object(p_root, "Obj0", m, make_material(obj_colors[0], 0.0f, 1.0f, 0.5f),
                          Vector3(0.5f, 0.5f, 0.5f), obj_positions[0]);
    }
    // 1: tall box — shiny metal (metallic, low roughness)
    {
        Ref<BoxMesh> m(new BoxMesh());
        m->set_size(Vector3(1.4f, 2.0f, 1.4f));
        make_rigid_object(p_root, "Obj1", m, make_material(obj_colors[1], 1.0f, 0.3f, 0.8f),
                          Vector3(0.7f, 1.0f, 0.7f), obj_positions[1]);
    }
    // 2: sphere — semi-metallic. Godot 3.6's SphereMesh is an ellipsoid (XZ
    // radius = radius, Y extent = height), so set height = 2 * radius to get a
    // true sphere.
    {
        Ref<SphereMesh> m(new SphereMesh());
        m->set_radius(1.0f);
        m->set_height(2.0f);
        make_rigid_object(p_root, "Obj2", m, make_material(obj_colors[2], 0.5f, 0.5f, 0.6f),
                          Vector3(1.0f, 1.0f, 1.0f), obj_positions[2]);
    }
    // 3: small sphere — dielectric, rough (matte)
    {
        Ref<SphereMesh> m(new SphereMesh());
        m->set_radius(0.5f);
        m->set_height(1.0f);
        make_rigid_object(p_root, "Obj3", m, make_material(obj_colors[3], 0.0f, 1.0f, 0.5f),
                          Vector3(0.5f, 0.5f, 0.5f), obj_positions[3]);
    }
    // 4: capsule — metal
    {
        Ref<CapsuleMesh> m(new CapsuleMesh());
        m->set_radius(0.4f);
        m->set_mid_height(1.0f);
        float tot = m->get_mid_height() + 2.0f * m->get_radius();
        make_rigid_object(p_root, "Obj4", m, make_material(obj_colors[4], 1.0f, 0.5f, 0.7f),
                          Vector3(0.4f, tot * 0.5f, 0.4f), obj_positions[4]);
    }
    // 5: hero sphere (textured, emissive glow)
    {
        Ref<SphereMesh> m(new SphereMesh());
        m->set_radius(1.3f);
        m->set_height(2.6f);
        m->set_radial_segments(32);
        m->set_rings(16);
        make_rigid_object(p_root, "Hero", m,
                          make_material(Color(1.0f, 1.0f, 1.0f, 1.0f), 0.3f, 0.6f, 0.5f,
                                        Color(0.9f, 0.2f, 0.1f, 1.0f)),
                          Vector3(1.3f, 1.3f, 1.3f), obj_positions[5],
                          make_radial_gradient(256));
    }

    // ---- Lights ----
    // A directional sun plus a central omni fill and two spotlights, so the
    // room is well lit and the wall/floor textures are clearly visible.
    DirectionalLight* sun = new DirectionalLight();
    sun->set_name("Sun");
    sun->set_light_color(Color(1.0f, 0.95f, 0.85f, 1.0f));
    sun->set_light_energy(1.0f);
    sun->set_rotation(Vector3(-0.9f, 0.2f, 0.0f));
    sun->set_position(Vector3(0.0f, 20.0f, 0.0f));
    p_root->add_child(sun);

    // Central omni fill light, large enough to reach every corner of the room.
    OmniLight* omni = new OmniLight();
    omni->set_name("Omni");
    omni->set_light_color(Color(0.8f, 0.8f, 0.9f, 1.0f));
    omni->set_light_energy(0.8f);
    omni->set_omni_range(25.0f);
    omni->set_position(Vector3(0.0f, 5.5f, 0.0f));
    p_root->add_child(omni);

    // Two spotlights aimed at opposite corners of the floor to create distinct
    // pools of light (look_at points the cone's -Z axis at the target).
    Spotlight* spot_a = new Spotlight();
    spot_a->set_name("SpotA");
    spot_a->set_light_color(Color(1.0f, 0.9f, 0.7f, 1.0f));
    spot_a->set_light_energy(1.2f);
    spot_a->set_spot_angle(50.0f);
    spot_a->set_spot_range(15.0f);
    spot_a->set_position(Vector3(-8.0f, 5.5f, -8.0f));
    p_root->add_child(spot_a);
    spot_a->look_at(Vector3(-6.0f, 0.0f, -6.0f));

    Spotlight* spot_b = new Spotlight();
    spot_b->set_name("SpotB");
    spot_b->set_light_color(Color(0.7f, 0.85f, 1.0f, 1.0f));
    spot_b->set_light_energy(1.2f);
    spot_b->set_spot_angle(50.0f);
    spot_b->set_spot_range(15.0f);
    spot_b->set_position(Vector3(8.0f, 5.5f, 8.0f));
    p_root->add_child(spot_b);
    spot_b->look_at(Vector3(6.0f, 0.0f, 6.0f));

    // ---- Player (KinematicBody capsule) + attached camera ----
    p_player->set_name("Player");
    p_player->set_position(Vector3(0.0f, 0.9f, 0.0f));
    p_root->add_child(p_player);

    // Collision capsule (centered on the player node: bottom at y=0).
    CollisionShape* player_shape = new CollisionShape();
    player_shape->set_name("Shape");
    Ref<CapsuleShape> cs(new CapsuleShape());
    cs->set_radius(0.3f);
    cs->set_height(0.8f); // total height = 0.8 + 2*0.3 = 1.4
    player_shape->set_shape(cs);
    p_player->add_child(player_shape);

    // Camera: child of the player just above the capsule top (world y = 1.5,
    // capsule top at 1.4) so the first-person view looks out.
    Camera* cam = new Camera();
    cam->set_name("Camera");
    cam->set_fov(70.0f);
    cam->set_position(Vector3(0.0f, 0.8f, 0.0f));
    p_player->add_child(cam);
    p_player->set_camera(cam);
}

int main() {
    std::cout << "=== GodotPP First-Person Demo ===" << std::endl;

    SDLWindow window;
    if (!window.create("GodotPP - first person", 1280, 720)) {
        std::cerr << "Failed to create a window with an OpenGL context." << std::endl;
        return 1;
    }

    std::cout << "GL context : " << window.get_gl_version_string().utf8() << std::endl;
    std::cout << "GL renderer: " << window.get_gl_renderer_string().utf8() << std::endl;

    std::unique_ptr<Renderer> renderer = Renderer::create(window.get_gl_major_version(),
                                                         window.get_gl_minor_version());
    std::cout << "Backend    : " << renderer->get_name() << std::endl;

    SceneTree tree;
    Viewport* root_viewport = new Viewport();
    root_viewport->set_name("RootViewport");
    tree.set_root(root_viewport);

    root_viewport->attach_renderer(std::move(renderer));
    Error err = root_viewport->initialize_rendering(window.get_width(), window.get_height());
    if (err != OK) {
        std::cerr << "Renderer initialization failed: " << error_string(err) << std::endl;
        return 1;
    }

    Player* player = new Player();
    build_scene(root_viewport, player);
    player->set_position(Vector3(0.0f, 0.7f, 0.0f)); // start at center, on the floor

    std::cout << "WASD/arrows to move, mouse to look, Shift to sprint, ESC to quit." << std::endl;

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

        // Feed input into the player (consumed in its _process).
        player->set_mouse_delta(input.mouse_dx, input.mouse_dy);
        player->set_input(input);

        // Godot frame order: input -> physics (fixed 1/60 s steps, with an
        // accumulator inside the server) -> process -> render.
        PhysicsServer::get_singleton()->advance_stepped(dt, [&](float step) {
            tree.physics_process(step);
        });

        tree.process(dt);

        if (input.width > 0 && input.height > 0) {
            root_viewport->update_viewport_size(input.width, input.height);
        }

        root_viewport->render_frame();
        window.swap_buffers();

        long long frame_time = now_ms() - now;
        if (frame_time < 16) {
            usleep(static_cast<useconds_t>((16 - frame_time) * 1000));
        }
    }

    tree.set_root(nullptr);
    delete root_viewport;

    PhysicsServer::get_singleton()->shutdown();

    window.destroy();
    std::cout << "Bye." << std::endl;
    return 0;
}
