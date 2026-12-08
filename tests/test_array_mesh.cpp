// ArrayMesh API tests (Godot 3.6 parity): surface construction from arrays,
// format masks, names, per-surface materials, blend-shape bookkeeping, AABB.

#include <cmath>
#include <iostream>
#include "godotpp/scene/array_mesh.hpp"
#include "godotpp/scene/material.hpp"

using namespace godot;

#define APPROX_EQ(a, b, eps) (std::abs((a) - (b)) < (eps))

static void fail(const char* p_msg) {
    std::cerr << "FAIL: " << p_msg << std::endl;
    exit(1);
}

// A unit triangle in the XZ plane at y = 0, with normals and UVs.
static ArrayMesh::SurfaceArrays make_triangle_arrays() {
    ArrayMesh::SurfaceArrays arrays;
    arrays.vertices.push_back(Vector3(0, 0, 0));
    arrays.vertices.push_back(Vector3(1, 0, 0));
    arrays.vertices.push_back(Vector3(0, 0, 1));
    for (int i = 0; i < 3; ++i) {
        arrays.normals.push_back(Vector3(0, 1, 0));
        arrays.uvs.push_back(Vector2(i * 0.5f, 0.0f));
    }
    return arrays;
}

void test_add_surface() {
    std::cout << "Test: ArrayMesh add_surface_from_arrays" << std::endl;

    ArrayMesh* mesh = new ArrayMesh();
    if (mesh->get_class_name().utf8()[0] != 'A') fail("class name");
    if (mesh->get_surface_count() != 0) fail("new mesh must have no surfaces");

    uint32_t version_before = mesh->get_version();
    Error err = mesh->add_surface_from_arrays(ArrayMesh::PRIMITIVE_TRIANGLES, make_triangle_arrays());
    if (err != OK) fail("valid triangle rejected");
    if (mesh->get_surface_count() != 1) fail("surface not added");
    if (mesh->get_version() == version_before) fail("version not bumped on add");

    // Array lengths and format mask
    if (mesh->surface_get_array_len(0) != 3) fail("array len != 3");
    if (mesh->surface_get_array_index_len(0) != 0) fail("index len must be 0 without indices");
    int expected_format = Mesh::ARRAY_FORMAT_VERTEX | Mesh::ARRAY_FORMAT_NORMAL | Mesh::ARRAY_FORMAT_TEX_UV;
    if (mesh->surface_get_format(0) != expected_format) {
        std::cerr << "FAIL: format mask " << mesh->surface_get_format(0)
                  << " != " << expected_format << std::endl;
        exit(1);
    }
    if (mesh->surface_get_primitive_type(0) != ArrayMesh::PRIMITIVE_TRIANGLES) fail("primitive type");

    // Geometry accessors: flat == surface 0, per-surface consistent
    if (mesh->get_vertex_count() != 3 || mesh->get_surface_vertices(0).size() != 3) fail("vertex count");
    if (mesh->get_surface_normals(0).size() != 3) fail("normal count");
    if (mesh->get_surface_uvs(0).size() != 3) fail("uv count");

    // Out-of-range queries return safe values, not garbage
    if (mesh->surface_get_array_len(5) != 0) fail("out-of-range array len");
    if (mesh->surface_get_format(5) != 0) fail("out-of-range format");
    if (!mesh->surface_get_name(5).is_empty()) fail("out-of-range name must be empty");
    if (mesh->get_surface_vertices(1).size() != 0) fail("out-of-range surface vertices");

    // AABB of the unit triangle: position (0,0,0), size (1,0,1)
    AABB aabb = mesh->get_aabb();
    if (!APPROX_EQ(aabb.position.x, 0, 0.001f) || !APPROX_EQ(aabb.size.x, 1, 0.001f) ||
        !APPROX_EQ(aabb.size.y, 0, 0.001f) || !APPROX_EQ(aabb.size.z, 1, 0.001f)) {
        fail("triangle AABB incorrect");
    }

    delete mesh;
    std::cout << "PASS" << std::endl;
}

void test_index_mode() {
    std::cout << "Test: ArrayMesh index mode" << std::endl;

    ArrayMesh* mesh = new ArrayMesh();
    ArrayMesh::SurfaceArrays arrays = make_triangle_arrays();
    // Index the same 3 vertices twice (two triangles sharing an edge) - this is
    // exactly what imported meshes look like.
    arrays.indices.push_back(0); arrays.indices.push_back(1); arrays.indices.push_back(2);
    arrays.indices.push_back(1); arrays.indices.push_back(2); arrays.indices.push_back(0);

    if (mesh->add_surface_from_arrays(ArrayMesh::PRIMITIVE_TRIANGLES, arrays) != OK) fail("indexed surface rejected");
    if (mesh->surface_get_array_index_len(0) != 6) fail("index len != 6");
    if (!(mesh->surface_get_format(0) & Mesh::ARRAY_FORMAT_INDEX)) fail("INDEX bit missing from format");
    if (mesh->get_index_count() != 6) fail("flat index count != surface 0 indices");

    delete mesh;
    std::cout << "PASS" << std::endl;
}

void test_validation() {
    std::cout << "Test: ArrayMesh add_surface_from_arrays validation" << std::endl;

    ArrayMesh* mesh = new ArrayMesh();

    // Empty vertex array is always rejected (Godot: the first sub-array is required)
    if (mesh->add_surface_from_arrays(ArrayMesh::PRIMITIVE_TRIANGLES, ArrayMesh::SurfaceArrays()) != ERR_INVALID_PARAMETER) {
        fail("empty vertices must be rejected");
    }

    // Auxiliary arrays must match the vertex count or be empty
    ArrayMesh::SurfaceArrays bad = make_triangle_arrays();
    bad.uvs.push_back(Vector2(0.9f, 0.9f)); // 4 UVs for 3 vertices
    if (mesh->add_surface_from_arrays(ArrayMesh::PRIMITIVE_TRIANGLES, bad) != ERR_INVALID_PARAMETER) {
        fail("UV count mismatch must be rejected");
    }

    // Grouped attributes need exactly 4 floats per vertex
    ArrayMesh::SurfaceArrays bad_tangent = make_triangle_arrays();
    bad_tangent.tangents.push_back(1.0f); // 1 float, not a multiple of 4
    if (mesh->add_surface_from_arrays(ArrayMesh::PRIMITIVE_TRIANGLES, bad_tangent) != ERR_INVALID_PARAMETER) {
        fail("tangent group size mismatch must be rejected");
    }

    // No index may go beyond the vertex array size
    ArrayMesh::SurfaceArrays bad_index = make_triangle_arrays();
    bad_index.indices.push_back(0); bad_index.indices.push_back(1); bad_index.indices.push_back(7);
    if (mesh->add_surface_from_arrays(ArrayMesh::PRIMITIVE_TRIANGLES, bad_index) != ERR_INVALID_PARAMETER) {
        fail("out-of-range index must be rejected");
    }

    // A failed add must not leave a surface behind
    if (mesh->get_surface_count() != 0) fail("failed adds must not create surfaces");

    delete mesh;
    std::cout << "PASS" << std::endl;
}

void test_multiple_surfaces_and_names() {
    std::cout << "Test: ArrayMesh multiple surfaces, names, removal" << std::endl;

    ArrayMesh* mesh = new ArrayMesh();
    for (int i = 0; i < 3; ++i) {
        if (mesh->add_surface_from_arrays(ArrayMesh::PRIMITIVE_TRIANGLES, make_triangle_arrays()) != OK) {
            fail("surface add failed");
        }
        mesh->surface_set_name(i, String("mat") + char('A' + i));
    }

    if (mesh->get_surface_count() != 3) fail("expected 3 surfaces");
    if (!(mesh->surface_get_name(1) == "matB")) fail("surface name not stored");
    if (mesh->surface_find_by_name("matC") != 2) fail("find_by_name wrong index");
    if (mesh->surface_find_by_name("nope") != -1) fail("find_by_name must return -1 when absent");

    // Removing the middle surface shifts the rest down one slot
    uint32_t version_before = mesh->get_version();
    mesh->surface_remove(1);
    if (mesh->get_surface_count() != 2) fail("remove did not shrink");
    if (!(mesh->surface_get_name(1) == "matC")) fail("surfaces must shift down after remove");
    if (mesh->get_version() == version_before) fail("version not bumped on remove");

    // Removing out-of-range is a no-op
    mesh->surface_remove(9);
    if (mesh->get_surface_count() != 2) fail("out-of-range remove must be a no-op");

    // clear_surfaces empties everything and bumps the version
    version_before = mesh->get_version();
    mesh->clear_surfaces();
    if (mesh->get_surface_count() != 0) fail("clear did not empty");
    if (!mesh->get_aabb().has_no_surface()) fail("AABB of an empty mesh must be empty");
    if (mesh->get_version() == version_before) fail("version not bumped on clear");

    delete mesh;
    std::cout << "PASS" << std::endl;
}

void test_surface_materials() {
    std::cout << "Test: ArrayMesh per-surface materials" << std::endl;

    ArrayMesh* mesh = new ArrayMesh();
    if (mesh->add_surface_from_arrays(ArrayMesh::PRIMITIVE_TRIANGLES, make_triangle_arrays()) != OK) fail("add");
    if (mesh->add_surface_from_arrays(ArrayMesh::PRIMITIVE_TRIANGLES, make_triangle_arrays()) != OK) fail("add");

    // Default: no material on any surface
    if (!mesh->surface_get_material(0).is_null()) fail("default surface material must be null");

    Ref<Material> red(new Material());
    red->set_albedo(Color::RED);
    mesh->surface_set_material(0, red);
    if (mesh->surface_get_material(0).get_ptr() != red.get_ptr()) fail("material not stored");
    if (!mesh->surface_get_material(1).is_null()) fail("other surface must stay null");

    // Out-of-range set is a no-op
    mesh->surface_set_material(7, red);
    if (mesh->get_surface_count() != 2) fail("out-of-range material set must be a no-op");

    delete mesh;
    std::cout << "PASS" << std::endl;
}

void test_properties_and_blend_shapes() {
    std::cout << "Test: ArrayMesh properties and blend shape bookkeeping" << std::endl;

    ArrayMesh* mesh = new ArrayMesh();

    // Godot defaults: blend_shape_mode == RELATIVE (1), custom_aabb empty
    if (mesh->get_blend_shape_mode() != ArrayMesh::BLEND_SHAPE_MODE_RELATIVE) fail("default blend shape mode");
    if (!mesh->get_custom_aabb().has_no_surface()) fail("default custom_aabb must be empty");

    mesh->set_blend_shape_mode(ArrayMesh::BLEND_SHAPE_MODE_NORMALIZED);
    if (mesh->get_blend_shape_mode() != ArrayMesh::BLEND_SHAPE_MODE_NORMALIZED) fail("blend shape mode set");

    AABB custom(Vector3(-1, -2, -3), Vector3(4, 5, 6));
    mesh->set_custom_aabb(custom);
    if (!(mesh->get_custom_aabb() == custom)) fail("custom_aabb round-trip");

    // get_aabb() is NOT affected by custom_aabb (Godot: culling-only override)
    if (mesh->add_surface_from_arrays(ArrayMesh::PRIMITIVE_TRIANGLES, make_triangle_arrays()) != OK) fail("add");
    AABB aabb = mesh->get_aabb();
    if (!APPROX_EQ(aabb.size.x, 1, 0.001f)) fail("get_aabb must ignore custom_aabb");

    // Blend shape names: add / query / rename / clear
    if (mesh->get_blend_shape_count() != 0) fail("default blend shape count");
    mesh->add_blend_shape("smile");
    mesh->add_blend_shape("frown");
    if (mesh->get_blend_shape_count() != 2) fail("blend shape count");
    if (!(mesh->get_blend_shape_name(1) == "frown")) fail("blend shape name");
    mesh->set_blend_shape_name(0, "grin");
    if (!(mesh->get_blend_shape_name(0) == "grin")) fail("blend shape rename");
    if (!mesh->get_blend_shape_name(9).is_empty()) fail("out-of-range blend shape name must be empty");
    mesh->clear_blend_shapes();
    if (mesh->get_blend_shape_count() != 0) fail("clear_blend_shapes");

    delete mesh;
    std::cout << "PASS" << std::endl;
}

void test_aabb_multi_surface() {
    std::cout << "Test: ArrayMesh get_aabb spans all surfaces" << std::endl;

    ArrayMesh* mesh = new ArrayMesh();

    // Surface 0: the unit triangle at the origin.
    if (mesh->add_surface_from_arrays(ArrayMesh::PRIMITIVE_TRIANGLES, make_triangle_arrays()) != OK) fail("add");

    // Surface 1: a single vertex far away in +X / -Y.
    ArrayMesh::SurfaceArrays point;
    point.vertices.push_back(Vector3(5, -2, 0));
    if (mesh->add_surface_from_arrays(ArrayMesh::PRIMITIVE_POINTS, point) != OK) fail("add");

    AABB aabb = mesh->get_aabb();
    // Union: x in [0, 5], y in [-2, 0], z in [0, 1]
    if (!APPROX_EQ(aabb.position.x, 0, 0.001f) || !APPROX_EQ(aabb.size.x, 5, 0.001f)) fail("aabb x");
    if (!APPROX_EQ(aabb.position.y, -2, 0.001f) || !APPROX_EQ(aabb.size.y, 2, 0.001f)) fail("aabb y");
    if (!APPROX_EQ(aabb.position.z, 0, 0.001f) || !APPROX_EQ(aabb.size.z, 1, 0.001f)) fail("aabb z");

    // The second surface's primitive type is queryable per surface
    if (mesh->surface_get_primitive_type(1) != ArrayMesh::PRIMITIVE_POINTS) fail("per-surface primitive type");

    delete mesh;
    std::cout << "PASS" << std::endl;
}

int main() {
    std::cout << "=== GodotPP ArrayMesh Tests ===" << std::endl;
    std::cout << std::endl;

    test_add_surface();
    test_index_mode();
    test_validation();
    test_multiple_surfaces_and_names();
    test_surface_materials();
    test_properties_and_blend_shapes();
    test_aabb_multi_surface();

    std::cout << std::endl;
    std::cout << "All tests passed!" << std::endl;
    return 0;
}
