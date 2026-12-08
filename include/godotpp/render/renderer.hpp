#ifndef GODOTPP_RENDERER_HPP
#define GODOTPP_RENDERER_HPP

#include "godotpp/core/error.hpp"
#include "godotpp/core/color.hpp"
#include "godotpp/core/math.hpp"
#include "godotpp/scene/image.hpp"
#include "godotpp/scene/light.hpp"
#include "godotpp/scene/mesh.hpp"
#include "godotpp/scene/material.hpp"
#include "godotpp/scene/texture.hpp"
#include <memory>
#include <utility>
#include <vector>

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

    // Camera world-space position for this frame (used by the shader to compute
    // the view direction for specular highlights). Set before drawing.
    virtual void set_view_position(const Vector3& p_position) = 0;

    // Set the lights for this frame (called once per frame before drawing).
    // An empty vector means "no lights" (ambient-only shading).
    virtual void set_lights(const std::vector<LightInfo>& p_lights) = 0;

    // Bind a texture (from an Image) for the following draw_mesh calls. Uploads
    // the image to a GL texture on demand (cached by image pointer + version) and
    // binds it to the unit the shader samples. Pass a null image to bind the
    // default (white) texture, which makes the albedo multiply a no-op.
    virtual void bind_texture(const Image* p_image) = 0;

    // Draw one mesh in world space. Every surface of the mesh is drawn: a
    // surface with its own material (ArrayMesh::surface_set_material) uses it -
    // including that material's albedo texture - while surfaces without one fall
    // back to p_fallback_material / p_fallback_texture (the MeshInstance's
    // slots). Null fallbacks use default shading and the white texture.
    virtual void draw_mesh(const Mesh* p_mesh, const Transform3D& p_world_transform,
                           const Material* p_fallback_material = nullptr,
                           const Texture* p_fallback_texture = nullptr) = 0;
};

} // namespace godot

#endif // GODOTPP_RENDERER_HPP
