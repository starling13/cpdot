#include "godotpp/render/gl2_renderer.hpp"

namespace godot {

static const char* GLSL120_VERTEX =
    "#version 120\n"
    "attribute vec3 a_position;\n"
    "attribute vec3 a_normal;\n"
    "uniform mat4 u_model;\n"
    "uniform mat4 u_view_proj;\n"
    "varying vec3 v_world_normal;\n"
    "void main() {\n"
    "    gl_Position = u_view_proj * (u_model * vec4(a_position, 1.0));\n"
    "    // Exact for rigid + uniform scale; the standard approximation otherwise\n"
    "    v_world_normal = normalize(mat3(u_model) * a_normal);\n"
    "}\n";

static const char* GLSL120_FRAGMENT =
    "#version 120\n"
    "uniform vec4 u_color;\n"
    "varying vec3 v_world_normal;\n"
    "void main() {\n"
    "    vec3 n = normalize(v_world_normal);\n"
    "    float diff = max(dot(n, normalize(vec3(0.4, 0.9, 0.6))), 0.0);\n"
    "    gl_FragColor = vec4(u_color.rgb * (0.35 + 0.65 * diff), u_color.a);\n"
    "}\n";

const char* GL2Renderer::get_vertex_shader_source() const {
    return GLSL120_VERTEX;
}

const char* GL2Renderer::get_fragment_shader_source() const {
    return GLSL120_FRAGMENT;
}

void GL2Renderer::bind_buffer(const GPUBuffer& p_buffer) {
    // No VAOs on 2.x: bind buffers and set attrib pointers per draw
    glBindBuffer(GL_ARRAY_BUFFER, p_buffer.vbo);
    set_attrib_pointers();
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, p_buffer.ibo);
}

} // namespace godot
