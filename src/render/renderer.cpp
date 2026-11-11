#include "godotpp/render/renderer.hpp"
#include "godotpp/render/gl2_renderer.hpp"
#include "godotpp/render/gl3_renderer.hpp"

namespace godot {

std::unique_ptr<Renderer> Renderer::create(int p_gl_major, int p_gl_minor) {
    if (p_gl_major >= 3) {
        std::unique_ptr<GL3Renderer> renderer(new GL3Renderer());
        // in/out shader syntax only exists from GLSL 1.50 (OpenGL 3.2 on);
        // 3.0/3.1 contexts get the attribute/varying dialect instead.
        if (p_gl_major == 3 && p_gl_minor < 2) {
            renderer->set_glsl_version(130);
        }
        return std::move(renderer);
    }
    // OpenGL 2.x: GLSL 120, no VAOs. Requires shader-capable driver (true for
    // all practical 2.0+ hardware; core GLSL is guaranteed from 2.1).
    return std::unique_ptr<Renderer>(new GL2Renderer());
}

} // namespace godot
