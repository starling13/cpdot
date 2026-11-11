#include "godotpp/render/gl3_renderer.hpp"

namespace godot {

// GLSL 150 (OpenGL >= 3.2): in/out syntax, output variable
static const char* VERT_150 =
    "#version 150\n"
    "in vec3 a_position;\n"
    "in vec3 a_normal;\n"
    "uniform mat4 u_model;\n"
    "uniform mat4 u_view_proj;\n"
    "out vec3 v_world_normal;\n"
    "void main() {\n"
    "    gl_Position = u_view_proj * (u_model * vec4(a_position, 1.0));\n"
    "    // Exact for rigid + uniform scale; approximated otherwise\n"
    "    v_world_normal = normalize(mat3(u_model) * a_normal);\n"
    "}\n";

static const char* FRAG_150 =
    "#version 150\n"
    "uniform vec4 u_color;\n"
    "in vec3 v_world_normal;\n"
    "out vec4 frag_color;\n"
    "void main() {\n"
    "    vec3 n = normalize(v_world_normal);\n"
    "    float diff = max(dot(n, normalize(vec3(0.4, 0.9, 0.6))), 0.0);\n"
    "    frag_color = vec4(u_color.rgb * (0.35 + 0.65 * diff), u_color.a);\n"
    "}\n";

// GLSL 130 (OpenGL 3.0 - 3.1): attribute/varying syntax, gl_FragColor
static const char* VERT_130 =
    "#version 130\n"
    "attribute vec3 a_position;\n"
    "attribute vec3 a_normal;\n"
    "uniform mat4 u_model;\n"
    "uniform mat4 u_view_proj;\n"
    "varying vec3 v_world_normal;\n"
    "void main() {\n"
    "    gl_Position = u_view_proj * (u_model * vec4(a_position, 1.0));\n"
    "    // Exact for rigid + uniform scale; approximated otherwise\n"
    "    v_world_normal = normalize(mat3(u_model) * a_normal);\n"
    "}\n";

static const char* FRAG_130 =
    "#version 130\n"
    "uniform vec4 u_color;\n"
    "varying vec3 v_world_normal;\n"
    "void main() {\n"
    "    vec3 n = normalize(v_world_normal);\n"
    "    float diff = max(dot(n, normalize(vec3(0.4, 0.9, 0.6))), 0.0);\n"
    "    gl_FragColor = vec4(u_color.rgb * (0.35 + 0.65 * diff), u_color.a);\n"
    "}\n";

const char* GL3Renderer::get_vertex_shader_source() const {
    return glsl_version >= 150 ? VERT_150 : VERT_130;
}

const char* GL3Renderer::get_fragment_shader_source() const {
    return glsl_version >= 150 ? FRAG_150 : FRAG_130;
}

void GL3Renderer::bind_buffer(const GPUBuffer& p_buffer) {
    glBindVertexArray(p_buffer.vao);
    // Workaround for a Mesa iris bug (22.x on Intel RKL, verified 2026-11): any
    // indexed draw segfaults inside the driver when the global ARRAY/ELEMENT
    // bindings are NULL while a user VAO is current - even with count == 0.
    // Re-binding the same buffers globally is spec-legal (the VAO's recorded
    // associations already match) and harmless on drivers without the bug.
    if (p_buffer.vbo) glBindBuffer(GL_ARRAY_BUFFER, p_buffer.vbo);
    if (p_buffer.ibo) glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, p_buffer.ibo);
}

} // namespace godot
