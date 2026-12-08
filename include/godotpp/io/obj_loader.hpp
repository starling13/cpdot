#ifndef GODOTPP_IO_OBJ_LOADER_HPP
#define GODOTPP_IO_OBJ_LOADER_HPP

#include "godotpp/core/error.hpp"
#include "godotpp/containers/string.hpp"
#include "godotpp/scene/array_mesh.hpp"

namespace godot {

// ObjLoader - runtime importer for Wavefront .obj / .mtl files (see
// https://en.wikipedia.org/wiki/Wavefront_.obj_file). Godot performs this
// conversion in its editor import pipeline; here it is a plain runtime loader
// that produces an ArrayMesh ready to be attached to a MeshInstance.
//
// Supported OBJ directives: v, vn, vt, f (all corner forms i, i/j, i//k and
// i/j/k, negative indices, polygon faces fan-triangulated), mtllib, usemtl,
// o/g (recorded but not used to split surfaces) and s (ignored). Surfaces are
// split at every usemtl switch - one surface per material, Godot-style.
//
// MTL directives: newmtl, Ka, Kd, Ks, Ns, d/Tr, map_Kd; everything else is
// ignored. The mapping onto this engine's simplified StandardMaterial3D is:
//   albedo            = Kd (white when absent)
//   metallic_specular = max(Ks.r, Ks.g, Ks.b) (the Material default 0.5 when absent)
//   roughness         = 1 - clamp(Ns / 256, 0, 1) (the Material default 1.0 when absent)
//   albedo alpha      = d (dissolve; Tr is converted as d = 1 - Tr)
//   albedo_texture    = map_Kd image (PNG only in this port)
//
// Normals: explicit vn values are used verbatim; corners without a normal get
// the area-weighted average of their adjacent face normals, and meshes with no
// vn data at all are smooth-shaded from geometry. UVs: when any corner carries
// a vt coordinate every vertex gets one (missing entries filled with 0.5).
class ObjLoader {
public:
    struct Options {
        // Directory used to resolve mtllib and map_Kd paths. Empty = the
        // directory containing the .obj file (the usual case).
        String base_dir;
        // Parse .mtl files into per-surface materials (default true). When
        // false, every surface gets a default white material.
        bool load_materials;
        // Decode map_Kd images into ImageTextures (default true). Requires
        // load_materials to have any effect.
        bool load_textures;

        Options() : load_materials(true), load_textures(true) {}
    };

    // Loads p_obj_path into r_mesh, which is cleared first and left empty on
    // failure. Returns OK on success; ERR_FILE_NOT_FOUND when the .obj file
    // cannot be opened (a missing referenced .mtl or texture only downgrades
    // to default materials / untextured surfaces with a warning);
    // ERR_INVALID_DATA for malformed faces or out-of-range vertex references.
    static Error load(const String& p_obj_path, Ref<ArrayMesh>& r_mesh, const Options& options = Options());

private:
    ObjLoader() = delete;
};

} // namespace godot

#endif // GODOTPP_IO_OBJ_LOADER_HPP
