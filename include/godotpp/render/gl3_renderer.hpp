#ifndef GODOTPP_GL3_RENDERER_HPP
#define GODOTPP_GL3_RENDERER_HPP

#include "godotpp/render/gl_renderer_base.hpp"

namespace godot {

// OpenGL 3.x backend (vertex array objects, GLSL 130 or 150 depending on the
// actual context version - VAOs exist since 3.0, in/out shader syntax since 3.2).
class GL3Renderer : public GLRenderer {
public:
    // The factory sets this from the real context version before initialize()
    void set_glsl_version(int p_version) { glsl_version = p_version; }

    const char* get_name() const override { return "opengl3"; }

protected:
    bool uses_vao() const override { return true; }

    const char* get_vertex_shader_source() const override;
    const char* get_fragment_shader_source() const override;

    void bind_buffer(const GPUBuffer& p_buffer) override;

private:
    int glsl_version{150};
};

} // namespace godot

#endif // GODOTPP_GL3_RENDERER_HPP
