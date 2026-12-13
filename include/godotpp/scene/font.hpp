#ifndef GODOTPP_FONT_HPP
#define GODOTPP_FONT_HPP

#include "godotpp/scene/resource.hpp"
#include "godotpp/core/math.hpp"
#include "godotpp/core/color.hpp"
#include "godotpp/containers/string.hpp"
#include "godotpp/containers/dictionary.hpp"
#include "godotpp/core/rid.hpp"

namespace godot {

// Font - a font resource (Godot 3.6: scene/resources/font.h).
//
// The full Godot Font is a rich polymorphic type with a large set of methods
// used to measure and rasterize text. Here the base class is concrete and
// provides neutral defaults (zero metrics, empty textures) so it can be held
// by Ref<Font> (Theme, Control, Label) and constructed with `new Font()`.
// The concrete FreeType-based implementation is DynamicFont (see
// dynamic_font.hpp).
class Font : public Resource {
public:
    Font() = default;
    virtual ~Font() = default;

    String get_class_name() const override { return "Font"; }

    // --- Drawing (no-ops in the base class; the canvas is API-only) ---

    // Draw the given string at the given position (Godot's Font::draw).
    virtual void draw(RID p_canvas_item, Vector2 p_position, const String& p_string,
                      const Color& p_modulate = Color(1, 1, 1, 1), int p_clip_w = -1,
                      const Color& p_outline_modulate = Color(1, 1, 1, 1)) const {
        (void)p_canvas_item; (void)p_position; (void)p_string; (void)p_modulate;
        (void)p_clip_w; (void)p_outline_modulate;
    }

    // Draw a single character at the given position. Returns the advance
    // width of the character (the horizontal space it occupies).
    virtual float draw_char(RID p_canvas_item, Vector2 p_position, int p_char, int p_next = -1,
                            const Color& p_modulate = Color(1, 1, 1, 1), bool p_outline = false) const {
        (void)p_canvas_item; (void)p_position; (void)p_char; (void)p_next; (void)p_modulate; (void)p_outline;
        return 0.0f;
    }

    // --- Metrics ---

    // The font's ascent (distance from the baseline to the top of the font).
    virtual float get_ascent() const { return 0.0f; }

    // The font's descent (distance from the baseline to the bottom of the font).
    virtual float get_descent() const { return 0.0f; }

    // The font's total height (ascent + descent).
    virtual float get_height() const { return 0.0f; }

    // The size (advance width x height) of a single character.
    virtual Vector2 get_char_size(int p_char, int p_next = 0) const {
        (void)p_char; (void)p_next; return Vector2();
    }

    // The total size (width x height) of a string.
    virtual Vector2 get_string_size(const String& p_string) const {
        (void)p_string; return Vector2();
    }

    // The total size (width x height) of a string wrapped to the given width.
    virtual Vector2 get_wordwrap_string_size(const String& p_string, float p_width) const {
        (void)p_string; (void)p_width; return Vector2();
    }

    // --- Glyph textures (each glyph is its own texture) ---

    // The RID of the texture for the given character (null if unavailable).
    virtual RID get_char_texture(int p_char, int p_next = 0, bool p_outline = false) const {
        (void)p_char; (void)p_next; (void)p_outline; return RID();
    }

    // The size of the texture for the given character.
    virtual Vector2 get_char_texture_size(int p_char, int p_next = 0, bool p_outline = false) const {
        (void)p_char; (void)p_next; (void)p_outline; return Vector2();
    }

    // The offset of the glyph texture from the character position.
    virtual Vector2 get_char_tx_offset(int p_char, int p_next = 0, bool p_outline = false) const {
        (void)p_char; (void)p_next; (void)p_outline; return Vector2();
    }

    // The size of the glyph texture (same as get_char_texture_size).
    virtual Vector2 get_char_tx_size(int p_char, int p_next = 0, bool p_outline = false) const {
        (void)p_char; (void)p_next; (void)p_outline; return Vector2();
    }

    // The UV rect of the glyph within its texture.
    virtual Rect2 get_char_tx_uv_rect(int p_char, int p_next = 0, bool p_outline = false) const {
        (void)p_char; (void)p_next; (void)p_outline; return Rect2();
    }

    // The contours (outline points) of the given character, as a Dictionary.
    virtual StringDictionary get_char_contours(int p_char, int p_next = 0) const {
        (void)p_char; (void)p_next; return StringDictionary();
    }

    // --- Misc ---

    // Whether the font has an outline (outline_size > 0).
    virtual bool has_outline() const { return false; }

    // Whether the font uses distance-field hinting.
    virtual bool is_distance_field_hint() const { return false; }

    // Called when the font's parameters change (invalidate caches).
    virtual void update_changes() {}
};

} // namespace godot

#endif // GODOTPP_FONT_HPP
