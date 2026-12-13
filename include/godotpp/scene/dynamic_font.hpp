#ifndef GODOTPP_DYNAMIC_FONT_HPP
#define GODOTPP_DYNAMIC_FONT_HPP

#include "godotpp/scene/font.hpp"
#include "godotpp/scene/dynamic_font_data.hpp"
#include "godotpp/scene/texture.hpp"
#include "godotpp/scene/image.hpp"
#include "godotpp/containers/string.hpp"
#include "godotpp/containers/list.hpp"
#include <map>
#include <cstdint>

// FreeType (system <freetype/freetype.h>) - the TTF loader / rasterizer.
#include <freetype/freetype.h>

namespace godot {

// DynamicFont - a font that rasterizes glyphs on the fly from a TTF file using
// FreeType (Godot 3.6: scene/fonts/dynamic_font.h).
//
// It loads the TTF referenced by its DynamicFontData, rasterizes each glyph to
// an Image (cached per character), and exposes the full measurement API
// (ascent/descent/height, char/string sizes, glyph textures). The canvas draw_*
// methods remain no-ops (API only); the produced textures are available to a
// renderer if one is ever added.
class DynamicFont : public Font {
public:
    // SpacingType (Godot 3.6: enum SpacingType)
    enum SpacingType {
        SPACING_TOP = 0,    // Spacing at the top.
        SPACING_BOTTOM = 1, // Spacing at the bottom.
        SPACING_CHAR = 2,   // Spacing between characters.
        SPACING_SPACE = 3   // Spacing for space characters.
    };

    DynamicFont() = default;
    virtual ~DynamicFont();

    String get_class_name() const override { return "DynamicFont"; }

    // --- Own properties (Godot 3.6) ---

    // font_data (default null)
    void set_font_data(const Ref<DynamicFontData>& p_font_data) { font_data = p_font_data; }
    Ref<DynamicFontData> get_font_data() const { return font_data; }

    // size (default 16)
    void set_size(int p_size) { size = p_size; update_changes(); }
    int get_size() const { return size; }

    // outline_size (default 0)
    void set_outline_size(int p_outline_size) { outline_size = p_outline_size; update_changes(); }
    int get_outline_size() const { return outline_size; }

    // outline_color (default white)
    void set_outline_color(const Color& p_outline_color) { outline_color = p_outline_color; update_changes(); }
    Color get_outline_color() const { return outline_color; }

    // use_filter (default false)
    void set_use_filter(bool p_use_filter) { use_filter = p_use_filter; }
    bool is_use_filter() const { return use_filter; }

    // use_mipmaps (default false)
    void set_use_mipmaps(bool p_use_mipmaps) { use_mipmaps = p_use_mipmaps; }
    bool is_use_mipmaps() const { return use_mipmaps; }

    // extra_spacing_top (default 0)
    void set_extra_spacing_top(int p_extra_spacing_top) { extra_spacing_top = p_extra_spacing_top; }
    int get_extra_spacing_top() const { return extra_spacing_top; }

    // extra_spacing_bottom (default 0)
    void set_extra_spacing_bottom(int p_extra_spacing_bottom) { extra_spacing_bottom = p_extra_spacing_bottom; }
    int get_extra_spacing_bottom() const { return extra_spacing_bottom; }

    // extra_spacing_char (default 0)
    void set_extra_spacing_char(int p_extra_spacing_char) { extra_spacing_char = p_extra_spacing_char; }
    int get_extra_spacing_char() const { return extra_spacing_char; }

    // extra_spacing_space (default 0)
    void set_extra_spacing_space(int p_extra_spacing_space) { extra_spacing_space = p_extra_spacing_space; }
    int get_extra_spacing_space() const { return extra_spacing_space; }

    // --- Fallback fonts (Godot 3.6) ---

    // Add a fallback font.
    void add_fallback(const Ref<DynamicFontData>& p_data);

    // Get the fallback at the given index (null if out of range).
    Ref<DynamicFontData> get_fallback(int p_idx) const;

    // Number of fallback fonts.
    int get_fallback_count() const;

    // Remove the fallback at the given index.
    void remove_fallback(int p_idx);

    // Replace the fallback at the given index (no-op if out of range).
    void set_fallback(int p_idx, const Ref<DynamicFontData>& p_data);

    // --- Spacing (Godot 3.6) ---

    // Set extra spacing for the given type.
    void set_spacing(int p_type, int p_value);

    // Get extra spacing for the given type.
    int get_spacing(int p_type) const;

    // All the characters available in the font (from the Unicode cmap).
    String get_available_chars() const;

    // --- Font base overrides ---

    virtual float get_ascent() const override;
    virtual float get_descent() const override;
    virtual float get_height() const override;
    virtual Vector2 get_char_size(int p_char, int p_next = 0) const override;
    virtual Vector2 get_string_size(const String& p_string) const override;
    virtual Vector2 get_wordwrap_string_size(const String& p_string, float p_width) const override;
    virtual RID get_char_texture(int p_char, int p_next = 0, bool p_outline = false) const override;
    virtual Vector2 get_char_texture_size(int p_char, int p_next = 0, bool p_outline = false) const override;
    virtual Vector2 get_char_tx_offset(int p_char, int p_next = 0, bool p_outline = false) const override;
    virtual Vector2 get_char_tx_size(int p_char, int p_next = 0, bool p_outline = false) const override;
    virtual Rect2 get_char_tx_uv_rect(int p_char, int p_next = 0, bool p_outline = false) const override;
    virtual StringDictionary get_char_contours(int p_char, int p_next = 0) const override;
    virtual bool has_outline() const override;
    virtual bool is_distance_field_hint() const override;
    virtual void update_changes() override;
    virtual float draw_char(RID p_canvas_item, Vector2 p_position, int p_char, int p_next = -1,
                            const Color& p_modulate = Color(1, 1, 1, 1), bool p_outline = false) const override;
    virtual void draw(RID p_canvas_item, Vector2 p_position, const String& p_string,
                      const Color& p_modulate = Color(1, 1, 1, 1), int p_clip_w = -1,
                      const Color& p_outline_modulate = Color(1, 1, 1, 1)) const override;

protected:
    // A cached glyph: its texture, dimensions and advance width.
    struct Glyph {
        Ref<Image> image;
        Ref<ImageTexture> texture;
        Vector2 size{0.0f, 0.0f};   // bitmap width x height
        Vector2 offset{0.0f, 0.0f}; // offset from the character position
        float advance{0.0f};        // advance width (px)
        RID texture_rid;            // RID of the glyph texture (0 if none)
    };

    // Lazily load the FreeType library + face from font_data.
    void load_font() const;

    // Get (or compute and cache) the glyph for the given character.
    Glyph get_glyph(int p_char, bool p_outline) const;

    // Release the FreeType face/library owned by this font.
    void free_ft_face() const;

    // Whether the font has been successfully loaded.
    bool is_loaded() const { return ft_face != nullptr; }

    Ref<DynamicFontData> font_data;
    int size{16};
    int outline_size{0};
    Color outline_color{1.0f, 1.0f, 1.0f, 1.0f};
    bool use_filter{false};
    bool use_mipmaps{false};
    int extra_spacing_top{0};
    int extra_spacing_bottom{0};
    int extra_spacing_char{0};
    int extra_spacing_space{0};

    List<Ref<DynamicFontData>> fallbacks;
    int spacing[4] = {0, 0, 0, 0};

    // FreeType state (owned by this object, freed in the destructor).
    // Marked mutable so the const metric/texture methods can lazily load the
    // face on first use (matching Godot's lazy-loading DynamicFont).
    // FT_Library / FT_Face are pointer types, so these hold the handle itself.
    mutable FT_Library ft_library{nullptr};
    mutable FT_Face ft_face{nullptr};

    // Cached glyphs (mutable so get_glyph can fill the cache from a const
    // context).
    mutable std::map<int, Glyph> glyphs;
    mutable std::map<int, Glyph> outline_glyphs;

    // Monotonic counter for assigning unique RIDs to glyph textures.
    mutable uint64_t next_texture_rid{1};
};

} // namespace godot

#endif // GODOTPP_DYNAMIC_FONT_HPP
