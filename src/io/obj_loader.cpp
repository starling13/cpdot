#include "godotpp/io/obj_loader.hpp"

#include "godotpp/scene/image.hpp"
#include "godotpp/scene/material.hpp"
#include "godotpp/scene/texture.hpp"

#include <cerrno>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <tuple>
#include <vector>

namespace godot {

namespace {

// ---------------------------------------------------------------------------
// Small parsing helpers
// ---------------------------------------------------------------------------

bool read_file(const String& p_path, std::string& r_out) {
    std::ifstream file(p_path.utf8(), std::ios::binary);
    if (!file.is_open()) return false;
    std::ostringstream buffer;
    buffer << file.rdbuf();
    r_out = buffer.str();
    return true;
}

// Directory part of a path ("a/b/c.obj" -> "a/b"); "." when there is none.
String dir_of(const String& p_path) {
    size_t pos = p_path.rfind('/');
    if (pos == std::string::npos) return ".";
    if (pos == 0) return "/";
    return p_path.substr(0, pos);
}

// Joins a directory and a file name; absolute names pass through unchanged.
String join_path(const String& p_dir, const String& p_name) {
    if (p_name.begins_with("/")) return p_name;
    if (p_dir == "." || p_dir.is_empty()) return p_name;
    return p_dir + "/" + p_name;
}

bool parse_float(const String& p_str, float& r_out) {
    const char* c = p_str.utf8();
    if (!c || !*c) return false;
    errno = 0;
    char* end = nullptr;
    double value = std::strtod(c, &end);
    if (errno == ERANGE || end == c || *end != '\0') return false;
    r_out = static_cast<float>(value);
    return true;
}

bool parse_int(const String& p_str, int& r_out) {
    const char* c = p_str.utf8();
    if (!c || !*c) return false;
    errno = 0;
    char* end = nullptr;
    long value = std::strtol(c, &end, 10);
    if (errno == ERANGE || end == c || *end != '\0') return false;
    r_out = static_cast<int>(value);
    return true;
}

// Whitespace-separated tokens of a line.
std::vector<String> tokenize(const String& p_line) {
    std::vector<String> tokens;
    size_t i = 0;
    while (i < p_line.length()) {
        while (i < p_line.length() && std::isspace(static_cast<unsigned char>(p_line[i]))) ++i;
        if (i >= p_line.length()) break;
        size_t start = i;
        while (i < p_line.length() && !std::isspace(static_cast<unsigned char>(p_line[i]))) ++i;
        tokens.push_back(p_line.substr(start, i - start));
    }
    return tokens;
}

// ---------------------------------------------------------------------------
// MTL side
// ---------------------------------------------------------------------------

struct MtlMaterial {
    Color kd{1.0f, 1.0f, 1.0f, 1.0f}; // diffuse -> albedo (white when absent)
    bool has_ks{false};
    Color ks;                          // specular -> metallic_specular strength
    bool has_ns{false};
    float ns{0.0f};                    // glossiness exponent -> roughness
    float d{1.0f};                     // dissolve -> albedo alpha
    String tex_path;                   // map_Kd image path (relative to the .obj)

    void reset() { *this = MtlMaterial(); }
};

// Parses an MTL file into name -> material data. Unknown directives are
// ignored, as is anything before the first newmtl.
bool parse_mtl(const String& p_path, std::map<String, MtlMaterial>& r_materials) {
    std::string raw;
    if (!read_file(p_path, raw)) return false;

    MtlMaterial* current = nullptr;
    size_t line_start = 0;
    const size_t n = raw.size();
    while (line_start <= n) {
        size_t line_end = raw.find('\n', line_start);
        if (line_end == std::string::npos) line_end = n;

        String line(raw.substr(line_start, line_end - line_start));
        if (!line.is_empty() && line[line.length() - 1] == '\r') {
            line.erase(line.length() - 1);
        }
        line_start = line_end + 1;

        std::vector<String> tokens = tokenize(line);
        if (tokens.empty()) continue; // blank line
        if (line.trimmed().begins_with("#")) continue; // comment

        const String& key = tokens[0];
        if (key == "newmtl") {
            String name = line.substr(line.find(key) + key.length()).trimmed();
            if (name.is_empty()) name = "unnamed";
            current = &r_materials[name];
            current->reset();
        } else if (!current) {
            continue; // directive before any newmtl: ignore
        } else if (key == "Ka" || key == "Kd" || key == "Ks") {
            float r = 0, g = 0, b = 0;
            if (tokens.size() < 4 || !parse_float(tokens[1], r) ||
                !parse_float(tokens[2], g) || !parse_float(tokens[3], b)) {
                continue;
            }
            Color color(r, g, b, 1.0f);
            if (key == "Kd") current->kd = color;
            else if (key == "Ks") { current->ks = color; current->has_ks = true; }
            // Ka is stored nowhere: this engine shades with a fixed ambient term.
        } else if (key == "Ns" && tokens.size() >= 2) {
            float value = 0;
            if (parse_float(tokens[1], value)) { current->ns = value; current->has_ns = true; }
        } else if ((key == "d" || key == "Tr") && tokens.size() >= 2) {
            float value = 0;
            if (parse_float(tokens[1], value)) {
                current->d = key == "d" ? value : 1.0f - value;
            }
        } else if (key == "map_Kd") {
            // The path may be preceded by option tokens ("-s 1 1", ...): take
            // the first argument that is not an option.
            for (size_t i = 1; i < tokens.size(); ++i) {
                if (!tokens[i].begins_with("-")) { current->tex_path = tokens[i]; break; }
            }
        }
    }
    return true;
}

// Builds the engine's Material from parsed MTL data (mapping documented in
// io/obj_loader.hpp). Loads the map_Kd image when present and enabled.
Ref<Material> build_material(const String& p_name, const MtlMaterial& p_mtl,
                             const ObjLoader::Options& p_options, const String& p_base_dir) {
    Ref<Material> material(new Material());
    material->set_resource_name(p_name);

    Color albedo = p_mtl.kd;
    albedo.a = p_mtl.d;
    material->set_albedo(albedo);

    if (p_mtl.has_ks) {
        float strength = std::max(p_mtl.ks.r, std::max(p_mtl.ks.g, p_mtl.ks.b));
        material->set_metallic_specular(strength);
    }
    if (p_mtl.has_ns) {
        float t = p_mtl.ns / 256.0f; // Blender-style glossiness exponent scale
        if (t < 0.0f) t = 0.0f;
        if (t > 1.0f) t = 1.0f;
        material->set_roughness(1.0f - t);
    }

    if (!p_mtl.tex_path.is_empty() && p_options.load_textures) {
        String path = join_path(p_base_dir, p_mtl.tex_path);
        Ref<Image> image(new Image());
        Error err = image->load_png(path);
        if (err == OK) {
            Ref<ImageTexture> texture(new ImageTexture());
            texture->create_from_image(image);
            material->set_albedo_texture(texture);
        } else {
            std::cerr << "[obj_loader] warning: could not load texture '" << path.utf8()
                      << "': " << error_string(err) << std::endl;
        }
    }
    return material;
}

// ---------------------------------------------------------------------------
// OBJ side
// ---------------------------------------------------------------------------

// Global vertex data of the file (v / vt / vn).
struct ObjData {
    std::vector<Vector3> positions;
    std::vector<Vector2> uvs;
    std::vector<Vector3> normals;
};

// Accumulates one surface (one material) while faces are parsed.
struct SurfaceBuilder {
    String material_name;
    // (position, uv, normal) triple -> expanded vertex index. Duplicating a
    // corner is what lets attributes vary along shared edges (Godot's
    // "index mode" requirement).
    std::map<std::tuple<int, int, int>, int> dedup;
    std::vector<Vector3> vertices;
    std::vector<Vector2> uvs;          // always full-size while building
    bool has_uv{false};
    std::vector<Vector3> normals;      // explicit normal or zero placeholder
    std::vector<bool> normal_explicit;
    std::vector<int> indices;          // flat triangle list (fan triangulated)

    void reset() { *this = SurfaceBuilder(); }

    int corner_index(const ObjData& p_data, int p_vi, int p_ti, int p_ni) {
        auto it = dedup.find(std::make_tuple(p_vi, p_ti, p_ni));
        if (it != dedup.end()) return it->second;
        int idx = static_cast<int>(vertices.size());
        vertices.push_back(p_data.positions[p_vi]);
        Vector2 uv = p_ti >= 0 ? p_data.uvs[p_ti] : Vector2(0.5f, 0.5f);
        // The Wavefront spec places (0,0) at the bottom-left of the texture
        // image, but this engine uploads image data as-is to GL (the image's
        // top row maps to v=0). Flip v so the texture lands in the right
        // place on the model.
        uv.y = 1.0f - uv.y;
        uvs.push_back(uv);
        has_uv = has_uv || (p_ti >= 0);
        normals.push_back(p_ni >= 0 ? p_data.normals[p_ni] : Vector3());
        normal_explicit.push_back(p_ni >= 0);
        dedup[std::make_tuple(p_vi, p_ti, p_ni)] = idx;
        return idx;
    }

    // Fills missing normals with the area-weighted average of adjacent face
    // normals (smooth shading from geometry).
    void compute_missing_normals() {
        std::vector<Vector3> accum(vertices.size(), Vector3());
        for (size_t t = 0; t + 2 < indices.size(); t += 3) {
            const Vector3& a = vertices[indices[t]];
            const Vector3& b = vertices[indices[t + 1]];
            const Vector3& c = vertices[indices[t + 2]];
            // Unnormalized cross: magnitude proportional to twice the area, so
            // large faces contribute proportionally more.
            Vector3 face_normal = (b - a).cross(c - a);
            for (int k = 0; k < 3; ++k) {
                int idx = indices[t + k];
                if (!normal_explicit[idx]) accum[idx] += face_normal;
            }
        }
        for (size_t i = 0; i < vertices.size(); ++i) {
            if (normal_explicit[i]) continue;
            Vector3 n = accum[i].normalized();
            if (n.length_squared() == 0.0f) n = Vector3(0, 1, 0); // degenerate corner
            normals[i] = n;
        }
    }
};

// Parses one face-corner token ("i", "i/j", "i//k" or "i/j/k") and resolves
// negative (end-relative) indices. Returns false on malformed input.
bool parse_face_corner(const String& p_token, const ObjData& p_data, int& r_vi, int& r_ti, int& r_ni) {
    std::vector<String> parts;
    size_t start = 0;
    while (start <= p_token.length()) {
        size_t slash = p_token.find('/', start);
        if (slash == std::string::npos) {
            parts.push_back(p_token.substr(start));
            break;
        }
        parts.push_back(p_token.substr(start, slash - start));
        start = slash + 1;
    }
    if (parts.size() > 3 || parts[0].is_empty()) return false;

    auto resolve = [](int p_raw, size_t p_count) -> int {
        // Positive: 1-based. Negative: relative to the end (-1 == last).
        return p_raw > 0 ? p_raw - 1 : static_cast<int>(p_count) + p_raw;
    };

    r_vi = -1; r_ti = -1; r_ni = -1;
    int raw = 0;
    if (!parse_int(parts[0], raw)) return false;
    r_vi = resolve(raw, p_data.positions.size());
    if (r_vi < 0 || static_cast<size_t>(r_vi) >= p_data.positions.size()) return false;

    if (parts.size() >= 2 && !parts[1].is_empty()) {
        if (!parse_int(parts[1], raw)) return false;
        r_ti = resolve(raw, p_data.uvs.size());
        if (r_ti < 0 || static_cast<size_t>(r_ti) >= p_data.uvs.size()) return false;
    }
    if (parts.size() == 3 && !parts[2].is_empty()) {
        if (!parse_int(parts[3 - 1], raw)) return false;
        r_ni = resolve(raw, p_data.normals.size());
        if (r_ni < 0 || static_cast<size_t>(r_ni) >= p_data.normals.size()) return false;
    }
    return true;
}

} // namespace

// ---------------------------------------------------------------------------
// ObjLoader::load
// ---------------------------------------------------------------------------

Error ObjLoader::load(const String& p_obj_path, Ref<ArrayMesh>& r_mesh, const Options& options) {
    std::string raw;
    if (!read_file(p_obj_path, raw)) {
        // A failed load must never leave stale geometry behind.
        if (!r_mesh.is_null()) r_mesh->clear_surfaces();
        return ERR_FILE_NOT_FOUND;
    }

    Ref<ArrayMesh> mesh = r_mesh.is_null() ? Ref<ArrayMesh>(new ArrayMesh()) : r_mesh;
    mesh->clear_surfaces();

    String base_dir = options.base_dir.is_empty() ? dir_of(p_obj_path) : options.base_dir;

    ObjData data;
    std::map<String, MtlMaterial> mtl_materials;
    bool mtl_loaded{false};
    std::vector<String> mtllib_paths;

    SurfaceBuilder builder; // faces before any usemtl land in the "" material

    auto load_mtls = [&]() {
        if (mtl_loaded) return;
        mtl_loaded = true;
        for (const String& name : mtllib_paths) {
            String path = join_path(base_dir, name);
            if (!parse_mtl(path, mtl_materials)) {
                std::cerr << "[obj_loader] warning: could not open MTL file '" << path.utf8()
                          << "'; using default materials" << std::endl;
            }
        }
    };

    // Finalizes the current surface (if it has geometry) into the mesh.
    auto finalize_surface = [&]() -> Error {
        if (builder.indices.empty()) {
            builder.reset();
            return OK;
        }

        builder.compute_missing_normals();
        ArrayMesh::SurfaceArrays arrays;
        arrays.vertices = std::move(builder.vertices);
        arrays.normals = std::move(builder.normals);
        arrays.uvs = builder.has_uv ? std::move(builder.uvs) : std::vector<Vector2>();
        arrays.indices = std::move(builder.indices);

        Error err = mesh->add_surface_from_arrays(ArrayMesh::PRIMITIVE_TRIANGLES, arrays);
        if (err != OK) return err;

        int surf_idx = mesh->get_surface_count() - 1;
        mesh->surface_set_name(surf_idx, builder.material_name);

        load_mtls();
        Ref<Material> material;
        auto it = mtl_materials.find(builder.material_name);
        if (options.load_materials && it != mtl_materials.end()) {
            material = build_material(builder.material_name, it->second, options, base_dir);
        } else {
            material = Ref<Material>(new Material()); // default white
            material->set_resource_name(builder.material_name.is_empty() ? "default" : builder.material_name);
        }
        mesh->surface_set_material(surf_idx, material);

        builder.reset();
        return OK;
    };

    size_t line_start = 0;
    const size_t n = raw.size();
    Error result = OK;
    while (line_start <= n && result == OK) {
        size_t line_end = raw.find('\n', line_start);
        if (line_end == std::string::npos) line_end = n;

        String line(raw.substr(line_start, line_end - line_start));
        if (!line.is_empty() && line[line.length() - 1] == '\r') {
            line.erase(line.length() - 1);
        }
        line_start = line_end + 1;

        std::vector<String> tokens = tokenize(line);
        if (tokens.empty()) continue; // blank or comment-only lines
        const String& key = tokens[0];

        if (key == "v") {
            float x = 0, y = 0, z = 0;
            if (tokens.size() < 4 || !parse_float(tokens[1], x) ||
                !parse_float(tokens[2], y) || !parse_float(tokens[3], z)) {
                result = ERR_INVALID_DATA; // a 'v' line must carry three numbers
                break;
            }
            data.positions.push_back(Vector3(x, y, z)); // an optional w is ignored
        } else if (key == "vn") {
            float x = 0, y = 0, z = 0;
            if (tokens.size() < 4 || !parse_float(tokens[1], x) ||
                !parse_float(tokens[2], y) || !parse_float(tokens[3], z)) {
                result = ERR_INVALID_DATA;
                break;
            }
            data.normals.push_back(Vector3(x, y, z));
        } else if (key == "vt") {
            float u = 0.0f, v = 0.0f; // v defaults to 0 per the spec
            if (tokens.size() < 2 || !parse_float(tokens[1], u)) {
                result = ERR_INVALID_DATA;
                break;
            }
            if (tokens.size() >= 3) parse_float(tokens[2], v);
            data.uvs.push_back(Vector2(u, v));
        } else if (key == "f") {
            std::vector<int> corners;
            for (size_t i = 1; i < tokens.size(); ++i) {
                int vi = -1, ti = -1, ni = -1;
                if (!parse_face_corner(tokens[i], data, vi, ti, ni)) {
                    result = ERR_INVALID_DATA; // malformed corner or out-of-range reference
                    break;
                }
                corners.push_back(builder.corner_index(data, vi, ti, ni));
            }
            if (result != OK) break;
            if (corners.size() < 3) continue; // degenerate face: skip

            // Fan triangulation preserves the file's winding order.
            for (size_t i = 1; i + 1 < corners.size(); ++i) {
                builder.indices.push_back(corners[0]);
                builder.indices.push_back(corners[i]);
                builder.indices.push_back(corners[i + 1]);
            }
        } else if (key == "mtllib") {
            for (size_t i = 1; i < tokens.size(); ++i) mtllib_paths.push_back(tokens[i]);
        } else if (key == "usemtl") {
            String name = line.substr(line.find(key) + key.length()).trimmed();
            if (name != builder.material_name) {
                result = finalize_surface();
                if (result != OK) break;
                builder.material_name = name;
            }
        } else if (key == "o" || key == "g") {
            // Object/group names: recorded nowhere - surfaces split on usemtl
            // only, matching how Godot imports multi-material OBJ files.
        } else if (key == "s") {
            // Smoothing groups are ignored; normals come from vn or geometry.
        }
        // Anything else is silently skipped.
    }

    if (result == OK) {
        result = finalize_surface();
    }

    if (result != OK) {
        mesh->clear_surfaces();
        return result;
    }

    // Name the resource after the file ("model.obj" -> "model").
    String file_name = p_obj_path;
    size_t slash = file_name.rfind('/');
    if (slash != std::string::npos) file_name = file_name.substr(slash + 1);
    size_t dot = file_name.rfind('.');
    if (dot != std::string::npos) file_name = file_name.substr(0, dot);
    mesh->set_resource_name(file_name);

    r_mesh = mesh;
    return OK;
}

} // namespace godot
