#ifndef GODOTPP_ARRAY_MESH_HPP
#define GODOTPP_ARRAY_MESH_HPP

#include "godotpp/core/error.hpp"
#include "godotpp/scene/mesh.hpp"
#include <vector>

namespace godot {

// ArrayMesh (Godot 3.6: scene/resources/array_mesh.h) - a Mesh constructed by
// specifying its attributes as arrays, one surface at a time. This is the mesh
// type produced by the OBJ/MTL importer (io/obj_loader.hpp) and the natural
// choice for any imported or procedurally assembled geometry with multiple
// materials.
//
// Godot's add_surface_from_arrays() takes an `Array arrays` indexed by
// ArrayType; this port uses a typed struct with one field per ArrayType in the
// same order, which is the idiomatic C++ equivalent.
class ArrayMesh : public Mesh {
public:
    // Array types (Godot 3.6 values): index into the arrays parameter of
    // add_surface_from_arrays().
    enum ArrayType {
        ARRAY_VERTEX = 0,   // vertex positions
        ARRAY_NORMAL = 1,   // vertex normals
        ARRAY_TANGENT = 2,  // tangents: 4 floats each (xyz + binormal sign -1/1)
        ARRAY_COLOR = 3,    // vertex colors
        ARRAY_TEX_UV = 4,   // UV coordinates
        ARRAY_TEX_UV2 = 5,  // second UV set
        ARRAY_BONES = 6,    // bone indices: 4 floats each
        ARRAY_WEIGHTS = 7,  // bone weights: 4 floats each
        ARRAY_INDEX = 8,    // index array (triples for triangles, pairs for lines)
        ARRAY_MAX = 9       // size of the enum
    };

    // Godot's constants.
    static const int NO_INDEX_ARRAY = -1;      // used internally when no indices are present
    static const int ARRAY_WEIGHTS_SIZE = 4;   // weights/bone indices per vertex (always 4)

    // C++ equivalent of Godot's `Array arrays` parameter: one field per
    // ArrayType, in enum order. vertices is mandatory; every other array is
    // optional - an empty vector means "this attribute is not present". When
    // indices is non-empty the surface is in "index mode": it selects the i'th
    // vertex/normal/color/UV for each corner (duplicate vertices are required
    // to vary attributes along a shared edge).
    struct SurfaceArrays {
        std::vector<Vector3> vertices;  // ARRAY_VERTEX - PoolVector3Array
        std::vector<Vector3> normals;   // ARRAY_NORMAL
        std::vector<float> tangents;    // ARRAY_TANGENT (4 floats per tangent)
        std::vector<Color> colors;      // ARRAY_COLOR
        std::vector<Vector2> uvs;       // ARRAY_TEX_UV
        std::vector<Vector2> uvs2;      // ARRAY_TEX_UV2
        std::vector<float> bones;       // ARRAY_BONES (4 floats per vertex)
        std::vector<float> weights;     // ARRAY_WEIGHTS (4 floats per vertex)
        std::vector<int> indices;       // ARRAY_INDEX
    };

    ArrayMesh();
    ~ArrayMesh() override = default;

    String get_class_name() const override { return "ArrayMesh"; }

    // Creates a new surface (Godot: add_surface_from_arrays). The new surface's
    // index is the previous get_surface_count(). Returns OK on success, or
    // ERR_INVALID_PARAMETER when the vertex array is empty, an auxiliary array
    // has a length that does not match the vertex count (or is not a multiple
    // of 4 where required), or an index lies outside the vertex array.
    // compress_flags are stored for API fidelity; this port performs no GPU-
    // side compression.
    Error add_surface_from_arrays(PrimitiveType p_primitive, const SurfaceArrays& p_arrays,
                                  int p_compress_flags = ARRAY_COMPRESS_DEFAULT);

    // Removes all surfaces (Godot: clear_surfaces).
    void clear_surfaces() override;

    // Per-surface queries (Godot 3.6). Out-of-range indices return safe values:
    // lengths 0, format 0, empty name, PRIMITIVE_TRIANGLES.
    int surface_get_array_index_len(int p_surf_idx) const;   // length of the index array
    int surface_get_array_len(int p_surf_idx) const;         // number of vertices
    int surface_get_format(int p_surf_idx) const;            // ArrayFormat mask of present arrays
    String surface_get_name(int p_surf_idx) const;
    PrimitiveType surface_get_primitive_type(int p_surf_idx) const;

    void surface_set_name(int p_surf_idx, const String& p_name);
    // Index of the first surface with this name, or -1 when none is found.
    int surface_find_by_name(const String& p_name) const;
    // Removes a surface, shifting greater surfaces one slot down.
    void surface_remove(int p_surf_idx);

    // Per-surface material (overrides the Mesh virtuals). A null material means
    // "use the MeshInstance's slots / default shading".
    Ref<Material> surface_get_material(int p_surface) const override;
    void surface_set_material(int p_surface, const Ref<Material>& p_material) override;

    // Blend shapes: this port stores the blend shape names only (there is no
    // morph-deformation pipeline). add_blend_shape() must be called before the
    // surfaces that use it are added.
    void add_blend_shape(const String& p_name);
    void clear_blend_shapes();
    int get_blend_shape_count() const;
    String get_blend_shape_name(int p_index) const;
    void set_blend_shape_name(int p_index, const String& p_name);

    // Properties (Godot 3.6). blend_shape_mode defaults to RELATIVE (1), as in
    // Godot. custom_aabb overrides the computed AABB for frustum culling only -
    // get_aabb() is not affected by it.
    enum BlendShapeMode {
        BLEND_SHAPE_MODE_NORMALIZED = 0,
        BLEND_SHAPE_MODE_RELATIVE = 1
    };

    void set_blend_shape_mode(BlendShapeMode p_mode) { blend_shape_mode = p_mode; }
    BlendShapeMode get_blend_shape_mode() const { return blend_shape_mode; }

    void set_custom_aabb(const AABB& p_aabb) { custom_aabb = p_aabb; }
    AABB get_custom_aabb() const { return custom_aabb; }

    // Mesh interface. The flat accessors describe surface 0 (the base-class
    // contract); the per-surface accessors below expose every surface to the
    // renderer.
    int get_surface_count() const override { return static_cast<int>(surfaces.size()); }
    size_t get_vertex_count() const override;
    size_t get_index_count() const override;
    const std::vector<Vector3>& get_vertices() const override;
    const std::vector<Vector3>& get_normals() const override;
    const std::vector<int>& get_indices() const override;
    const std::vector<Vector2>& get_uvs() const override;

    const std::vector<Vector3>& get_surface_vertices(int p_surface) const override;
    const std::vector<Vector3>& get_surface_normals(int p_surface) const override;
    const std::vector<int>& get_surface_indices(int p_surface) const override;
    const std::vector<Vector2>& get_surface_uvs(int p_surface) const override;

    // Smallest AABB enclosing all surfaces in local space (Godot: "only
    // implemented for ArrayMesh and PrimitiveMesh").
    AABB get_aabb() const override;

private:
    struct Surface {
        PrimitiveType primitive{PRIMITIVE_TRIANGLES};
        String name;
        int format_mask{0};
        std::vector<Vector3> vertices;
        std::vector<Vector3> normals;
        std::vector<float> tangents;
        std::vector<Color> colors;
        std::vector<Vector2> uvs;
        std::vector<Vector2> uvs2;
        std::vector<float> bones;
        std::vector<float> weights;
        std::vector<int> indices;
        Ref<Material> material;
    };

    static bool in_range(int p_idx, size_t p_count) { return p_idx >= 0 && static_cast<size_t>(p_idx) < p_count; }

    std::vector<Surface> surfaces;
    std::vector<String> blend_shape_names;
    BlendShapeMode blend_shape_mode{BLEND_SHAPE_MODE_RELATIVE}; // Godot's default (1)
    AABB custom_aabb;
};

} // namespace godot

#endif // GODOTPP_ARRAY_MESH_HPP
