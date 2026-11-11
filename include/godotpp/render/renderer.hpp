#ifndef GODOTPP_RENDERER_HPP
#define GODOTPP_RENDERER_HPP

#include "godotpp/core/error.hpp"
#include "godotpp/core/color.hpp"
#include "godotpp/core/math.hpp"
#include "godotpp/scene/mesh.hpp"
#include <memory>
#include <utility>

namespace godot {

// Renderer - abstract rendering backend (Godot's RenderingServer equivalent,
// scoped to what this project needs). Backends are replaceable: the application
// picks one via Renderer::create() based on the available OpenGL version, or
// constructs a specific backend directly.
//
// Contract: all methods must be called with a current GL context owned by the
// window layer (see SDLWindow in render/sdl_window.hpp). The renderer itself
// never creates windows or presents frames - presentation stays with the window.
class Renderer {
public:
    virtual ~Renderer() = default;

    // Pick a backend for the given OpenGL context version:
    // 3.x -> GL3Renderer (VAOs), 2.x -> GL2Renderer (no VAOs).
    static std::unique_ptr<Renderer> create(int p_gl_major, int p_gl_minor);

    // Backend identifier, e.g. "opengl3" / "opengl2"
    virtual const char* get_name() const = 0;

    // Compile programs and set up fixed GL state. Returns OK on success.
    virtual Error initialize() = 0;

    // Release all GPU resources
    virtual void shutdown() = 0;

    // Frame start: set the draw size and clear color/depth buffers
    virtual void begin_frame(int p_width, int p_height, const Color& p_clear_color) = 0;

    // Camera matrices for this frame (projection * view), set before drawing
    virtual void set_view_projection_matrix(const Matrix& p_view_projection) = 0;

    // Draw one mesh in world space with the given surface color
    virtual void draw_mesh(const Mesh* p_mesh, const Transform3D& p_world_transform, const Color& p_surface_color) = 0;
};

} // namespace godot

#endif // GODOTPP_RENDERER_HPP
