// ObjLoader tests: imports the biplane hull (test_data/i15.obj + i15.mtl +
// SPAIN1.png) and checks geometry, materials and textures against values known
// to be correct for that file; plus synthetic OBJ cases (no normals/UVs,
// negative indices, error paths).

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

// Ground truth for test_data/i15.obj (Blender export of the i15 biplane hull):
//   794 v / 678 vn / 912 vt, 482 faces -> 953 triangles after fan triangulation
//   every face corner is a unique v/vt/vn triple -> 912 expanded vertices
//   single material "Material": Kd (1,1,1), Ks 0.191609, Ns 96.078431, map_Kd SPAIN1.png
static const char* I15_OBJ = GODOTPP_TEST_DATA "/i15.obj";

void test_load_biplane_hull() {
    std::cout << "Test: ObjLoader imports the biplane hull (i15.obj)" << std::endl;

    Ref<ArrayMesh> mesh;
    Error err = ObjLoader::load(I15_OBJ, mesh);
    if (err != OK) {
        std::cerr << "FAIL: load returned " << error_string(err) << std::endl;
        exit(1);
    }
    if (mesh.is_null()) fail("mesh is null after successful load");

    // One usemtl switch in the file -> exactly one surface, named after the material.
    if (mesh->get_surface_count() != 1) {
        std::cerr << "FAIL: expected 1 surface, got " << mesh->get_surface_count() << std::endl;
        exit(1);
    }
    if (!(mesh->surface_get_name(0) == "Material")) fail("surface must be named after the MTL material");

    // Geometry: every face corner is unique, so expanded vertices == 912 and
    // indices == 953 triangles * 3.
    if (mesh->surface_get_array_len(0) != 912) {
        std::cerr << "FAIL: expected 912 vertices, got " << mesh->surface_get_array_len(0) << std::endl;
        exit(1);
    }
    if (mesh->surface_get_array_index_len(0) != 2859) {
        std::cerr << "FAIL: expected 2859 indices, got " << mesh->surface_get_array_index_len(0) << std::endl;
        exit(1);
    }

    // Format: vertices + normals (vn present) + UVs (vt present) + index mode.
    int format = mesh->surface_get_format(0);
    if (!(format & Mesh::ARRAY_FORMAT_VERTEX)) fail("VERTEX bit missing");
    if (!(format & Mesh::ARRAY_FORMAT_NORMAL)) fail("NORMAL bit missing");
    if (!(format & Mesh::ARRAY_FORMAT_TEX_UV)) fail("TEX_UV bit missing");
    if (!(format & Mesh::ARRAY_FORMAT_INDEX)) fail("INDEX bit missing");

    // All indices in range; every vertex has a normal and a UV.
    const std::vector<int>& indices = mesh->get_surface_indices(0);
    for (int idx : indices) {
        if (idx < 0 || idx >= 912) fail("index out of range");
    }
    if (mesh->get_surface_normals(0).size() != 912) fail("normals must cover every vertex");
    if (mesh->get_surface_uvs(0).size() != 912) fail("UVs must cover every vertex");

    // Normals are unit length (explicit vn data from the file).
    for (const Vector3& n : mesh->get_surface_normals(0)) {
        if (!APPROX_EQ(n.length(), 1.0f, 0.01f)) fail("normal not unit length");
    }

    // AABB of the referenced vertices (computed from the file's v/f data).
    AABB aabb = mesh->get_aabb();
    if (!APPROX_EQ(aabb.position.x, -2.463013f, 0.001f) || !APPROX_EQ(aabb.size.x, 4.644143f, 0.001f)) {
        std::cerr << "FAIL: AABB x [" << aabb.position.x << ", " << (aabb.position.x + aabb.size.x) << "]" << std::endl;
        exit(1);
    }
    if (!APPROX_EQ(aabb.position.y, -0.537693f, 0.001f) || !APPROX_EQ(aabb.size.y, 2.179242f, 0.001f)) {
        std::cerr << "FAIL: AABB y [" << aabb.position.y << ", " << (aabb.position.y + aabb.size.y) << "]" << std::endl;
        exit(1);
    }
    if (!APPROX_EQ(aabb.position.z, -1.729383f, 0.001f) || !APPROX_EQ(aabb.size.z, 3.458767f, 0.001f)) {
        std::cerr << "FAIL: AABB z [" << aabb.position.z << ", " << (aabb.position.z + aabb.size.z) << "]" << std::endl;
        exit(1);
    }

    // Resource named after the file ("i15.obj" -> "i15").
    if (!(mesh->get_resource_name() == "i15")) fail("resource name must be the obj file base name");

    std::cout << "PASS" << std::endl;
}

void test_biplane_material_and_texture() {
    std::cout << "Test: ObjLoader MTL material + SPAIN1.png texture" << std::endl;

    Ref<ArrayMesh> mesh;
    if (ObjLoader::load(I15_OBJ, mesh) != OK) fail("load failed");

    Ref<Material> material = mesh->surface_get_material(0);
    if (material.is_null()) fail("surface must carry its MTL material");

    // Kd 1 1 1 -> white albedo; d absent -> alpha 1.
    Color albedo = material->get_albedo();
    if (!APPROX_EQ(albedo.r, 1.0f, 0.001f) || !APPROX_EQ(albedo.g, 1.0f, 0.001f) ||
        !APPROX_EQ(albedo.b, 1.0f, 0.001f)) {
        fail("albedo must be the MTL Kd (white)");
    }

    // Ks 0.191609 -> metallic_specular = max component.
    if (!APPROX_EQ(material->get_metallic_specular(), 0.191609f, 0.001f)) {
        std::cerr << "FAIL: metallic_specular " << material->get_metallic_specular() << std::endl;
        exit(1);
    }

    // Ns 96.078431 -> roughness = 1 - Ns/256 ~= 0.6247.
    if (!APPROX_EQ(material->get_roughness(), 1.0f - 96.078431f / 256.0f, 0.001f)) {
        std::cerr << "FAIL: roughness " << material->get_roughness() << std::endl;
        exit(1);
    }

    // map_Kd SPAIN1.png -> albedo texture with the decoded 1024x1024 image.
    Ref<Texture> tex = material->get_albedo_texture();
    if (tex.is_null()) fail("material must carry the map_Kd texture");
    const ImageTexture* img_tex = dynamic_cast<const ImageTexture*>(tex.get_ptr());
    if (!img_tex) fail("texture must be an ImageTexture");
    Ref<Image> image = img_tex->get_image();
    if (image.is_null() || image->is_empty()) fail("texture image is empty");
    if (image->get_width() != 1024 || image->get_height() != 1024) {
        std::cerr << "FAIL: SPAIN1.png decoded as " << image->get_width() << "x" << image->get_height() << std::endl;
        exit(1);
    }

    // The texture must actually contain non-white content (the Spanish flag).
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
