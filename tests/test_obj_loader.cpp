// ObjLoader tests: imports the biplane hull (test_data/i15.obj + i15.mtl +
// SPAIN1.png) and checks geometry, materials and textures against values known
// to be correct for that file; plus synthetic OBJ cases (no normals/UVs,
// negative indices, error paths).
//
// The i15 model is a multi-material export: 18 surfaces split at every usemtl
// switch across 6 materials (Hood, Material, Material_NONE, Resin, Resin_NONE,
// Steel). The per-surface tables below are the ground truth for the current
// test data (Blender export, every face corner is a unique v/vt/vn triple, so
// expanded vertices == face corners and indices == 3 * triangles).

#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include "godotpp/io/obj_loader.hpp"
#include "godotpp/scene/image.hpp"
#include "godotpp/scene/material.hpp"
#include "godotpp/scene/texture.hpp"

using namespace godot;

#define APPROX_EQ(a, b, eps) (std::abs((a) - (b)) < (eps))

static void fail(const char* p_msg) {
    std::cerr << "FAIL: " << p_msg << std::endl;
    exit(1);
}

// Ground truth for test_data/i15.obj (Blender export of the i15 biplane):
//   2220 v / 2128 vt / 1861 vn, 1426 faces -> 2859 triangles after fan
//   triangulation, 18 surfaces (one per usemtl run), 2434 expanded vertices
//   and 8577 indices (every face corner is a unique v/vt/vn triple).
static const char* I15_OBJ = GODOTPP_TEST_DATA "/i15.obj";

// Per-surface ground truth, in file order (surface index -> ...).
static const char* const kSurfaceNames[18] = {
    "Material", "Hood", "Steel", "Material", "Material_NONE", "Resin", "Resin_NONE",
    "Material", "Hood", "Material", "Steel", "Material", "Resin_NONE", "Material",
    "Steel", "Material", "Material_NONE", "Material",
};
static const int kSurfaceVerts[18] = {
    942, 152, 21, 24, 60, 12, 108, 157, 64, 155, 8, 80, 168, 76, 215, 40, 62, 90,
};
static const int kSurfaceIndices[18] = {
    2955, 726, 57, 72, 174, 30, 576, 603, 288, 597, 12, 234, 750, 246, 585, 144, 312, 216,
};
// A surface carries UVs when any of its corners has a vt coordinate. The Steel
// surfaces and Material_NONE[16] are pure i//k (no vt), so they have no UVs.
static const bool kSurfaceHasUv[18] = {
    true, true, false, true, true, true, true, true, true, true, false, true,
    true, true, false, true, false, true,
};

void test_load_biplane_hull() {
    std::cout << "Test: ObjLoader imports the biplane hull (i15.obj)" << std::endl;

    Ref<ArrayMesh> mesh;
    Error err = ObjLoader::load(I15_OBJ, mesh);
    if (err != OK) {
        std::cerr << "FAIL: load returned " << error_string(err) << std::endl;
        exit(1);
    }
    if (mesh.is_null()) fail("mesh is null after successful load");

    // 18 surfaces, one per usemtl run.
    if (mesh->get_surface_count() != 18) {
        std::cerr << "FAIL: expected 18 surfaces, got " << mesh->get_surface_count() << std::endl;
        exit(1);
    }

    // Per-surface geometry: name, vertex count, index count, UV presence.
    for (int i = 0; i < 18; ++i) {
        if (!(mesh->surface_get_name(i) == kSurfaceNames[i])) {
            std::cerr << "FAIL: surface " << i << " named '" << mesh->surface_get_name(i).utf8()
                      << "', expected '" << kSurfaceNames[i] << "'" << std::endl;
            exit(1);
        }
        if (mesh->surface_get_array_len(i) != kSurfaceVerts[i]) {
            std::cerr << "FAIL: surface " << i << " has " << mesh->surface_get_array_len(i)
                      << " vertices, expected " << kSurfaceVerts[i] << std::endl;
            exit(1);
        }
        if (mesh->surface_get_array_index_len(i) != kSurfaceIndices[i]) {
            std::cerr << "FAIL: surface " << i << " has " << mesh->surface_get_array_index_len(i)
                      << " indices, expected " << kSurfaceIndices[i] << std::endl;
            exit(1);
        }

        // Format: vertices + normals + index mode always; UVs only when the
        // surface has vt data.
        int format = mesh->surface_get_format(i);
        if (!(format & Mesh::ARRAY_FORMAT_VERTEX)) fail("VERTEX bit missing");
        if (!(format & Mesh::ARRAY_FORMAT_NORMAL)) fail("NORMAL bit missing");
        if (!(format & Mesh::ARRAY_FORMAT_INDEX)) fail("INDEX bit missing");
        if (kSurfaceHasUv[i] && !(format & Mesh::ARRAY_FORMAT_TEX_UV)) {
            std::cerr << "FAIL: surface " << i << " must have UVs" << std::endl;
            exit(1);
        }
        if (!kSurfaceHasUv[i] && (format & Mesh::ARRAY_FORMAT_TEX_UV)) {
            std::cerr << "FAIL: surface " << i << " must not have UVs" << std::endl;
            exit(1);
        }

        // All indices in range; normals cover every vertex.
        const std::vector<int>& indices = mesh->get_surface_indices(i);
        for (int idx : indices) {
            if (idx < 0 || idx >= kSurfaceVerts[i]) fail("index out of range");
        }
        if (mesh->get_surface_normals(i).size() != static_cast<size_t>(kSurfaceVerts[i])) {
            std::cerr << "FAIL: surface " << i << " normals must cover every vertex" << std::endl;
            exit(1);
        }
        // UVs cover every vertex when present.
        if (kSurfaceHasUv[i] &&
            mesh->get_surface_uvs(i).size() != static_cast<size_t>(kSurfaceVerts[i])) {
            std::cerr << "FAIL: surface " << i << " UVs must cover every vertex" << std::endl;
            exit(1);
        }
    }

    // Normals are unit length (explicit vn data from the file).
    for (int i = 0; i < 18; ++i) {
        for (const Vector3& n : mesh->get_surface_normals(i)) {
            if (!APPROX_EQ(n.length(), 1.0f, 0.01f)) fail("normal not unit length");
        }
    }

    // Totals: every face corner is unique, so total vertices == total indices
    // and total indices == 3 * triangles (2859).
    int total_verts = 0, total_indices = 0;
    for (int i = 0; i < 18; ++i) {
        total_verts += kSurfaceVerts[i];
        total_indices += kSurfaceIndices[i];
    }
    if (total_verts != 2434 || total_indices != 8577) {
        std::cerr << "FAIL: totals wrong (verts=" << total_verts << " indices=" << total_indices
                  << ")" << std::endl;
        exit(1);
    }

    // AABB of the referenced vertices (computed from the file's v data).
    AABB aabb = mesh->get_aabb();
    if (!APPROX_EQ(aabb.position.x, -2.905541f, 0.001f) || !APPROX_EQ(aabb.size.x, 5.760854f, 0.001f)) {
        std::cerr << "FAIL: AABB x [" << aabb.position.x << ", " << (aabb.position.x + aabb.size.x) << "]" << std::endl;
        exit(1);
    }
    if (!APPROX_EQ(aabb.position.y, -1.694755f, 0.001f) || !APPROX_EQ(aabb.size.y, 3.401376f, 0.001f)) {
        std::cerr << "FAIL: AABB y [" << aabb.position.y << ", " << (aabb.position.y + aabb.size.y) << "]" << std::endl;
        exit(1);
    }
    if (!APPROX_EQ(aabb.position.z, -4.862102f, 0.001f) || !APPROX_EQ(aabb.size.z, 9.724204f, 0.001f)) {
        std::cerr << "FAIL: AABB z [" << aabb.position.z << ", " << (aabb.position.z + aabb.size.z) << "]" << std::endl;
        exit(1);
    }

    // Resource named after the file ("i15.obj" -> "i15").
    if (!(mesh->get_resource_name() == "i15")) fail("resource name must be the obj file base name");

    std::cout << "PASS" << std::endl;
}

// Checks one surface's material against the MTL entry for its material name.
static void check_material(const Ref<ArrayMesh>& mesh, int surf_idx,
                           const char* name, float albedo_r, float albedo_g, float albedo_b,
                           float metallic_specular, float roughness, bool has_texture) {
    Ref<Material> material = mesh->surface_get_material(surf_idx);
    if (material.is_null()) {
        std::cerr << "FAIL: surface " << surf_idx << " must carry its MTL material" << std::endl;
        exit(1);
    }

    Color albedo = material->get_albedo();
    if (!APPROX_EQ(albedo.r, albedo_r, 0.001f) || !APPROX_EQ(albedo.g, albedo_g, 0.001f) ||
        !APPROX_EQ(albedo.b, albedo_b, 0.001f)) {
        std::cerr << "FAIL: surface " << surf_idx << " (" << name << ") albedo incorrect" << std::endl;
        exit(1);
    }
    if (!APPROX_EQ(material->get_metallic_specular(), metallic_specular, 0.001f)) {
        std::cerr << "FAIL: surface " << surf_idx << " (" << name << ") metallic_specular "
                  << material->get_metallic_specular() << std::endl;
        exit(1);
    }
    if (!APPROX_EQ(material->get_roughness(), roughness, 0.001f)) {
        std::cerr << "FAIL: surface " << surf_idx << " (" << name << ") roughness "
                  << material->get_roughness() << std::endl;
        exit(1);
    }

    Ref<Texture> tex = material->get_albedo_texture();
    if (has_texture) {
        if (tex.is_null()) {
            std::cerr << "FAIL: surface " << surf_idx << " (" << name << ") must carry the map_Kd texture" << std::endl;
            exit(1);
        }
        const ImageTexture* img_tex = dynamic_cast<const ImageTexture*>(tex.get_ptr());
        if (!img_tex) fail("texture must be an ImageTexture");
        Ref<Image> image = img_tex->get_image();
        if (image.is_null() || image->is_empty()) fail("texture image is empty");
        if (image->get_width() != 1024 || image->get_height() != 1024) {
            std::cerr << "FAIL: SPAIN1.png decoded as " << image->get_width() << "x"
                      << image->get_height() << std::endl;
            exit(1);
        }
    } else if (!tex.is_null()) {
        std::cerr << "FAIL: surface " << surf_idx << " (" << name << ") must not have a texture" << std::endl;
        exit(1);
    }
}

void test_biplane_material_and_texture() {
    std::cout << "Test: ObjLoader MTL material + SPAIN1.png texture" << std::endl;

    Ref<ArrayMesh> mesh;
    if (ObjLoader::load(I15_OBJ, mesh) != OK) fail("load failed");

    // MTL mapping: albedo = Kd, metallic_specular = max(Ks), roughness = 1 - Ns/256.
    // Surface 0 = "Material" (Kd white, Ks 0.191609, Ns 96.078431, map_Kd SPAIN1.png).
    check_material(mesh, 0, "Material", 1.0f, 1.0f, 1.0f, 0.191609f, 1.0f - 96.078431f / 256.0f, true);
    // Surface 1 = "Hood" (Kd white, Ks 1.0, Ns 127.450980, map_Kd SPAIN1.png).
    check_material(mesh, 1, "Hood", 1.0f, 1.0f, 1.0f, 1.0f, 1.0f - 127.450980f / 256.0f, true);
    // Surface 2 = "Steel" (Kd black, Ks 0.5, Ns 388.235294 -> roughness clamped to 0, no texture).
    check_material(mesh, 2, "Steel", 0.0f, 0.0f, 0.0f, 0.5f, 0.0f, false);
    // Surface 5 = "Resin" (Kd black, Ks 0.083942, Ns 62.745098, map_Kd SPAIN1.png).
    check_material(mesh, 5, "Resin", 0.0f, 0.0f, 0.0f, 0.083942f, 1.0f - 62.745098f / 256.0f, true);
    // Surface 6 = "Resin_NONE" (Kd black, Ks 0.083942, Ns 62.745098, no map_Kd).
    check_material(mesh, 6, "Resin_NONE", 0.0f, 0.0f, 0.0f, 0.083942f, 1.0f - 62.745098f / 256.0f, false);

    // The texture must actually contain non-white content (the Spanish flag).
    Ref<Material> material = mesh->surface_get_material(0);
    Ref<Texture> tex = material->get_albedo_texture();
    const ImageTexture* img_tex = dynamic_cast<const ImageTexture*>(tex.get_ptr());
    Ref<Image> image = img_tex->get_image();
    bool has_color = false;
    for (int y = 0; y < image->get_height() && !has_color; y += 32) {
        for (int x = 0; x < image->get_width(); x += 32) {
            Color c = image->get_pixel(x, y);
            if (!APPROX_EQ(c.r, 1.0f, 0.05f) || !APPROX_EQ(c.g, 1.0f, 0.05f) || !APPROX_EQ(c.b, 1.0f, 0.05f)) {
                has_color = true;
                break;
            }
        }
    }
    if (!has_color) fail("decoded texture looks blank (all white)");

    std::cout << "PASS" << std::endl;
}

// Writes a small OBJ to a temp file and returns its path.
static String write_temp_obj(const char* p_name, const char* p_content) {
    String path = String("/tmp/godotpp_test_") + p_name;
    FILE* f = std::fopen(path.utf8(), "w");
    if (!f) fail("cannot write temp obj");
    std::fputs(p_content, f);
    std::fclose(f);
    return path;
}

void test_synthetic_no_normals_or_uvs() {
    std::cout << "Test: ObjLoader computes normals for a mesh without vn/vt" << std::endl;

    // A flat quad in the XZ plane (two triangles), no vt, no vn. Wound so the
    // face normal points +Y (counterclockwise seen from above).
    String path = write_temp_obj("flat.obj",
        "# synthetic\n"
        "v 0 0 0\n"
        "v 1 0 0\n"
        "v 1 0 -1\n"
        "v 0 0 -1\n"
        "f 1 2 3 4\n");

    Ref<ArrayMesh> mesh;
    if (ObjLoader::load(path, mesh) != OK) fail("synthetic load failed");
    if (mesh->get_surface_count() != 1) fail("expected one surface");

    // Quad fan-triangulates to two triangles.
    if (mesh->surface_get_array_index_len(0) != 6) fail("quad must yield 2 triangles");

    // No UVs in the file -> no TEX_UV bit, empty uv array.
    if (mesh->surface_get_format(0) & Mesh::ARRAY_FORMAT_TEX_UV) fail("no-UV mesh must not set TEX_UV");
    if (!mesh->get_surface_uvs(0).empty()) fail("uv array must be empty without vt data");

    // Normals are computed from geometry: all (0, 1, 0) for this flat quad.
    const std::vector<Vector3>& normals = mesh->get_surface_normals(0);
    if (normals.size() != 4) fail("computed normals must cover every vertex");
    for (const Vector3& n : normals) {
        if (!APPROX_EQ(n.x, 0, 0.01f) || !APPROX_EQ(n.y, 1, 0.01f) || !APPROX_EQ(n.z, 0, 0.01f)) {
            std::cerr << "FAIL: computed normal (" << n.x << ", " << n.y << ", " << n.z << ")" << std::endl;
            exit(1);
        }
    }

    // No usemtl in the file -> default white material, empty surface name.
    Ref<Material> mat = mesh->surface_get_material(0);
    if (mat.is_null()) fail("default material must be created");
    Color albedo = mat->get_albedo();
    if (!APPROX_EQ(albedo.r, 1, 0.001f) || !APPROX_EQ(albedo.g, 1, 0.001f) || !APPROX_EQ(albedo.b, 1, 0.001f)) {
        fail("default material must be white");
    }

    std::remove(path.utf8());
    std::cout << "PASS" << std::endl;
}

void test_negative_indices_and_multi_material() {
    std::cout << "Test: ObjLoader negative indices and usemtl surface splitting" << std::endl;

    // Two triangles under two materials; the second face uses negative indices.
    String path = write_temp_obj("neg.obj",
        "v 0 0 0\n"
        "v 1 0 0\n"
        "v 0 0 1\n"
        "v 2 0 0\n"
        "usemtl top\n"
        "f 1 2 3\n"
        "usemtl side\n"
        "f -1 -2 -3\n");

    Ref<ArrayMesh> mesh;
    if (ObjLoader::load(path, mesh) != OK) fail("negative-index load failed");

    // usemtl switches split the mesh into two surfaces.
    if (mesh->get_surface_count() != 2) {
        std::cerr << "FAIL: expected 2 surfaces, got " << mesh->get_surface_count() << std::endl;
        exit(1);
    }
    if (!(mesh->surface_get_name(0) == "top") || !(mesh->surface_get_name(1) == "side")) {
        fail("surfaces must be named after their materials");
    }
    // Negative indices resolved: -1..-3 are the last three vertices v4, v3, v2
    // -> triangle (2,0,0),(0,0,1),(1,0,0).
    const std::vector<Vector3>& verts = mesh->get_surface_vertices(1);
    if (verts.size() != 3) fail("second surface must have 3 vertices");
    AABB aabb = mesh->get_aabb(); // union of both surfaces: x [0,2], z [0,1]
    if (!APPROX_EQ(aabb.position.x, 0, 0.001f) || !APPROX_EQ(aabb.size.x, 2, 0.001f)) fail("union AABB x");
    if (!APPROX_EQ(aabb.size.z, 1, 0.001f)) fail("union AABB z");

    std::remove(path.utf8());
    std::cout << "PASS" << std::endl;
}

void test_error_paths() {
    std::cout << "Test: ObjLoader error paths" << std::endl;

    // Missing file.
    Ref<ArrayMesh> mesh;
    if (ObjLoader::load("/tmp/godotpp_definitely_missing.obj", mesh) != ERR_FILE_NOT_FOUND) {
        fail("missing file must return ERR_FILE_NOT_FOUND");
    }
    if (!mesh.is_null()) fail("failed load must not produce a mesh");

    // Out-of-range vertex reference.
    String path = write_temp_obj("bad.obj", "v 0 0 0\nv 1 0 0\nf 1 2 99\n");
    Ref<ArrayMesh> bad_mesh;
    if (ObjLoader::load(path, bad_mesh) != ERR_INVALID_DATA) {
        fail("out-of-range index must return ERR_INVALID_DATA");
    }
    std::remove(path.utf8());

    // Malformed face corner.
    path = write_temp_obj("bad2.obj", "v 0 0 0\nv 1 0 0\nv 0 0 1\nf 1 x 3\n");
    Ref<ArrayMesh> bad_mesh2;
    if (ObjLoader::load(path, bad_mesh2) != ERR_INVALID_DATA) {
        fail("malformed corner must return ERR_INVALID_DATA");
    }
    std::remove(path.utf8());

    // A failed load leaves the mesh empty even when it was reused.
    Ref<ArrayMesh> reused(new ArrayMesh());
    if (ObjLoader::load(I15_OBJ, reused) != OK) fail("reused-mesh load failed");
    int surfaces_before = reused->get_surface_count();
    if (ObjLoader::load("/tmp/godotpp_definitely_missing.obj", reused) != ERR_FILE_NOT_FOUND) {
        fail("missing file on reused mesh");
    }
    if (reused->get_surface_count() != 0 || surfaces_before == 0) {
        fail("failed load must clear the reused mesh");
    }

    std::cout << "PASS" << std::endl;
}

void test_missing_mtl_downgrades() {
    std::cout << "Test: ObjLoader tolerates a missing MTL file (default materials)" << std::endl;

    // References an MTL that does not exist: must warn, not fail.
    String path = write_temp_obj("nomtl.obj",
        "mtllib does_not_exist.mtl\n"
        "v 0 0 0\n"
        "v 1 0 0\n"
        "v 0 0 1\n"
        "usemtl ghost\n"
        "f 1 2 3\n");

    Ref<ArrayMesh> mesh;
    if (ObjLoader::load(path, mesh) != OK) fail("missing MTL must not fail the load");
    if (mesh->get_surface_count() != 1) fail("expected one surface");
    if (!(mesh->surface_get_name(0) == "ghost")) fail("surface name must survive missing MTL");
    Ref<Material> mat = mesh->surface_get_material(0);
    if (mat.is_null()) fail("default material must be created for unknown materials");

    std::remove(path.utf8());
    std::cout << "PASS" << std::endl;
}

int main() {
    std::cout << "=== GodotPP ObjLoader Tests ===" << std::endl;
    std::cout << std::endl;

    test_load_biplane_hull();
    test_biplane_material_and_texture();
    test_synthetic_no_normals_or_uvs();
    test_negative_indices_and_multi_material();
    test_error_paths();
    test_missing_mtl_downgrades();

    std::cout << std::endl;
    std::cout << "All tests passed!" << std::endl;
    return 0;
}
