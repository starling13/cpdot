cmake_minimum_required(VERSION 3.10)
project(godotpp VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Find OpenGL, SDL2 and libpng (via pkg-config). The window layer
# (render/sdl_window) creates the window + GL context through SDL; renderers
# only use raw GL on it. libpng backs Image::load_png() for texture import.
find_package(OpenGL REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(SDL2 REQUIRED sdl2)
pkg_check_modules(LIBPNG REQUIRED libpng)

# FreeType (fonts). Backs DynamicFont's TTF loading / rasterization.
pkg_check_modules(FREETYPE REQUIRED freetype2)

# OpenAL (audio). The libopenal-dev package provides the unversioned
# libopenal.so symlink and the <AL/al.h> / <AL/alc.h> headers.
find_library(OPENAL_LIB NAMES OpenAL openal)
if(NOT OPENAL_LIB)
    set(OPENAL_LIB "/usr/lib/x86_64-linux-gnu/libopenal.so.1")
endif()

# Ogg Vorbis (audio file loading). The libvorbis-dev package provides the
# vorbisfile/vorbis/ogg libraries and headers.
find_library(VORBISFILE_LIB NAMES vorbisfile)
find_library(VORBIS_LIB NAMES vorbis)
find_library(OGG_LIB NAMES ogg)

# Bullet physics backend (libbullet-dev ships no CMake config file, so link the
# library names directly: Dynamics pulls in Collision + LinearMath). Bullet's own
# headers use relative includes ("LinearMath/..."), hence the include path.
set(BULLET_LIBRARIES BulletDynamics BulletCollision LinearMath)

# Include directories
include_directories(${CMAKE_SOURCE_DIR}/include)
include_directories(/usr/include/bullet)
include_directories(${OPENGL_INCLUDE_DIR})
include_directories(${SDL2_INCLUDE_DIRS})
include_directories(${LIBPNG_INCLUDE_DIRS})
include_directories(${FREETYPE_INCLUDE_DIRS})

# Library sources
set(LIB_SOURCES
    src/core/math.cpp
    src/core/error.cpp
    src/core/object.cpp
    src/core/color.cpp
    src/containers/variant.cpp
    src/scene/node.cpp
    src/scene/spatial.cpp
    src/scene/camera.cpp
    src/scene/mesh.cpp
    src/scene/array_mesh.cpp
    src/scene/primitive_mesh.cpp
    src/scene/mesh_instance.cpp
    src/scene/lod.cpp
    src/scene/viewport.cpp
    src/physics/rigid_body.cpp
    src/physics/physics_server.cpp
    src/physics/collision_object.cpp
    src/physics/collision_shape.cpp
    src/physics/physics_body.cpp
    src/physics/static_body.cpp
    src/physics/kinematic_body.cpp
    src/physics/vehicle_body.cpp
    src/scene/light.cpp
    src/scene/image.cpp
    src/scene/texture.cpp
    src/scene/canvas_item.cpp
    src/scene/control.cpp
    src/scene/label.cpp
    src/scene/dynamic_font.cpp
    src/scene/dynamic_font_data.cpp
    src/io/obj_loader.cpp
    src/render/renderer.cpp
    src/render/gl_renderer_base.cpp
    src/render/gl2_renderer.cpp
    src/render/gl3_renderer.cpp
    src/render/sdl_window.cpp
    src/audio/audio_server.cpp
    src/audio/audio_stream_sample.cpp
    src/audio/audio_stream_player.cpp
    src/audio/audio_stream_player_3d.cpp
    src/engine.cpp
)

# Create static library
add_library(godotpp_static STATIC ${LIB_SOURCES})
target_link_libraries(godotpp_static ${BULLET_LIBRARIES} ${SDL2_LIBRARIES} ${OPENGL_LIBRARIES} ${LIBPNG_LIBRARIES} ${FREETYPE_LIBRARIES} ${OPENAL_LIB} ${VORBISFILE_LIB} ${VORBIS_LIB} ${OGG_LIB})

# Create shared library
add_library(godotpp SHARED ${LIB_SOURCES})
target_link_libraries(godotpp ${BULLET_LIBRARIES} ${SDL2_LIBRARIES} ${OPENGL_LIBRARIES} ${LIBPNG_LIBRARIES} ${FREETYPE_LIBRARIES} ${OPENAL_LIB} ${VORBISFILE_LIB} ${VORBIS_LIB} ${OGG_LIB})

# Demo applications - a progression from simplest to most complex. Each needs
# SDL2 + OpenGL at link time.

# 01: minimal - initialize the engine, close the window.
add_executable(demo_01_minimal demo/01_minimal.cpp)
target_link_libraries(demo_01_minimal godotpp_static ${BULLET_LIBRARIES} ${SDL2_LIBRARIES} ${OPENGL_LIBRARIES})

# 02: minimal scene - a static scene (plane, ball, spotlight), no physics/input.
add_executable(demo_02_minimal_scene demo/02_minimal_scene.cpp)
target_link_libraries(demo_02_minimal_scene godotpp_static ${BULLET_LIBRARIES} ${SDL2_LIBRARIES} ${OPENGL_LIBRARIES})

# 03: physics - a floor with dynamic boxes and balls (previously godotpp_demo,
# migrated to the Engine API).
add_executable(demo_03_physics demo/03_physics.cpp)
target_link_libraries(demo_03_physics godotpp_static ${BULLET_LIBRARIES} ${SDL2_LIBRARIES} ${OPENGL_LIBRARIES})

# 04: first-person navigation (KinematicBody player + attached camera).
add_executable(demo_04_fps demo/04_fps.cpp)
target_link_libraries(demo_04_fps godotpp_static ${BULLET_LIBRARIES} ${SDL2_LIBRARIES} ${OPENGL_LIBRARIES})

# 05: flight simulator - FPV, mouse look, a KinematicBody with adjustable speed.
add_executable(demo_05_flight_sim demo/05_flight_sim.cpp)
target_link_libraries(demo_05_flight_sim godotpp_static ${BULLET_LIBRARIES} ${SDL2_LIBRARIES} ${OPENGL_LIBRARIES})

# 06: GTA-style game - top-down camera, box buildings, roads, a VehicleBody
# with wheels.
add_executable(demo_06_gta demo/06_gta.cpp)
target_link_libraries(demo_06_gta godotpp_static ${BULLET_LIBRARIES} ${SDL2_LIBRARIES} ${OPENGL_LIBRARIES})

# 07: sound - OpenAL AudioServer + AudioStreamSample + players.
add_executable(demo_07_sound demo/07_sound.cpp)
target_link_libraries(demo_07_sound godotpp_static ${SDL2_LIBRARIES} ${OPENGL_LIBRARIES} ${OPENAL_LIB})

# 08: Label / Control (CanvasItem -> Control -> Label). The canvas is API-only:
# the Control and Label are added to the scene tree but not rendered. Links
# FreeType because the demo uses a TTF-backed DynamicFont.
add_executable(demo_08_label demo/08_label.cpp)
target_link_libraries(demo_08_label godotpp_static ${SDL2_LIBRARIES} ${OPENGL_LIBRARIES} ${FREETYPE_LIBRARIES})

# OBJ/MTL import demo: renders the biplane hull from test_data/i15.obj with its
# imported material + SPAIN1.png texture (path overridable via argv[1]).
add_executable(obj_demo demo/obj_demo.cpp)
target_link_libraries(obj_demo godotpp_static ${BULLET_LIBRARIES} ${SDL2_LIBRARIES} ${OPENGL_LIBRARIES} ${LIBPNG_LIBRARIES})

# Enable testing
enable_testing()
add_executable(test_node tests/test_node.cpp)
target_link_libraries(test_node godotpp_static)
add_test(NAME TestNode COMMAND test_node)

add_executable(test_spatial tests/test_spatial.cpp)
target_link_libraries(test_spatial godotpp_static)
add_test(NAME TestSpatial COMMAND test_spatial)

# Math core conventions (right-handed YXZ Euler, column Basis ctor).
add_executable(test_math tests/test_math.cpp)
target_link_libraries(test_math godotpp_static)
add_test(NAME TestMath COMMAND test_math)

add_executable(test_mesh tests/test_mesh.cpp)
target_link_libraries(test_mesh godotpp_static)
add_test(NAME TestMesh COMMAND test_mesh)

add_executable(test_camera tests/test_camera.cpp)
target_link_libraries(test_camera godotpp_static)
add_test(NAME TestCamera COMMAND test_camera)

add_executable(test_renderer tests/test_renderer.cpp)
target_link_libraries(test_renderer godotpp_static ${SDL2_LIBRARIES} ${OPENGL_LIBRARIES})
add_test(NAME TestRenderer COMMAND test_renderer)

add_executable(test_physics tests/test_physics.cpp)
target_link_libraries(test_physics godotpp_static ${BULLET_LIBRARIES})
add_test(NAME TestPhysics COMMAND test_physics)

# VehicleBody (raycast-vehicle) simulation over the PhysicsServer.
add_executable(test_vehicle_body tests/test_vehicle_body.cpp)
target_link_libraries(test_vehicle_body godotpp_static ${BULLET_LIBRARIES})
add_test(NAME TestVehicleBody COMMAND test_vehicle_body)

# Audio (OpenAL-based AudioServer + AudioStreamSample + players).
add_executable(test_audio tests/test_audio.cpp)
target_link_libraries(test_audio godotpp_static ${OPENAL_LIB} ${VORBISFILE_LIB} ${VORBIS_LIB} ${OGG_LIB})
target_compile_definitions(test_audio PRIVATE GODOTPP_TEST_DATA="${CMAKE_SOURCE_DIR}/test_data")
add_test(NAME TestAudio COMMAND test_audio)

add_executable(test_light tests/test_light.cpp)
target_link_libraries(test_light godotpp_static)
add_test(NAME TestLight COMMAND test_light)

add_executable(test_texture tests/test_texture.cpp)
target_link_libraries(test_texture godotpp_static)
add_test(NAME TestTexture COMMAND test_texture)

# Engine frame semantics: fixed-step _physics_process, queue_free end-of-frame,
# SceneTree singleton -> active engine tree. Links SDL2/OpenGL because the
# static library pulls in the window layer (no window is actually created).
add_executable(test_engine tests/test_engine.cpp)
target_link_libraries(test_engine godotpp_static ${BULLET_LIBRARIES} ${SDL2_LIBRARIES} ${OPENGL_LIBRARIES})
add_test(NAME TestEngine COMMAND test_engine)

# ArrayMesh API: surfaces, formats, names, materials, AABB (no GL needed).
add_executable(test_array_mesh tests/test_array_mesh.cpp)
target_link_libraries(test_array_mesh godotpp_static)
add_test(NAME TestArrayMesh COMMAND test_array_mesh)

# OBJ/MTL import against the biplane hull in test_data/. Links libpng because
# the static library's Image::load_png / ObjLoader symbols need it at final link.
add_executable(test_obj_loader tests/test_obj_loader.cpp)
target_link_libraries(test_obj_loader godotpp_static ${LIBPNG_LIBRARIES})
target_compile_definitions(test_obj_loader PRIVATE GODOTPP_TEST_DATA="${CMAKE_SOURCE_DIR}/test_data")
add_test(NAME TestObjLoader COMMAND test_obj_loader)

# Core containers: Godot-style String (string.hpp).
add_executable(test_string tests/test_string.cpp)
target_link_libraries(test_string godotpp_static)
add_test(NAME TestString COMMAND test_string)

# Core containers: Variant (the type-erased value holder).
add_executable(test_variant tests/test_variant.cpp)
target_link_libraries(test_variant godotpp_static)
add_test(NAME TestVariant COMMAND test_variant)

# Core types: Color (RGBA + HSV).
add_executable(test_color tests/test_color.cpp)
target_link_libraries(test_color godotpp_static)
add_test(NAME TestColor COMMAND test_color)

# Core containers: List, Set, Dictionary.
add_executable(test_containers tests/test_containers.cpp)
target_link_libraries(test_containers godotpp_static)
add_test(NAME TestContainers COMMAND test_containers)

# Scene resources: Material (simplified StandardMaterial3D).
add_executable(test_material tests/test_material.cpp)
target_link_libraries(test_material godotpp_static)
add_test(NAME TestMaterial COMMAND test_material)

# Scene: CanvasItem -> Control -> Label (API-only canvas). Links FreeType
# because the static library's DynamicFont symbols need it at final link.
add_executable(test_canvas tests/test_canvas.cpp)
target_link_libraries(test_canvas godotpp_static ${FREETYPE_LIBRARIES})
target_compile_definitions(test_canvas PRIVATE GODOTPP_TEST_DATA="${CMAKE_SOURCE_DIR}/test_data")
add_test(NAME TestCanvas COMMAND test_canvas)
