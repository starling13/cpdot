#ifndef GODOTPP_VIEWPORT_HPP
#define GODOTPP_VIEWPORT_HPP

#include "godotpp/scene/node.hpp"
#include "godotpp/render/renderer.hpp"
#include "godotpp/core/color.hpp"
#include <memory>
#include <vector>

namespace godot {

// Full types are needed only by the .cpp implementation
class Camera;
class MeshInstance;

// Viewport - renders its subtree through a pluggable Renderer (Godot:
// scene/main/viewport.h). The root viewport in an application owns the window's
// renderer; child scenes hang off it as nodes, exactly like Godot's root.
class Viewport : public Node {
public:
    Viewport();
    ~Viewport() override = default;

    String get_class_name() const override { return "Viewport"; }

    // Attach a rendering backend (takes ownership). The renderer must be
    // created for the window's GL context version - see Renderer::create().
    void attach_renderer(std::unique_ptr<Renderer> p_renderer);
    Renderer* get_renderer() const { return renderer.get(); }

    // Compile programs / set up fixed state. Returns OK on success.
    Error initialize_rendering(int p_width, int p_height);

    // Clear color and drawing size (call again after window resizes)
    void set_clear_color(const Color& p_color) { clear_color = p_color; }
    Color get_clear_color() const { return clear_color; }
    void update_viewport_size(int p_width, int p_height);

    // Camera used for rendering: explicit one if set, otherwise the first
    // Camera found in this viewport's subtree.
    void set_camera(Camera* p_camera);
    Camera* get_camera() const;

    // Render one frame: clear, then draw every visible MeshInstance in the
    // subtree through the attached renderer.
    void render_frame();

private:
    std::unique_ptr<Renderer> renderer;
    Color clear_color{0.25f, 0.30f, 0.35f};
    int viewport_width{1};
    int viewport_height{1};
    Camera* current_camera{nullptr}; // optional override; not owned

    void collect_mesh_instances(Node* p_node, std::vector<MeshInstance*>& p_out);
};

} // namespace godot

#endif // GODOTPP_VIEWPORT_HPP
