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
    void set_view_position(const Vector3& p_position) override;
    void set_lights(const std::vector<LightInfo>& p_lights) override;
    void bind_texture(const Image* p_image) override;
    void draw_mesh(const Mesh* p_mesh, const Transform3D& p_world_transform,
                   const Material* p_fallback_material = nullptr,
                   const Texture* p_fallback_texture = nullptr) override;

protected:
    GLRenderer() = default;
    ~GLRenderer() override { shutdown(); }

    // Backend-specific pieces
    virtual const char* get_vertex_shader_source() const = 0;   // includes its #version line
    virtual const char* get_fragment_shader_source() const = 0;
    virtual bool uses_vao() const { return false; }             // GL >= 3.0

    struct GPUBuffer {
        GLuint vbo{0};     // interleaved position(3) + normal(3) + uv(2), floats
        GLuint ibo{0};
        GLuint vao{0};     // valid only when uses_vao()
        int index_count{0};
    };

    // One GPUBuffer per mesh surface; the whole set is invalidated together via
    // Mesh::get_version().
    struct MeshCache {
        uint32_t mesh_version{0};
        int surface_count{-1};
        std::vector<GPUBuffer> surfaces;
    };

    void ensure_uploaded(const Mesh* p_mesh, MeshCache& p_cache);

    // Called once per draw before glDrawElements (GL2: bind buffers + attribs; GL3: bind VAO)
    virtual void bind_buffer(const GPUBuffer& p_buffer) = 0;

    // Interleaved pos+normal+uv pointer setup; requires the ARRAY buffer to be bound
    void set_attrib_pointers() const;

private:
    static GLuint compile_shader(GLenum p_type, const char* p_source);
    void release_buffer(GPUBuffer& p_buffer);

    GLuint program{0};
    GLint loc_model{-1};
    GLint loc_view_proj{-1};
    GLint loc_color{-1};

    // Material uniforms (set per draw via draw_mesh()).
    GLint loc_metallic{-1};
    GLint loc_roughness{-1};
    GLint loc_specular{-1};
    GLint loc_emissive{-1};
    GLint loc_view_pos{-1};
    GLint loc_vertex_lighting{-1};

    // Light uniforms (set per frame via set_lights()).
    GLint loc_light_dir{-1};
    GLint loc_light_pos{-1};
    GLint loc_light_color{-1};
    GLint loc_light_range{-1};
    GLint loc_light_cos_angle{-1};
    GLint loc_light_type{-1};
    GLint loc_light_count{-1};
    bool lights_applied{false};
    std::vector<LightInfo> lights;

    // Apply the stored light array to the GL uniforms (called lazily once per
    // frame, on the first draw after set_lights()).
    void apply_light_uniforms();

    // Texture state (set per draw via bind_texture()).
    GLuint current_texture{0};
    bool current_texture_bound{false};

    // A 1x1 white texture bound for untextured surfaces. The GL default texture
    // (unit 0) samples to black, so it can't be used as a no-op albedo multiplier.
    GLuint white_texture{0};

    struct TextureCache {
        int image_version{0};
        GLuint tex{0};
    };
    std::unordered_map<const Image*, TextureCache> texture_cache;

    Matrix view_projection;
    Vector3 view_position;
    bool initialized{false};

    std::unordered_map<const Mesh*, MeshCache> mesh_cache;
};

} // namespace godot

#endif // GODOTPP_GL_RENDERER_BASE_HPP
