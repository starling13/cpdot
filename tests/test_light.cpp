// Light tests: Light -> LightInfo conversion for each concrete light type
// (DirectionalLight / OmniLight / Spotlight), including world-space direction,
// range, cone half-angle, and the light_color * light_energy color.

#include <iostream>
#include <cmath>

#include "godotpp/scene/light.hpp"

using namespace godot;

#define APPROX_EQ(a, b, eps) (std::abs((a) - (b)) < (eps))

void test_light_info() {
    std::cout << "Test: Light to_light_info() conversion" << std::endl;

    // DirectionalLight: type 0, range 0, cos_angle 1, direction = -emit.
    // At identity, emit direction is (0, 0, -1) so toward-the-light is (0, 0, 1).
    DirectionalLight* sun = new DirectionalLight();
    sun->set_light_color(Color(1.0f, 0.5f, 0.0f, 1.0f));
    sun->set_light_energy(2.0f);
    LightInfo si = sun->to_light_info();
    if (si.type != 0) {
        std::cerr << "FAIL: DirectionalLight type must be 0, got " << si.type << std::endl;
        delete sun;
        exit(1);
    }
    if (!APPROX_EQ(si.range, 0.0f, 0.001f) || !APPROX_EQ(si.cos_angle, 1.0f, 0.001f)) {
        std::cerr << "FAIL: DirectionalLight range/cos_angle incorrect" << std::endl;
        delete sun;
        exit(1);
    }
    if (!APPROX_EQ(si.direction.x, 0.0f, 0.001f) ||
        !APPROX_EQ(si.direction.y, 0.0f, 0.001f) ||
        !APPROX_EQ(si.direction.z, 1.0f, 0.001f)) {
        std::cerr << "FAIL: DirectionalLight direction incorrect: ("
                  << si.direction.x << ", " << si.direction.y << ", " << si.direction.z << ")" << std::endl;
        delete sun;
        exit(1);
    }
    // color = light_color * light_energy = (1, 0.5, 0) * 2 = (2, 1, 0)
    if (!APPROX_EQ(si.color.r, 2.0f, 0.001f) ||
        !APPROX_EQ(si.color.g, 1.0f, 0.001f) ||
        !APPROX_EQ(si.color.b, 0.0f, 0.001f)) {
        std::cerr << "FAIL: DirectionalLight color not light_color*light_energy" << std::endl;
        delete sun;
        exit(1);
    }
    delete sun;

    // OmniLight: type 1, world position, range, cos_angle 1.
    OmniLight* omni = new OmniLight();
    omni->set_position(Vector3(1.0f, 2.0f, 3.0f));
    omni->set_omni_range(5.0f);
    omni->set_light_color(Color(1.0f, 1.0f, 1.0f, 1.0f));
    omni->set_light_energy(1.5f);
    LightInfo oi = omni->to_light_info();
    if (oi.type != 1) {
        std::cerr << "FAIL: OmniLight type must be 1, got " << oi.type << std::endl;
        delete omni;
        exit(1);
    }
    if (!APPROX_EQ(oi.position.x, 1.0f, 0.001f) ||
        !APPROX_EQ(oi.position.y, 2.0f, 0.001f) ||
        !APPROX_EQ(oi.position.z, 3.0f, 0.001f)) {
        std::cerr << "FAIL: OmniLight position incorrect" << std::endl;
        delete omni;
        exit(1);
    }
    if (!APPROX_EQ(oi.range, 5.0f, 0.001f) || !APPROX_EQ(oi.cos_angle, 1.0f, 0.001f)) {
        std::cerr << "FAIL: OmniLight range/cos_angle incorrect" << std::endl;
        delete omni;
        exit(1);
    }
    // color = (1, 1, 1) * 1.5 = (1.5, 1.5, 1.5)
    if (!APPROX_EQ(oi.color.r, 1.5f, 0.001f) ||
        !APPROX_EQ(oi.color.g, 1.5f, 0.001f) ||
        !APPROX_EQ(oi.color.b, 1.5f, 0.001f)) {
        std::cerr << "FAIL: OmniLight color not light_color*light_energy" << std::endl;
        delete omni;
        exit(1);
    }
    delete omni;

    // Spotlight: type 2, world position, direction = emit (cone axis), range,
    // cos_angle = cos(spot_angle * 0.5).
    Spotlight* spot = new Spotlight();
    spot->set_position(Vector3(0.0f, 5.0f, 0.0f));
    spot->set_spot_angle(90.0f); // half-angle 45 deg -> cos(45) = sqrt(2)/2
    spot->set_spot_range(10.0f);
    spot->set_light_color(Color(0.5f, 1.0f, 0.5f, 1.0f));
    spot->set_light_energy(2.0f);
    LightInfo sti = spot->to_light_info();
    if (sti.type != 2) {
        std::cerr << "FAIL: Spotlight type must be 2, got " << sti.type << std::endl;
        delete spot;
        exit(1);
    }
    if (!APPROX_EQ(sti.range, 10.0f, 0.001f)) {
        std::cerr << "FAIL: Spotlight range incorrect" << std::endl;
        delete spot;
        exit(1);
    }
    // At identity, emit direction is (0, 0, -1); the cone axis points that way.
    if (!APPROX_EQ(sti.direction.x, 0.0f, 0.001f) ||
        !APPROX_EQ(sti.direction.y, 0.0f, 0.001f) ||
        !APPROX_EQ(sti.direction.z, -1.0f, 0.001f)) {
        std::cerr << "FAIL: Spotlight direction incorrect: ("
                  << sti.direction.x << ", " << sti.direction.y << ", " << sti.direction.z << ")" << std::endl;
        delete spot;
        exit(1);
    }
    float expected_cos = std::cos(45.0f * PI / 180.0f);
    if (!APPROX_EQ(sti.cos_angle, expected_cos, 0.001f)) {
        std::cerr << "FAIL: Spotlight cos_angle incorrect: " << sti.cos_angle
                  << " != " << expected_cos << std::endl;
        delete spot;
        exit(1);
    }
    // color = (0.5, 1, 0.5) * 2 = (1, 2, 1)
    if (!APPROX_EQ(sti.color.r, 1.0f, 0.001f) ||
        !APPROX_EQ(sti.color.g, 2.0f, 0.001f) ||
        !APPROX_EQ(sti.color.b, 1.0f, 0.001f)) {
        std::cerr << "FAIL: Spotlight color not light_color*light_energy" << std::endl;
        delete spot;
        exit(1);
    }
    delete spot;

    std::cout << "PASS" << std::endl;
}

// CPU-side probe of the spotlight cone computation used by the fragment
// shaders (gl2 + gl3): cone = dot(light->point dir, cone axis), with linear
// edge falloff between cos_half and 1. Uses the demo's spot setup so the
// numbers match what the scene actually renders.
void test_spot_cone_falloff() {
    std::cout << "Test: spotlight cone sign + edge falloff (shader math probe)" << std::endl;

    // Same setup as demo/main.cpp: spot at (0,8,5), rotated -90 deg about X so
    // the emit direction (local -Z) points straight down.
    Spotlight* spot = new Spotlight();
    spot->set_position(Vector3(0.0f, 8.0f, 5.0f));
    spot->set_rotation(Vector3(-PI * 0.5f, 0.0f, 0.0f));
    spot->set_spot_angle(60.0f); // half-angle 30 deg
    LightInfo li = spot->to_light_info();
    delete spot;

    const Vector3 pos = li.position;
    const Vector3 axis = li.direction.normalized();
    const float cos_half = li.cos_angle;

    if (!APPROX_EQ(axis.x, 0.0f, 1e-4f) || !APPROX_EQ(axis.y, -1.0f, 1e-4f) ||
        !APPROX_EQ(axis.z, 0.0f, 1e-4f)) {
        std::cerr << "FAIL: demo spot emit direction must be (0,-1,0), got ("
                  << axis.x << ", " << axis.y << ", " << axis.z << ")" << std::endl;
        exit(1);
    }

    auto falloff = [&](const Vector3& p) {
        const float cone = (p - pos).normalized().dot(axis);
        float f = (cone - cos_half) / (1.0f - cos_half);
        if (f < 0.0f) f = 0.0f;
        if (f > 1.0f) f = 1.0f;
        return f;
    };

    // On-axis point below the spot: full intensity.
    if (!APPROX_EQ(falloff(Vector3(0.0f, 3.0f, 5.0f)), 1.0f, 1e-4f)) {
        std::cerr << "FAIL: on-axis point must give falloff 1" << std::endl;
        exit(1);
    }

    // Point exactly at the half-angle boundary (30 deg off axis): ~zero.
    const Vector3 edge_dir(std::sin(PI / 6.0f), -std::cos(PI / 6.0f), 0.0f);
    if (!APPROX_EQ(falloff(pos + edge_dir * 10.0f), 0.0f, 0.01f)) {
        std::cerr << "FAIL: boundary point must give ~zero falloff" << std::endl;
        exit(1);
    }

    // Mid-cone point (15 deg off axis): strictly between 0 and 1.
    const Vector3 mid_dir(std::sin(PI / 12.0f), -std::cos(PI / 12.0f), 0.0f);
    const float mid = falloff(pos + mid_dir * 10.0f);
    if (mid <= 0.0f || mid >= 1.0f) {
        std::cerr << "FAIL: mid-cone point must give falloff in (0,1), got " << mid << std::endl;
        exit(1);
    }

    // Point outside the cone (90 deg off axis): clamped to zero — with the old
    // sign-inverted formula this case was fine but every INSIDE-cone point hit 0.
    if (!APPROX_EQ(falloff(Vector3(8.0f, 8.0f, 5.0f)), 0.0f, 1e-6f)) {
        std::cerr << "FAIL: outside-cone point must give zero falloff" << std::endl;
        exit(1);
    }

    std::cout << "PASS" << std::endl;
}

int main() {
    std::cout << "=== GodotPP Light Tests ===" << std::endl;
    std::cout << std::endl;

    test_light_info();
    test_spot_cone_falloff();

    std::cout << std::endl;
    std::cout << "All tests passed!" << std::endl;
    return 0;
}
