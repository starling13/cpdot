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

int main() {
    std::cout << "=== GodotPP Light Tests ===" << std::endl;
    std::cout << std::endl;

    test_light_info();

    std::cout << std::endl;
    std::cout << "All tests passed!" << std::endl;
    return 0;
}
