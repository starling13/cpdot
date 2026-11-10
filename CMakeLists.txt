cmake_minimum_required(VERSION 3.10)
project(godotpp VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Find SDL2
find_package(PkgConfig REQUIRED)
pkg_check_modules(SDL2 REQUIRED sdl2)

# Find OpenGL
find_package(OpenGL REQUIRED)

# Include directories
include_directories(${CMAKE_SOURCE_DIR}/include)
include_directories(${SDL2_INCLUDE_DIRS})
include_directories(${OPENGL_INCLUDE_DIR})

# Library sources
set(LIB_SOURCES
    src/core/math.cpp
    src/core/error.cpp
    src/core/object.cpp
    src/containers/variant.cpp
    src/scene/node.cpp
    src/scene/spatial.cpp
    src/scene/mesh.cpp
    src/scene/primitive_mesh.cpp
    src/scene/mesh_instance.cpp
)

# Create static library
add_library(godotpp_static STATIC ${LIB_SOURCES})
target_link_libraries(godotpp_static ${SDL2_LIBRARIES} ${OPENGL_LIBRARIES})

# Create shared library
add_library(godotpp SHARED ${LIB_SOURCES})
target_link_libraries(godotpp ${SDL2_LIBRARIES} ${OPENGL_LIBRARIES})

# Test application
add_executable(godotpp_demo demo/main.cpp)
target_link_libraries(godotpp_demo godotpp_static)

# Enable testing
enable_testing()
add_executable(test_node tests/test_node.cpp)
target_link_libraries(test_node godotpp_static)
add_test(NAME TestNode COMMAND test_node)

add_executable(test_spatial tests/test_spatial.cpp)
target_link_libraries(test_spatial godotpp_static)
add_test(NAME TestSpatial COMMAND test_spatial)

add_executable(test_mesh tests/test_mesh.cpp)
target_link_libraries(test_mesh godotpp_static)
add_test(NAME TestMesh COMMAND test_mesh)
