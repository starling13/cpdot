// Color tests (Godot 3.6 Color: RGBA with components in [0, 1]).
//
// Covers construction, the HSV constructor, common constants, scalar scaling,
// lerp, and the index accessor.

#include <iostream>
#include <cmath>

#include "godotpp/core/color.hpp"

using namespace godot;

#define APPROX_EQ(a, b, eps) (std::abs((a) - (b)) < (eps))

#define CHECK(cond, msg) \
    do { if (!(cond)) { std::cerr << "FAIL: " << msg << std::endl; exit(1); } } while (0)

void test_construction() {
    std::cout << "Test: Color construction" << std::endl;

    Color c;
    CHECK(APPROX_EQ(c.r, 0.0f, 1e-6f) && APPROX_EQ(c.g, 0.0f, 1e-6f) &&
          APPROX_EQ(c.b, 0.0f, 1e-6f) && APPROX_EQ(c.a, 1.0f, 1e-6f),
          "default color is black with alpha 1");

    Color c2(1.0f, 0.5f, 0.0f, 0.5f);
    CHECK(APPROX_EQ(c2.r, 1.0f, 1e-6f) && APPROX_EQ(c2.g, 0.5f, 1e-6f) &&
          APPROX_EQ(c2.b, 0.0f, 1e-6f) && APPROX_EQ(c2.a, 0.5f, 1e-6f),
          "4-arg constructor");

    Color c3(1.0f, 0.0f, 0.0f);
    CHECK(APPROX_EQ(c3.a, 1.0f, 1e-6f), "alpha defaults to 1");

    std::cout << "PASS" << std::endl;
}

void test_from_hsv() {
    std::cout << "Test: Color::from_hsv" << std::endl;

    // Primary hues at full saturation/value.
    CHECK(Color::from_hsv(0, 1, 1) == Color(1, 0, 0), "hsv(0) is red");
    CHECK(Color::from_hsv(120, 1, 1) == Color(0, 1, 0), "hsv(120) is green");
    CHECK(Color::from_hsv(240, 1, 1) == Color(0, 0, 1), "hsv(240) is blue");
    CHECK(Color::from_hsv(60, 1, 1) == Color(1, 1, 0), "hsv(60) is yellow");
    CHECK(Color::from_hsv(180, 1, 1) == Color(0, 1, 1), "hsv(180) is cyan");
    CHECK(Color::from_hsv(300, 1, 1) == Color(1, 0, 1), "hsv(300) is magenta");

    // Zero saturation is gray at the value.
    CHECK(Color::from_hsv(0, 0, 0.5) == Color(0.5, 0.5, 0.5), "hsv s=0 is gray");
    CHECK(Color::from_hsv(120, 0, 1.0f) == Color::WHITE, "hsv s=0 v=1 is white");

    // Alpha is preserved.
    CHECK(APPROX_EQ(Color::from_hsv(0, 1, 1, 0.25f).a, 0.25f, 1e-6f), "hsv alpha preserved");

    // Half saturation: hsv(120, 0.5, 1) = (0.5, 1.0, 0.5).
    CHECK(Color::from_hsv(120, 0.5f, 1.0f) == Color(0.5f, 1.0f, 0.5f), "hsv(120, 0.5, 1)");

    std::cout << "PASS" << std::endl;
}

void test_constants() {
    std::cout << "Test: Color constants" << std::endl;

    CHECK(Color::WHITE == Color(1, 1, 1), "WHITE");
    CHECK(Color::BLACK == Color(0, 0, 0), "BLACK");
    CHECK(Color::RED == Color(1, 0, 0), "RED");
    CHECK(Color::GREEN == Color(0, 1, 0), "GREEN");
    CHECK(Color::BLUE == Color(0, 0, 1), "BLUE");
    CHECK(Color::YELLOW == Color(1, 1, 0), "YELLOW");
    CHECK(Color::CYAN == Color(0, 1, 1), "CYAN");
    CHECK(Color::MAGENTA == Color(1, 0, 1), "MAGENTA");
    CHECK(Color::GRAY == Color(0.5, 0.5, 0.5), "GRAY");

    std::cout << "PASS" << std::endl;
}

void test_operations() {
    std::cout << "Test: Color operations" << std::endl;

    // Index accessor: 0=r, 1=g, 2=b, default=a.
    Color c(1.0f, 2.0f, 3.0f, 4.0f);
    CHECK(APPROX_EQ(c[0], 1.0f, 1e-6f), "operator[] 0 = r");
    CHECK(APPROX_EQ(c[1], 2.0f, 1e-6f), "operator[] 1 = g");
    CHECK(APPROX_EQ(c[2], 3.0f, 1e-6f), "operator[] 2 = b");
    CHECK(APPROX_EQ(c[3], 4.0f, 1e-6f), "operator[] 3 = a");
    CHECK(APPROX_EQ(c[99], 4.0f, 1e-6f), "operator[] out-of-range = a");

    // Scalar multiplication.
    Color d = Color(1.0f, 2.0f, 3.0f, 4.0f) * 2.0f;
    CHECK(APPROX_EQ(d.r, 2.0f, 1e-6f) && APPROX_EQ(d.g, 4.0f, 1e-6f) &&
          APPROX_EQ(d.b, 6.0f, 1e-6f) && APPROX_EQ(d.a, 8.0f, 1e-6f),
          "operator* scalar");

    Color e = Color(1.0f, 1.0f, 1.0f, 1.0f);
    e *= 0.5f;
    CHECK(APPROX_EQ(e.r, 0.5f, 1e-6f), "operator*= scalar");

    // Lerp.
    Color l = Color::lerp(Color(0, 0, 0), Color(1, 1, 1), 0.5f);
    CHECK(APPROX_EQ(l.r, 0.5f, 1e-6f) && APPROX_EQ(l.g, 0.5f, 1e-6f) &&
          APPROX_EQ(l.b, 0.5f, 1e-6f), "lerp midpoint");
    CHECK(Color::lerp(Color(0, 0, 0), Color(1, 1, 1), 0.0f) == Color(0, 0, 0), "lerp t=0");
    CHECK(Color::lerp(Color(0, 0, 0), Color(1, 1, 1), 1.0f) == Color(1, 1, 1), "lerp t=1");

    // Equality.
    CHECK(Color(1, 0, 0) == Color(1, 0, 0), "operator==");
    CHECK(Color(1, 0, 0) != Color(0, 1, 0), "operator!=");

    std::cout << "PASS" << std::endl;
}

int main() {
    std::cout << "=== GodotPP Color Tests ===" << std::endl;
    std::cout << std::endl;

    test_construction();
    test_from_hsv();
    test_constants();
    test_operations();

    std::cout << std::endl;
    std::cout << "All tests passed!" << std::endl;
    return 0;
}
