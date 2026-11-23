// Math core tests (Godot 3.6 conventions): right-handed coordinate system,
// +Y up, node forward = -Z, Euler order YXZ (R = Ry * Rx * Rz), and the
// Basis(x_axis, y_axis, z_axis) constructor taking COLUMNS.
//
// These are the acceptance vectors from the fix plan: they pin down the
// handedness of every rotation entry point so a regression to left-handed or
// transposed matrices fails loudly here instead of in the demos.

#include <iostream>
#include <cmath>

#include "godotpp/core/math.hpp"

using namespace godot;

#define APPROX_EQ(a, b, eps) (std::abs((a) - (b)) < (eps))

static bool vec_approx(const Vector3& a, const Vector3& b, float eps) {
    return APPROX_EQ(a.x, b.x, eps) && APPROX_EQ(a.y, b.y, eps) && APPROX_EQ(a.z, b.z, eps);
}

static void fail(const char* msg) {
    std::cerr << "FAIL: " << msg << std::endl;
    exit(1);
}

// The three acceptance vectors from the plan.
void test_euler_acceptance_vectors() {
    std::cout << "Test: Euler acceptance vectors (YXZ, right-handed)" << std::endl;

    // Yaw +90 degrees: forward (-Z) must point to world -X.
    Basis yaw = Basis::from_euler(Vector3(0, PI / 2, 0));
    if (!vec_approx(yaw * Vector3(0, 0, -1), Vector3(-1, 0, 0), 0.001f)) {
        fail("from_euler((0, pi/2, 0)) must map -Z to (-1, 0, 0)");
    }

    // Pitch -90 degrees: forward must point straight down.
    Basis pitch = Basis::from_euler(Vector3(-PI / 2, 0, 0));
    if (!vec_approx(pitch * Vector3(0, 0, -1), Vector3(0, -1, 0), 0.001f)) {
        fail("from_euler((-pi/2, 0, 0)) must map -Z to (0, -1, 0)");
    }

    // Roll +90 degrees: the local X axis must point up.
    Basis roll = Basis::from_euler(Vector3(0, 0, PI / 2));
    if (!vec_approx(roll * Vector3(1, 0, 0), Vector3(0, 1, 0), 0.001f)) {
        fail("from_euler((0, 0, pi/2)) must map +X to (0, 1, 0)");
    }

    std::cout << "PASS" << std::endl;
}

// Each single-axis Euler angle must equal the corresponding axis-angle rotation.
void test_single_axis_rotations() {
    std::cout << "Test: Single-axis rotations (all three axes)" << std::endl;

    // Pitch +90: +Y -> +Z, forward (-Z) -> up (+Y).
    Basis rx = Basis::from_euler(Vector3(PI / 2, 0, 0));
    if (!vec_approx(rx * Vector3(0, 1, 0), Vector3(0, 0, 1), 0.001f) ||
        !vec_approx(rx * Vector3(0, 0, -1), Vector3(0, 1, 0), 0.001f)) {
        fail("pitch +90 must map +Y to +Z and -Z to +Y");
    }

    // Yaw +90: +X -> -Z (right-handed turn).
    Basis ry = Basis::from_euler(Vector3(0, PI / 2, 0));
    if (!vec_approx(ry * Vector3(1, 0, 0), Vector3(0, 0, -1), 0.001f)) {
        fail("yaw +90 must map +X to (0, 0, -1)");
    }

    // Roll +90: +X -> +Y, +Y -> -X.
    Basis rz = Basis::from_euler(Vector3(0, 0, PI / 2));
    if (!vec_approx(rz * Vector3(1, 0, 0), Vector3(0, 1, 0), 0.001f) ||
        !vec_approx(rz * Vector3(0, 1, 0), Vector3(-1, 0, 0), 0.001f)) {
        fail("roll +90 must map +X to +Y and +Y to -X");
    }

    std::cout << "PASS" << std::endl;
}

// The YXZ Euler matrix must equal the independently built Ry * Rx * Rz product.
void test_yxz_composition() {
    std::cout << "Test: YXZ composition equals Ry * Rx * Rz" << std::endl;

    const float x = -PI / 4, y = PI / 3, z = PI / 6;
    Basis from_euler = Basis::from_euler(Vector3(x, y, z));

    Basis ry = Basis::identity().rotated(Vector3(0, 1, 0), y);
    Basis rx = Basis::identity().rotated(Vector3(1, 0, 0), x);
    Basis rz = Basis::identity().rotated(Vector3(0, 0, 1), z);
    Basis product = ry * rx * rz;

    for (int i = 0; i < 3; ++i) {
        if (!vec_approx(from_euler.rows[i], product.rows[i], 0.00001f)) {
            fail("from_euler must equal Ry * Rx * Rz element-wise");
        }
    }

    // And both must agree when applied to vectors.
    const Vector3 probes[4] = {Vector3(1, 2, -3), Vector3(0, 0, -1),
                               Vector3(-1, 0.5f, 2), Vector3(0.7f, -0.7f, 0.7f)};
    for (const Vector3& v : probes) {
        if (!vec_approx(from_euler * v, product * v, 0.0001f)) {
            fail("from_euler and Ry*Rx*Rz must transform vectors identically");
        }
    }

    std::cout << "PASS" << std::endl;
}

// The three-argument constructor takes COLUMNS (local axes), Godot-style.
void test_basis_column_ctor() {
    std::cout << "Test: Basis(x_axis, y_axis, z_axis) column semantics" << std::endl;

    const Vector3 x_axis(1, 2, 3), y_axis(4, 5, 6), z_axis(7, 8, 9);
    Basis b(x_axis, y_axis, z_axis);

    if (!vec_approx(b * Vector3(1, 0, 0), x_axis, 0.00001f) ||
        !vec_approx(b * Vector3(0, 1, 0), y_axis, 0.00001f) ||
        !vec_approx(b * Vector3(0, 0, 1), z_axis, 0.00001f)) {
        fail("Basis columns must be the constructor's axis vectors");
    }

    // Orthonormal case: a look-at style frame whose local X points along world
    // -Z, Y stays up and Z points along world +X. Each unit axis must map to
    // the corresponding column (the local axes in world space).
    Basis frame(Vector3(0, 0, -1), Vector3(0, 1, 0), Vector3(1, 0, 0));
    if (!vec_approx(frame * Vector3(1, 0, 0), Vector3(0, 0, -1), 0.00001f) ||
        !vec_approx(frame * Vector3(0, 1, 0), Vector3(0, 1, 0), 0.00001f) ||
        !vec_approx(frame * Vector3(0, 0, 1), Vector3(1, 0, 0), 0.00001f)) {
        fail("orthonormal column frame must map unit axes to its columns");
    }

    std::cout << "PASS" << std::endl;
}

// get_euler must invert from_euler: a grid of angles plus the gimbal cases,
// where only matrix-level equivalence is required (roll is unobservable).
void test_euler_round_trip() {
    std::cout << "Test: Euler round-trip (grid + gimbal lock)" << std::endl;

    const float pitches[5] = {-1.3f, -0.7f, 0.0f, 0.4f, 1.2f};
    const float yaws[5] = {-2.5f, -0.9f, 0.0f, 1.1f, 2.8f};
    const float rolls[3] = {-0.6f, 0.0f, 0.5f};

    for (float x : pitches) {
        for (float y : yaws) {
            for (float z : rolls) {
                Vector3 v(x, y, z);
                Vector3 back = Basis::from_euler(v).get_euler();
                if (!vec_approx(back, v, 0.0001f)) {
                    std::cerr << "  input: (" << x << ", " << y << ", " << z << ")" << std::endl;
                    std::cerr << "  got:   (" << back.x << ", " << back.y << ", " << back.z << ")" << std::endl;
                    fail("get_euler(from_euler(v)) must equal v");
                }
            }
        }
    }

    // Near-gimbal with pitch still inside [-90, +90]: the angles themselves
    // must come back (asin is well-conditioned here), with looser tolerance.
    const float near_gimbal_in_range[2] = {PI / 2 - 0.01f, -PI / 2 + 0.01f};
    for (float x : near_gimbal_in_range) {
        Vector3 v(x, 0.9f, -0.4f);
        Vector3 back = Basis::from_euler(v).get_euler();
        if (!vec_approx(back, v, 0.001f)) {
            fail("near-gimbal round-trip must stay within 0.001 rad");
        }
    }

    // Near-gimbal with pitch OUTSIDE [-90, +90]: asin (like Godot's) folds the
    // recovered pitch back into range and shifts yaw/roll by +/-pi - a different
    // but equivalent Euler triple. Only matrix-level equivalence is required:
    // R(pi/2+e, y, z) == R(pi/2-e, y+pi, z+pi), and likewise for -pi/2-e.
    const float near_gimbal_out_of_range[2] = {PI / 2 + 0.01f, -PI / 2 - 0.01f};
    for (float x : near_gimbal_out_of_range) {
        Vector3 v(x, 0.9f, -0.4f);
        Basis original = Basis::from_euler(v);
        Basis recovered = Basis::from_euler(original.get_euler());
        for (int i = 0; i < 3; ++i) {
            if (!vec_approx(recovered.rows[i], original.rows[i], 0.001f)) {
                fail("out-of-range near-gimbal round-trip must preserve the matrix");
            }
        }
    }

    // Exact gimbal lock: the decomposition fixes roll to zero and folds it into
    // yaw (x = +90: yaw' = y - z; x = -90: yaw' = y + z). The recovered Euler
    // angles need not equal the input, but they must describe the SAME matrix.
    const Vector3 gimbal_cases[4] = {Vector3(PI / 2, 1.2f, 0.5f), Vector3(PI / 2, -0.8f, 2.0f),
                                     Vector3(-PI / 2, 0.7f, -1.1f), Vector3(-PI / 2, -2.4f, 0.3f)};
    for (const Vector3& v : gimbal_cases) {
        Basis original = Basis::from_euler(v);
        Basis recovered = Basis::from_euler(original.get_euler());
        for (int i = 0; i < 3; ++i) {
            if (!vec_approx(recovered.rows[i], original.rows[i], 0.001f)) {
                fail("gimbal-lock round-trip must preserve the matrix");
            }
        }
    }

    std::cout << "PASS" << std::endl;
}

// Axis-angle (Rodrigues) rotation: right-handed, orthonormal result, and the
// rotation axis is a fixed point.
void test_rotated_axis_angle() {
    std::cout << "Test: rotated(axis, angle) right-handed Rodrigues" << std::endl;

    // Single axes must match the Euler entry points exactly.
    if (!vec_approx(Basis::identity().rotated(Vector3(0, 1, 0), PI / 2).rows[0],
                    Basis::from_euler(Vector3(0, PI / 2, 0)).rows[0], 0.00001f) ||
        !vec_approx(Basis::identity().rotated(Vector3(1, 0, 0), -PI / 3).rows[1],
                    Basis::from_euler(Vector3(-PI / 3, 0, 0)).rows[1], 0.00001f) ||
        !vec_approx(Basis::identity().rotated(Vector3(0, 0, 1), PI).rows[2],
                    Basis::from_euler(Vector3(0, 0, PI)).rows[2], 0.00001f)) {
        fail("axis-angle rotation must match the Euler construction per axis");
    }

    // Arbitrary axis: orthonormal rows, unit determinant (proper rotation),
    // and the axis itself is invariant.
    Vector3 axis(1, 2, -1);
    axis = axis.normalized();
    const float angle = 0.9f;
    Basis r = Basis::identity().rotated(axis, angle);

    for (int i = 0; i < 3; ++i) {
        if (!APPROX_EQ(r.rows[i].length(), 1.0f, 0.0001f)) {
            fail("Rodrigues rotation must keep unit row lengths");
        }
    }
    for (int i = 0; i < 3; ++i) {
        for (int j = i + 1; j < 3; ++j) {
            if (!APPROX_EQ(r.rows[i].dot(r.rows[j]), 0.0f, 0.0001f)) {
                fail("Rodrigues rotation must keep rows orthogonal");
            }
        }
    }
    float det = r.rows[0].dot(r.rows[1].cross(r.rows[2]));
    if (!APPROX_EQ(det, 1.0f, 0.0001f)) {
        fail("Rodrigues rotation must have determinant +1 (right-handed)");
    }
    if (!vec_approx(r * axis, axis, 0.0001f)) {
        fail("the rotation axis must be a fixed point of the rotation");
    }

    // Pre-multiplication: rotating an already-rotated basis composes globally.
    Basis composed = Basis::identity().rotated(Vector3(0, 1, 0), PI / 2).rotated(axis, angle);
    if (!vec_approx(composed.rows[0], (r * Basis::from_euler(Vector3(0, PI / 2, 0))).rows[0], 0.0001f)) {
        fail("rotated() must pre-multiply (global-frame composition)");
    }

    std::cout << "PASS" << std::endl;
}

// Basis <-> Quaternion round-trip through both directions at once.
void test_quaternion_round_trip() {
    std::cout << "Test: Basis <-> Quaternion round-trip" << std::endl;

    const Vector3 eulers[5] = {Vector3(0, 0, 0), Vector3(PI / 2, 0, 0), Vector3(0, PI / 2, 0),
                               Vector3(-PI / 4, PI / 3, PI / 6), Vector3(1.2f, -2.5f, 0.7f)};

    for (const Vector3& e : eulers) {
        Basis b = Basis::from_euler(e);
        Quaternion q = b.get_rotation_quaternion();
        Basis back = Basis::from_quaternion(q);
        for (int i = 0; i < 3; ++i) {
            if (!vec_approx(back.rows[i], b.rows[i], 0.0001f)) {
                fail("Basis -> Quaternion -> Basis must be the identity");
            }
        }

        // The quaternion's vector rotation must match the basis'.
        const Vector3 probes[2] = {Vector3(1, -2, 3), Vector3(0, 0, -1)};
        for (const Vector3& v : probes) {
            if (!vec_approx(q * v, b * v, 0.0001f)) {
                fail("quaternion and basis must rotate vectors identically");
            }
        }
    }

    std::cout << "PASS" << std::endl;
}

int main() {
    std::cout << "=== GodotPP Math Tests ===" << std::endl;
    std::cout << std::endl;

    test_euler_acceptance_vectors();
    test_single_axis_rotations();
    test_yxz_composition();
    test_basis_column_ctor();
    test_euler_round_trip();
    test_rotated_axis_angle();
    test_quaternion_round_trip();

    std::cout << std::endl;
    std::cout << "All tests passed!" << std::endl;
    return 0;
}
