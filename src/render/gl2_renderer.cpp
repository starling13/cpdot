#include "godotpp/render/gl2_renderer.hpp"

namespace godot {

// GLSL 120 (OpenGL 2.x): attribute/varying syntax, gl_FragColor
static const char* GLSL120_VERTEX =
    "#version 120\n"
    "attribute vec3 a_position;\n"
    "attribute vec3 a_normal;\n"
    "attribute vec2 a_tex_uv;\n"
    "uniform mat4 u_model;\n"
    "uniform mat4 u_view_proj;\n"
    "varying vec3 v_world_normal;\n"
    "varying vec3 v_world_position;\n"
    "varying vec2 v_tex_uv;\n"
    "void main() {\n"
    "    vec4 world_pos = u_model * vec4(a_position, 1.0);\n"
    "    gl_Position = u_view_proj * world_pos;\n"
    "    v_world_normal = normalize(mat3(u_model) * a_normal);\n"
    "    v_world_position = world_pos.xyz;\n"
    "    v_tex_uv = a_tex_uv;\n"
    "}\n";

static const char* GLSL120_FRAGMENT =
    "#version 120\n"
    "uniform vec4 u_color;\n"
    "uniform int u_has_texture;\n"
    "uniform sampler2D u_texture;\n"
    "uniform float u_metallic;\n"
    "uniform float u_roughness;\n"
    "uniform float u_specular;\n"
    "uniform vec3 u_emissive;\n"
    "uniform vec3 u_view_pos;\n"
    "varying vec3 v_world_normal;\n"
    "varying vec3 v_world_position;\n"
    "varying vec2 v_tex_uv;\n"
    "uniform int u_light_count;\n"
    "uniform vec3 u_light_dir[8];\n"
    "uniform vec3 u_light_pos[8];\n"
    "uniform vec3 u_light_color[8];\n"
    "uniform float u_light_range[8];\n"
    "uniform float u_light_cos_angle[8];\n"
    "uniform float u_light_type[8];\n"
    "void main() {\n"
    "    vec3 n = normalize(v_world_normal);\n"
    "    vec3 albedo = u_color.rgb;\n"
    "    if (u_has_texture > 0) {\n"
    "        albedo *= texture2D(u_texture, v_tex_uv).rgb;\n"
    "    }\n"
    "    vec3 v = normalize(u_view_pos - v_world_position);\n"
    "    vec3 diffuse = vec3(0.0);\n"
    "    vec3 specular = vec3(0.0);\n"
    "    for (int i = 0; i < 8; i++) {\n"
    "        if (i >= u_light_count) break;\n"
    "        vec3 to_light;\n"
    "        if (u_light_type[i] == 0.0) {\n"
    "            to_light = normalize(u_light_dir[i]); // directional: toward light\n"
    "        } else {\n"
    "            to_light = u_light_pos[i] - v_world_position;\n"
    "        }\n"
    "        float n_dot_l = max(dot(n, normalize(to_light)), 0.0);\n"
    "        float attenuation = 1.0;\n"
    "        if (u_light_type[i] > 0.0) {\n"
    "            float dist = length(to_light);\n"
    "            float range = u_light_range[i];\n"
    "            if (range > 0.0) {\n"
    "                float t = clamp(1.0 - dist / range, 0.0, 1.0);\n"
    "                attenuation = t * t;\n"
    "            }\n"
    "            float cos_half = u_light_cos_angle[i];\n"
    "            if (cos_half < 1.0) {\n"
    "                // Cone axis points away from the light, so test against the\n"
    "                // light->point direction; inside-cone gives dot ~ +1.\n"
    "                float cone = dot(normalize(v_world_position - u_light_pos[i]), normalize(u_light_dir[i]));\n"
    "                attenuation *= clamp((cone - cos_half) / (1.0 - cos_half), 0.0, 1.0);\n"
    "            }\n"
    "        }\n"
    "        // Metals reflect mostly specularly, so dim their diffuse term.\n"
    "        float diff_scale = mix(1.0, 0.15, u_metallic);\n"
    "        diffuse += albedo * n_dot_l * u_light_color[i].rgb * attenuation * diff_scale;\n"
    "        // Blinn-Phong highlight: roughness controls sharpness, metallic tints it.\n"
    "        vec3 l = normalize(to_light);\n"
    "        vec3 h = normalize(l + v);\n"
    "        float nh = max(dot(n, h), 0.0);\n"
    "        float shininess = mix(16.0, 128.0, 1.0 - u_roughness);\n"
    "        float spec = pow(nh, shininess);\n"
    "        vec3 spec_color = mix(vec3(1.0), albedo, u_metallic);\n"
    "        specular += spec_color * spec * u_specular * u_light_color[i].rgb * attenuation;\n"
    "    }\n"
    "    float ambient = 0.15;\n"
    "    gl_FragColor = vec4(albedo * ambient + diffuse + specular + u_emissive, u_color.a);\n"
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
