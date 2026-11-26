cmake_minimum_required(VERSION 3.10)
project(godotpp VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Find OpenGL and SDL2 (via pkg-config). The window layer (render/sdl_window)
# creates the window + GL context through SDL; renderers only use raw GL on it.
find_package(OpenGL REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(SDL2 REQUIRED sdl2)

# Bullet physics backend (libbullet-dev ships no CMake config file, so link the
# library names directly: Dynamics pulls in Collision + LinearMath). Bullet's own
# headers use relative includes ("LinearMath/..."), hence the include path.
set(BULLET_LIBRARIES BulletDynamics BulletCollision LinearMath)

# Include directories
include_directories(${CMAKE_SOURCE_DIR}/include)
include_directories(/usr/include/bullet)
include_directories(${OPENGL_INCLUDE_DIR})
include_directories(${SDL2_INCLUDE_DIRS})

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
    src/scene/light.cpp
    src/scene/image.cpp
    src/scene/texture.cpp
    src/render/renderer.cpp
    src/render/gl_renderer_base.cpp
    src/render/gl2_renderer.cpp
    src/render/gl3_renderer.cpp
    src/render/sdl_window.cpp
    src/engine.cpp
)

# Create static library
add_library(godotpp_static STATIC ${LIB_SOURCES})
target_link_libraries(godotpp_static ${BULLET_LIBRARIES} ${SDL2_LIBRARIES} ${OPENGL_LIBRARIES})

# Create shared library
add_library(godotpp SHARED ${LIB_SOURCES})
target_link_libraries(godotpp ${BULLET_LIBRARIES} ${SDL2_LIBRARIES} ${OPENGL_LIBRARIES})

# Demo application (interactive 3D scene; needs SDL2 + OpenGL at link time)
add_executable(godotpp_demo demo/main.cpp)
target_link_libraries(godotpp_demo godotpp_static ${BULLET_LIBRARIES} ${SDL2_LIBRARIES} ${OPENGL_LIBRARIES})

# First-person navigation demo (KinematicBody player + attached camera).
add_executable(fps_demo demo/fps/fps_demo.cpp)
target_link_libraries(fps_demo godotpp_static ${BULLET_LIBRARIES} ${SDL2_LIBRARIES} ${OPENGL_LIBRARIES})

# Minimal example of the new Engine API (app only builds a scene + runs it).
add_executable(engine_minimal demo/engine_minimal.cpp)
target_link_libraries(engine_minimal godotpp_static ${BULLET_LIBRARIES} ${SDL2_LIBRARIES} ${OPENGL_LIBRARIES})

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
