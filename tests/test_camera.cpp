#include <iostream>
#include <cmath>
#include "godotpp/scene/camera.hpp"

using namespace godot;

#define APPROX_EQ(a, b, eps) (std::abs((a) - (b)) < (eps))

// NDC z of a point under a projection matrix (full clip-space divide)
float ndc_z(const Matrix& p_m, const Vector3& p_point) {
    float w = p_m(3, 0) * p_point.x + p_m(3, 1) * p_point.y + p_m(3, 2) * p_point.z + p_m(3, 3);
    float z = p_m(2, 0) * p_point.x + p_m(2, 1) * p_point.y + p_m(2, 2) * p_point.z + p_m(2, 3);
    return w != 0.0f ? z / w : 0.0f;
}

void test_matrix_basics() {
    std::cout << "Test: Matrix identity and multiplication" << std::endl;

    Matrix m = Matrix::identity();
    Vector3 p(1, 2, 3);
    Vector3 r = m.xform(p);
    if (!(r == p)) {
        std::cerr << "FAIL: Identity matrix must not move points" << std::endl;
        exit(1);
    }

    // Translation-only transform from Transform3D
    Transform3D t(Basis::identity(), Vector3(4, 5, 6));
    Matrix mt = Matrix::from_transform(t);
    r = mt.xform(Vector3());
    if (!APPROX_EQ(r.x, 4, 0.001f) || !APPROX_EQ(r.y, 5, 0.001f) || !APPROX_EQ(r.z, 6, 0.001f)) {
        std::cerr << "FAIL: from_transform translation incorrect" << std::endl;
        exit(1);
    }

    // Identity * M == M
    Matrix a = Matrix::perspective(PI / 4, 2.0f, 0.1f, 10.0f);
    Matrix b = Matrix::identity() * a;
    if (!APPROX_EQ(b(0, 0), a(0, 0), 0.001f) || !APPROX_EQ(b(3, 2), a(3, 2), 0.001f)) {
        std::cerr << "FAIL: Identity * M != M" << std::endl;
        exit(1);
    }

    // fill_gl_column_major must be the transpose of row-major storage
    float gl[16];
    a.fill_gl_column_major(gl);
    if (!APPROX_EQ(gl[2], a(0, 2), 1e-6f) || !APPROX_EQ(gl[8], a(2, 0), 1e-6f)) {
        std::cerr << "FAIL: Column-major upload layout incorrect" << std::endl;
        exit(1);
    }

    std::cout << "PASS" << std::endl;
}

void test_perspective_projection() {
    std::cout << "Test: Perspective projection matrix" << std::endl;

    Camera cam;
    cam.set_fov(90.0f);
    cam.set_near(0.1f);
    cam.set_far(10.0f);
    Matrix m = cam.get_projection_matrix(2.0f); // aspect 2:1

    float f = 1.0f / std::tan(90.0f * DEG_TO_RAD * 0.5f); // tan(45deg) = 1 -> f = 1
    if (!APPROX_EQ(m(1, 1), f, 0.001f)) {
        std::cerr << "FAIL: Perspective y-scale incorrect" << std::endl;
        exit(1);
    }
    if (!APPROX_EQ(m(0, 0), f / 2.0f, 0.001f)) {
        std::cerr << "FAIL: Perspective x-scale must be divided by aspect" << std::endl;
        exit(1);
    }

    // A point on the view axis stays centered
    Vector3 center = m.xform(Vector3(0, 0, -5));
    if (!APPROX_EQ(center.x, 0, 0.001f) || !APPROX_EQ(center.y, 0, 0.001f)) {
        std::cerr << "FAIL: View-axis point must project to center" << std::endl;
        exit(1);
    }

    // Near plane maps to NDC z = -1, far plane to +1 (OpenGL convention)
    float zn = ndc_z(m, Vector3(0, 0, -cam.get_near()));
    float zf = ndc_z(m, Vector3(0, 0, -cam.get_far()));
    if (!APPROX_EQ(zn, -1.0f, 0.01f)) {
        std::cerr << "FAIL: Near plane NDC z = " << zn << ", expected -1" << std::endl;
        exit(1);
    }
    if (!APPROX_EQ(zf, 1.0f, 0.01f)) {
        std::cerr << "FAIL: Far plane NDC z = " << zf << ", expected +1" << std::endl;
        exit(1);
    }

    // A point on the frustum edge (tan(45deg) * distance up at d=5) -> NDC y = +1
    float w = m(3, 2) * (-5.0f); // w_clip for z=-5
    Vector3 edge_clip = m.xform(Vector3(0, 5.0f, -5.0f));
    if (!APPROX_EQ(edge_clip.y / w, 1.0f, 0.01f)) {
        std::cerr << "FAIL: Frustum edge must map to NDC y = +1" << std::endl;
        exit(1);
    }

    // Wider FOV sees more of the scene, so the projection scale f = 1/tan(fov/2) shrinks
    Camera wide;
    wide.set_fov(120.0f);
    Matrix mw = wide.get_projection_matrix(2.0f);
    if (!(mw(1, 1) < m(1, 1))) {
        std::cerr << "FAIL: Wider FOV must decrease the projection scale" << std::endl;
        exit(1);
    }

    std::cout << "PASS" << std::endl;
}

void test_ortho_projection() {
    std::cout << "Test: Orthographic projection matrix" << std::endl;

    Camera cam;
    cam.set_projection(Camera::PROJECTION_ORTHOGONAL);
    cam.set_size(2.0f);
    cam.set_near(0.1f);
    cam.set_far(10.0f);
    Matrix m = cam.get_projection_matrix(2.0f);

    // Center of the view stays centered
    Vector3 c = m.xform(Vector3(0, 0, -5));
    if (!APPROX_EQ(c.x, 0, 0.001f) || !APPROX_EQ(c.y, 0, 0.001f)) {
        std::cerr << "FAIL: Ortho center must project to origin" << std::endl;
        exit(1);
    }

    // Half extents map to NDC +-1 (w = 1 for ortho)
    Vector3 corner = m.xform(Vector3(2.0f, 1.0f, -5)); // half_w=size*aspect/2=2, half_h=1
    if (!APPROX_EQ(corner.x, 1.0f, 0.01f) || !APPROX_EQ(corner.y, 1.0f, 0.01f)) {
        std::cerr << "FAIL: Ortho corner must map to NDC (1, 1)" << std::endl;
        exit(1);
    }

    // Depth is preserved linearly
    float zn = ndc_z(m, Vector3(0, 0, -cam.get_near()));
    float zf = ndc_z(m, Vector3(0, 0, -cam.get_far()));
    if (!APPROX_EQ(zn, -1.0f, 0.01f) || !APPROX_EQ(zf, 1.0f, 0.01f)) {
        std::cerr << "FAIL: Ortho near/far must map to NDC z = -1/+1" << std::endl;
        exit(1);
    }

    std::cout << "PASS" << std::endl;
}

void test_camera_view_transform() {
    std::cout << "Test: Camera view transform" << std::endl;

    // Translation-only camera at (0, 0, 5): world origin appears at (0, 0, -5)
    Camera cam;
    cam.set_position(Vector3(0, 0, 5));
    Transform3D view = cam.get_view_transform();
    Vector3 p = view * Vector3();
    if (!APPROX_EQ(p.x, 0, 0.001f) || !APPROX_EQ(p.y, 0, 0.001f) || !APPROX_EQ(p.z, -5, 0.001f)) {
        std::cerr << "FAIL: View transform of translated camera incorrect" << std::endl;
        exit(1);
    }

    // Round trip: view * global must be identity for any local point
    cam.rotate_y(PI / 3);
    cam.translate(Vector3(1, -2, 0));
    Transform3D gt = cam.get_global_transform();
    view = cam.get_view_transform();
    Vector3 local(0.7f, -1.3f, 4.2f);
    Vector3 world = gt * local;
    Vector3 back = view * world;
    if (!APPROX_EQ(back.x, local.x, 0.001f) || !APPROX_EQ(back.y, local.y, 0.001f) ||
        !APPROX_EQ(back.z, local.z, 0.001f)) {
        std::cerr << "FAIL: view * global must round-trip a local point" << std::endl;
        exit(1);
    }

    // get_class_name sanity for the new class in the hierarchy
    if (cam.get_class_name() != "Camera") {
        std::cerr << "FAIL: Camera class name incorrect" << std::endl;
        exit(1);
    }

    std::cout << "PASS" << std::endl;
}

int main() {
    std::cout << "=== GodotPP Camera Tests ===" << std::endl;
    std::cout << std::endl;

    test_matrix_basics();
    test_perspective_projection();
    test_ortho_projection();
    test_camera_view_transform();

    std::cout << std::endl;
    std::cout << "All tests passed!" << std::endl;

    return 0;
}
