#include "godotpp/render/gl_renderer_base.hpp"
#include <iostream>

namespace godot {

GLuint GLRenderer::compile_shader(GLenum p_type, const char* p_source) {
    GLuint shader = glCreateShader(p_type);
    if (!shader) return 0;

    glShaderSource(shader, 1, &p_source, nullptr);
    glCompileShader(shader);

    GLint compiled = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (compiled != GL_TRUE) {
        char log[2048];
        GLsizei len = 0;
        glGetShaderInfoLog(shader, sizeof(log), &len, log);
        std::cerr << "[renderer] shader compile failed: " << log << std::endl;
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

Error GLRenderer::initialize() {
    if (initialized) return OK;

    GLuint vs = compile_shader(GL_VERTEX_SHADER, get_vertex_shader_source());
    GLuint fs = compile_shader(GL_FRAGMENT_SHADER, get_fragment_shader_source());
    if (!vs || !fs) {
        if (vs) glDeleteShader(vs);
        if (fs) glDeleteShader(fs);
        return ERR_COMPILATION_FAILED;
    }

    program = glCreateProgram();
    glAttachShader(program, vs);
    glAttachShader(program, fs);

    // Fixed attribute locations so both backends share the pointer setup code
    glBindAttribLocation(program, 0, "a_position");
    glBindAttribLocation(program, 1, "a_normal");
    glBindAttribLocation(program, 2, "a_tex_uv");

    glLinkProgram(program);
    GLint linked = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &linked);
    if (linked != GL_TRUE) {
        char log[2048];
        GLsizei len = 0;
        glGetProgramInfoLog(program, sizeof(log), &len, log);
        std::cerr << "[renderer] program link failed: " << log << std::endl;
        glDeleteShader(vs);
        glDeleteShader(fs);
        glDeleteProgram(program);
        program = 0;
        return ERR_LINK_FAILED;
    }

    // Shaders are consumed by the program from here on
    glDetachShader(program, vs);
    glDetachShader(program, fs);
    glDeleteShader(vs);
    glDeleteShader(fs);

    loc_model = glGetUniformLocation(program, "u_model");
    loc_view_proj = glGetUniformLocation(program, "u_view_proj");
    loc_color = glGetUniformLocation(program, "u_color");

    // Material uniforms
    loc_metallic = glGetUniformLocation(program, "u_metallic");
    loc_roughness = glGetUniformLocation(program, "u_roughness");
    loc_specular = glGetUniformLocation(program, "u_specular");
    loc_emissive = glGetUniformLocation(program, "u_emissive");
    loc_view_pos = glGetUniformLocation(program, "u_view_pos");
    loc_vertex_lighting = glGetUniformLocation(program, "u_vertex_lighting");

    // Light uniforms
    loc_light_dir = glGetUniformLocation(program, "u_light_dir");
    loc_light_pos = glGetUniformLocation(program, "u_light_pos");
    loc_light_color = glGetUniformLocation(program, "u_light_color");
    loc_light_range = glGetUniformLocation(program, "u_light_range");
    loc_light_cos_angle = glGetUniformLocation(program, "u_light_cos_angle");
    loc_light_type = glGetUniformLocation(program, "u_light_type");
    loc_light_count = glGetUniformLocation(program, "u_light_count");

    // Fixed state for the whole context lifetime. On core-profile 3.x contexts
    // attribute enabling is per-VAO, so those are enabled inside each VAO instead.
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    if (!uses_vao()) {
        glEnableVertexAttribArray(0);
        glEnableVertexAttribArray(1);
        glEnableVertexAttribArray(2);
    }

    // Create the 1x1 white texture used for untextured surfaces.
    glGenTextures(1, &white_texture);
    glBindTexture(GL_TEXTURE_2D, white_texture);
    const unsigned char white[4] = { 255, 255, 255, 255 };
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, white);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

    initialized = true;
    return OK;
}

void GLRenderer::shutdown() {
    if (!initialized && program == 0) return;

    for (auto& entry : mesh_cache) {
        for (GPUBuffer& buffer : entry.second.surfaces) {
            release_buffer(buffer);
        }
        entry.second = MeshCache();
    }
    mesh_cache.clear();

    for (auto& entry : texture_cache) {
        if (entry.second.tex) glDeleteTextures(1, &entry.second.tex);
    }
    texture_cache.clear();

    if (white_texture) {
        glDeleteTextures(1, &white_texture);
        white_texture = 0;
    }

    if (program) {
        glDeleteProgram(program);
        program = 0;
    }
    initialized = false;
    current_texture = 0;
    current_texture_bound = false;
}

void GLRenderer::begin_frame(int p_width, int p_height, const Color& p_clear_color) {
    if (!initialized) return;

    glViewport(0, 0, p_width, p_height);
    glClearColor(p_clear_color.r, p_clear_color.g, p_clear_color.b, p_clear_color.a);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void GLRenderer::set_view_projection_matrix(const Matrix& p_view_projection) {
    view_projection = p_view_projection;
}

void GLRenderer::set_view_position(const Vector3& p_position) {
    view_position = p_position;
}

void GLRenderer::set_lights(const std::vector<LightInfo>& p_lights) {
    lights = p_lights;
    lights_applied = false; // re-apply on the next draw
}

void GLRenderer::bind_texture(const Image* p_image) {
    // Upload to a GL texture on demand (cached by image pointer + version).
    if (!p_image || p_image->is_empty()) {
        // Bind the 1x1 white texture so untextured surfaces sample (1,1,1) and
        // the albedo multiply is a no-op. The GL default texture (unit 0) samples
        // to black, so it cannot be used here.
        glBindTexture(GL_TEXTURE_2D, white_texture);
        current_texture = white_texture;
        current_texture_bound = true;
        return;
    }

    TextureCache& cache = texture_cache[p_image];
    // Upload (or re-upload) if the image version changed or no texture exists.
    if (cache.tex == 0 || cache.image_version != p_image->get_version()) {
        if (cache.tex) glDeleteTextures(1, &cache.tex);
        glGenTextures(1, &cache.tex);
        glBindTexture(GL_TEXTURE_2D, cache.tex);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA,
                     p_image->get_width(), p_image->get_height(), 0,
                     GL_RGBA, GL_UNSIGNED_BYTE, p_image->get_data());
        // Linear filtering + repeat wrapping (works for both 2.x and 3.x).
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        cache.image_version = p_image->get_version();
    }
    glBindTexture(GL_TEXTURE_2D, cache.tex); // bind to unit 0 (the default)
    current_texture = cache.tex;
    current_texture_bound = true;
}

// Upload the stored light array to the GL uniforms. Called lazily once per
// frame (after set_lights()) so we don't pay the cost when there are no lights
// or when no draw follows.
void GLRenderer::apply_light_uniforms() {
    if (!initialized) {
        return;
    }

    // Clamp to the shader's fixed array size.
    const int max_lights = 8;
    int count = static_cast<int>(lights.size());
    if (count > max_lights) count = max_lights;

    // Unused slots are left at zero color / type 0 / full cone, so they
    // contribute nothing to the shading.
    std::vector<float> dir(max_lights * 3, 0.0f);
    std::vector<float> pos(max_lights * 3, 0.0f);
    std::vector<float> color(max_lights * 3, 0.0f);
    std::vector<float> range(max_lights, 0.0f);
    std::vector<float> cos_angle(max_lights, 1.0f);
    std::vector<float> type(max_lights, 0.0f);

    for (int i = 0; i < count; ++i) {
        const LightInfo& li = lights[i];
        dir[i * 3 + 0] = li.direction.x;
        dir[i * 3 + 1] = li.direction.y;
        dir[i * 3 + 2] = li.direction.z;
        pos[i * 3 + 0] = li.position.x;
        pos[i * 3 + 1] = li.position.y;
        pos[i * 3 + 2] = li.position.z;
        color[i * 3 + 0] = li.color.r;
        color[i * 3 + 1] = li.color.g;
        color[i * 3 + 2] = li.color.b;
        range[i] = li.range;
        cos_angle[i] = li.cos_angle;
        type[i] = static_cast<float>(li.type);
    }

    glUniform3fv(loc_light_dir, max_lights, dir.data());
    glUniform3fv(loc_light_pos, max_lights, pos.data());
    glUniform3fv(loc_light_color, max_lights, color.data());
    glUniform1fv(loc_light_range, max_lights, range.data());
    glUniform1fv(loc_light_cos_angle, max_lights, cos_angle.data());
    glUniform1fv(loc_light_type, max_lights, type.data());
    glUniform1i(loc_light_count, count);

    lights_applied = true;
}

// The image behind a texture (null when the texture is not an ImageTexture or
// wraps an empty image).
static const Image* texture_image(const Texture* p_texture) {
    if (!p_texture) return nullptr;
    const ImageTexture* img_tex = dynamic_cast<const ImageTexture*>(p_texture);
    if (!img_tex || img_tex->get_image().is_null()) return nullptr;
    return img_tex->get_image().get_ptr();
}

void GLRenderer::draw_mesh(const Mesh* p_mesh, const Transform3D& p_world_transform,
                           const Material* p_fallback_material, const Texture* p_fallback_texture) {
    if (!initialized || !p_mesh) return;

    // The program must be bound before any glUniform call: on the first frame
    // of a session no program is bound yet, and setting uniforms on an unbound
    // (or stale) program is a no-op, so the lights would never reach the shader.
    glUseProgram(program);

    // Set the light uniforms once per frame (they only change between draws).
    // Doing it here (lazily) avoids a per-frame cost when no lights are set.
    // Note: the Viewport calls set_lights() once per frame; we apply them to the
    // uniforms on the first draw of that frame.
    if (lights_applied != true) {
        apply_light_uniforms();
        lights_applied = true;
    }

    MeshCache& cache = mesh_cache[p_mesh];
    ensure_uploaded(p_mesh, cache);
    const int surface_count = p_mesh->get_surface_count();
    if (surface_count == 0 || cache.surfaces.empty()) return; // empty mesh

    float model_data[16];
    Matrix::from_transform(p_world_transform).fill_gl_column_major(model_data);
    float vp_data[16];
    view_projection.fill_gl_column_major(vp_data);
    glUniformMatrix4fv(loc_model, 1, GL_FALSE, model_data);
    glUniformMatrix4fv(loc_view_proj, 1, GL_FALSE, vp_data);

    // Draw every surface. A surface with its own material (ArrayMesh) uses it -
    // including that material's albedo texture; otherwise the instance-level
    // fallbacks apply. This is what lets imported multi-material meshes render
    // each part with its own look while single-surface meshes keep working
    // through the MeshInstance slots alone.
    for (int i = 0; i < surface_count && i < static_cast<int>(cache.surfaces.size()); ++i) {
        const GPUBuffer& buffer = cache.surfaces[i];
        if (buffer.index_count == 0) continue;

        Ref<Material> surface_material = p_mesh->surface_get_material(i);
        const Material* material = !surface_material.is_null() ? surface_material.get_ptr()
                                                              : p_fallback_material;

        const Image* image = nullptr;
        if (material) {
            image = texture_image(material->get_albedo_texture().get_ptr());
        }
        if (!image) {
            image = texture_image(p_fallback_texture);
        }
        bind_texture(image); // null binds the 1x1 white texture

        bind_buffer(buffer);

        // Material parameters (fall back to the Material defaults when null).
        const Color albedo = material ? material->get_albedo() : Color(1.0f, 1.0f, 1.0f, 1.0f);
        const float metallic = material ? material->get_metallic() : 0.0f;
        const float roughness = material ? material->get_roughness() : 1.0f;
        const float specular = material ? material->get_metallic_specular() : 0.5f;
        const Color emissive = material ? material->get_emissive() : Color(0.0f, 0.0f, 0.0f, 1.0f);
        const bool vertex_lighting = material ? material->get_flag(Material::FLAG_USE_VERTEX_LIGHTING) : false;

        glUniform4f(loc_color, albedo.r, albedo.g, albedo.b, albedo.a);
        glUniform1f(loc_metallic, metallic);
        glUniform1f(loc_roughness, roughness);
        glUniform1f(loc_specular, specular);
        glUniform3f(loc_emissive, emissive.r, emissive.g, emissive.b);
        glUniform3f(loc_view_pos, view_position.x, view_position.y, view_position.z);
        glUniform1f(loc_vertex_lighting, vertex_lighting ? 1.0f : 0.0f);
        glDrawElements(GL_TRIANGLES, buffer.index_count, GL_UNSIGNED_INT, nullptr);
    }
}

void GLRenderer::ensure_uploaded(const Mesh* p_mesh, MeshCache& p_cache) {
    const int surface_count = p_mesh->get_surface_count();
    if (p_cache.surface_count == surface_count && p_cache.mesh_version == p_mesh->get_version()) {
        return; // still current
    }

    for (GPUBuffer& buffer : p_cache.surfaces) {
        release_buffer(buffer);
    }
    p_cache = MeshCache();
    p_cache.surface_count = surface_count;
    p_cache.mesh_version = p_mesh->get_version();
    p_cache.surfaces.resize(surface_count);

    for (int i = 0; i < surface_count; ++i) {
        GPUBuffer& buffer = p_cache.surfaces[i];

        const std::vector<Vector3>& vertices = p_mesh->get_surface_vertices(i);
        const std::vector<Vector3>& normals = p_mesh->get_surface_normals(i);
        const std::vector<Vector2>& uvs = p_mesh->get_surface_uvs(i);
        const std::vector<int>& indices = p_mesh->get_surface_indices(i);
        if (vertices.empty() || indices.empty()) {
            continue; // empty surface: no buffers, skipped at draw time
        }

        // Interleave position + normal + uv: 8 floats per vertex
        std::vector<float> data(vertices.size() * 8);
        for (size_t v = 0; v < vertices.size(); ++v) {
            const Vector3& pos = vertices[v];
            const Vector3& nrm = v < normals.size() ? normals[v] : Vector3(0, 1, 0);
            const Vector2& uv = v < uvs.size() ? uvs[v] : Vector2(0.5f, 0.5f);
            data[v * 8 + 0] = pos.x;
            data[v * 8 + 1] = pos.y;
            data[v * 8 + 2] = pos.z;
            data[v * 8 + 3] = nrm.x;
            data[v * 8 + 4] = nrm.y;
            data[v * 8 + 5] = nrm.z;
            data[v * 8 + 6] = uv.x;
            data[v * 8 + 7] = uv.y;
        }

        glGenBuffers(1, &buffer.vbo);
        glBindBuffer(GL_ARRAY_BUFFER, buffer.vbo);
        glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(data.size() * sizeof(float)), data.data(), GL_STATIC_DRAW);

        glGenBuffers(1, &buffer.ibo);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, buffer.ibo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, (GLsizeiptr)(indices.size() * sizeof(int)), indices.data(), GL_STATIC_DRAW);

        if (uses_vao()) {
            // Capture buffers + attrib setup into a VAO so per-draw cost is one bind.
            // In 3.x the enabled-attribute state belongs to the VAO, so enable inside it.
            glGenVertexArrays(1, &buffer.vao);
            glBindVertexArray(buffer.vao);
            glEnableVertexAttribArray(0);
            glEnableVertexAttribArray(1);
            glEnableVertexAttribArray(2);
            set_attrib_pointers();
            glBindVertexArray(0);
        }

        buffer.index_count = static_cast<int>(indices.size());
    }

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
}

void GLRenderer::release_buffer(GPUBuffer& p_buffer) {
    if (p_buffer.vbo) glDeleteBuffers(1, &p_buffer.vbo);
    if (p_buffer.ibo) glDeleteBuffers(1, &p_buffer.ibo);
    if (p_buffer.vao) glDeleteVertexArrays(1, &p_buffer.vao);
    p_buffer = GPUBuffer();
}

void GLRenderer::set_attrib_pointers() const {
    // The ARRAY buffer must already be bound (interleaved pos+normal+uv layout)
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), nullptr);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float),
                          reinterpret_cast<const void*>(3 * sizeof(float)));
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float),
                          reinterpret_cast<const void*>(6 * sizeof(float)));
}

} // namespace godot
