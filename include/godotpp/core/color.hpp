#ifndef GODOTPP_COLOR_HPP
#define GODOTPP_COLOR_HPP

#include <cmath>

namespace godot {

// Color - RGBA color, components in [0, 1] (Godot: core/color.h)
class Color {
public:
    float r, g, b, a;

    constexpr Color() : r(0), g(0), b(0), a(1) {}
    constexpr Color(float p_r, float p_g, float p_b, float p_a = 1.0f)
        : r(p_r), g(p_g), b(p_b), a(p_a) {}

    // From HSV (h in [0, 360], s/v in [0, 1]) - Godot convention
    static Color from_hsv(float p_h, float p_s, float p_v, float p_alpha = 1.0f) {
        if (p_s == 0.0f) {
            return Color(p_v, p_v, p_v, p_alpha);
        }
        p_h = std::fmod(p_h / 60.0f, 6.0f);
        if (p_h < 0.0f) p_h += 6.0f;
        int i = static_cast<int>(p_h);
        float f = p_h - static_cast<float>(i);
        float p = p_v * (1.0f - p_s);
        float q = p_v * (1.0f - p_s * f);
        float t = p_v * (1.0f - p_s * (1.0f - f));

        switch (i) {
            case 0: return Color(p_v, t, p, p_alpha);
            case 1: return Color(q, p_v, p, p_alpha);
            case 2: return Color(p, p_v, t, p_alpha);
            case 3: return Color(p, q, p_v, p_alpha);
            case 4: return Color(t, p, p_v, p_alpha);
            default: return Color(p_v, p, q, p_alpha);
        }
    }

    // Common constants
    static const Color WHITE;
    static const Color BLACK;
    static const Color RED;
    static const Color GREEN;
    static const Color BLUE;
    static const Color YELLOW;
    static const Color CYAN;
    static const Color MAGENTA;
    static const Color GRAY;

    float operator[](int p_idx) const {
        switch (p_idx) {
            case 0: return r;
            case 1: return g;
            case 2: return b;
            default: return a;
        }
    }

    Color operator*(float s) const {
        return Color(r * s, g * s, b * s, a * s);
    }
    Color& operator*=(float s) {
        r *= s; g *= s; b *= s; a *= s;
        return *this;
    }

    bool operator==(const Color& c) const {
        return r == c.r && g == c.g && b == c.b && a == c.a;
    }

    bool operator!=(const Color& c) const { return !(*this == c); }

    static Color lerp(const Color& from, const Color& to, float t) {
        return Color(from.r + (to.r - from.r) * t,
                     from.g + (to.g - from.g) * t,
                     from.b + (to.b - from.b) * t,
                     from.a + (to.a - from.a) * t);
    }
};

} // namespace godot

#endif // GODOTPP_COLOR_HPP
