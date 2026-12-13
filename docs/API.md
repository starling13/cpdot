# GodotPP — API Reference

A C++11 micro-engine that mirrors the **Godot 3.6** class hierarchy, naming,
property defaults and behavior. Everything lives in the `godot` namespace and is
declared in `include/godotpp/`. This document is the complete public API
reference, organized by module.

> **Source of truth for Godot parity:** the local Godot 3.6 docs at
> `~/SKILLS/godot-docs-html-3.6` (offline). Where a property has a Godot 3.6
> name or default, it is noted in the *Godot* column.

## How to use

```cpp
#include "godotpp/engine.hpp"
#include "godotpp/scene/node.hpp"
#include "godotpp/scene/spatial.hpp"
#include "godotpp/scene/mesh_instance.hpp"
#include "godotpp/scene/primitive_mesh.hpp"
#include "godotpp/scene/material.hpp"

using namespace godot;

int main() {
    Engine engine;
    engine.set_window_title("Hello");
    engine.set_window_size(1280, 720);

    // Build the scene tree.
    Node* root = new Node();
    root->set_name("Root");

    MeshInstance* ball = new MeshInstance();
    ball->set_name("Ball");
    Ref<SphereMesh> mesh(new SphereMesh());
    mesh->set_radius(1.0f);
    ball->set_mesh(mesh);
    ball->set_position(Vector3(0, 1, 0));
    root->add_child(ball);

    engine.set_root(root);
    engine.run();   // blocks until the window is closed
    return 0;
}
```

### Include map

| Module | Headers |
|--------|---------|
| Core | `core/object.hpp`, `core/refcounted.hpp`, `core/math.hpp`, `core/color.hpp`, `core/error.hpp` |
| Containers | `containers/string.hpp`, `containers/variant.hpp`, `containers/list.hpp`, `containers/set.hpp`, `containers/dictionary.hpp` |
| Scene (resources) | `scene/resource.hpp`, `scene/mesh.hpp`, `scene/material.hpp`, `scene/image.hpp`, `scene/texture.hpp`, `scene/primitive_mesh.hpp`, `scene/array_mesh.hpp` |
| Scene (nodes) | `scene/node.hpp`, `scene/spatial.hpp`, `scene/camera.hpp`, `scene/light.hpp`, `scene/mesh_instance.hpp`, `scene/lod.hpp`, `scene/viewport.hpp` |
| Physics | `physics/shape.hpp`, `physics/collision_object.hpp`, `physics/collision_shape.hpp`, `physics/physics_body.hpp`, `physics/rigid_body.hpp`, `physics/static_body.hpp`, `physics/kinematic_body.hpp`, `physics/vehicle_body.hpp`, `physics/wheel_setup.hpp`, `physics/physics_server.hpp` |
| Render | `render/renderer.hpp`, `render/gl_renderer_base.hpp`, `render/gl2_renderer.hpp`, `render/gl3_renderer.hpp`, `render/sdl_window.hpp` |
| Audio | `audio/audio_server.hpp`, `audio/audio_stream.hpp`, `audio/audio_stream_sample.hpp`, `audio/audio_stream_player.hpp`, `audio/audio_stream_player_3d.hpp` |
| IO | `io/obj_loader.hpp` |
| Engine | `engine.hpp` |

## Class hierarchy

```
Object                      refcount machinery, class name, instance id
  RefCounted                reference-counted base
    Resource                named resource
      Mesh                  vertex/normal/index arrays + version counter
        BoxMesh / SphereMesh / PlaneMesh
        CapsuleMesh / CylinderMesh / TorusMesh
        ArrayMesh           surfaces built from attribute arrays
      Material              albedo + PBR factors + flags
      Image                 CPU RGBA (programmatic pixel access, load_png)
      Texture               wraps a Ref<Image>
        ImageTexture        create() / set_data()
      Shape                 collision shapes (shareable resources)
        BoxShape / SphereShape / CapsuleShape / CylinderShape
      AudioStream           base audio stream
        AudioStreamSample   32-bit float PCM
    Node                    tree-owned: parent/children, name, groups
      Spatial               Transform3D = Basis + origin
        MeshInstance        Ref<Mesh> + Ref<Material> + Ref<Texture>
        Camera              fov / near / far -> view + projection
        Light               DirectionalLight / OmniLight / Spotlight
        LOD                 child-band level switching (hysteresis)
        CollisionObject     collision_layer / collision_mask, shape owners
          CollisionShape    holds a Shape resource + disabled flag
          PhysicsBody       RigidBody / StaticBody / KinematicBody
            RigidBody
            StaticBody
            KinematicBody
            VehicleBody     RigidBody with wheels (raycast-vehicle)
  SceneTree                 manages the active scene (singleton)
  Viewport                  renders its subtree through a Renderer
```

`Renderer` and `Engine` are standalone (not part of the `Object` tree).
`Ref<T>` is the smart reference (Godot's `Ref`): `get_ptr()`, `operator->/*`,
`is_null()`. `math.hpp` provides `Vector2/3`, `Color`, `Basis`, `Transform3D`,
`AABB` and a `Matrix` with `perspective()` / `ortho()`. `ObjLoader` is a static
utility, not an Object.

---

# Core

## `Object`

Root class for all engine objects. Like Godot 3.x, the reference-counting
machinery lives here; only `RefCounted` subclasses are deleted at refcount zero.
Plain `Object` (e.g. `Node`) is owned by its parent / scene tree, keeping
`queue_free()` safe from double frees.

| Method | Description |
|--------|-------------|
| `String get_class_name() const` | Class name for type identification (overridden by each derived class). |
| `static uint64_t get_next_instance_id()` | Next unique instance id (starts at 1). |
| `uint64_t get_instance_id() const` | This object's unique instance id. |
| `bool is_class(const String& p_class) const` | Type check against a class name. |
| `void ref()` / `void unref()` | Increment / decrement reference count. |
| `int get_reference_count() const` | Current reference count. |

Copy is deleted; move is not provided.

## `RefCounted`

Reference-counted base. Enabling the refcount here is what makes `unref()`
delete the instance at zero.

| Method | Description |
|--------|-------------|
| `void set_weak_ref_counted(bool p_enable)` | Weak-ref tracking (simplified Godot weakref). |
| `bool is_weak_ref_counted() const` | Whether weak-ref tracking is enabled. |

## `Ref<T>`

Smart pointer for reference-counted objects (Godot's `Ref<T>`). Copying
increments the count; destructing/`clear()` decrements it.

| Method | Description |
|--------|-------------|
| `Ref()` | Null reference. |
| `explicit Ref(T* p_ptr)` | Wrap a raw pointer (refs it). |
| `Ref(const Ref<U>&)` | Converting ctor: `Ref<BoxMesh>` → `Ref<Mesh>` (derived → base). |
| `Ref(Ref&&)` / `Ref& operator=(Ref&&)` | Move (no refcount change). |
| `Ref& operator=(const Ref&)` | Copy assign (ref/unref). |
| `Ref& operator=(T* p_ptr)` | Assign raw pointer. |
| `T& operator*() const` / `T* operator->() const` | Deref / arrow. |
| `T* get_ptr() const` | Raw pointer (null if empty). |
| `bool is_null() const` | Null check. |
| `explicit operator bool() const` | Truthiness. |
| `void clear()` | Release and null. |
| `int get_reference_count() const` | Underlying object's refcount (0 if null). |
| `operator==` / `operator!=` | Compare against `Ref` or raw pointer. |

## `Error`

Error codes matching Godot's convention. Use `error_string()` for a human-readable name.

| Value | Name |
|-------|------|
| `OK` = 0 | OK |
| `ERR_UNAVAILABLE` = 1 | Unavailable |
| `ERR_UNCONFIGURED` = 2 | Unconfigured |
| `ERR_UNAUTHORIZED` = 3 | Unauthorized |
| `ERR_PARAMETER_RANGE_ERROR` = 4 | Parameter range error |
| `ERR_OUT_OF_MEMORY` = 5 | Out of memory |
| `ERR_FILE_NOT_FOUND` = 6 | File not found |
| `ERR_FILE_BAD_DRIVE` = 7 | File bad drive |
| `ERR_FILE_BAD_PATH` = 8 | File bad path |
| `ERR_FILE_NO_PERMISSION` = 9 | File no permission |
| `ERR_FILE_ALREADY_IN_USE` = 10 | File already in use |
| `ERR_CANT_OPEN` = 11 | Can't open |
| `ERR_CANT_WRITE` = 12 | Can't write |
| `ERR_CANT_READ` = 13 | Can't read |
| `ERR_LOCKED` = 14 | Locked |
| `ERR_TIMEOUT` = 15 | Timeout |
| `ERR_CANT_CREATE` = 16 | Can't create |
| `ERR_ALREADY_EXISTS` = 17 | Already exists |
| `ERR_INVALID_DATA` = 18 | Invalid data |
| `ERR_DOES_NOT_EXIST` = 19 | Does not exist |
| `ERR_COMPILATION_FAILED` = 20 | Compilation failed |
| `ERR_LINK_FAILED` = 21 | Link failed |
| `ERR_SCRIPT_FAILED` = 22 | Script failed |
| `ERR_CYCLIC_LINK` = 23 | Cyclic link |
| `ERR_SIMULATION_FAILED` = 24 | Simulation failed |
| `ERR_NOT_FOUND` = 25 | Not found |
| `ERR_ALREADY_IN_USE` = 26 | Already in use |
| `ERR_METHOD_NOT_FOUND` = 27 | Method not found |
| `ERR_LINKED_OBJECT_FAILED` = 28 | Linked object failed |
| `ERR_INVALID_PARAMETER` = 29 | Invalid parameter |
| `ERR_ALREADY_REFCOUNTED` = 30 | Already refcounted |
| `ERR_INVALID_OPERATION` = 31 | Invalid operation |
| `ERR_NO_RESOURCES` = 32 | No resources |
| `ERR_NOT_SUPPORTED` = 33 | Not supported |
| `ERR_OUT_OF_ORDER` = 34 | Out of order |
| `ERR_INVALID_CONTEXT` = 35 | Invalid context |
| `ERR_PARSE_ERROR` = 36 | Parse error |

`const char* error_string(Error p_error)` — human-readable name.

## `Color`

RGBA color, components in [0, 1] (Godot: `core/color.h`).

| Property | Type | Default | Godot |
|----------|------|---------|-------|
| `r, g, b, a` | float | (0, 0, 0, 1) | `r/g/b/a` |

| Method | Description |
|--------|-------------|
| `Color()` | Black, opaque. |
| `Color(float r, float g, float b, float a = 1.0f)` | Construct from components. |
| `static Color from_hsv(float h, float s, float v, float alpha = 1.0f)` | From HSV (h in [0,360], s/v in [0,1]) — Godot convention. |
| `static const Color WHITE / BLACK / RED / GREEN / BLUE / YELLOW / CYAN / MAGENTA / GRAY` | Common constants. |
| `float operator[](int p_idx) const` | Component access (0=r,1=g,2=b,3=a). |
| `Color operator*(float s) const` / `operator*=` | Scale all components. |
| `operator==` / `operator!=` | Equality. |
| `static Color lerp(const Color& from, const Color& to, float t)` | Interpolate. |

## Math types

All in `core/math.hpp`. Constants: `PI`, `TAU`, `DEG_TO_RAD`, `RAD_TO_DEG`,
`CMP_EPSILON` (1e-5), `CMP_EPSILON_SQ`.

### `Vector2`

2D vector.

| Method | Description |
|--------|-------------|
| `Vector2()` / `Vector2(float x, float y)` | Construct. |
| `float& operator[](int)` / `const float& operator[](int) const` | Component access (0=x,1=y). |
| `operator+ - * /` / `+= -= *= /=` | Arithmetic (scalar × is float). |
| `operator-()` | Negate. |
| `operator==` / `!=` / `<` | Comparison. |
| `float length() const` / `float length_squared() const` | Length / squared length. |
| `Vector2 normalized() const` | Normalized copy (zero → zero). |
| `float dot(const Vector2& v) const` | Dot product. |
| `float cross(const Vector2& v) const` | 2D cross (scalar). |
| `Vector2 abs() const` | Absolute components. |
| `Vector2 slide(const Vector2& normal) const` | Remove component along normal. |
| `Vector2 project(const Vector2& v) const` | Project onto v. |
| `Vector2 rotated(float angle) const` | Rotate by angle (radians). |
| `Vector2 orthogonal() const` | Perpendicular (−y, x). |
| `static float dot(a, b)` / `static float cross(a, b)` | Static dot/cross. |
| `static float distance(a, b)` / `distance_squared(a, b)` | Distance. |
| `static Vector2 lerp(a, b, t)` | Linear interpolate. |
| `static Vector2 move_toward(a, b, max_move)` | Move a toward b by at most max_move. |

### `Vector3`

3D vector.

| Property | Type | Default |
|----------|------|---------|
| `x, y, z` | float | 0 |
| `static const Vector3 AXIS_X / AXIS_Y / AXIS_Z` | Vector3 | (1,0,0) / (0,1,0) / (0,0,1) |
| `static const Vector3 ONE / ZERO / INF` | Vector3 | (1,1,1) / (0,0,0) / (inf,inf,inf) |

| Method | Description |
|--------|-------------|
| `Vector3()` / `Vector3(float x, float y, float z)` | Construct. |
| `float& operator[](int)` / `const float& operator[](int) const` | Component access (0=x,1=y,2=z). |
| `operator+ - * /` / `+= -= *= /=` | Arithmetic. |
| `operator-()` | Negate. |
| `operator==` / `!=` / `<` | Comparison. |
| `float length() const` / `length_squared() const` / `length_inverse() const` | Length, squared length, 1/length (0 if zero). |
| `Vector3 normalized() const` | Normalized copy. |
| `float dot(const Vector3& v) const` | Dot product. |
| `Vector3 cross(const Vector3& v) const` | Cross product. |
| `Vector3 abs() const` | Absolute components. |
| `Vector3 min(const Vector3&) const` / `max(const Vector3&) const` | Component-wise min/max (Godot `Vector3.min/.max`). |
| `Vector3 floor() const` / `ceil() const` / `round() const` | Component-wise. |
| `static float dot(a, b)` / `static Vector3 cross(a, b)` | Static. |
| `static float distance(a, b)` / `distance_squared(a, b)` | Distance. |
| `static Vector3 lerp(a, b, t)` | Linear interpolate. |
| `static Vector3 slerp(a, b, t)` | Spherical interpolate. |
| `static Vector3 move_toward(a, b, max_move)` | Move toward. |
| `static Vector3 reflect(a, b)` | Reflect a about normal b. |
| `static Vector3 rotate(a, axis, angle)` | Rotate a about axis by angle (radians). |

### `Quaternion`

3D rotation.

| Property | Type | Default |
|----------|------|---------|
| `x, y, z, w` | float | (0, 0, 0, 1) |

| Method | Description |
|--------|-------------|
| `Quaternion()` / `Quaternion(float x, float y, float z, float w)` | Construct. |
| `static Quaternion from_euler(const Vector3& e)` | From Euler (default XYZ order). |
| `static Quaternion from_euler_order(const Vector3& e, int order)` | From Euler, order 0 = XYZ. |
| `operator+ -` / `operator-()` / `operator* (float)` / `operator/ (float)` | Arithmetic. |
| `Quaternion operator*(const Quaternion& q) const` | Quaternion multiply. |
| `Vector3 operator*(const Vector3& v) const` | Rotate a vector. |
| `float length() const` / `length_squared() const` | Length. |
| `Quaternion normalized() const` | Normalized. |
| `float dot(const Quaternion& q) const` | Dot. |
| `Quaternion inverse() const` | Inverse. |
| `Quaternion conjugate() const` | Conjugate. |
| `static Quaternion slerp(const Quaternion& a, const Quaternion& b, float t)` | Slerp (handles antiparallel). |
| `Vector3 get_euler() const` | To Euler angles (XYZ order). |

### `Basis`

3×3 rotation/scale matrix. `rows[3]` are the matrix rows. The constructor
`Basis(x_axis, y_axis, z_axis)` takes the local axes as **columns** (the
Godot convention).

| Method | Description |
|--------|-------------|
| `Basis()` | Identity. |
| `Basis(const Vector3& x, const Vector3& y, const Vector3& z)` | From local axes (columns). |
| `static Basis identity()` | Identity. |
| `static Basis from_euler(const Vector3& e)` | From Euler (YXZ order, Godot). |
| `static Basis from_quaternion(const Quaternion& q)` | From quaternion. |
| `Vector3& operator[](int)` / `const Vector3& operator[](int) const` | Row access. |
| `Basis operator*(const Basis&) const` | Matrix multiply. |
| `Vector3 operator*(const Vector3& v) const` | Transform vector. |
| `Basis rotated(const Vector3& axis, float angle) const` | Rotate about axis (pre-multiply). |
| `Basis rotated(const Vector3& euler) const` | Rotate by Euler (YXZ, Godot). |
| `Basis scaled(const Vector3& scale) const` | Scale rows. |
| `Basis get_rotation_scaled() const` | Normalized rows (rotation only). |
| `Vector3 get_scale() const` | Row lengths. |
| `Quaternion get_rotation_quaternion() const` | Rotation as quaternion. |
| `Vector3 get_euler() const` | Euler (YXZ, Godot). |
| `Basis transposed() const` | Transpose. |
| `Basis inverted() const` | Inverse (assumes orthonormal). |
| `static Quaternion get_rotation_quaternion_from_basis(const Basis& b)` | Basis → quaternion. |

### `Transform3D`

3D transform = `Basis basis` + `Vector3 origin`.

| Method | Description |
|--------|-------------|
| `Transform3D()` | Identity. |
| `Transform3D(const Basis&, const Vector3&)` | Construct. |
| `static Transform3D identity()` | Identity. |
| `static Transform3D from_quaternion(const Quaternion& q, const Vector3& pos = ZERO)` | From quaternion + position. |
| `static Transform3D from_euler(const Vector3& euler, const Vector3& pos = ZERO)` | From Euler + position. |
| `Transform3D operator*(const Transform3D& t) const` | Transform multiply. |
| `Vector3 operator*(const Vector3& v) const` | Transform point. |
| `Transform3D translated(const Vector3& v) const` | Translate. |
| `Transform3D rotated(const Vector3& axis, float angle) const` | Rotate about axis. |
| `Transform3D rotated(const Vector3& euler) const` | Rotate by Euler. |
| `Transform3D scaled(const Vector3& scale) const` | Scale. |
| `Transform3D affined_inverted() const` | Inverse. |
| `Vector3 get_origin() const` / `Basis get_basis() const` | Components. |
| `Quaternion get_rotation() const` | Rotation as quaternion. |
| `Vector3 get_scale() const` / `Vector3 get_euler() const` | Scale / Euler. |
| `operator==` / `!=` | Equality. |

### `Matrix`

4×4 matrix, row-major storage (`m[r*4+c]`).

| Method | Description |
|--------|-------------|
| `Matrix()` | Identity. |
| `void set_identity()` | Reset to identity. |
| `static Matrix identity()` | Identity. |
| `float operator()(int row, int col) const` / `void set(int row, int col, float)` | Element access. |
| `Matrix operator*(const Matrix&) const` | Matrix multiply. |
| `Vector3 xform(const Vector3& p_point) const` | Affine transform of a point (w=1). |
| `static Matrix from_transform(const Transform3D& t)` | Build from Transform3D. |
| `static Matrix perspective(float fovy_rad, float aspect, float near, float far)` | Perspective projection (vertical FOV, radians). |
| `static Matrix ortho(float size, float aspect, float near, float far)` | Orthographic projection (size = vertical extent). |
| `void fill_gl_column_major(float out[16]) const` | Write in OpenGL column-major layout. |

### `AABB`

Axis-aligned bounding box: `position` + `size`.

| Property | Type | Default |
|----------|------|---------|
| `position` | Vector3 | (0,0,0) |
| `size` | Vector3 | (0,0,0) |

| Method | Description |
|--------|-------------|
| `AABB()` / `AABB(const Vector3& position, const Vector3& size)` | Construct. |
| `void set_position(const Vector3&)` / `Vector3 get_position() const` | Position. |
| `void set_size(const Vector3&)` / `Vector3 get_size() const` | Size. |
| `void set_end(const Vector3&)` / `Vector3 get_end() const` | End corner (position + size). |
| `AABB abs() const` | Re-base so min corner is origin, size positive. |
| `bool encloses(const AABB& with) const` | Fully encloses another. |
| `AABB expand(const Vector3& to_point) const` | Copy expanded to include a point. |
| `float get_area() const` | Volume. |
| `Vector3 get_center() const` | Center. |
| `Vector3 get_endpoint(int idx) const` | One of 8 corners (bit 0=x,1=y,2=z). |
| `AABB grow(float by) const` | Grow by `by` on all sides. |
| `bool has_no_area() const` / `has_no_surface() const` | Flat / empty. |
| `bool has_point(const Vector3& p) const` | Contains a point. |
| `AABB intersection(const AABB& with) const` | Intersection (empty AABB on no overlap). |
| `bool intersects(const AABB& with) const` | Overlaps. |
| `bool is_equal_approx(const AABB&, float eps = 0.0001f) const` | Approximate equality. |
| `operator==` / `!=` | Equality. |
| `AABB merge(const AABB& with) const` | Smallest AABB containing both. |

---

# Containers

## `String`

Godot-style string wrapping `std::string`.

| Method | Description |
|--------|-------------|
| `String()` / `String(const std::string&)` / `String(const char*)` / `String(char)` | Construct. |
| `operator=(...)` | Assign from String / std::string / const char* / char. |
| `operator std::string() const` / `const char* utf8() const` | Convert. |
| `size_t length() const` / `size() const` / `bool is_empty() const` / `void reserve(size_t)` | Capacity. |
| `char operator[](size_t)` / `char at(size_t) const` / non-const `at` | Character access. |
| `begin()` / `end()` / `cbegin()` / `cend()` | Iterators. |
| `void clear()` / `append(...)` / `insert(pos, ...)` / `erase(pos, len = npos)` / `replace(pos, len, str)` | Modify. |
| `operator+` / `operator+=` | Concatenate (String / const char* / char). |
| `operator==` / `!=` / `<` / `<=` / `>` / `>=` | Comparison (also vs const char*). |
| `String substr(size_t pos, size_t len = npos) const` | Substring. |
| `size_t find(...)` / `rfind(...)` / `bool contains(...)` | Search. |
| `bool begins_with(const String&) const` / `ends_with(const String&) const` | Prefix / suffix. |
| `String to_lower() const` / `to_upper() const` / `capitalized() const` | Case. |
| `String trim_prefix(const String&) const` / `trim_suffix(const String&) const` / `trimmed() const` / `strip_edges() const` | Trim. |
| `static String num(double val, int decimals = -1)` / `num_int64(int64_t)` | Format number. |
| `int to_int() const` / `float to_float() const` / `double to_double() const` | Parse. |
| `size_t hash() const` | Hash. |
| `static const String& empty()` | Static empty string. |

## `Variant`

Holds any supported type (Godot's `Variant`). The `String` member is kept
outside the tagged union so it is always constructed/destroyed.

Supported types: `VARIANT_NIL`, `VARIANT_BOOL`, `VARIANT_INT`, `VARIANT_FLOAT`,
`VARIANT_STRING`, `VARIANT_VECTOR2`, `VARIANT_VECTOR3`, `VARIANT_QUATERNION`,
`VARIANT_TRANSFORM3D`, `VARIANT_OBJECT`, `VARIANT_DICTIONARY`, `VARIANT_ARRAY`.

| Method | Description |
|--------|-------------|
| `Variant()` | Nil. |
| `explicit Variant(bool/int/float/double/String/const char*/Vector2/Vector3/Quaternion/Transform3D/Object*)` | Construct from a value. |
| `Variant(const Variant&)` / `Variant(Variant&&)` / `operator=` | Copy / move / assign (all types). |
| `VariantType get_type() const` / `bool is_nil() const` / `bool is_valid() const` | Type info. |
| `is_bool()` / `is_int()` / `is_float()` / `is_string()` / `is_vector2()` / `is_vector3()` / `is_quaternion()` / `is_transform3d()` / `is_object()` | Type checks. |
| `operator bool() const` | Truthiness (int/float/bool). |
| `int to_int() const` / `float to_float() const` / `const String& to_string() const` | Lossy getters. |
| `as_bool()` / `as_int()` / `as_float()` / `as_string()` / `as_vector2()` / `as_vector3()` / `as_quaternion()` / `as_transform3d()` / `as_object()` | Explicit typed getters (zero/default when type differs). |
| `operator==` / `!=` / `<` | Comparison. |
| `String string() const` | String representation. |
| `size_t hash() const` | Hash. |

## `List<T>`

Godot-style list (doubly-linked, wraps `std::list<T>`).

| Method | Description |
|--------|-------------|
| `List()` / `List(size_t count, const T& value = T())` / `List(std::initializer_list<T>)` | Construct. |
| `begin()` / `end()` / `cbegin()` / `cend()` / `rbegin()` / `rend()` | Iterators. |
| `bool is_empty() const` / `size_t size() const` / `void clear()` / `void resize(size_t, const T&)` | Capacity. |
| `front()` / `back()` | End access. |
| `push_back(...)` / `push_front(...)` / `pop_back()` / `pop_front()` | Insert/remove ends. |
| `insert(iterator, ...)` / `erase(iterator)` / `erase(it, it)` | Insert/erase. |
| `remove(const T&)` / `remove_if(Predicate)` | Remove by value/predicate. |
| `unique()` / `unique(BinaryPredicate)` | Remove consecutive duplicates. |
| `splice(iterator, List&)` / `splice(iterator, List&, iterator)` / `splice(iterator, List&, it, it)` | Splice. |
| `remove_and_swap(const T&)` | Remove and swap with next. |
| `sort()` / `sort(Compare)` / `reverse()` / `swap(List&)` | Sort/reverse/swap. |
| `bool has(const T&) const` / `size_t count(const T&) const` | Search. |
| `const std::list<T>& _data() const` | Underlying container. |

## `Set<T, Compare = std::less<T>>`

Sorted unique set (wraps `std::set<T>`).

| Method | Description |
|--------|-------------|
| `Set()` / `Set(const Compare&)` / `Set(std::initializer_list<T>)` / `Set(std::initializer_list<T>, const Compare&)` | Construct. |
| `begin()` / `end()` / `cbegin()` / `cend()` / `rbegin()` / `rend()` | Iterators. |
| `bool is_empty() const` / `size_t size() const` / `void clear()` | Capacity. |
| `insert(const T&)` / `insert(T&&)` / `insert(iterator, ...)` / `insert(InputIt, InputIt)` / `insert(std::initializer_list<T>)` | Insert. |
| `erase(const T&)` / `erase(iterator)` / `erase(iterator, iterator)` | Erase. |
| `bool has(const T&) const` / `size_t count(const T&) const` / `find(...)` | Search. |
| `lower_bound(const T&)` / `upper_bound(const T&)` / `equal_range(const T&)` | Bounds. |
| `operator==` / `!=` / `<` / `<=` / `>` / `>=` | Comparison. |
| `swap(Set&)` / `key_comp()` / `value_comp()` | Utility. |
| `const std::set<T, Compare>& _data() const` | Underlying container. |

## `Dictionary<K, V, Hash = std::hash<K>, KeyEqual = std::equal_to<K>>`

Key-value map (wraps `std::unordered_map<K,V>`). Type alias:
`using StringDictionary = Dictionary<String, Variant>;`

| Method | Description |
|--------|-------------|
| `Dictionary()` / `Dictionary(size_t, const Hash&, const KeyEqual&)` / `Dictionary(std::initializer_list<value_type>)` | Construct. |
| `begin()` / `end()` / `cbegin()` / `cend()` | Iterators. |
| `bool is_empty() const` / `size_t size() const` / `void clear()` | Capacity. |
| `insert(const value_type&)` / `insert(value_type&&)` / `insert(iterator, ...)` / `insert(InputIt, InputIt)` / `insert(std::initializer_list<value_type>)` | Insert. |
| `void set(const K& key, const V& value)` / `set(const K&, V&&)` | Insert or assign (Godot-style). |
| `erase(const K&)` / `erase(iterator)` / `erase(iterator, iterator)` | Erase. |
| `bool has(const K&) const` / `size_t count(const K&) const` / `find(...)` | Search. |
| `equal_range(const K&)` | Range. |
| `V& operator[](const K&)` / `V& operator[](K&&)` / `const V& at(const K&) const` / `V& at(const K&)` | Access. |
| `V get(const K& key, const V& default = V()) const` | Get with default. |
| `V get_and_erase(const K& key, const V& default = V())` | Get and remove. |
| `bool erase_with_value(const K& key, V& out)` | Remove and return value. |
| `template <typename Container = List<K>> Container keys() const` | Keys. |
| `template <typename Container = List<V>> Container values() const` | Values. |
| `void merge(const Dictionary&)` / `merge(const Dictionary&, bool overwrite)` | Merge. |
| `swap(Dictionary&)` / `reserve(size_t)` / `bucket_count()` / `load_factor()` / `rehash(size_t)` | Utility. |
| `const std::unordered_map<K, V, Hash, KeyEqual>& _data() const` | Underlying container. |

---

# Scene — Resources

## `Resource`

Base class for all resources. Reference-counted data objects shareable between
nodes.

| Method | Description |
|--------|-------------|
| `void set_resource_name(const String&)` / `String get_resource_name() const` | Human-readable name (Godot `resource_name`). |

## `Mesh`

Base class for all mesh types. Holds vertex/normal/index arrays, a version
counter (bumped on every geometry change so renderers can invalidate their GPU
cache), and per-surface materials.

| Enum | Values |
|------|--------|
| `SurfaceFormat` | `SURFACE_FORMAT_VS`=0, `SURFACE_FORMAT_GS`=1, `SURFACE_FORMAT_INS`=2 |
| `PrimitiveType` | `PRIMITIVE_POINTS`=0, `PRIMITIVE_LINES`=1, `PRIMITIVE_LINE_STRIP`=2, `PRIMITIVE_LINE_LOOP`=3, `PRIMITIVE_TRIANGLES`=4, `PRIMITIVE_TRIANGLE_STRIP`=5, `PRIMITIVE_TRIANGLE_FAN`=6 |
| `ArrayFormat` | `ARRAY_FORMAT_VERTEX`=1, `NORMAL`=2, `TANGENT`=4, `COLOR`=8, `TEX_UV`=16, `TEX_UV2`=32, `BONES`=64, `WEIGHTS`=128, `INDEX`=256 |
| `ArrayCompress` | `ARRAY_COMPRESS_NONE`=0, … (bit flags, `ARRAY_COMPRESS_DEFAULT`=2194432 = all except vertices) |
| `VertexAttribute` | `VERTEX_POSITION`=0, `VERTEX_NORMAL`=1, `VERTEX_TEX_UV`=2, `VERTEX_COLOR`=3 |

| Method | Description |
|--------|-------------|
| `int get_surface_count() const` | Number of surfaces. |
| `void clear_surfaces()` | Remove all surfaces. |
| `PrimitiveType get_primitive_type() const` | Primitive type. |
| `void update_surface_aabb(int surface = 0)` | Update a surface's AABB. |
| `Transform3D get_surface_transform(int surface = 0) const` / `set_surface_transform(int, const Transform3D&)` | Surface transform. |
| `size_t get_vertex_count() const` / `get_index_count() const` | Counts. |
| `const std::vector<Vector3>& get_vertices() const` / `get_normals() const` | Surface-0 vertex data. |
| `const std::vector<int>& get_indices() const` / `const std::vector<Vector2>& get_uvs() const` | Surface-0 indices / UVs. |
| `const std::vector<Vector3>& get_surface_vertices(int) const` / `get_surface_normals(int)` / `get_surface_indices(int)` / `get_surface_uvs(int)` | Per-surface geometry (out-of-range → empty). |
| `Ref<Material> surface_get_material(int) const` / `void surface_set_material(int, const Ref<Material>&)` | Per-surface material. |
| `AABB get_aabb() const` | Smallest AABB enclosing the mesh in local space. |
| `uint32_t get_version() const` | Data version (bumped on geometry change). |

## `Material`

Simplified `StandardMaterial3D`: albedo + metallic/roughness/specular/emissive
factors.

| Property | Type | Default | Godot |
|----------|------|---------|-------|
| `albedo` | Color | white (1,1,1,1) | `albedo_color` |
| `albedo_texture` | Ref<Texture> | null | `albedo_texture` |
| `metallic` | float | 0.0 | `metallic` |
| `roughness` | float | 1.0 | `roughness` |
| `metallic_specular` | float | 0.5 | `metallic_specular` |
| `emissive` | Color | black (0,0,0,1) | `emission` |
| `emission_energy` | float | 1.0 | `emission_energy` |
| `emission_enabled` | bool | false | `emission_enabled` |
| `flags` | int | 0 | `flags` |

| Method | Description |
|--------|-------------|
| `set_albedo(const Color&)` / `get_albedo()` | Albedo color. |
| `set_albedo_texture(const Ref<Texture>&)` / `get_albedo_texture()` | Albedo texture. |
| `set_metallic(float)` / `get_metallic()` | Metallic (0=dielectric, 1=metal). |
| `set_roughness(float)` / `get_roughness()` | Roughness (0=smooth, 1=rough). |
| `set_metallic_specular(float)` / `get_metallic_specular()` | Specular intensity. |
| `set_emissive(const Color&)` / `get_emissive()` | Emissive color. |
| `set_emission_energy(float)` / `get_emission_energy()` | Emission energy. |
| `set_emission_enabled(bool)` / `is_emission_enabled()` | Emission on/off. |
| `set_flags(int)` / `get_flags()` | Raw flags bitmask. |
| `set_flag(Flags, bool)` / `get_flag(Flags)` | Set/clear a single flag. |

`Flags` enum (bit positions; only `FLAG_USE_VERTEX_LIGHTING` is wired to the
shader, the rest are stored): `FLAG_UNSHADED`=0, `FLAG_USE_VERTEX_LIGHTING`=1,
`FLAG_DISABLE_DEPTH_TEST`=2, `FLAG_ALBEDO_FROM_VERTEX_COLOR`=3,
`FLAG_SRGB_VERTEX_COLOR`=4, `FLAG_USE_POINT_SIZE`=5, `FLAG_FIXED_SIZE`=6,
`FLAG_BILLBOARD_KEEP_SCALE`=7, `FLAG_UV1_USE_TRIPLANAR`=8,
`FLAG_UV2_USE_TRIPLANAR`=9, `FLAG_AO_ON_UV2`=11, `FLAG_EMISSION_ON_UV2`=12,
`FLAG_USE_ALPHA_SCISSOR`=13, `FLAG_TRIPLANAR_USE_WORLD`=10,
`FLAG_ALBEDO_TEXTURE_FORCE_SRGB`=14, `FLAG_DONT_RECEIVE_SHADOWS`=15,
`FLAG_ENSURE_CORRECT_NORMALS`=16, `FLAG_USE_SHADOW_TO_OPACITY`=18,
`FLAG_ALBEDO_TEXTURE_SDF`=19, `FLAG_MAX`=20.

## `Image`

Native image data type (CPU RGBA). File loading limited to PNG via
`load_png()`. No color management (no sRGB→linear).

| Method | Description |
|--------|-------------|
| `Image()` / `~Image()` | Construct. |
| `Error load_png(const String& p_path)` | Load PNG (OK / ERR_FILE_NOT_FOUND / ERR_INVALID_DATA). |
| `void create(int width, int height)` | Create/resize (clears data). |
| `void fill(const Color&)` | Clear to a color. |
| `void set_pixel(int x, int y, const Color&)` / `Color get_pixel(int x, int y) const` | Pixel access (out-of-range clamped). |
| `void set_pixelv(const Vector2&, const Color&)` / `Color get_pixelv(const Vector2&) const` | Pixel access by Vector2. |
| `int get_width() const` / `get_height() const` / `Vector2 get_size() const` | Size. |
| `bool is_empty() const` / `is_invisible() const` | Empty. |
| `const uint8_t* get_data() const` / `size_t get_data_size() const` / `int get_bytes_per_pixel() const` | Raw RGBA (4 bytes/pixel, row-major, top-to-bottom). |
| `int get_version() const` | Version (bumped on mutation). |
| `void flip_x()` / `flip_y()` | Flip. |

## `Texture`

Base texture: wraps an `Image`, uploaded to the GPU by the renderer.

| Method | Description |
|--------|-------------|
| `Texture()` / `~Texture()` | Construct. |
| `int get_flags() const` / `set_flags(int)` | Flags (default 4; bit 0 = filter, bit 1 = mipmaps). |
| `Vector2 get_size() const` / `int get_width() const` / `get_height() const` | Size (from image). |
| `bool has_alpha() const` | Always true (RGBA). |
| `const Image* get_image_ptr() const` | Wrapped image. |

### `ImageTexture`

A `Texture` based on an `Image`.

| Method | Description |
|--------|-------------|
| `void create(int width, int height, int flags = 4)` | Create empty texture of given size. |
| `void create_from_image(const Ref<Image>&, int flags = 4)` | Attach an image. |
| `void set_data(const Ref<Image>&)` | Replace the underlying image. |
| `const Ref<Image>& get_image() const` | The image. |
| `float get_lossy_quality() const` / `set_lossy_quality(float)` | Lossy quality (default 0.7; unused by renderer). |
| `int get_storage() const` / `set_storage(int)` | Storage (default 0; unused). |
| `void set_size_override(const Vector2&)` | Size override (ignored). |

## Primitive meshes

All are single-surface meshes with Godot 3.6 property names/defaults and
per-vertex UVs. Each exposes `get_surface_count()` (=1), `get_vertex_count()`,
`get_index_count()`, and `get_vertices()` / `get_normals()` / `get_indices()` /
`get_uvs()`.

### `BoxMesh`

| Property | Type | Default | Godot |
|----------|------|---------|-------|
| `size` | Vector3 | (1,1,1) | `size` |
| `subdivisions` | int | 1 | `subdivisions` |

| Method | Description |
|--------|-------------|
| `set_size(const Vector3&)` / `get_size()` | Size. |
| `set_subdivisions(int)` / `get_subdivisions()` | Subdivisions. |

### `SphereMesh`

| Property | Type | Default | Godot |
|----------|------|---------|-------|
| `radius` | float | 1.0 | `radius` |
| `height` | float | 2.0 | `height` |
| `is_hemisphere` | bool | false | `is_hemisphere` |
| `radial_segments` | int | 64 | `radial_segments` |
| `rings` | int | 32 | `rings` |

| Method | Description |
|--------|-------------|
| `set_radius(float)` / `get_radius()` | Radius. |
| `set_height(float)` / `get_height()` | Full height. |
| `set_is_hemisphere(bool)` / `get_is_hemisphere()` | Hemisphere. |
| `set_radial_segments(int)` / `get_radial_segments()` | Radial segments. |
| `set_rings(int)` / `get_rings()` | Rings. |

### `PlaneMesh`

| Property | Type | Default | Godot |
|----------|------|---------|-------|
| `size` | Vector2 | (2,2) | `size` |
| `subdivide_width` | int | 0 | `subdivide_width` |
| `subdivide_depth` | int | 0 | `subdivide_depth` |
| `center_offset` | Vector3 | (0,0,0) | `center_offset` |

| Method | Description |
|--------|-------------|
| `set_size(const Vector2&)` / `get_size()` | Width/depth. |
| `set_subdivide_width(int)` / `get_subdivide_width()` | Subdivide width. |
| `set_subdivide_depth(int)` / `get_subdivide_depth()` | Subdivide depth. |
| `set_center_offset(const Vector3&)` / `get_center_offset()` | Center offset. |

### `CapsuleMesh`

| Property | Type | Default | Godot |
|----------|------|---------|-------|
| `mid_height` | float | 1.0 | `mid_height` |
| `radial_segments` | int | 64 | `radial_segments` |
| `radius` | float | 1.0 | `radius` |
| `rings` | int | 8 | `rings` |

| Method | Description |
|--------|-------------|
| `set_mid_height(float)` / `get_mid_height()` | Cylindrical middle height (total = mid + 2·radius). |
| `set_radial_segments(int)` / `get_radial_segments()` | Radial segments. |
| `set_radius(float)` / `get_radius()` | Radius. |
| `set_rings(int)` / `get_rings()` | Rings. |

### `CylinderMesh`

Cylinder (or cone when a radius is 0).

| Property | Type | Default | Godot |
|----------|------|---------|-------|
| `bottom_radius` | float | 1.0 | `bottom_radius` |
| `height` | float | 2.0 | `height` |
| `radial_segments` | int | 64 | `radial_segments` |
| `rings` | int | 4 | `rings` |
| `top_radius` | float | 1.0 | `top_radius` |

| Method | Description |
|--------|-------------|
| `set_bottom_radius(float)` / `get_bottom_radius()` | Bottom radius. |
| `set_height(float)` / `get_height()` | Height. |
| `set_radial_segments(int)` / `get_radial_segments()` | Radial segments. |
| `set_rings(int)` / `get_rings()` | Rings. |
| `set_top_radius(float)` / `get_top_radius()` | Top radius. |

### `TorusMesh`

Torus lying flat (hole along +Y).

| Property | Type | Default | Godot |
|----------|------|---------|-------|
| `inner_radius` | float | 0.5 | `inner_radius` |
| `outer_radius` | float | 1.0 | `outer_radius` |
| `ring_segments` | int | 32 | `ring_segments` |
| `rings` | int | 64 | `rings` |

| Method | Description |
|--------|-------------|
| `set_inner_radius(float)` / `get_inner_radius()` | Inner radius. |
| `set_outer_radius(float)` / `get_outer_radius()` | Outer radius. |
| `set_ring_segments(int)` / `get_ring_segments()` | Tube cross-section segments. |
| `set_rings(int)` / `get_rings()` | Slices around centerline. |

## `ArrayMesh`

A `Mesh` built from attribute arrays, one surface at a time. Produced by the
OBJ/MTL importer; the natural choice for imported or procedurally assembled
multi-material geometry.

| Enum | Values |
|------|--------|
| `ArrayType` | `ARRAY_VERTEX`=0, `ARRAY_NORMAL`=1, `ARRAY_TANGENT`=2, `ARRAY_COLOR`=3, `ARRAY_TEX_UV`=4, `ARRAY_TEX_UV2`=5, `ARRAY_BONES`=6, `ARRAY_WEIGHTS`=7, `ARRAY_INDEX`=8, `ARRAY_MAX`=9 |
| `BlendShapeMode` | `BLEND_SHAPE_MODE_NORMALIZED`=0, `BLEND_SHAPE_MODE_RELATIVE`=1 (Godot default) |

Constants: `NO_INDEX_ARRAY = -1`, `ARRAY_WEIGHTS_SIZE = 4`.

**`SurfaceArrays`** — C++ equivalent of Godot's `Array arrays` parameter; one
field per `ArrayType` in enum order. `vertices` is mandatory; every other array
is optional (empty = attribute absent). When `indices` is non-empty the surface
is in index mode.

| Field | Type | Meaning |
|-------|------|---------|
| `vertices` | `std::vector<Vector3>` | `ARRAY_VERTEX` |
| `normals` | `std::vector<Vector3>` | `ARRAY_NORMAL` |
| `tangents` | `std::vector<float>` | `ARRAY_TANGENT` (4 floats each) |
| `colors` | `std::vector<Color>` | `ARRAY_COLOR` |
| `uvs` | `std::vector<Vector2>` | `ARRAY_TEX_UV` |
| `uvs2` | `std::vector<Vector2>` | `ARRAY_TEX_UV2` |
| `bones` | `std::vector<float>` | `ARRAY_BONES` (4 floats each) |
| `weights` | `std::vector<float>` | `ARRAY_WEIGHTS` (4 floats each) |
| `indices` | `std::vector<int>` | `ARRAY_INDEX` |

| Method | Description |
|--------|-------------|
| `Error add_surface_from_arrays(PrimitiveType, const SurfaceArrays&, int compress_flags = ARRAY_COMPRESS_DEFAULT)` | Create a new surface. OK, or ERR_INVALID_PARAMETER on bad data. |
| `void clear_surfaces()` | Remove all surfaces. |
| `int surface_get_array_index_len(int) const` | Index array length. |
| `int surface_get_array_len(int) const` | Vertex count. |
| `int surface_get_format(int) const` | `ArrayFormat` mask of present arrays. |
| `String surface_get_name(int) const` / `void surface_set_name(int, const String&)` | Surface name. |
| `int surface_find_by_name(const String&) const` | First surface with name, or -1. |
| `void surface_remove(int)` | Remove a surface. |
| `PrimitiveType surface_get_primitive_type(int) const` | Surface primitive type. |
| `Ref<Material> surface_get_material(int) const` / `void surface_set_material(int, const Ref<Material>&)` | Per-surface material. |
| `void add_blend_shape(const String&)` / `clear_blend_shapes()` / `int get_blend_shape_count() const` / `String get_blend_shape_name(int) const` / `void set_blend_shape_name(int, const String&)` | Blend shapes (names only). |
| `set_blend_shape_mode(BlendShapeMode)` / `get_blend_shape_mode()` | Blend shape mode. |
| `set_custom_aabb(const AABB&)` / `get_custom_aabb()` | Custom AABB (frustum culling only). |
| `int get_surface_count() const` / `size_t get_vertex_count() const` / `get_index_count() const` | Counts. |
| `get_vertices()` / `get_normals()` / `get_indices()` / `get_uvs()` | Surface-0 accessors. |
| `get_surface_vertices(int)` / `get_surface_normals(int)` / `get_surface_indices(int)` / `get_surface_uvs(int)` | Per-surface accessors. |
| `AABB get_aabb() const` | Smallest AABB enclosing all surfaces. |

---

# Scene — Nodes

## `Node`

Base class for all scene objects. Tree-owned: parent/children, name, groups,
owner, `queue_free`, and `_process` / `_physics_process` callbacks.

| Enum | Values |
|------|--------|
| `ProcessMode` | `PROCESS_MODE_INHERIT`=0, `PROCESS_MODE_ALWAYS`=1, `PROCESS_MODE_PAUSABLE`=2 |
| `Notification` | `NOTIFICATION_ENTER_TREE`=100, `NOTIFICATION_EXIT_TREE`=101, `NOTIFICATION_READY`=102, `NOTIFICATION_POST_ENTER_TREE`=103, `NOTIFICATION_POST_EXIT_TREE`=104, `NOTIFICATION_PAUSED`=105, `NOTIFICATION_UNPAUSED`=106 |

| Method | Description |
|--------|-------------|
| `Node()` / `~Node()` | Construct. |
| `String get_class_name() const` | "Node". |
| `void set_name(const String&)` / `String get_name() const` | Name. |
| `void set_filename(const String&)` / `String get_filename() const` | File name (Godot `filename`). |
| `void set_unique_name_in_owner(bool)` / `bool is_unique_name_in_owner() const` | Unique name in owner. |
| `void set_physics_interpolation_mode(int)` / `int get_physics_interpolation_mode() const` | Physics interpolation mode (0 = off). |
| `void add_child(Node*, bool p_force_readable_name = false)` | Add child. |
| `void remove_child(Node*)` | Remove child. |
| `Node* get_parent() const` / `const List<Node*>& get_children() const` | Parent / children. |
| `Node* get_child(int) const` / `int get_child_count() const` | Child by index / count. |
| `Node* find_node(const String& mask, bool recursive = true, bool owned = true) const` | Find by name mask. |
| `Node* find_parent(const String& mask) const` | Find parent by name mask. |
| `NodePath get_path() const` / `NodePath get_path_to(Node*) const` | Path. |
| `void set_owner(Node*)` / `Node* get_owner() const` | Owner. |
| `void add_to_group(const String&, bool persistent = false)` / `void remove_from_group(const String&)` / `bool is_in_group(const String&) const` / `const Set<String>& get_groups() const` | Groups. |
| `void set_process(bool)` / `bool is_processing() const` | Process on/off. |
| `void set_process_priority(int)` / `int get_process_priority() const` | Process priority. |
| `void set_physics_process(bool)` / `bool is_physics_processing() const` | Physics process on/off. |
| `set_process_input(bool)` / `is_processing_input()` / `set_process_unhandled_input(bool)` / `is_processing_unhandled_input()` / `set_process_unhandled_key_input(bool)` / `is_processing_unhandled_key_input()` | Input processing flags. |
| `bool can_process() const` | Whether this node should process. |
| `float get_process_delta_time() const` / `float get_physics_process_delta_time() const` | Last delta. |
| `void reset_physics_interpolation()` | Reset physics interpolation. |
| `void set_pause_mode(ProcessMode)` / `ProcessMode get_pause_mode() const` | Pause mode. |
| `bool is_inside_tree() const` / `bool is_ready() const` | Tree state. |
| `void queue_free()` | Deferred delete. |
| `virtual void _enter_tree()` / `_exit_tree()` / `_ready()` / `_process(float)` / `_physics_process(float)` | Lifecycle / process callbacks (override). |
| `virtual void _input(const SDLWindow::InputState&)` / `_unhandled_input(const SDLWindow::InputState&)` / `_unhandled_key_input(const SDLWindow::InputState&)` | Input callbacks (override). |
| `void set_tree(SceneTree*)` / `SceneTree* get_tree() const` | Tree reference. |
| `void process(float)` / `void physics_process(float)` | Process (called by SceneTree). |
| `void notification(int)` | Notification. |

### `NodePath`

Path to a node in the scene tree.

| Method | Description |
|--------|-------------|
| `NodePath()` / `NodePath(const String& path)` | Construct (parses path). |
| `String string() const` / `bool is_empty() const` | String form / empty. |

## `SceneTree`

Manages the active scene. Not a resource; the application owns the instance.

| Method | Description |
|--------|-------------|
| `SceneTree()` / `~SceneTree()` | Construct. |
| `static SceneTree* get_singleton()` | Active tree (Engine-registered, else a standalone fallback). |
| `static void set_active_tree(SceneTree*)` | Register the active tree (nullptr to unregister). |
| `static SceneTree* get_active_tree()` | Active tree. |
| `void set_root(Node*)` / `Node* get_root() const` | Root node. |
| `void process(float)` / `void physics_process(float)` | Process the tree. |
| `void set_pause(bool)` / `bool is_paused() const` | Pause. |
| `void set_auto_accept_quit(bool)` / `bool is_auto_accept_quit() const` | Accept quit signal (default true). |
| `void set_debug_collisions_hint(bool)` / `is_debug_collisions_hint()` | Debug collisions (default false). |
| `void set_debug_navigation_hint(bool)` / `is_debug_navigation_hint()` | Debug navigation (default false). |
| `void set_physics_interpolation(bool)` / `is_physics_interpolation()` | Physics interpolation (default false). |
| `void set_quit_on_go_back(bool)` / `is_quit_on_go_back()` | Quit on go-back (default true). |
| `Node* get_node(const NodePath&) const` | Get node by path. |
| `List<Node*> get_nodes_in_group(const String&) const` | Nodes in a group. |
| `void dispatch_input(const SDLWindow::InputState&)` | Dispatch polled input (root first, then depth-first). |
| `void queue_node_for_free(Node*)` | Queue a node for deferred deletion. |
| `void _process_queued_frees()` | Process queued frees at end of frame. |

## `Spatial`

Base class for all 3D nodes.

| Method | Description |
|--------|-------------|
| `Spatial()` / `~Spatial()` | Construct. |
| `void set_transform(const Transform3D&)` / `Transform3D get_transform() const` | Local transform. |
| `void set_position(const Vector3&)` / `Vector3 get_position() const` | Position. |
| `void set_rotation(const Vector3&)` / `Vector3 get_rotation() const` | Rotation (Euler, radians). |
| `void set_rotation_degrees(const Vector3&)` / `Vector3 get_rotation_degrees() const` | Rotation in degrees. |
| `void set_scale(const Vector3&)` / `Vector3 get_scale() const` | Scale. |
| `void set_global_transform(const Transform3D&)` / `Transform3D get_global_transform() const` | Global transform. |
| `Vector3 get_global_position() const` / `get_global_rotation() const` | Global position / rotation. |
| `void translate(const Vector3&)` / `global_translate(const Vector3&)` | Translate. |
| `void rotate(const Vector3& axis, float angle)` / `global_rotate(const Vector3& axis, float angle)` | Rotate about axis. |
| `rotate_x(float)` / `rotate_y(float)` / `rotate_z(float)` | Rotate about axis. |
| `void rotate_object_local(const Vector3& axis, float angle)` | Rotate object-local. |
| `void scale_object_local(const Vector3& scale)` | Scale object-local. |
| `void look_at(const Vector3& target, const Vector3& up = AXIS_Y)` | Look at target. |
| `void look_at_from_position(const Vector3& position, const Vector3& target, const Vector3& up = AXIS_Y)` | Look at from position. |
| `void set_visible(bool)` / `bool is_visible() const` / `show()` / `hide()` | Visibility. |
| `bool is_visible_in_tree() const` | Visible in tree. |
| `void set_as_toplevel(bool)` / `bool is_set_as_toplevel() const` | Toplevel mode. |
| `void set_notify_transform(bool)` / `is_transform_notification_enabled()` / `set_notify_local_transform(bool)` / `is_local_transform_notification_enabled()` | Transform notifications. |
| `void set_lod_range(float)` / `float get_lod_range() const` | LOD range (default 10.0). |
| `void set_merging_mode(MergingMode)` / `MergingMode get_merging_mode() const` | Merging mode. |
| `Spatial* get_parent_spatial() const` | Nearest Spatial parent. |
| `Vector3 to_global(const Vector3& local) const` / `Vector3 to_local(const Vector3& global) const` | Coordinate conversion. |
| `void set_identity()` | Reset transform. |

## `Camera`

Defines the viewpoint used by a `Viewport`.

| Property | Type | Default | Godot |
|----------|------|---------|-------|
| `projection` | ProjectionType | `PROJECTION_PERSPECTIVE` | `projection_mode` |
| `fov` | float | 70.0 (deg) | `fov` |
| `near_clip` | float | 0.05 | `near` |
| `far_clip` | float | 100.0 | `far` |
| `ortho_size` | float | 1.0 | `size` |
| `affect_lod` | bool | true | `affect_lod` |
| `cull_mask` | int | 1048575 | `cull_mask` |
| `current` | bool | false | `current` |
| `doppler_tracking` | int | 0 | `doppler_tracking` |
| `frustum_offset` | Vector2 | (0,0) | `frustum_offset` |
| `h_offset` / `v_offset` | float | 0.0 | `h_offset` / `v_offset` |
| `keep_aspect` | int | 1 | `keep_aspect` |

`ProjectionType`: `PROJECTION_PERSPECTIVE`=0, `PROJECTION_ORTHOGONAL`=1.

| Method | Description |
|--------|-------------|
| `set_projection(ProjectionType)` / `get_projection()` | Projection mode. |
| `set_fov(float)` / `get_fov()` | Vertical FOV (degrees). |
| `set_near(float)` / `get_near()` / `set_far(float)` / `get_far()` | Near/far planes. |
| `set_size(float)` / `get_size()` | Ortho vertical extent. |
| `set_affect_lod(bool)` / `is_affect_lod()` | Affect LOD. |
| `set_cull_mask(int)` / `get_cull_mask()` | Cull mask. |
| `set_current(bool)` / `is_current()` | Current camera. |
| `set_doppler_tracking(int)` / `get_doppler_tracking()` | Doppler tracking. |
| `set_frustum_offset(const Vector2&)` / `get_frustum_offset()` | Frustum offset. |
| `set_h_offset(float)` / `get_h_offset()` / `set_v_offset(float)` / `get_v_offset()` | View offsets. |
| `set_keep_aspect(int)` / `get_keep_aspect()` | Keep aspect. |
| `Transform3D get_view_transform() const` | View matrix (world → camera). |
| `Matrix get_projection_matrix(float aspect) const` | Projection matrix for current settings + aspect. |

## `Light`

Abstract base for all light nodes. Inherits `Spatial` (world position +
direction = local −Z). Carries common light parameters; concrete lights override
`to_light_info()`.

### `LightInfo`

Renderer-oriented description of one light.

| Field | Type | Default | Meaning |
|-------|------|---------|---------|
| `type` | int | 0 | 0 = directional, 1 = omni, 2 = spotlight |
| `position` | Vector3 | (0,0,0) | World-space origin (omni/spot only) |
| `direction` | Vector3 | (0,0,0) | World-space: directional = toward light; spotlight = cone axis |
| `color` | Color | black | `light_color * light_energy` |
| `range` | float | 0.0 | Range in world units (0 = infinite) |
| `cos_angle` | float | 1.0 | Spotlight cos(half-angle); 1.0 = no cone |

| Method | Description |
|--------|-------------|
| `Light()` / `~Light()` | Construct. |
| `Vector3 get_world_emit_direction() const` | World-space emit direction (local −Z). |
| `Vector3 get_world_position() const` | World-space origin. |
| `virtual LightInfo to_light_info() const = 0` | Convert to renderer LightInfo. |

Common light parameters (Godot defaults) with accessors:

| Property | Type | Default | Godot |
|----------|------|---------|-------|
| `editor_only` | bool | false | `editor_only` |
| `light_bake_mode` | int | 0 | `bake_mode` |
| `light_color` | Color | white | `light_color` |
| `light_cull_mask` | int | 0xFFFFFFFF | `light_cull_mask` |
| `light_energy` | float | 1.0 | `light_energy` |
| `light_indirect_energy` | float | 1.0 | `light_indirect_energy` |
| `light_negative` | bool | false | `light_negative` |
| `light_size` | float | 0.0 | `light_size` |
| `light_specular` | float | 0.5 | `light_specular` |
| `shadow_bias` | float | 0.15 | `shadow_bias` |
| `shadow_color` | Color | black | `shadow_color` |
| `shadow_contact` | float | 0.0 | `shadow_contact` |
| `shadow_enabled` | bool | false | `shadow_enabled` |
| `shadow_reverse_cull_face` | bool | false | `shadow_reverse_cull_face` |

| Method | Description |
|--------|-------------|
| `set_light_color(const Color&)` / `get_light_color()` | Light color. |
| `set_light_energy(float)` / `get_light_energy()` | Light energy. |
| `set_light_bake_mode(int)` / `get_light_bake_mode()` | Bake mode. |
| `set_light_cull_mask(int)` / `get_light_cull_mask()` | Cull mask. |
| `set_light_size(float)` / `get_light_size()` | Light size. |
| `set_light_specular(float)` / `get_light_specular()` | Specular. |
| `set_shadow_enabled(bool)` / `is_shadow_enabled()` | Shadow on/off. |
| `set_shadow_bias(float)` / `get_shadow_bias()` | Shadow bias. |
| `set_shadow_color(const Color&)` / `get_shadow_color()` | Shadow color. |

### `DirectionalLight`

Infinite parallel-ray light (sun/moon). Only direction matters.

| Method | Description |
|--------|-------------|
| `DirectionalLight()` / `~DirectionalLight()` | Construct. |
| `LightInfo to_light_info() const override` | type=0, direction = toward light. |

### `OmniLight`

Omnidirectional point light with distance attenuation.

| Property | Type | Default | Godot |
|----------|------|---------|-------|
| `omni_attenuation` | float | 1.0 | `attenuation` |
| `omni_range` | float | 5.0 | `range` |

| Method | Description |
|--------|-------------|
| `set_omni_attenuation(float)` / `get_omni_attenuation()` | Attenuation exponent. |
| `set_omni_range(float)` / `get_omni_range()` | Range. |
| `LightInfo to_light_info() const override` | type=1. |

### `Spotlight`

Cone-shaped light.

| Property | Type | Default | Godot |
|----------|------|---------|-------|
| `spot_angle` | float | 45.0 (deg) | `spot_angle` |
| `spot_angle_attenuation` | float | 1.0 | `spot_angle_attenuation` |
| `spot_attenuation` | float | 1.0 | `attenuation` |
| `spot_range` | float | 5.0 | `range` |

| Method | Description |
|--------|-------------|
| `set_spot_angle(float)` / `get_spot_angle()` | Cone half-angle (degrees). |
| `set_spot_angle_attenuation(float)` / `get_spot_angle_attenuation()` | Cone edge attenuation. |
| `set_spot_attenuation(float)` / `get_spot_attenuation()` | Distance attenuation. |
| `set_spot_range(float)` / `get_spot_range()` | Range. |
| `LightInfo to_light_info() const override` | type=2, cone axis + cos_angle. |

## `MeshInstance`

Displays a mesh in 3D space.

| Method | Description |
|--------|-------------|
| `MeshInstance()` / `~MeshInstance()` | Construct. |
| `void set_mesh(const Ref<Mesh>&)` / `Ref<Mesh> get_mesh() const` | Mesh. |
| `void set_surface_material(const Ref<Material>&)` / `Ref<Material> get_surface_material() const` | Surface material override (single slot). |
| `void set_texture(const Ref<Texture>&)` / `Ref<Texture> get_texture() const` | Texture (single slot). |
| `set_cast_shadow(CastingMode)` / `get_cast_shadow()` | Casting mode. |
| `set_receive_shadow(bool)` / `has_receive_shadow()` | Receive shadow. |
| `set_software_skinning_transform_normals(bool)` / `is_software_skinning_transform_normals()` | Software skinning normals (default true). |

`CastingMode`: `CASTING_SHADOWS_DISABLED`=0, `CASTING_SHADOWS_OMNI`=1,
`CASTING_SHADOWS_DIRECTIONAL`=2.

## `LOD`

Discrete level-of-detail. Automatically shows/hides `Spatial` children based on
camera distance. Children occupy cumulative distance bands (each band's width is
the child's `lod_range`, default 10). Exactly one child visible at any distance.

| Method | Description |
|--------|-------------|
| `LOD()` | Construct. |
| `void set_hysteresis(float)` / `float get_hysteresis() const` | Hysteresis (default 1.0). |
| `void set_lod_priority(int)` / `int get_lod_priority() const` | Update rate (default 0 = every frame). |
| `int get_current_level() const` | Current level index, or -1 if all hidden. |

## `Viewport`

Renders its subtree through a pluggable `Renderer`. The root viewport owns the
window's renderer; child scenes hang off it.

| Method | Description |
|--------|-------------|
| `Viewport()` / `~Viewport()` | Construct. |
| `void attach_renderer(std::unique_ptr<Renderer>)` | Attach a rendering backend (takes ownership). |
| `Renderer* get_renderer() const` | Renderer. |
| `Error initialize_rendering(int width, int height)` | Compile programs / set up fixed state. |
| `void set_clear_color(const Color&)` / `Color get_clear_color() const` | Clear color (default (0.25,0.30,0.35)). |
| `void update_viewport_size(int width, int height)` | Update size (call after resize). |
| `void set_camera(Camera*)` / `Camera* get_camera() const` | Camera (explicit, else first in subtree). |
| `void render_frame()` | Render one frame. |

---

# Physics

## `Shape`

Base class for collision shapes. Shapes are resources, so one shape can be
shared by several bodies.

| Property | Type | Default | Godot |
|----------|------|---------|-------|
| `margin` | float | 0.04 | `margin` |

| Method | Description |
|--------|-------------|
| `void set_margin(float)` / `float get_margin() const` | Collision margin. |

### `BoxShape`

| Property | Type | Default | Godot |
|----------|------|---------|-------|
| `extents` | Vector3 | (1,1,1) | `extents` |

| Method | Description |
|--------|-------------|
| `void set_extents(const Vector3&)` / `const Vector3& get_extents() const` | Half extents (full size = 2×extents). |

### `SphereShape`

| Property | Type | Default | Godot |
|----------|------|---------|-------|
| `radius` | float | 1.0 | `radius` |

| Method | Description |
|--------|-------------|
| `void set_radius(float)` / `float get_radius() const` | Radius. |

### `CapsuleShape`

| Property | Type | Default | Godot |
|----------|------|---------|-------|
| `height` | float | 1.0 | `height` |
| `radius` | float | 1.0 | `radius` |

| Method | Description |
|--------|-------------|
| `void set_height(float)` / `float get_height() const` | Cylindrical middle height (total = height + 2·radius). |
| `void set_radius(float)` / `float get_radius() const` | Radius. |

### `CylinderShape`

Cylinder centered on origin, axis along Y.

| Property | Type | Default | Godot |
|----------|------|---------|-------|
| `height` | float | 2.0 | `height` |
| `radius` | float | 1.0 | `radius` |

| Method | Description |
|--------|-------------|
| `void set_height(float)` / `float get_height() const` | Full height. |
| `void set_radius(float)` / `float get_radius() const` | Radius. |

## `CollisionObject`

Base class for physics objects. Inherits `Spatial`; carries collision
layer/mask plus the shape-owner machinery.

| Property | Type | Default | Godot |
|----------|------|---------|-------|
| `collision_layer` | int | 1 | `collision_layer` |
| `collision_mask` | int | 1 | `collision_mask` |
| `input_capture_on_drag` | bool | false | `input_capture_on_drag` |
| `input_ray_pickable` | bool | true | `input_ray_pickable` |

| Method | Description |
|--------|-------------|
| `get_collision_layer()` / `set_collision_layer(int)` / `get_collision_mask()` / `set_collision_mask(int)` | Layer/mask. |
| `get_collision_layer_bit(int)` / `set_collision_layer_bit(int, bool)` / `get_collision_mask_bit(int)` / `set_collision_mask_bit(int, bool)` | Bit access. |
| `get_input_capture_on_drag()` / `set_input_capture_on_drag(bool)` / `get_input_ray_pickable()` / `set_input_ray_pickable(bool)` | Input pickability. |
| `int create_shape_owner()` | Create a shape owner (id starts at 1). |
| `bool is_shape_owner(int) const` | Is shape owner. |
| `shape_owner_add_shape(int, const Ref<Shape>&)` / `shape_owner_remove_shape(int, const Ref<Shape>&)` | Add/remove shape. |
| `Ref<Shape> shape_owner_get_shape(int, int) const` / `int shape_owner_get_shape_count(int) const` | Get shape / count. |
| `shape_owner_set_transform(int, const Transform3D&)` / `shape_owner_get_transform(int) const` | Owner transform. |
| `shape_owner_set_disabled(int, bool)` / `is_shape_owner_disabled(int) const` | Disable owner. |
| `void shape_owner_clear_shapes(int)` | Clear shapes. |
| `void remove_shape_owner(int)` | Remove a shape owner. |
| `std::vector<ShapeEntry> get_shape_entries() const` | Flat (shape, local_transform) pairs. |
| `std::vector<Ref<Shape>> get_shapes() const` | Flat shape list. |

`ShapeEntry` — `{ Ref<Shape> shape; Transform3D transform{identity}; }`.

## `CollisionShape`

A node that holds a collision `Shape` resource. Inherits `Spatial` (like Godot
3.6). Normally a child of a `PhysicsBody`; while in the tree it registers itself
as a shape owner of its `CollisionObject` parent. The node's transform is the
shape's local offset/rotation.

| Method | Description |
|--------|-------------|
| `CollisionShape()` / `~CollisionShape()` | Construct. |
| `void set_shape(const Ref<Shape>&)` / `Ref<Shape> get_shape() const` | Shape resource. |
| `void set_disabled(bool)` / `bool is_disabled() const` | Disabled flag. |

## `PhysicsBody`

Base class for all physics bodies. Inherits `CollisionObject`. Carries a
primary shape plus CollisionShape children; shared friction/bounce.

| Property | Type | Default | Godot |
|----------|------|---------|-------|
| `friction` | float | 0.5 | `friction` |
| `bounce` | float | 0.0 | `bounce` |

| Method | Description |
|--------|-------------|
| `PhysicsBody()` / `~PhysicsBody()` | Construct. |
| `virtual bool is_dynamic() const` | True for RigidBody. |
| `virtual float get_mass() const` | Mass (kg) (overridden by RigidBody). |
| `void set_shape(const Ref<Shape>&)` / `Ref<Shape> get_shape() const` / `void clear_shape()` | Primary shape. |
| `float get_friction() const` / `set_friction(float)` | Friction. |
| `float get_bounce() const` / `set_bounce(float)` | Bounce. |
| `std::vector<ShapeEntry> collect_shapes() const` | All shapes + local transforms. |

## `RigidBody`

Dynamically simulated body. The node owns the physics properties; while in the
tree the PhysicsServer keeps its Bullet body in sync. The node is **not** the
source of truth for dynamic bodies.

| Property | Type | Default | Godot |
|----------|------|---------|-------|
| `mass` | float | 1.0 | `mass` |
| `constant_linear_velocity` | Vector3 | (0,0,0) | `constant_linear_velocity` |
| `constant_angular_velocity` | Vector3 | (0,0,0) | `constant_angular_velocity` |
| `linear_damping` | float | 0.0 | `linear_damping` |
| `angular_damping` | float | 0.0 | `angular_damping` |

| Method | Description |
|--------|-------------|
| `RigidBody()` / `~RigidBody()` | Construct. |
| `void set_mass(float)` / `float get_mass() const override` | Mass (kg). |
| `bool is_dynamic() const override` | True. |
| `set_constant_linear_velocity(const Vector3&)` / `get_constant_linear_velocity()` | Constant linear velocity. |
| `set_constant_angular_velocity(const Vector3&)` / `get_constant_angular_velocity()` | Constant angular velocity. |
| `set_linear_damping(float)` / `get_linear_damping()` | Linear damping. |
| `set_angular_damping(float)` / `get_angular_damping()` | Angular damping. |
| `Vector3 get_velocity() const` | Linear velocity (world-space). |

## `StaticBody`

A body that doesn't move under physics simulation. Useful for floors and walls.
Never simulated, but participates in collision as a solid.

| Property | Type | Default | Godot |
|----------|------|---------|-------|
| `constant_linear_velocity` | Vector3 | (0,0,0) | `constant_linear_velocity` |
| `constant_angular_velocity` | Vector3 | (0,0,0) | `constant_angular_velocity` |

| Method | Description |
|--------|-------------|
| `StaticBody()` / `~StaticBody()` | Construct. |
| `set_constant_linear_velocity(const Vector3&)` / `get_constant_linear_velocity()` | Velocity set each step. |
| `set_constant_angular_velocity(const Vector3&)` / `get_constant_angular_velocity()` | Angular velocity set each step. |

## `KinematicBody`

User-controlled body. Not affected by physics; to other bodies it behaves like a
static body. The node's transform is the source of truth.

| Property | Type | Default | Godot |
|----------|------|---------|-------|
| `axis_lock[3]` | bool | false | `axis_lock_x/y/z` |
| `move_lock[3]` | bool | false | `move_lock_x/y/z` |
| `collision_safe_margin` | float | 0.001 | `collision_safe_margin` |

| Method | Description |
|--------|-------------|
| `KinematicBody()` / `~KinematicBody()` | Construct. |
| `void set_axis_lock(int axis, bool)` / `bool get_axis_lock(int axis) const` | Axis lock. |
| `void set_move_lock(int axis, bool)` / `bool get_move_lock(int axis) const` | Move lock. |
| `float get_collision_safe_margin() const` / `set_collision_safe_margin(float)` | Safe margin. |
| `Vector3 move_and_slide(const Vector3& linear_velocity, const Vector3& up = (0,0,0), const Vector3& slide = (0,0,0))` | Move + resolve collisions; returns new global position. |
| `Vector3 move_and_slide_with_snap(const Vector3& linear_velocity, const Vector3& snap, const Vector3& up = (0,0,0))` | Same; snap accepted but unused. |
| `Vector3 move_and_collide(const Vector3& rel_vec, bool infinite_inertia = true, bool exclude_raycast = false)` | Single collision-resolved move. |
| `int get_contact_count() const` | Contact count (last move). |
| `bool is_on_floor() const` / `is_on_wall() const` / `is_on_ceiling() const` | Contact state (last move). |
| `Vector3 get_floor_normal() const` / `Vector3 get_floor_velocity() const` | Floor normal / velocity. |

## `VehicleBody`

A dynamic body that simulates a car with wheels (Godot 3.6 `VehicleBody3D`).
Extends `RigidBody`; the node's transform is driven by the simulation. Wheel
suspension, engine force, braking and steering are computed in `_physics_process`
using world-space raycasts against the ground.

| Property | Type | Default | Godot |
|----------|------|---------|-------|
| `brake` | float | 0.0 | `brake` |
| `engine_force` | float | 0.0 | `engine_force` |
| `steering` | float | 0.0 | `steering` |
| `weight` | float | 392.0 | `weight` |

| Method | Description |
|--------|-------------|
| `VehicleBody()` / `~VehicleBody()` | Construct. |
| `set_brake(float)` / `get_brake()` | Braking force (while in contact). |
| `set_engine_force(float)` / `get_engine_force()` | Engine force (negative = reverse). |
| `set_steering(float)` / `get_steering()` | Steering angle (radians). |
| `set_weight(float)` / `get_weight()` | Weight (N). |
| `void add_wheel(WheelSetup*)` / `void remove_wheel(WheelSetup*)` | Wheel management. |
| `WheelSetup* get_wheel(int) const` / `int get_wheel_count() const` | Wheel by index / count. |
| `set_wheel_brake(int, float)` / `get_wheel_brake(int)` | Per-wheel brake override. |
| `set_wheel_motor(int, float)` / `get_wheel_motor(int)` | Per-wheel motor override. |
| `set_wheel_steer(int, float)` / `get_wheel_steer(int)` | Per-wheel steer override. |
| `set_wheel_visual(int, Spatial*)` / `Spatial* get_wheel_visual(int) const` | Associate a visual node with a wheel. |
| `void _physics_process(float)` / `void _process(float)` | Physics callbacks. |

## `WheelSetup`

Per-wheel configuration of a `VehicleBody`. A `Resource`, so one setup can be
shared by several wheels. Stores the wheel's local position and suspension/wheel
parameters.

| Property | Type | Default | Godot |
|----------|------|---------|-------|
| `position` | Vector3 | (0,0,0) | `position` |
| `suspension_stiffness` | float | 5.88 | `suspension_stiffness` |
| `suspension_damping` | float | 0.83 | `suspension_damping` |
| `suspension_rest_length` | float | 0.15 | `suspension_rest_length` |
| `suspension_preload` | float | 0.0 | `suspension_preload` |
| `suspension_compression` | float | 0.0 | `suspension_compression` |
| `suspension_decompression` | float | 0.0 | `suspension_decompression` |
| `wheel_radius` | float | 0.5 | `wheel_radius` |
| `wheel_width` | float | 0.2 | `wheel_width` |
| `wheel_friction` | float | 1.0 | `wheel_friction` |
| `wheel_color` | Color | white | `wheel_color` |
| `use_as_traction` | bool | false | `use_as_traction` |
| `use_as_steering` | bool | false | `use_as_steering` |

| Method | Description |
|--------|-------------|
| `WheelSetup()` / `~WheelSetup()` | Construct. |
| `set_position(const Vector3&)` / `get_position()` | Local position. |
| `set_suspension_stiffness(float)` / `get_suspension_stiffness()` | Spring stiffness. |
| `set_suspension_damping(float)` / `get_suspension_damping()` | Damping. |
| `set_suspension_rest_length(float)` / `get_suspension_rest_length()` | Rest length. |
| `set_suspension_preload(float)` / `get_suspension_preload()` | Preload. |
| `set_suspension_compression(float)` / `get_suspension_compression()` | Compression damping. |
| `set_suspension_decompression(float)` / `get_suspension_decompression()` | Decompression damping. |
| `set_wheel_radius(float)` / `get_wheel_radius()` | Radius. |
| `set_wheel_width(float)` / `get_wheel_width()` | Width. |
| `set_wheel_friction(float)` / `get_wheel_friction()` | Friction. |
| `set_wheel_color(const Color&)` / `get_wheel_color()` | Color. |
| `set_use_as_traction(bool)` / `is_used_as_traction()` | Traction. |
| `set_use_as_steering(bool)` / `is_used_as_steering()` | Steering. |

## `PhysicsServer`

Physics backend singleton (Godot `servers/physics_server.h`). Owns a Bullet
`btDiscreteDynamicsWorld`. `PhysicsBody` nodes register on tree entry and
unregister on exit; the server keeps each body in sync with its mass/shape
properties. Call `advance()` once per frame with the real delta; internally the
world steps in fixed 1/60 s increments (accumulator), so results are
frame-rate independent.

| Method | Description |
|--------|-------------|
| `static PhysicsServer* get_singleton()` | Singleton. |
| `void advance(float p_frame_dt)` | Advance by frame delta (clamped; non-positive = no-op). |
| `int advance_stepped(float p_frame_dt, const std::function<void(float)>& on_step)` | Advance, invoking `on_step(fixed_step)` per sub-step. Returns sub-step count. |
| `void set_gravity(const Vector3&)` / `const Vector3& get_gravity() const` | Gravity (default (0,-9.8,0)). |
| `void set_fixed_step(float)` / `float get_fixed_step() const` | Fixed sub-step (default 1/60). |
| `void shutdown()` | Release the world; usable again only by re-advancing. |
| `void register_body(PhysicsBody*)` / `void unregister_body(PhysicsBody*)` | Lifecycle hooks (called by PhysicsBody). |
| `RaycastResult raycast(const Vector3& from, const Vector3& to, int mask = 0xFFFFFFFF, const PhysicsBody* exclude = nullptr) const` | World-space raycast. |
| `KinematicMoveResult move_kinematic(PhysicsBody*, const Vector3& motion)` | Move a kinematic body (sweep + slide). |
| `void apply_force(PhysicsBody*, const Vector3&)` | Apply central force (world-space). |
| `void apply_torque(PhysicsBody*, const Vector3&)` | Apply torque (world-space). |
| `Vector3 get_linear_velocity(const PhysicsBody*) const` | Linear velocity (world-space). |

### Raycast result types

**`RaycastResult`** — `{ bool hit; Vector3 position; Vector3 normal; float distance; int object_id; }`
(hit, world-space hit point, contact normal, distance from origin, body index or -1).

**`KinematicContact`** — `{ Vector3 normal; Vector3 position; }` (world-space contact).

**`KinematicMoveResult`** — `{ Vector3 applied_motion; std::vector<KinematicContact> contacts; }`
(motion actually applied, contacts at stop positions).

---

# Render

## `Renderer`

Abstract rendering backend (Godot's `RenderingServer`, scoped to what this
project needs). Backends are replaceable. All methods must be called with a
current GL context owned by the window layer. The renderer never creates
windows or presents frames.

| Method | Description |
|--------|-------------|
| `virtual ~Renderer()` | Dtor. |
| `static std::unique_ptr<Renderer> create(int gl_major, int gl_minor)` | Pick backend: 3.x → GL3Renderer, 2.x → GL2Renderer. |
| `virtual const char* get_name() const = 0` | Backend identifier ("opengl3" / "opengl2"). |
| `virtual Error initialize() = 0` | Compile programs / set up fixed state. |
| `virtual void shutdown() = 0` | Release GPU resources. |
| `virtual void begin_frame(int width, int height, const Color& clear_color) = 0` | Frame start. |
| `virtual void set_view_projection_matrix(const Matrix&) = 0` | Camera matrices (projection × view). |
| `virtual void set_view_position(const Vector3&) = 0` | Camera world position. |
| `virtual void set_lights(const std::vector<LightInfo>&) = 0` | Set lights (empty = no lights). |
| `virtual void bind_texture(const Image*) = 0` | Bind a texture (null = default white). |
| `virtual void draw_mesh(const Mesh*, const Transform3D&, const Material* fallback = nullptr, const Texture* fallback_texture = nullptr) = 0` | Draw one mesh in world space. |

## `GLRenderer` (base)

Shared implementation for the OpenGL 2.x and 3.x backends: shader program,
per-mesh GPU buffer cache (invalidated via `Mesh::get_version()`), uniforms.
Backends differ only in GLSL version and whether VAOs are used.

| Method | Description |
|--------|-------------|
| `Error initialize() override` / `void shutdown() override` | Init / shutdown. |
| `void begin_frame(int, int, const Color&) override` | Frame start. |
| `void set_view_projection_matrix(const Matrix&) override` | View-projection. |
| `void set_view_position(const Vector3&) override` | View position. |
| `void set_lights(const std::vector<LightInfo>&) override` | Lights. |
| `void bind_texture(const Image*) override` | Bind texture. |
| `void draw_mesh(const Mesh*, const Transform3D&, const Material*, const Texture*) override` | Draw mesh. |
| `virtual const char* get_vertex_shader_source() const = 0` | Vertex shader (includes #version). |
| `virtual const char* get_fragment_shader_source() const = 0` | Fragment shader. |
| `virtual bool uses_vao() const { return false; }` | Whether VAOs are used. |
| `void ensure_uploaded(const Mesh*, MeshCache&)` | Upload mesh to GPU. |
| `virtual void bind_buffer(const GPUBuffer&) = 0` | Bind buffer before draw. |
| `void set_attrib_pointers() const` | Interleaved pos+normal+uv pointer setup. |

`GPUBuffer` — `{ GLuint vbo, ibo, vao; int index_count; }`. `MeshCache` —
per-mesh cache with version + surface list.

## `GL2Renderer`

OpenGL 2.x backend (GLSL 120, no vertex array objects). Works on any context with
shader support.

| Method | Description |
|--------|-------------|
| `const char* get_name() const override` | "opengl2". |
| `bool uses_vao() const override` | false. |
| `const char* get_vertex_shader_source() const override` / `get_fragment_shader_source() const override` | GLSL 120 shaders. |
| `void bind_buffer(const GPUBuffer&) override` | Bind buffers + attribs. |

## `GL3Renderer`

OpenGL 3.x backend (vertex array objects, GLSL 130 or 150 depending on the
actual context version).

| Method | Description |
|--------|-------------|
| `void set_glsl_version(int)` | Factory sets from the real context version before initialize(). |
| `const char* get_name() const override` | "opengl3". |
| `bool uses_vao() const override` | true. |
| `const char* get_vertex_shader_source() const override` / `get_fragment_shader_source() const override` | GLSL 130/150 shaders. |
| `void bind_buffer(const GPUBuffer&) override` | Bind VAO. |

## `SDLWindow`

Window + OpenGL context owner (the OS/display-server layer). All windowing and
GL context management goes through SDL2: it requests a modern 3.x context first,
falls back to whatever the driver provides, then reports the real version so
`Renderer::create()` can pick the matching backend.

### `InputState`

Per-frame input snapshot.

| Field | Type | Default | Meaning |
|-------|------|---------|---------|
| `quit` | bool | false | Quit requested. |
| `mouse_dx` / `mouse_dy` | float | 0.0 | Accumulated mouse motion since last poll. |
| `width` / `height` | int | -1 | Set when the window was resized this frame. |
| `key_w` / `key_a` / `key_s` / `key_d` / `key_space` / `key_shift` / `key_up` / `key_down` / `key_left` / `key_right` | bool | false | Keys currently held down. |

| Method | Description |
|--------|-------------|
| `SDLWindow()` / `~SDLWindow()` | Construct. |
| `bool create(const String& title, int width, int height)` | Create window + GL context (false if no display). |
| `void destroy()` | Destroy. |
| `bool is_valid() const` | Window valid. |
| `int get_gl_major_version() const` / `get_gl_minor_version() const` | Context version. |
| `String get_gl_version_string() const` / `get_gl_renderer_string() const` | GL version / renderer strings. |
| `int get_width() const` / `int get_height() const` | Window size (updated on resize). |
| `InputState poll_events()` | Consume queued events, accumulate per-frame input. |
| `void swap_buffers()` | Present the back buffer. |

---

# Audio

## `AudioServer`

Audio backend singleton (Godot `audio/audio_server.h`). Owns the OpenAL context
and all sound sources. Players create playback handles through the server. Uses
the system `<AL/al.h>` / `<AL/alc.h>` headers (libopenal-dev). If no audio device
can be opened, `initialize()` fails and all playback becomes no-ops.

### `Playback`

Opaque playback handle, created by `create_playback()` and owned by the server.

| Field | Type | Default | Meaning |
|-------|------|---------|---------|
| `source` | ALuint | 0 | OpenAL source. |
| `buffers` | `std::vector<ALuint>` | — | Queued buffer chunks (long files are chunked). |
| `sample` | AudioStreamSample* | nullptr | The stream. |
| `active` | bool | false | Active. |
| `paused` | bool | false | Paused. |
| `loop` | bool | false | Loop. |
| `is_3d` | bool | false | Positional. |
| `pitch` | float | 1.0 | Pitch scale. |
| `volume_db` | float | 0.0 | Volume (dB). |
| `position` | Vector3 | (0,0,0) | Position (3D). |

| Method | Description |
|--------|-------------|
| `static AudioServer* get_singleton()` | Singleton. |
| `void initialize()` / `void shutdown()` / `bool is_initialized() const` | OpenAL context lifecycle (idempotent). |
| `float get_mix_rate() const` | Mix rate. |
| `void set_master_volume_db(float)` / `float get_master_volume_db() const` | Master volume (dB). |
| `void set_listener_position(const Vector3&)` / `set_listener_orientation(const Vector3& forward, const Vector3& up)` | Listener position/orientation. |
| `Playback* create_playback(AudioStreamSample*, bool loop, float pitch_scale, bool is_3d)` | Create a playback handle. |
| `void destroy_playback(Playback*)` | Destroy. |
| `void play(Playback*)` / `stop(Playback*)` / `pause(Playback*)` / `resume(Playback*)` | Playback control. |
| `void seek(Playback*, float position)` / `float get_playback_position(Playback*) const` | Seek / position (seconds). |
| `bool is_playing(Playback*) const` / `is_paused(Playback*) const` | State. |
| `void set_volume_db(Playback*, float)` / `set_pitch(Playback*, float)` / `set_loop(Playback*, bool)` | Per-playback control. |
| `void update_position(Playback*, const Vector3&)` | Update position (3D). |

## `AudioStream`

Base class for audio streams.

| Method | Description |
|--------|-------------|
| `AudioStream()` / `~AudioStream()` | Construct. |
| `virtual float get_length() const` | Length in seconds (0 for empty/unknown). |

## `AudioStreamSample`

Stores sound samples. Unlike Godot's `PoolByteArray`-based version, the PCM data
is a `std::vector<float>` of 32-bit float samples (interleaved when stereo).

| Enum | Values |
|------|--------|
| `Format` | `FORMAT_8BIT`=0, `FORMAT_16BIT`=1, `FORMAT_32BIT`=2, `FORMAT_32BIT_FLOAT`=3 |
| `LoopMode` | `LOOP_MODE_DISABLE`=0, `LOOP_MODE_FORWARD`=1, `LOOP_MODE_BACKWARD`=2 |

| Property | Type | Default |
|----------|------|---------|
| `data` | `std::vector<float>` | — |
| `mix_rate` | int | 44100 |
| `stereo` | bool | false |
| `loop_begin` | int | 0 |
| `loop_end` | int | 0 |
| `loop_mode` | LoopMode | `LOOP_MODE_DISABLE` |
| `format` | Format | `FORMAT_32BIT_FLOAT` |

| Method | Description |
|--------|-------------|
| `AudioStreamSample()` / `~AudioStreamSample()` | Construct. |
| `void set_data(const std::vector<float>&)` / `const std::vector<float>& get_data() const` | Raw PCM. |
| `void set_mix_rate(int)` / `int get_mix_rate() const` | Sample rate. |
| `void set_stereo(bool)` / `bool is_stereo() const` | Stereo. |
| `set_loop_begin(int)` / `get_loop_begin()` / `set_loop_end(int)` / `get_loop_end()` | Loop region. |
| `set_loop_mode(LoopMode)` / `get_loop_mode()` | Loop mode. |
| `set_format(Format)` / `get_format()` | Sample format (informational). |
| `float get_length() const override` | Length in seconds. |
| `Error load_ogg(const String& p_path)` | Load Ogg Vorbis (OK / ERR_FILE_NOT_FOUND / ERR_INVALID_DATA). |

## `AudioStreamPlayer`

Plays an audio stream non-positionally. The actual playback is managed by the
`AudioServer`; this node holds the stream and a `Playback*` handle and exposes
player-level properties. The stream must be an `AudioStreamSample` to actually
play.

| Property | Type | Default |
|----------|------|---------|
| `stream` | AudioStream* | nullptr |
| `playback_` | AudioServer::Playback* | nullptr |
| `loop` | bool | false |
| `autoplay` | bool | false |
| `pitch_scale` | float | 1.0 |
| `volume_db` | float | 0.0 |
| `is_3d_` | bool | false (AudioStreamPlayer3D sets true) |

| Method | Description |
|--------|-------------|
| `AudioStreamPlayer()` / `~AudioStreamPlayer()` | Construct (sets process on). |
| `void set_stream(AudioStream*)` / `AudioStream* get_stream() const` | Stream. |
| `void set_volume_db(float)` / `float get_volume_db() const` | Volume (dB). |
| `void set_pitch_scale(float)` / `float get_pitch_scale() const` | Pitch scale. |
| `void set_loop(bool)` / `bool is_looping() const` | Loop. |
| `void set_autoplay(bool)` / `bool is_autoplay() const` | Autoplay when ready. |
| `bool is_playing() const` / `bool is_stream_paused() const` | Playback state. |
| `void play(float from_position = 0.0f)` | Play from position (seconds). |
| `void stop()` / `pause()` / `resume()` | Stop / pause / resume. |
| `void seek(float to_position)` | Seek (seconds). |
| `float get_playback_position() const` | Current position (seconds). |
| `void _ready() override` / `void _process(float) override` | Node callbacks. |

## `AudioStreamPlayer3D`

Plays a sound positionally. Extends `AudioStreamPlayer`; the sound's position is
tracked from this node's global position each frame.

| Property | Type | Default | Godot |
|----------|------|---------|-------|
| `max_distance` | float | 0.0 | `max_distance` |
| `panning_strength` | float | 1.0 | `panning_strength` |
| `unit_size` | float | 1.0 | `unit_size` |
| `attenuation_filter_cutoff_hz` | float | 5000.0 | `attenuation_filter_cutoff_hz` |
| `attenuation_filter_db` | float | -24.0 | `attenuation_filter_db` |
| `attenuation_model` | int | 0 | `attenuation_model` |

| Method | Description |
|--------|-------------|
| `AudioStreamPlayer3D()` / `~AudioStreamPlayer3D()` | Construct. |
| `set_max_distance(float)` / `get_max_distance()` | Max distance (0 = no falloff). |
| `set_panning_strength(float)` / `get_panning_strength()` | Panning strength (0..1). |
| `set_unit_size(float)` / `get_unit_size()` | Unit size. |
| `set_attenuation_filter_cutoff_hz(float)` / `get_attenuation_filter_cutoff_hz()` | Low-pass cutoff (Hz). |
| `set_attenuation_filter_db(float)` / `get_attenuation_filter_db()` | Low-pass attenuation (dB). |
| `set_attenuation_model(int)` / `get_attenuation_model()` | Model (0=inverse,1=inverse-squared,2=linear,3=log). |
| `void _process(float) override` | Node callback. |

---

# IO

## `ObjLoader`

Runtime importer for Wavefront `.obj` / `.mtl` files. Produces an `ArrayMesh`
ready to attach to a `MeshInstance`.

**Supported OBJ directives:** `v`, `vn`, `vt`, `f` (all corner forms `i`,
`i/j`, `i//k`, `i/j/k`; negative indices; polygon faces fan-triangulated),
`mtllib`, `usemtl`, `o`/`g` (recorded but not used to split surfaces), `s`
(ignored). Surfaces are split at every `usemtl` switch — one surface per
material.

**MTL directives:** `newmtl`, `Ka`, `Kd`, `Ks`, `Ns`, `d`/`Tr`, `map_Kd`;
everything else ignored. Mapping onto the simplified StandardMaterial3D:

| MTL | Material | Rule |
|-----|----------|------|
| `Kd` | `albedo` | Kd (white when absent) |
| `Ks` | `metallic_specular` | max(Ks.r, Ks.g, Ks.b) (0.5 when absent) |
| `Ns` | `roughness` | 1 − clamp(Ns/256, 0, 1) (1.0 when absent) |
| `d` | albedo alpha | d (dissolve; `Tr` → d = 1 − Tr) |
| `map_Kd` | `albedo_texture` | PNG image |

**Normals:** explicit `vn` used verbatim; corners without a normal get the
area-weighted average of adjacent face normals; meshes with no `vn` data are
smooth-shaded from geometry. **UVs:** when any corner carries `vt`, every
vertex gets one (missing entries filled with 0.5).

| Method | Description |
|--------|-------------|
| `struct Options { String base_dir; bool load_materials; bool load_textures; }` | Options (base_dir empty = obj's directory; both flags default true). |
| `static Error load(const String& p_obj_path, Ref<ArrayMesh>& r_mesh, const Options& options = Options())` | Load into r_mesh (cleared first, empty on failure). OK / ERR_FILE_NOT_FOUND / ERR_INVALID_DATA. |

---

# Engine

## `Engine`

Owns the window, renderer, scene tree, and physics server, and runs the
application loop. Application code only builds a scene (a Node tree) and hands
it to the Engine; the Engine drives input, physics and rendering.

| Enum | Values |
|------|--------|
| `ThreadModel` | `SINGLE`=0, `TWO_THREADS`=1 |

| Property | Type | Default |
|----------|------|---------|
| `window_title_` | String | "GodotPP" |
| `window_w_` / `window_h_` | int | 1280 / 720 |
| `physics_step_` | float | 1/60 |
| `render_fps_` | int | 60 |
| `thread_model_` | ThreadModel | SINGLE |

| Method | Description |
|--------|-------------|
| `Engine()` / `~Engine()` | Construct / destroy (registers tree as active in ctor). |
| `void set_root(Node*)` / `Node* get_root() const` | Scene root. |
| `SceneTree* get_scene_tree()` | The SceneTree this engine drives (also what `SceneTree::get_singleton()` returns). |
| `static int pump_physics(SceneTree&, float p_dt)` | One frame of fixed-step physics (server advance + `_physics_process` per sub-step). Returns step count. |
| `void set_window_title(const String&)` / `set_window_size(int, int)` | Window title / size. |
| `void set_physics_step(float)` | Physics fixed step (seconds). |
| `void set_render_fps(int)` | Target render frame rate. |
| `void set_thread_model(ThreadModel)` / `ThreadModel get_thread_model() const` | Thread model. |
| `void run()` | Run the engine; blocks until the window is closed. |

### Thread model

- **SINGLE** — one thread; input → physics (fixed steps) → process → render,
  all in one frame loop.
- **TWO_THREADS** — a render thread (input + draw, at render_fps) and a
  separate physics thread (fixed step). Scene state is mutex-protected.

---

## Quick reference — common patterns

### Create a scene with a mesh

```cpp
Node* root = new Node();
root->set_name("Root");

MeshInstance* ball = new MeshInstance();
ball->set_name("Ball");
Ref<SphereMesh> mesh(new SphereMesh());
mesh->set_radius(1.0f);
ball->set_mesh(mesh);
ball->set_position(Vector3(0, 1, 0));
root->add_child(ball);

// Attach a material.
Ref<Material> mat(new Material());
mat->set_albedo(Color(0.8f, 0.2f, 0.2f));
ball->set_surface_material(mat);
```

### Add a static floor

```cpp
StaticBody* floor = new StaticBody();
floor->set_name("Floor");

CollisionShape* floorShape = new CollisionShape();
Ref<BoxShape> shape(new BoxShape());
shape->set_extents(Vector3(10.0f, 0.5f, 10.0f));
floorShape->set_shape(shape);
floorShape->set_position(Vector3(0, -0.5f, 0));
floor->add_child(floorShape);
root->add_child(floor);
```

### Play a sound

```cpp
AudioStreamPlayer* player = new AudioStreamPlayer();
player->set_name("Sound");

Ref<AudioStreamSample> sample(new AudioStreamSample());
sample->load_ogg("test_data/1.ogg");
player->set_stream(sample.get_ptr());
player->set_loop(false);
player->set_volume_db(0.0f);
player->play();
root->add_child(player);
```

### Import an OBJ model

```cpp
Ref<ArrayMesh> mesh;
ObjLoader::load("test_data/i15.obj", mesh);
MeshInstance* model = new MeshInstance();
model->set_mesh(mesh);
root->add_child(model);
```
