#include "godotpp/core/math.hpp"

namespace godot {

// Vector3 constants definitions
const Vector3 Vector3::AXIS_X(1, 0, 0);
const Vector3 Vector3::AXIS_Y(0, 1, 0);
const Vector3 Vector3::AXIS_Z(0, 0, 1);
const Vector3 Vector3::ONE(1, 1, 1);
const Vector3 Vector3::ZERO(0, 0, 0);
const Vector3 Vector3::INF(1e30f, 1e30f, 1e30f);

// Vector3 helper implementations
Vector3 Vector3::slerp(const Vector3& a, const Vector3& b, float t) {
    if (t <= 0) return a;
    if (t >= 1) return b;

    float d = a.dot(b);
    float k = d < 0 ? -1 : 1;

    float cos_angle = k * d / (a.length() * b.length());
    if (cos_angle >= 1.0f) return a;

    float angle = std::acos(cos_angle);
    float sin_angle = std::sin(angle);

    float a_coef = std::sin((1 - t) * angle) / sin_angle;
    float b_coef = std::sin(t * angle) / sin_angle;

    return a * a_coef + b * b_coef;
}

Vector3 Vector3::rotate(const Vector3& a, const Vector3& axis, float angle) {
    Quaternion q = Quaternion::from_euler(axis * angle);
    return q * a;
}

} // namespace godot
