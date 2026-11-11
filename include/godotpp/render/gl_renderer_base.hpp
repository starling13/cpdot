#ifndef GODOTPP_GL_RENDERER_BASE_HPP
#define GODOTPP_GL_RENDERER_BASE_HPP

#include "godotpp/render/renderer.hpp"

// Request function prototypes from glext.h (Khronos-style headers only declare
// them under this guard), then pull in GL 1.x core + all extension entry points.
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>

#include <unordered_map>
#include <vector>

namespace godot {

// Shared implementation for the OpenGL 2.x and 3.x backends: shader program,
// per-mesh GPU buffer cache (invalidated via Mesh::get_version()), uniforms.
// Backends differ only in GLSL version and whether vertex array objects are used.
class GLRenderer : public Renderer {
public:
    Error initialize() override;
    void shutdown() override;

    void begin_frame(int p_width, int p_height, const Color& p_clear_color) override;
    void set_view_projection_matrix(const Matrix& p_view_projection) override;
    void draw_mesh(const Mesh* p_mesh, const Transform3D& p_world_transform, const Color& p_surface_color) override;

protected:
    GLRenderer() = default;
    ~GLRenderer() override { shutdown(); }

    // Backend-specific pieces
    virtual const char* get_vertex_shader_source() const = 0;   // includes its #version line
    virtual const char* get_fragment_shader_source() const = 0;
    virtual bool uses_vao() const { return false; }             // GL >= 3.0

    struct GPUBuffer {
        uint32_t mesh_version{0};
        GLuint vbo{0};     // interleaved position(3) + normal(3), floats
        GLuint ibo{0};
        GLuint vao{0};     // valid only when uses_vao()
        int index_count{0};
    };

    void ensure_uploaded(const Mesh* p_mesh, GPUBuffer& p_buffer);

    // Called once per draw before glDrawElements (GL2: bind buffers + attribs; GL3: bind VAO)
    virtual void bind_buffer(const GPUBuffer& p_buffer) = 0;

    // Interleaved pos+normal pointer setup; requires the ARRAY buffer to be bound
    void set_attrib_pointers() const;

private:
    static GLuint compile_shader(GLenum p_type, const char* p_source);
    void release_buffer(GPUBuffer& p_buffer);

    GLuint program{0};
    GLint loc_model{-1};
    GLint loc_view_proj{-1};
    GLint loc_color{-1};

    Matrix view_projection;
    bool initialized{false};

    std::unordered_map<const Mesh*, GPUBuffer> mesh_cache;
};

} // namespace godot

#endif // GODOTPP_GL_RENDERER_BASE_HPP
