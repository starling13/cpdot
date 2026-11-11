#ifndef GODOTPP_GL2_RENDERER_HPP
#define GODOTPP_GL2_RENDERER_HPP

#include "godotpp/render/gl_renderer_base.hpp"

namespace godot {

// OpenGL 2.x backend (GLSL 120, no vertex array objects).
// Works on any context with shader support (all practical 2.x drivers;
// core GLSL is available from 2.1, and 2.0 drivers carry the ARB extensions).
class GL2Renderer : public GLRenderer {
public:
    const char* get_name() const override { return "opengl2"; }

protected:
    bool uses_vao() const override { return false; }

    const char* get_vertex_shader_source() const override;
    const char* get_fragment_shader_source() const override;

    void bind_buffer(const GPUBuffer& p_buffer) override;
};

} // namespace godot

#endif // GODOTPP_GL2_RENDERER_HPP
