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
      Mesh                  vertex/normal/index arrays + version counter
        BoxMesh / SphereMesh / PlaneMesh
        CapsuleMesh / CylinderMesh / TorusMesh
      Material              albedo + PBR factors (metallic/roughness/
                            specular/emissive) + Flags
      Image                 CPU RGBA (programmatic pixel access)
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
`is_null()`. `math.hpp` provides `Vector2/3`, `Color`, `Basis`, `Transform3D`
and a column-major 4x4 `Matrix` with `perspective()` / `ortho()`.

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
- **Texturing** — programmatic `Image` (RGBA pixel access) -> `Texture` /
  `ImageTexture`, uploaded to GL on demand and cached by (image, version).
- **Physics** — `RigidBody` (dynamic), `StaticBody`, `KinematicBody` with
  `move_and_slide` / `is_on_floor` / `is_on_wall` / `is_on_ceiling` contact
  queries; `CollisionShape` child nodes with per-shape local transforms;
  world-space raycasts.
- **LOD** — discrete level-of-detail by camera distance using cumulative
  `lod_range` bands and a hysteresis term (Godot 3.6 behavior).
- **Engine** — application loop with selectable thread model, fixed-step
  physics (`_physics_process` per sub-step), input dispatch to the scene, and
  end-of-frame `queue_free` processing.

## Demos

| Target             | What it shows                                                                 |
|--------------------|-------------------------------------------------------------------------------|
| `godotpp_demo`     | Orbit-camera scene: floor, dynamic boxes, spin group, parametric meshes, LOD, hero sphere, three lights. |
| `fps_demo`         | First-person navigation: `KinematicBody` capsule player, attached camera, mouse look + WASD, walled textured room, dynamic objects. |
| `engine_minimal`   | Minimal `Engine` API: build a scene, hand it to the `Engine`, run it. Demonstrates input routed into the scene. |

## Build & Run

```sh
cmake -S . -B build && cmake --build build -j
cd build && ctest --output-on-failure     # 10 suites

DISPLAY=:0 ./build/godotpp_demo           # orbit-camera scene
DISPLAY=:0 ./build/fps_demo               # first-person navigation
DISPLAY=:0 ./build/engine_minimal         # minimal Engine API
```

Dependencies: C++11, SDL2, OpenGL, and `libbullet-dev` (linked manually —
`-lBulletDynamics -lBulletCollision -lLinearMath`, with `/usr/include/bullet`
added to the include path because Bullet's own headers use relative includes).

## Testing

Ten CTest suites, all green as of the current stage:

`TestNode`, `TestSpatial`, `TestMath`, `TestMesh`, `TestCamera`,
`TestRenderer`, `TestPhysics`, `TestLight`, `TestTexture`, `TestEngine`.

They cover the math-core conventions (YXZ Euler, column Basis ctor, `look_at`),
the physics hierarchy and contact probes, light-to-`LightInfo` conversion,
image/texture wrapping, and the Engine frame semantics (fixed-step
`_physics_process`, end-of-frame `queue_free`, SceneTree singleton -> active
engine tree).

## Status

**Stage 04 (2026-12-02).** The full core is in place and green: class
hierarchy, replaceable renderer, window layer, parametric meshes, LOD,
Bullet-backed physics, lighting, texturing, PBR materials, per-vertex
lighting, the `Engine` abstraction, and three demos. See `docs/STAGE_04.txt`
for the detailed stage report (and `STAGE_01.txt`–`STAGE_03.txt` for the
history).

**Not yet (candidates for Stage 05):**

- Physics joints/constraints and shape-shape queries (raycast is present;
  sphere/box shape queries not yet).
- Animation, skeletal mesh, scene serialization.
- Shadow maps (lights carry `shadow_*` properties but the renderer ignores
  them).
- Texture file codecs (only programmatic `Image` creation; machine is offline).
- The remaining `Material::Flags` (other than `FLAG_USE_VERTEX_LIGHTING`) are
  stored but not wired to the shader.

## Reference

- Godot 3.6 docs (offline): `~/tmp/godot-3.6-docs` — class pages at
  `classes/class_<ClassName>.html`.
- Stage reports: `docs/STAGE_01.txt` … `docs/STAGE_04.txt`.
- `QWEN.md` — project reference notes.
