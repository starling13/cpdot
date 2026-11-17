#ifndef GODOTPP_MATH_HPP
#define GODOTPP_MATH_HPP

#include <cmath>
#include <cstdint>

namespace godot {

// PI constants
constexpr float PI = 3.14159265358979323846f;
constexpr float TAU = 6.28318530717958647692f;
constexpr float DEG_TO_RAD = PI / 180.0f;
constexpr float RAD_TO_DEG = 180.0f / PI;
constexpr float CMP_EPSILON = 1e-5f;
constexpr float CMP_EPSILON_SQ = CMP_EPSILON * CMP_EPSILON;

// Vector2 - 2D vector
class Vector2 {
public:
    float x, y;

    // Constructors
    constexpr Vector2() : x(0), y(0) {}
    constexpr Vector2(float p_x, float p_y) : x(p_x), y(p_y) {}

    // Component access
    float& operator[](int p_idx) { return p_idx == 0 ? x : y; }
    const float& operator[](int p_idx) const { return p_idx == 0 ? x : y; }

    // Arithmetic operators
    Vector2 operator+(const Vector2& v) const { return Vector2(x + v.x, y + v.y); }
    Vector2 operator-(const Vector2& v) const { return Vector2(x - v.x, y - v.y); }
    Vector2 operator*(float s) const { return Vector2(x * s, y * s); }
    Vector2 operator/(float s) const { return Vector2(x / s, y / s); }
    Vector2& operator+=(const Vector2& v) { x += v.x; y += v.y; return *this; }
    Vector2& operator-=(const Vector2& v) { x -= v.x; y -= v.y; return *this; }
    Vector2& operator*=(float s) { x *= s; y *= s; return *this; }
    Vector2& operator/=(float s) { x /= s; y /= s; return *this; }
    Vector2 operator-() const { return Vector2(-x, -y); }

    // Comparison
    bool operator==(const Vector2& v) const { return x == v.x && y == v.y; }
    bool operator!=(const Vector2& v) const { return !(*this == v); }
    bool operator<(const Vector2& v) const { return x < v.x || (x == v.x && y < v.y); }

    // Math operations
    float length() const { return std::sqrt(x * x + y * y); }
    float length_squared() const { return x * x + y * y; }
    Vector2 normalized() const {
        float len = length();
        return len > 0 ? *this / len : Vector2();
    }
    float dot(const Vector2& v) const { return x * v.x + y * v.y; }
    float cross(const Vector2& v) const { return x * v.y - y * v.x; }
    Vector2 abs() const { return Vector2(x < 0 ? -x : x, y < 0 ? -y : y); }
    Vector2 slide(const Vector2& normal) const { return *this - normal * normal.dot(*this); }
    Vector2 project(const Vector2& v) const { return v * v.dot(*this) / v.length_squared(); }
    Vector2 rotated(float angle) const {
        float c = std::cos(angle);
        float s = std::sin(angle);
        return Vector2(x * c - y * s, x * s + y * c);
    }
    Vector2 orthogonal() const { return Vector2(-y, x); }

    // Static methods
    static float dot(const Vector2& a, const Vector2& b) { return a.x * b.x + a.y * b.y; }
    static float cross(const Vector2& a, const Vector2& b) { return a.x * b.y - a.y * b.x; }
    static float distance(const Vector2& a, const Vector2& b) { return (a - b).length(); }
    static float distance_squared(const Vector2& a, const Vector2& b) { return (a - b).length_squared(); }
    static Vector2 lerp(const Vector2& a, const Vector2& b, float t) { return a + (b - a) * t; }
    static Vector2 move_toward(const Vector2& a, const Vector2& b, float max_move) {
        Vector2 diff = b - a;
        float len = diff.length();
        if (len <= max_move) return b;
        if (len == 0) return a;
        return a + diff / len * max_move;
    }
};

// Vector3 - 3D vector
class Vector3 {
public:
    float x, y, z;

    // Constructors
    constexpr Vector3() : x(0), y(0), z(0) {}
    constexpr Vector3(float p_x, float p_y, float p_z) : x(p_x), y(p_y), z(p_z) {}

    // Constants (declared here, defined in .cpp)
    static const Vector3 AXIS_X;
    static const Vector3 AXIS_Y;
    static const Vector3 AXIS_Z;
    static const Vector3 ONE;
    static const Vector3 ZERO;
    static const Vector3 INF;

    // Component access
    float& operator[](int p_idx) {
        if (p_idx == 0) return x;
        if (p_idx == 1) return y;
        return z;
    }
    const float& operator[](int p_idx) const {
        if (p_idx == 0) return x;
        if (p_idx == 1) return y;
        return z;
    }

    // Arithmetic operators
    Vector3 operator+(const Vector3& v) const { return Vector3(x + v.x, y + v.y, z + v.z); }
    Vector3 operator-(const Vector3& v) const { return Vector3(x - v.x, y - v.y, z - v.z); }
    Vector3 operator*(float s) const { return Vector3(x * s, y * s, z * s); }
    Vector3 operator/(float s) const { return Vector3(x / s, y / s, z / s); }
    Vector3& operator+=(const Vector3& v) { x += v.x; y += v.y; z += v.z; return *this; }
    Vector3& operator-=(const Vector3& v) { x -= v.x; y -= v.y; z -= v.z; return *this; }
    Vector3& operator*=(float s) { x *= s; y *= s; z *= s; return *this; }
    Vector3& operator/=(float s) { x /= s; y /= s; z /= s; return *this; }
    Vector3 operator-() const { return Vector3(-x, -y, -z); }

    // Comparison
    bool operator==(const Vector3& v) const { return x == v.x && y == v.y && z == v.z; }
    bool operator!=(const Vector3& v) const { return !(*this == v); }
    bool operator<(const Vector3& v) const { return x < v.x || (x == v.x && (y < v.y || (y == v.y && z < v.z))); }

    // Math operations
    float length() const { return std::sqrt(x * x + y * y + z * z); }
    float length_squared() const { return x * x + y * y + z * z; }
    float length_inverse() const {
        float len = length();
        return len > 0 ? 1.0f / len : 0;
    }
    Vector3 normalized() const {
        float len = length();
        return len > 0 ? *this / len : Vector3();
    }
    float dot(const Vector3& v) const { return x * v.x + y * v.y + z * v.z; }
    Vector3 cross(const Vector3& v) const {
        return Vector3(y * v.z - z * v.y, z * v.x - x * v.z, x * v.y - y * v.x);
    }
    Vector3 abs() const { return Vector3(x < 0 ? -x : x, y < 0 ? -y : y, z < 0 ? -z : z); }
    Vector3 floor() const { return Vector3(std::floor(x), std::floor(y), std::floor(z)); }
    Vector3 ceil() const { return Vector3(std::ceil(x), std::ceil(y), std::ceil(z)); }
    Vector3 round() const { return Vector3(std::round(x), std::round(y), std::round(z)); }

    // Static methods
    static float dot(const Vector3& a, const Vector3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
    static Vector3 cross(const Vector3& a, const Vector3& b) {
        return Vector3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
    }
    static float distance(const Vector3& a, const Vector3& b) { return (a - b).length(); }
    static float distance_squared(const Vector3& a, const Vector3& b) { return (a - b).length_squared(); }
    static Vector3 lerp(const Vector3& a, const Vector3& b, float t) { return a + (b - a) * t; }
    static Vector3 slerp(const Vector3& a, const Vector3& b, float t);
    static Vector3 move_toward(const Vector3& a, const Vector3& b, float max_move) {
        Vector3 diff = b - a;
        float len = diff.length();
        if (len <= max_move) return b;
        if (len == 0) return a;
        return a + diff / len * max_move;
    }
    static Vector3 reflect(const Vector3& a, const Vector3& b) { return a - b * 2 * a.dot(b); }
    static Vector3 rotate(const Vector3& a, const Vector3& axis, float angle);
};

// Quaternion - 3D rotation
class Quaternion {
public:
    float x, y, z, w;

    // Constructors
    constexpr Quaternion() : x(0), y(0), z(0), w(1) {}
    constexpr Quaternion(float p_x, float p_y, float p_z, float p_w) : x(p_x), y(p_y), z(p_z), w(p_w) {}

    // From axis-angle
    static Quaternion look_at(const Vector3& p_direction, const Vector3& p_up = Vector3::AXIS_Y) {
        Vector3 forward = p_direction.normalized();
        Vector3 right = forward.cross(p_up).normalized();
        Vector3 up = forward.cross(right);
        return Quaternion(right.x, right.y, right.z, 0) * Quaternion(up.x, up.y, up.z, 0) + Quaternion(0, 0, 0, 1);
    }

    // From euler angles
    static Quaternion from_euler(const Vector3& e) {
        return Quaternion::from_euler_order(e, 0); // Default order
    }

    static Quaternion from_euler_order(const Vector3& e, int order) {
        float cx = std::cos(e.x * 0.5f), sx = std::sin(e.x * 0.5f);
        float cy = std::cos(e.y * 0.5f), sy = std::sin(e.y * 0.5f);
        float cz = std::cos(e.z * 0.5f), sz = std::sin(e.z * 0.5f);

        if (order == 0) { // XYZ
            return Quaternion(cx * sy * sz + sx * cy * cz,
                              sx * cy * sz - cx * sy * cz,
                              cx * sy * cz + sx * cy * sz,
                              cx * cy * cz - sx * sy * sz);
        }
        return Quaternion();
    }

    // Arithmetic
    Quaternion operator+(const Quaternion& q) const {
        return Quaternion(x + q.x, y + q.y, z + q.z, w + q.w);
    }
    Quaternion operator-(const Quaternion& q) const {
        return Quaternion(x - q.x, y - q.y, z - q.z, w - q.w);
    }
    Quaternion operator-() const {
        return Quaternion(-x, -y, -z, -w);
    }
    Quaternion operator*(float s) const {
        return Quaternion(x * s, y * s, z * s, w * s);
    }
    Quaternion operator/(float s) const {
        return Quaternion(x / s, y / s, z / s, w / s);
    }
    Quaternion operator*(const Quaternion& q) const {
        return Quaternion(
            w * q.x + x * q.w + y * q.z - z * q.y,
            w * q.y - x * q.z + y * q.w + z * q.x,
            w * q.z + x * q.y - y * q.x + z * q.w,
            w * q.w - x * q.x - y * q.y - z * q.z
        );
    }
    Vector3 operator*(const Vector3& v) const {
        Vector3 uv = Vector3::cross(Vector3(x, y, z), v);
        Vector3 uuv = Vector3::cross(Vector3(x, y, z), uv);
        return v + (uv * w + uuv) * 2;
    }

    // Math operations
    float length() const { return std::sqrt(x * x + y * y + z * z + w * w); }
    float length_squared() const { return x * x + y * y + z * z + w * w; }
    Quaternion normalized() const {
        float len = length();
        return len > 0 ? *this / len : Quaternion();
    }
    float dot(const Quaternion& q) const { return x * q.x + y * q.y + z * q.z + w * q.w; }
    Quaternion inverse() const {
        float len = length_squared();
        if (len == 0) return Quaternion();
        return Quaternion(-x / len, -y / len, -z / len, w / len);
    }
    Quaternion conjugate() const { return Quaternion(-x, -y, -z, w); }

    // Static methods
    static Quaternion slerp(const Quaternion& a, const Quaternion& b, float t) {
        if (t <= 0) return a;
        if (t >= 1) return b;

        float dot = a.dot(b);
        Quaternion b_out = b;

        if (dot < 0) {
            dot = -dot;
            b_out = -b;
        }

        if (dot > 0.9995f) {
            // Nearly parallel, use linear interpolation
            Quaternion result = a + (b_out - a) * t;
            return result.normalized();
        }

        float theta = std::acos(dot);
        float sin_theta = std::sin(theta);
        float a_coef = std::sin((1 - t) * theta) / sin_theta;
        float b_coef = std::sin(t * theta) / sin_theta;

        return a * a_coef + b_out * b_coef;
    }

    // To euler angles (XYZ order)
    Vector3 get_euler() const {
        // Calculate sin(2*angle) for each axis
        float sin_2x = 2 * (w * x + y * z);
        float sin_2y = 2 * (w * y - x * z);
        float sin_2z = 2 * (w * z + x * y);
        float cos_2x = 1 - 2 * (y * y + z * z);
        float cos_2z = 1 - 2 * (x * x + y * y);

        // Handle gimbal lock
        if (sin_2y >= 1.0f - CMP_EPSILON) {
            return Vector3(0, PI / 2, 0);
        }
        if (sin_2y <= -1.0f + CMP_EPSILON) {
            return Vector3(0, -PI / 2, 0);
        }

        return Vector3(
            std::atan2(sin_2x, cos_2x),
            std::asin(sin_2y),
            std::atan2(sin_2z, cos_2z)
        );
    }
};

// Basis - 3x3 matrix for rotation/scale
class Basis {
public:
    Vector3 rows[3];

    // Constructors
    Basis() {
        rows[0] = Vector3(1, 0, 0);
        rows[1] = Vector3(0, 1, 0);
        rows[2] = Vector3(0, 0, 1);
    }

    Basis(const Vector3& r0, const Vector3& r1, const Vector3& r2) {
        rows[0] = r0;
        rows[1] = r1;
        rows[2] = r2;
    }

    // Static constructors
    static Basis identity() {
        return Basis(Vector3(1, 0, 0), Vector3(0, 1, 0), Vector3(0, 0, 1));
    }

    static Basis from_euler(const Vector3& e) {
        return Basis::identity().rotated(e);
    }

    static Basis from_quaternion(const Quaternion& q) {
        return Basis(
            Vector3(1 - 2 * q.y * q.y - 2 * q.z * q.z, 2 * q.x * q.y - 2 * q.w * q.z, 2 * q.x * q.z + 2 * q.w * q.y),
            Vector3(2 * q.x * q.y + 2 * q.w * q.z, 1 - 2 * q.x * q.x - 2 * q.z * q.z, 2 * q.y * q.z - 2 * q.w * q.x),
            Vector3(2 * q.x * q.z - 2 * q.w * q.y, 2 * q.y * q.z + 2 * q.w * q.x, 1 - 2 * q.x * q.x - 2 * q.y * q.y)
        );
    }

    static Basis look_at(const Vector3& target, const Vector3& up = Vector3::AXIS_Y) {
        Vector3 z = -target.normalized();
        Vector3 x = up.cross(z).normalized();
        Vector3 y = z.cross(x);
        return Basis(x, y, z);
    }

    // Component access
    Vector3& operator[](int idx) { return rows[idx]; }
    const Vector3& operator[](int idx) const { return rows[idx]; }

    // Arithmetic
    Basis operator*(const Basis& b) const {
        // Standard matrix multiplication for row-based matrices
        return Basis(
            Vector3(
                rows[0].x * b.rows[0].x + rows[0].y * b.rows[1].x + rows[0].z * b.rows[2].x,
                rows[0].x * b.rows[0].y + rows[0].y * b.rows[1].y + rows[0].z * b.rows[2].y,
                rows[0].x * b.rows[0].z + rows[0].y * b.rows[1].z + rows[0].z * b.rows[2].z
            ),
            Vector3(
                rows[1].x * b.rows[0].x + rows[1].y * b.rows[1].x + rows[1].z * b.rows[2].x,
                rows[1].x * b.rows[0].y + rows[1].y * b.rows[1].y + rows[1].z * b.rows[2].y,
                rows[1].x * b.rows[0].z + rows[1].y * b.rows[1].z + rows[1].z * b.rows[2].z
            ),
            Vector3(
                rows[2].x * b.rows[0].x + rows[2].y * b.rows[1].x + rows[2].z * b.rows[2].x,
                rows[2].x * b.rows[0].y + rows[2].y * b.rows[1].y + rows[2].z * b.rows[2].y,
                rows[2].x * b.rows[0].z + rows[2].y * b.rows[1].z + rows[2].z * b.rows[2].z
            )
        );
    }

    Vector3 operator*(const Vector3& v) const {
        // Standard matrix-vector multiplication (rows are matrix rows)
        return Vector3(
            rows[0].x * v.x + rows[0].y * v.y + rows[0].z * v.z,
            rows[1].x * v.x + rows[1].y * v.y + rows[1].z * v.z,
            rows[2].x * v.x + rows[2].y * v.y + rows[2].z * v.z
        );
    }

    // Transform operations
    Basis rotated(const Vector3& axis, float angle) const {
        // Left-handed rotation matrix (Godot style)
        float c = std::cos(angle);
        float s = std::sin(angle);
        float t = 1 - c;
        float ax = axis.x, ay = axis.y, az = axis.z;

        // Left-handed rotation matrix (Godot convention)
        Vector3 r0(t * ax * ax + c, t * ax * ay + s * az, t * ax * az - s * ay);
        Vector3 r1(t * ax * ay - s * az, t * ay * ay + c, t * ay * az + s * ax);
        Vector3 r2(t * ax * az + s * ay, t * ay * az - s * ax, t * az * az + c);

        return Basis(r0, r1, r2) * *this;
    }

    Basis rotated(const Vector3& euler) const {
        float cx = std::cos(euler.x), sx = std::sin(euler.x);
        float cy = std::cos(euler.y), sy = std::sin(euler.y);
        float cz = std::cos(euler.z), sz = std::sin(euler.z);

        return Basis(
            Vector3(cy * cz, cy * sz, -sy),
            Vector3(sx * sy * cz - cx * sz, sx * sy * sz + cx * cz, sx * cy),
            Vector3(cx * sy * cz + sx * sz, cx * sy * sz - sx * cz, cx * cy)
        ) * *this;
    }

    Basis scaled(const Vector3& scale) const {
        return Basis(rows[0] * scale.x, rows[1] * scale.y, rows[2] * scale.z);
    }

    Basis get_rotation_scaled() const {
        return Basis(
            rows[0].normalized(),
            rows[1].normalized(),
            rows[2].normalized()
        );
    }

    Vector3 get_scale() const {
        return Vector3(rows[0].length(), rows[1].length(), rows[2].length());
    }

    Quaternion get_rotation_quaternion() const {
        return get_rotation_quaternion_from_basis(*this);
    }

    Vector3 get_euler() const {
        return get_rotation_quaternion().get_euler();
    }

    Basis transposed() const {
        return Basis(
            Vector3(rows[0].x, rows[1].x, rows[2].x),
            Vector3(rows[0].y, rows[1].y, rows[2].y),
            Vector3(rows[0].z, rows[1].z, rows[2].z)
        );
    }

    Basis inverted() const {
        return transposed(); // For orthonormal basis
    }

    // Static helper
    static Quaternion get_rotation_quaternion_from_basis(const Basis& b) {
        float tr = b.rows[0].x + b.rows[1].y + b.rows[2].z;
        Quaternion q;

        if (tr > 0) {
            float s = std::sqrt(tr + 1) * 2;
            q.w = 0.25f * s;
            q.x = (b.rows[2].y - b.rows[1].z) / s;
            q.y = (b.rows[0].z - b.rows[2].x) / s;
            q.z = (b.rows[1].x - b.rows[0].y) / s;
        } else if (b.rows[0].x > b.rows[1].y && b.rows[0].x > b.rows[2].z) {
            float s = std::sqrt(1 + b.rows[0].x - b.rows[1].y - b.rows[2].z) * 2;
            q.w = (b.rows[2].y - b.rows[1].z) / s;
            q.x = 0.25f * s;
            q.y = (b.rows[0].y + b.rows[1].x) / s;
            q.z = (b.rows[0].z + b.rows[2].x) / s;
        } else if (b.rows[1].y > b.rows[2].z) {
            float s = std::sqrt(1 + b.rows[1].y - b.rows[0].x - b.rows[2].z) * 2;
            q.w = (b.rows[0].z - b.rows[2].x) / s;
            q.x = (b.rows[0].y + b.rows[1].x) / s;
            q.y = 0.25f * s;
            q.z = (b.rows[1].z + b.rows[2].y) / s;
        } else {
            float s = std::sqrt(1 + b.rows[2].z - b.rows[0].x - b.rows[1].y) * 2;
            q.w = (b.rows[1].x - b.rows[0].y) / s;
            q.x = (b.rows[0].z + b.rows[2].x) / s;
            q.y = (b.rows[1].z + b.rows[2].y) / s;
            q.z = 0.25f * s;
        }

        return q;
    }
};

// Transform3D - 3D transform (Basis + position)
class Transform3D {
public:
    Basis basis;
    Vector3 origin;

    // Constructors
    Transform3D() : basis(Basis::identity()), origin(Vector3::ZERO) {}

    Transform3D(const Basis& p_basis, const Vector3& p_origin)
        : basis(p_basis), origin(p_origin) {}

    // Static constructors
    static Transform3D identity() {
        return Transform3D(Basis::identity(), Vector3::ZERO);
    }

    static Transform3D look_at(const Vector3& target, const Vector3& up = Vector3::AXIS_Y) {
        return Transform3D(Basis::look_at(target), Vector3::ZERO);
    }

    static Transform3D from_quaternion(const Quaternion& q, const Vector3& pos = Vector3::ZERO) {
        return Transform3D(Basis::from_quaternion(q), pos);
    }

    static Transform3D from_euler(const Vector3& euler, const Vector3& pos = Vector3::ZERO) {
        return Transform3D(Basis::from_euler(euler), pos);
    }

    // Arithmetic
    Transform3D operator*(const Transform3D& t) const {
        return Transform3D(basis * t.basis, basis * t.origin + origin);
    }

    Vector3 operator*(const Vector3& v) const {
        return basis * v + origin;
    }

    // Transform operations
    Transform3D translated(const Vector3& v) const {
        return Transform3D(basis, origin + v);
    }

    Transform3D rotated(const Vector3& axis, float angle) const {
        return Transform3D(basis.rotated(axis, angle), origin);
    }

    Transform3D rotated(const Vector3& euler) const {
        return Transform3D(basis.rotated(euler), origin);
    }

    Transform3D scaled(const Vector3& scale) const {
        return Transform3D(basis.scaled(scale), origin);
    }

    // Inverse
    Transform3D affined_inverted() const {
        Basis inv_basis = basis.inverted();
        return Transform3D(inv_basis, inv_basis * -origin);
    }

    // Get components
    Vector3 get_origin() const { return origin; }
    Basis get_basis() const { return basis; }
    Quaternion get_rotation() const { return basis.get_rotation_quaternion(); }
    Vector3 get_scale() const { return basis.get_scale(); }
    Vector3 get_euler() const { return basis.get_euler(); }

    // Comparison
    bool operator==(const Transform3D& t) const {
        return origin == t.origin &&
               basis.rows[0] == t.basis.rows[0] &&
               basis.rows[1] == t.basis.rows[1] &&
               basis.rows[2] == t.basis.rows[2];
    }
    bool operator!=(const Transform3D& t) const { return !(*this == t); }
};

// Matrix - 4x4 matrix, row-major storage (Godot: core/matrix44.h)
class Matrix {
public:
    // Element access (row r, column c), rows and columns in [0, 3]
    float operator()(int p_row, int p_col) const { return m[p_row * 4 + p_col]; }
    void set(int p_row, int p_col, float p_value) { m[p_row * 4 + p_col] = p_value; }

    // Constructors
    Matrix() { set_identity(); }

    void set_identity() {
        for (int i = 0; i < 16; ++i) m[i] = 0.0f;
        m[0] = m[5] = m[10] = m[15] = 1.0f;
    }

    static Matrix identity() { return Matrix(); }

    // Arithmetic
    Matrix operator*(const Matrix& p_other) const {
        Matrix result;
        for (int r = 0; r < 4; ++r) {
            for (int c = 0; c < 4; ++c) {
                float sum = 0.0f;
                for (int k = 0; k < 4; ++k) {
                    sum += m[r * 4 + k] * p_other.m[k * 4 + c];
                }
                result.set(r, c, sum);
            }
        }
        return result;
    }

    // Transform a point (w = 1) by this affine matrix
    Vector3 xform(const Vector3& p_point) const {
        return Vector3(
            m[0] * p_point.x + m[1] * p_point.y + m[2] * p_point.z + m[3],
            m[4] * p_point.x + m[5] * p_point.y + m[6] * p_point.z + m[7],
            m[8] * p_point.x + m[9] * p_point.y + m[10] * p_point.z + m[11]);
    }

    // Build from a Transform3D (basis + origin)
    static Matrix from_transform(const Transform3D& p_t) {
        Matrix result;
        for (int r = 0; r < 3; ++r) {
            const Vector3& row = p_t.basis.rows[r];
            result.set(r, 0, row.x);
            result.set(r, 1, row.y);
            result.set(r, 2, row.z);
        }
        result.set(0, 3, p_t.origin.x);
        result.set(1, 3, p_t.origin.y);
        result.set(2, 3, p_t.origin.z);
        return result;
    }

    // Perspective projection (Godot's Camera perspective mode).
    // fovy in radians, vertical field of view.
    static Matrix perspective(float p_fovy_rad, float p_aspect, float p_near, float p_far) {
        Matrix result;
        for (int i = 0; i < 16; ++i) result.m[i] = 0.0f;

        float f = 1.0f / std::tan(p_fovy_rad * 0.5f);
        result.set(0, 0, f / p_aspect);
        result.set(1, 1, f);
        result.set(2, 2, (p_far + p_near) / (p_near - p_far));
        result.set(2, 3, (2.0f * p_far * p_near) / (p_near - p_far));
        result.set(3, 2, -1.0f); // w_clip = -z
        return result;
    }

    // Orthographic projection (Godot's Camera ortho mode).
    // p_size is the vertical extent of the visible area at z = -near.
    static Matrix ortho(float p_size, float p_aspect, float p_near, float p_far) {
        Matrix result;
        for (int i = 0; i < 16; ++i) result.m[i] = 0.0f;

        float half_h = p_size * 0.5f;
        float half_w = half_h * p_aspect;
        result.set(0, 0, 1.0f / half_w);
        result.set(1, 1, 1.0f / half_h);
        result.set(2, 2, -2.0f / (p_far - p_near));
        result.set(2, 3, -(p_far + p_near) / (p_far - p_near));
        result.set(3, 3, 1.0f); // w stays 1 for orthographic projection
        return result;
    }

    // Write in OpenGL's column-major layout for glMatrix4fv (transpose = false)
    void fill_gl_column_major(float p_out[16]) const {
        for (int r = 0; r < 4; ++r) {
            for (int c = 0; c < 4; ++c) {
                p_out[c * 4 + r] = m[r * 4 + c];
            }
        }
    }

private:
    float m[16]; // row-major: element (r, c) at m[r*4+c]
};

} // namespace godot

#endif // GODOTPP_MATH_HPP
