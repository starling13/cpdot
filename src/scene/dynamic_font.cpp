#include "godotpp/scene/dynamic_font.hpp"
#include "godotpp/scene/image.hpp"
#include "godotpp/scene/texture.hpp"

#include <algorithm>
#include <cstdint>
#include <vector>

namespace godot {

// Load the glyph at the given index into the face's glyph slot and render it
// to a coverage buffer (8-bit grayscale, row-major, top row first). Returns the
// bitmap width/height and origin (position of the bitmap's top-left corner
// relative to the glyph origin, in device pixels). On failure the buffers are
// left empty.
//
// The system FreeType renders into the face's shared glyph slot (face->glyph):
// its bitmap is a FT_Bitmap (rows/width/pitch/buffer) and the origin is stored
// in the slot's bitmap_left / bitmap_top fields.
static void rasterize_glyph(FT_Face face, FT_UInt glyph_index,
                            std::vector<uint8_t>& coverage,
                            int& width, int& height,
                            float& x_origin, float& y_origin) {
    width = 0;
    height = 0;
    x_origin = 0.0f;
    y_origin = 0.0f;
    coverage.clear();

    if (FT_Load_Glyph(face, glyph_index, FT_LOAD_DEFAULT) != 0) return;
    if (FT_Render_Glyph(face->glyph, FT_RENDER_MODE_NORMAL) != 0) return;

    const FT_Bitmap& bitmap = face->glyph->bitmap;
    width = static_cast<int>(bitmap.width);
    height = static_cast<int>(bitmap.rows);
    if (width <= 0 || height <= 0) return;
    x_origin = static_cast<float>(face->glyph->bitmap_left);
    y_origin = static_cast<float>(face->glyph->bitmap_top);

    const int row_pitch = bitmap.pitch < 0 ? -bitmap.pitch : bitmap.pitch;
    const uint8_t* pixels = bitmap.buffer;
    coverage.assign(static_cast<size_t>(width) * height, 0);
    for (int y = 0; y < height; ++y) {
        // The bitmap may flow up or down; normalize to top-row-first.
        const int row = (bitmap.pitch < 0) ? (height - 1 - y) : y;
        for (int x = 0; x < width; ++x) {
            coverage[static_cast<size_t>(y) * width + x] =
                pixels[static_cast<size_t>(row) * row_pitch + x];
        }
    }
}

// Release the FreeType face/library owned by this font.
void DynamicFont::free_ft_face() const {
    if (ft_face) {
        FT_Done_Face(ft_face);
        ft_face = nullptr;
    }
    if (ft_library) {
        FT_Done_FreeType(ft_library);
        ft_library = nullptr;
    }
}

// Load flags derived from the requested hinting mode. The system FreeType has
// no FT_SetHintingHint; hinting is controlled per-glyph via FT_Load_Glyph flags.
static FT_Int32 hinting_load_flags(const DynamicFontData& p_data) {
    switch (p_data.get_hinting()) {
        case DynamicFontData::HINTING_NONE: return FT_LOAD_NO_HINTING;
        case DynamicFontData::HINTING_LIGHT:
        case DynamicFontData::HINTING_NORMAL:
        default: return FT_LOAD_DEFAULT;
    }
}

// Load the glyph (outline + metrics) into the face's slot and return its advance
// width in device pixels. Returns false if the character is not in the font.
static bool get_glyph_advance(FT_Face face, int p_char, float& p_advance) {
    p_advance = 0.0f;
    const FT_UInt glyph_index = FT_Get_Char_Index(face, static_cast<FT_ULong>(p_char));
    if (glyph_index == 0) return false;
    // The advance is only available after loading the glyph's metrics.
    if (FT_Load_Glyph(face, glyph_index, FT_LOAD_DEFAULT) != 0) {
        return false;
    }
    p_advance = static_cast<float>(face->glyph->metrics.horiAdvance) / 64.0f;
    return true;
}

DynamicFont::~DynamicFont() {
    glyphs.clear();
    outline_glyphs.clear();
    free_ft_face();
}

// Lazily load the FreeType library + face from font_data. Safe to call from
// const methods; it only initializes the (mutable) FreeType state on first use.
void DynamicFont::load_font() const {
    if (is_loaded()) return;
    if (!font_data) return;

    const String path = font_data->get_font_path();
    if (path.is_empty()) return;

    FT_Library library = nullptr;
    if (FT_Init_FreeType(&library) != 0) return;

    FT_Face face = nullptr;
    if (FT_New_Face(library, path.utf8(), 0, &face) != 0) {
        FT_Done_FreeType(library);
        return;
    }

    ft_library = library;
    ft_face = face;

    // Scale the face to the requested pixel size (this also rescales the
    // ascender/descender/advance values to device pixels, in 1/64 units).
    FT_Set_Pixel_Sizes(face, size, size);
}

// Get (or compute and cache) the glyph for the given character. The glyph is
// rasterized to a white Image whose alpha channel holds the coverage, and
// wrapped in an ImageTexture. The p_outline flag produces an outline-only
// texture (a ring around the glyph) when outline_size > 0.
DynamicFont::Glyph DynamicFont::get_glyph(int p_char, bool p_outline) const {
    load_font();
    if (!is_loaded()) return Glyph();

    const FT_UInt glyph_index = FT_Get_Char_Index(ft_face, static_cast<FT_ULong>(p_char));
    if (glyph_index == 0) return Glyph();

    const std::map<int, Glyph>& cache = p_outline ? outline_glyphs : glyphs;
    auto it = cache.find(p_char);
    if (it != cache.end()) return it->second;

    std::vector<uint8_t> coverage;
    int width = 0, height = 0;
    float x_origin = 0.0f, y_origin = 0.0f;
    rasterize_glyph(ft_face, glyph_index, coverage, width, height, x_origin, y_origin);
    if (width <= 0 || height <= 0) return Glyph();

    // The advance width is available from the loaded glyph's metrics (set by
    // rasterize_glyph), in 1/64 units.
    const float advance = static_cast<float>(ft_face->glyph->metrics.horiAdvance) / 64.0f;

    Ref<Image> image(new Image());
    image->create(width, height);

    if (!p_outline || outline_size <= 0) {
        // Normal glyph: white pixels with alpha = coverage.
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                uint8_t v = coverage[static_cast<size_t>(y) * width + x];
                image->set_pixel(x, y, Color(1.0f, 1.0f, 1.0f, static_cast<float>(v) / 255.0f));
            }
        }
    } else {
        // Outline: a ring of thickness outline_size around the glyph.
        // inside = coverage > 128; dilated = inside expanded by outline_size;
        // outline = dilated && !inside.
        std::vector<bool> inside(static_cast<size_t>(width) * height, false);
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                inside[static_cast<size_t>(y) * width + x] =
                    coverage[static_cast<size_t>(y) * width + x] > 128;
            }
        }
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                bool in_ring = false;
                for (int dy = -outline_size; dy <= outline_size && !in_ring; ++dy) {
                    for (int dx = -outline_size; dx <= outline_size; ++dx) {
                        const int nx = x + dx;
                        const int ny = y + dy;
                        if (nx < 0 || ny < 0 || nx >= width || ny >= height) continue;
                        if (inside[static_cast<size_t>(ny) * width + nx]) {
                            in_ring = true;
                            break;
                        }
                    }
                }
                const bool is_inside = inside[static_cast<size_t>(y) * width + x];
                const uint8_t a = (in_ring && !is_inside) ? 255 : 0;
                image->set_pixel(x, y, Color(1.0f, 1.0f, 1.0f, static_cast<float>(a) / 255.0f));
            }
        }
    }

    Ref<ImageTexture> texture(new ImageTexture());
    texture->create_from_image(image);

    Glyph glyph;
    glyph.image = image;
    glyph.texture = texture;
    glyph.size = Vector2(static_cast<float>(width), static_cast<float>(height));
    // The bitmap's x_origin is relative to the glyph origin (on the baseline);
    // y_origin points up in font space, so it becomes negative in screen space.
    glyph.offset = Vector2(x_origin, -y_origin);
    glyph.advance = advance;
    glyph.texture_rid = RID(next_texture_rid++);

    (p_outline ? outline_glyphs : glyphs)[p_char] = glyph;
    return glyph;
}

// --- Metrics ---

float DynamicFont::get_ascent() const {
    load_font();
    if (!is_loaded()) return 0.0f;
    // The scaled metrics live in the face's size object (26.6 fractional
    // pixels); face->ascender/descender stay in font units and are not
    // rescaled by FT_Set_Pixel_Sizes.
    return static_cast<float>(ft_face->size->metrics.ascender) / 64.0f + extra_spacing_top;
}

float DynamicFont::get_descent() const {
    load_font();
    if (!is_loaded()) return 0.0f;
    return static_cast<float>(-ft_face->size->metrics.descender) / 64.0f + extra_spacing_bottom;
}

float DynamicFont::get_height() const {
    return get_ascent() + get_descent();
}

Vector2 DynamicFont::get_char_size(int p_char, int p_next) const {
    load_font();
    if (!is_loaded()) return Vector2();
    (void)p_next; // No ligature support: the next character is ignored.

    float advance = 0.0f;
    if (!get_glyph_advance(ft_face, p_char, advance)) return Vector2();
    advance += extra_spacing_char;
    if (p_char == ' ') advance += extra_spacing_space;
    return Vector2(advance, 0.0f);
}

Vector2 DynamicFont::get_string_size(const String& p_string) const {
    load_font();
    if (!is_loaded()) return Vector2();

    Vector2 size(0.0f, 0.0f);
    for (size_t i = 0; i < p_string.length(); ++i) {
        const char c = p_string[i];
        if (c == '\n') {
            size.x = 0.0f; // Newline starts a new line.
            size.y += get_height();
            continue;
        }
        const Vector2 char_size = get_char_size(c, static_cast<int>(p_string[i + 1]));
        size.x += char_size.x;
        size.y += char_size.y;
    }
    return size;
}

Vector2 DynamicFont::get_wordwrap_string_size(const String& p_string, float p_width) const {
    load_font();
    if (!is_loaded()) return Vector2();
    if (p_string.is_empty()) return Vector2();

    Vector2 size(0.0f, 0.0f);
    float line_width = 0.0f;
    bool line_started = false;

    // End the current line: record its width and add its height.
    auto end_line = [&]() {
        if (line_started) {
            size.x = std::max(size.x, line_width);
            size.y += get_height();
        }
        line_width = 0.0f;
        line_started = false;
    };

    int i = 0;
    const int len = static_cast<int>(p_string.length());
    while (i < len) {
        const char c = p_string[i];
        if (c == '\n') {
            end_line();
            ++i;
            continue;
        }
        if (c == ' ') {
            ++i;
            if (!line_started) continue; // Skip leading spaces on a new line.
            const Vector2 space_size = get_char_size(' ', 0);
            if (line_width + space_size.x > p_width) {
                end_line(); // Wrap before the space.
                continue;
            }
            line_width += space_size.x;
            line_started = true;
            continue;
        }
        // A word: scan to the next space or newline.
        const int word_start = i;
        while (i < len && p_string[i] != ' ' && p_string[i] != '\n') ++i;
        const String word = p_string.substr(word_start, static_cast<size_t>(i - word_start));
        const Vector2 word_size = get_string_size(word);
        if (!line_started) {
            line_width = word_size.x;
            line_started = true;
        } else if (line_width + word_size.x > p_width) {
            end_line(); // Wrap before this word.
            line_width = word_size.x;
            line_started = true;
        } else {
            line_width += word_size.x;
        }
    }
    end_line();
    return size;
}

// --- Glyph textures ---

RID DynamicFont::get_char_texture(int p_char, int p_next, bool p_outline) const {
    (void)p_next;
    const Glyph glyph = get_glyph(p_char, p_outline);
    if (glyph.image.is_null()) return RID();
    return glyph.texture_rid;
}

Vector2 DynamicFont::get_char_texture_size(int p_char, int p_next, bool p_outline) const {
    (void)p_next;
    const Glyph glyph = get_glyph(p_char, p_outline);
    return glyph.size;
}

Vector2 DynamicFont::get_char_tx_offset(int p_char, int p_next, bool p_outline) const {
    (void)p_next;
    const Glyph glyph = get_glyph(p_char, p_outline);
    return glyph.offset;
}

Vector2 DynamicFont::get_char_tx_size(int p_char, int p_next, bool p_outline) const {
    (void)p_next;
    const Glyph glyph = get_glyph(p_char, p_outline);
    return glyph.size;
}

Rect2 DynamicFont::get_char_tx_uv_rect(int p_char, int p_next, bool p_outline) const {
    (void)p_next;
    const Glyph glyph = get_glyph(p_char, p_outline);
    // The glyph fills its texture, so the UV rect is the whole texture.
    return Rect2(Vector2(0.0f, 0.0f), Vector2(glyph.size.x, glyph.size.y));
}

StringDictionary DynamicFont::get_char_contours(int p_char, int p_next) const {
    (void)p_char; (void)p_next;
    // API only: the glyph outline points are not computed in this port.
    return StringDictionary();
}

bool DynamicFont::has_outline() const { return outline_size > 0; }

bool DynamicFont::is_distance_field_hint() const { return false; }

// Invalidate the glyph caches and reload the face (so size/hinting/outline
// changes take effect on the next access).
void DynamicFont::update_changes() {
    glyphs.clear();
    outline_glyphs.clear();
    free_ft_face();
}

// --- Draw (no-ops; API only, no rendering) ---

float DynamicFont::draw_char(RID p_canvas_item, Vector2 p_position, int p_char, int p_next,
                             const Color& p_modulate, bool p_outline) const {
    (void)p_canvas_item; (void)p_position; (void)p_char; (void)p_next; (void)p_modulate; (void)p_outline;
    return 0.0f;
}

void DynamicFont::draw(RID p_canvas_item, Vector2 p_position, const String& p_string,
                       const Color& p_modulate, int p_clip_w, const Color& p_outline_modulate) const {
    (void)p_canvas_item; (void)p_position; (void)p_string; (void)p_modulate; (void)p_clip_w; (void)p_outline_modulate;
}

// --- Fallback fonts ---

void DynamicFont::add_fallback(const Ref<DynamicFontData>& p_data) {
    fallbacks.push_back(p_data);
}

Ref<DynamicFontData> DynamicFont::get_fallback(int p_idx) const {
    if (p_idx < 0 || p_idx >= static_cast<int>(fallbacks.size())) return Ref<DynamicFontData>();
    return *std::next(fallbacks.begin(), p_idx);
}

int DynamicFont::get_fallback_count() const {
    return static_cast<int>(fallbacks.size());
}

void DynamicFont::remove_fallback(int p_idx) {
    if (p_idx < 0 || p_idx >= static_cast<int>(fallbacks.size())) return;
    fallbacks.erase(std::next(fallbacks.begin(), p_idx));
}

void DynamicFont::set_fallback(int p_idx, const Ref<DynamicFontData>& p_data) {
    if (p_idx < 0 || p_idx >= static_cast<int>(fallbacks.size())) return;
    *std::next(fallbacks.begin(), p_idx) = p_data;
}

// --- Spacing ---

void DynamicFont::set_spacing(int p_type, int p_value) {
    switch (p_type) {
        case SPACING_TOP: extra_spacing_top = p_value; break;
        case SPACING_BOTTOM: extra_spacing_bottom = p_value; break;
        case SPACING_CHAR: extra_spacing_char = p_value; break;
        case SPACING_SPACE: extra_spacing_space = p_value; break;
        default: break;
    }
}

int DynamicFont::get_spacing(int p_type) const {
    switch (p_type) {
        case SPACING_TOP: return extra_spacing_top;
        case SPACING_BOTTOM: return extra_spacing_bottom;
        case SPACING_CHAR: return extra_spacing_char;
        case SPACING_SPACE: return extra_spacing_space;
        default: return 0;
    }
}

// All the characters available in the font (from the Unicode cmap). The system
// FreeType exposes no public charmap-iteration API, so probe the codepoint range
// and keep every code that maps to a real (non-missing) glyph.
String DynamicFont::get_available_chars() const {
    load_font();
    if (!is_loaded()) return String();

    String result;
    for (FT_ULong unicode = 0; unicode < 0x10000; ++unicode) {
        const FT_UInt glyph_index = FT_Get_Char_Index(ft_face, unicode);
        if (glyph_index > 0) {
            result.append(static_cast<char>(unicode));
        }
    }
    return result;
}

} // namespace godot
