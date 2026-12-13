#ifndef GODOTPP_STYLE_BOX_HPP
#define GODOTPP_STYLE_BOX_HPP

#include "godotpp/scene/resource.hpp"
#include "godotpp/scene/font.hpp"
#include "godotpp/scene/texture.hpp"
#include "godotpp/core/math.hpp"

namespace godot {

// StyleBox - a resource that defines the visual style of a Control's
// background and borders (Godot 3.6: scene/resources/style_box.h). A
// simplified faithful subset: font, colors, border, content rect, and texture
// accessors. Held by Ref<StyleBox> in Control's stylebox overrides.
class StyleBox : public Resource {
public:
    StyleBox() = default;
    virtual ~StyleBox() = default;

    String get_class_name() const override { return "StyleBox"; }

    // font (default null)
    void set_font(const Ref<Font>& p_font) { font = p_font; }
    Ref<Font> get_font() const { return font; }

    // font_size (default 16)
    void set_font_size(int p_size) { font_size = p_size; }
    int get_font_size() const { return font_size; }

    // font_color (default white)
    void set_font_color(const Color& p_color) { font_color = p_color; }
    Color get_font_color() const { return font_color; }

    // border_width (default 0)
    void set_border_width(int p_width) { border_width = p_width; }
    int get_border_width() const { return border_width; }

    // border_color (default black)
    void set_border_color(const Color& p_color) { border_color = p_color; }
    Color get_border_color() const { return border_color; }

    // bg_color (default black)
    void set_bg_color(const Color& p_color) { bg_color = p_color; }
    Color get_bg_color() const { return bg_color; }

    // content_rect (default empty)
    void set_content_rect(const Rect2& p_rect) { content_rect = p_rect; }
    Rect2 get_content_rect() const { return content_rect; }

    // expand (default (0, 0))
    void set_expand(const Vector2& p_expand) { expand = p_expand; }
    Vector2 get_expand() const { return expand; }

    // corner_radius (default 0)
    void set_corner_radius(int p_radius) { corner_radius = p_radius; }
    int get_corner_radius() const { return corner_radius; }

    // texture (default null)
    void set_texture(const Ref<Texture>& p_texture) { texture = p_texture; }
    Ref<Texture> get_texture() const { return texture; }

    // texture_rect (default empty)
    void set_texture_rect(const Rect2& p_rect) { texture_rect = p_rect; }
    Rect2 get_texture_rect() const { return texture_rect; }

    // texture_rotated (default false)
    void set_texture_rotated(bool p_rotated) { texture_rotated = p_rotated; }
    bool get_texture_rotated() const { return texture_rotated; }

    // texture_stretch (default 1)
    void set_texture_stretch(int p_stretch) { texture_stretch = p_stretch; }
    int get_texture_stretch() const { return texture_stretch; }

    // texture_offsets (default (0, 0))
    void set_texture_offsets(const Vector2& p_offsets) { texture_offsets = p_offsets; }
    Vector2 get_texture_offsets() const { return texture_offsets; }

protected:
    Ref<Font> font;
    int font_size{16};
    Color font_color{1.0f, 1.0f, 1.0f, 1.0f};
    int border_width{0};
    Color border_color{0.0f, 0.0f, 0.0f, 1.0f};
    Color bg_color{0.0f, 0.0f, 0.0f, 1.0f};
    Rect2 content_rect;
    Vector2 expand;
    int corner_radius{0};
    Ref<Texture> texture;
    Rect2 texture_rect;
    bool texture_rotated{false};
    int texture_stretch{1};
    Vector2 texture_offsets;
};

} // namespace godot

#endif // GODOTPP_STYLE_BOX_HPP
