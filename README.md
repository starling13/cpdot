# GodotPP

A C++11 micro-engine that reproduces the Godot 3.6 class hierarchy and
conventions, with a real, working renderer (SDL2 + OpenGL) and a Bullet-backed
physics layer. The point is to write Godot-style scene code in plain C++ and
run it natively — with a replaceable rendering backend and no X11 code (the
window/context layer goes entirely through SDL2).

## Goal

Build a small, dependency-light 3D engine whose API, class names, property
defaults and behavior mirror Godot 3.6 as closely as practical. The engine is
layered so that the rendering backend is a replaceable component, the physics
server is a singleton (over Bullet, with a Godot-style public API), and the
application only builds a scene (a `Node` tree) and hands it to an `Engine`
that drives input, physics and rendering.

Class names and property defaults are taken from the local Godot 3.6
documentation at `~/tmp/godot-3.6-docs` (this machine is offline — consult
those docs instead of web lookups; see `QWEN.md`).

## Architecture

```
Object                      refcount machinery, class name, instance id
  RefCounted                reference-counted base
    Resource                named resource
      Mesh                  vertex/normal/index arrays + version counter,
                            per-surface materials, get_aabb()
        BoxMesh / SphereMesh / PlaneMesh
        CapsuleMesh / CylinderMesh / TorusMesh
        ArrayMesh           surfaces built from attribute arrays
                            (add_surface_from_arrays)
      Material              albedo (+albedo_texture) + PBR factors
                            (metallic/roughness/specular/emissive) + Flags
      Image                 CPU RGBA (programmatic pixel access, load_png)
      Texture               wraps a Ref<Image>
        ImageTexture        create() / set_data()
      Shape                 collision shapes (shareable resources)
        BoxShape / SphereShape / CapsuleShape
    Node                    tree-owned: parent/children, name, groups,
                            _process / _physics_process, queue_free
      Spatial               Transform3D = Basis + origin
        MeshInstance        Ref<Mesh> + Ref<Material> + Ref<Texture>
        Camera              fov / near / far -> view + projection
        Light               DirectionalLight / OmniLight / Spotlight
        LOD                 child-band level switching (hysteresis)
        CollisionObject     collision_layer / collision_mask, shape owners
          CollisionShape    holds a Shape resource + disabled flag
          PhysicsBody       RigidBody / StaticBody / KinematicBody
    Viewport                renders its subtree through a Renderer
  SceneTree                 manages the active scene (singleton)
```

`Renderer` and `Engine` are standalone classes (not part of the `Object`
tree):

```
Renderer                    abstract rendering backend (replaceable)
  GLRenderer
    GL2Renderer             no VAOs, GLSL 120
    GL3Renderer             VAOs, GLSL 130/150

Engine                      owns window/renderer/scene tree/physics server,
                            runs the application loop
```

`Ref<T>` is the smart reference (Godot's `Ref`): `get_ptr()`, `operator->/*`,
`is_null()`. `math.hpp` provides `Vector2/3`, `Color`, `Basis`, `Transform3D`,
an axis-aligned `AABB` and a column-major 4x4 `Matrix` with
`perspective()` / `ortho()`.

`ObjLoader` (io/obj_loader) is a static utility, not an Object: it imports
Wavefront `.obj`/`.mtl` files into an `ArrayMesh` at runtime.

Layers:

- **Window** — `SDLWindow` creates the window + GL context through SDL2,
  negotiates the GL version, and reports it so the renderer backend can be
  picked. Presentation (`swap_buffers`) stays here.
- **Renderer** — abstract `Renderer` interface with two backends: `GL3Renderer`
  (VAOs, GLSL 130/150) and `GL2Renderer` (no VAOs, GLSL 120). Selected at
  runtime via `Renderer::create(gl_major, gl_minor)`. Supports up to 8 lights,
  texture sampling, PBR shading and per-vertex lighting.
- **Physics** — `PhysicsServer` singleton over Bullet's
  `btDiscreteDynamicsWorld`. The public API never leaks Bullet types; only
  `src/physics/physics_server.cpp` sees them. Fixed-step simulation with an
  accumulator, world-space raycasts, and `move_kinematic` (sweep + slide).
- **Engine** — owns the window, renderer, scene tree and physics server and
  runs the loop. Selectable thread model: `SINGLE` (one thread) or
  `TWO_THREADS` (render thread + physics thread, scene state mutex-protected).

## Capabilities

- **Scene tree** — `Node`/`Spatial` hierarchy with parent/children, names,
  groups, owner, `queue_free`, and `_enter_tree`/`_exit_tree`/`_ready`/
  `_process`/`_physics_process`/`_input`/`_unhandled_input` callbacks.
- **Parametric meshes** — Box, Sphere, Plane, Capsule, Cylinder, Torus, each
  with Godot 3.6 property names/defaults and per-vertex UVs.
- **Materials & lighting** — `Material` as a simplified `StandardMaterial3D`
  (albedo, metallic, roughness, specular, emissive) with a `Flags` enum.
  Lights: `DirectionalLight`, `OmniLight`, `Spotlight` (up to 8 per frame).
  Shading is per-light Lambertian diffuse + Blinn-Phong specular + emissive;
  a `FLAG_USE_VERTEX_LIGHTING` path computes lighting in the vertex shader.
- **Texturing** — programmatic `Image` (RGBA pixel access) or PNG files via
  `Image::load_png()` (libpng) -> `Texture` / `ImageTexture`, uploaded to GL on
  demand and cached by (image, version). Materials carry an optional
  `albedo_texture` that the renderer samples per surface.
- **OBJ/MTL import** — `ObjLoader::load(path)` imports Wavefront `.obj` +
  `.mtl` into an `ArrayMesh`: all face-corner forms (`i`, `i/j`, `i//k`,
  `i/j/k`), negative indices, polygon fan triangulation, per-corner vertex
  deduplication, smooth normals computed from geometry when `vn` is absent.
  Surfaces split at every `usemtl` switch; MTL maps Kd->albedo, Ks/Ns/d ->
  PBR factors, map_Kd -> albedo texture (PNG). See `demo/obj_demo.cpp`
  (renders the i15 biplane hull from `test_data/`).
- **Physics** — `RigidBody` (dynamic), `StaticBody`, `KinematicBody` with
  `move_and_slide` / `is_on_floor` / `is_on_wall` / `is_on_ceiling` contact
  queries; `CollisionShape` child nodes with per-shape local transforms;
  world-space raycasts. `VehicleBody` (a `RigidBody` with wheels) implements a
  raycast-vehicle: per-wheel downward raycasts drive a spring + damper
  suspension, and the body applies engine force, braking and a steering yaw
  torque (Godot 3.6 `VehicleBody3D` surface: `brake` / `engine_force` /
  `steering` / `weight` + per-wheel management).
- **LOD** — discrete level-of-detail by camera distance using cumulative
  `lod_range` bands and a hysteresis term (Godot 3.6 behavior).
- **Engine** — application loop with selectable thread model, fixed-step
  physics (`_physics_process` per sub-step), input dispatch to the scene, and
  end-of-frame `queue_free` processing.

## Demos

| Target                  | What it shows                                                                 |
|-------------------------|-------------------------------------------------------------------------------|
| `demo_01_minimal`       | Minimal: initialize the `Engine`, run it, close the window. No scene. |
| `demo_02_minimal_scene` | Minimal scene: a `PlaneMesh` floor, a `SphereMesh` ball and a `Spotlight` (plus a `DirectionalLight`), no physics or input. |
| `demo_03_physics`       | Physics: orbit-camera scene with a floor, dynamic boxes, a spin group, parametric meshes, LOD, hero sphere, three lights. |
| `demo_04_fps`           | First-person navigation: `KinematicBody` capsule player, attached camera, mouse look + WASD, walled textured room, dynamic objects. |
| `demo_05_flight_sim`    | Flight simulator: FPV camera, mouse look, a `KinematicBody` with adjustable speed (throttle + strafe) over a city of boxes. |
| `demo_06_gta`           | GTA-style: top-down perspective camera, box buildings, roads, and a `VehicleBody` car with four wheels (engine force, braking, steering). |
| `demo_07_sound`         | Sound: an OpenAL-based `AudioServer`, `AudioStreamSample`/`AudioStreamPlayer` (non-positional) and `AudioStreamPlayer3D` (positional); a looping tone plays on start, Space plays a one-shot tone. |
| `demo_08_label`         | Label / Control: a `Control` panel with a `Label` child using a TTF-based `DynamicFont` (metrics, alignment, autowrap); the canvas is API-only. |
| `obj_demo`              | OBJ/MTL import: renders the i15 biplane hull from `test_data/i15.obj` with its imported MTL material + SPAIN1.png texture (path overridable via argv[1]). |

## Build & Run

```sh
cmake -S . -B build && cmake --build build -j
cd build && ctest --output-on-failure     # 20 suites

DISPLAY=:0 ./build/demo_01_minimal        # minimal (engine init, close window)
DISPLAY=:0 ./build/demo_02_minimal_scene  # minimal scene (plane, ball, spotlight)
DISPLAY=:0 ./build/demo_03_physics        # physics (boxes + balls)
DISPLAY=:0 ./build/demo_04_fps            # first-person navigation
DISPLAY=:0 ./build/demo_05_flight_sim     # flight simulator (FPV)
DISPLAY=:0 ./build/demo_06_gta            # GTA-style (VehicleBody car)
DISPLAY=:0 ./build/demo_07_sound          # sound (OpenAL)
DISPLAY=:0 ./build/demo_08_label [font.ttf]  # label / control (TTF font; default: test_data/DejaVuSerif-Bold.ttf)
DISPLAY=:0 ./build/obj_demo [model.obj]   # OBJ import (default: test_data/i15.obj)
```

Dependencies: C++11, SDL2, OpenGL, `libpng`, `libbullet-dev` (Bullet linked
manually — `-lBulletDynamics -lBulletCollision -lLinearMath`, with
`/usr/include/bullet` added to the include path because Bullet's own headers
use relative includes) and `libopenal-dev` (provides the `<AL/al.h>` /
`<AL/alc.h>` headers and `libopenal.so` that the audio server uses).
`libfreetype-dev` backs the TTF font loading / rasterization in `DynamicFont`.

## Testing

Twenty CTest suites, all green as of the current stage:

`TestNode`, `TestSpatial`, `TestMath`, `TestMesh`, `TestCamera`,
`TestRenderer`, `TestPhysics`, `TestVehicleBody`, `TestAudio`,
`TestLight`, `TestTexture`, `TestEngine`, `TestArrayMesh`, `TestObjLoader`,
`TestString`, `TestVariant`, `TestColor`, `TestContainers`, `TestMaterial`,
`TestCanvas`.

They cover the math-core conventions (YXZ Euler, column Basis ctor, `look_at`),
the physics hierarchy and contact probes, the `VehicleBody` raycast-vehicle
simulation (suspension, engine force, braking, steering), light-to-`LightInfo`
conversion, image/texture wrapping, the Engine frame semantics (fixed-step
`_physics_process`, end-of-frame `queue_free`, SceneTree singleton -> active
engine tree), the ArrayMesh surface API, and OBJ/MTL import against the i15
biplane hull in `test_data/` (per-surface vertex/index counts, MTL->Material
mapping, PNG decode) plus synthetic error paths. The core-type suites cover
`String`, `Variant` (including object reference counting), `Color` (including
HSV), the `List`/`Set`/`Dictionary` containers, and `Material` (properties and
flags). The canvas suite covers `CanvasItem`, `Control` (anchors, margins,
theme overrides, focus) and `Label` (text, alignment, line counting), plus a
TTF-based `DynamicFont` (FreeType): ascent/descent/height, per-character and
string sizes, word wrap, glyph textures, outlines and available characters.

## Status

**Stage 05 (2026-12-07).** Stage 04 is unchanged and green; this stage adds
the `ArrayMesh` class (Godot 3.6 API), the Wavefront OBJ/MTL importer, PNG
loading (`Image::load_png` via libpng), per-surface materials/textures in the
renderer, and an `AABB` type. See `docs/STAGE_05.txt` for the detailed stage
report (and `STAGE_01.txt`–`STAGE_04.txt` for the history).

**Not yet (candidates for Stage 06):**

- Physics joints/constraints and shape-shape queries (raycast is present;
  sphere/box shape queries not yet).
- Animation, skeletal mesh, scene serialization.
- Shadow maps (lights carry `shadow_*` properties but the renderer ignores
  them).
- Non-PNG texture codecs (JPEG/TGA/etc.; PNG covers the current test data).
- The remaining `Material::Flags` (other than `FLAG_USE_VERTEX_LIGHTING`) are
  stored but not wired to the shader.

## Reference

- Godot 3.6 docs (offline): `~/tmp/godot-3.6-docs` — class pages at
  `classes/class_<ClassName>.html`.
- Stage reports: `docs/STAGE_01.txt` … `docs/STAGE_05.txt`.
- `QWEN.md` — project reference notes.
