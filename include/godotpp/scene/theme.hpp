#ifndef GODOTPP_THEME_HPP
#define GODOTPP_THEME_HPP

#include "godotpp/scene/resource.hpp"
#include "godotpp/scene/font.hpp"
#include "godotpp/core/math.hpp"

namespace godot {

// Forward declaration (Theme holds a reference to a parent Theme).
class Theme;

// Theme - a resource that defines the visual style of a Control
// (Godot 3.6: scene/resources/theme.h). A simplified faithful subset: the main
// color/size properties plus references to a Font and a parent Theme.
class Theme : public Resource {
public:
    Theme() = default;
    virtual ~Theme() = default;

    String get_class_name() const override { return "Theme"; }

    // font_color (default white)
    void set_font_color(const Color& p_color) { font_color = p_color; }
    Color get_font_color() const { return font_color; }

    // font_size (default 16)
    void set_font_size(int p_size) { font_size = p_size; }
    int get_font_size() const { return font_size; }

    // font (default null)
    void set_font(const Ref<Font>& p_font) { font = p_font; }
    Ref<Font> get_font() const { return font; }

    // theme (parent theme, default null)
    void set_theme(const Ref<Theme>& p_theme) { theme = p_theme; }
    Ref<Theme> get_theme() const { return theme; }

    // highlight_color (default white)
    void set_highlight_color(const Color& p_color) { highlight_color = p_color; }
    Color get_highlight_color() const { return highlight_color; }

    // shadow_color (default black)
    void set_shadow_color(const Color& p_color) { shadow_color = p_color; }
    Color get_shadow_color() const { return shadow_color; }

    // accent (default (0.6, 0.3, 0.3, 1.0))
    void set_accent(const Color& p_color) { accent = p_color; }
    Color get_accent() const { return accent; }

protected:
    Color font_color{1.0f, 1.0f, 1.0f, 1.0f};
    int font_size{16};
    Ref<Font> font;
    Ref<Theme> theme;
    Color highlight_color{1.0f, 1.0f, 1.0f, 1.0f};
    Color shadow_color{0.0f, 0.0f, 0.0f, 1.0f};
    Color accent{0.6f, 0.3f, 0.3f, 1.0f};
};

} // namespace godot

#endif // GODOTPP_THEME_HPP
