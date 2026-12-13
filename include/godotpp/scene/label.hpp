#ifndef GODOTPP_LABEL_HPP
#define GODOTPP_LABEL_HPP

#include "godotpp/scene/control.hpp"
#include "godotpp/scene/font.hpp"
#include "godotpp/containers/string.hpp"

namespace godot {

// Label - a Control that displays text (Godot 3.6: scene/label.h).
// A simplified faithful subset: the text and its alignment/wrapping properties
// plus the line/character counting methods. Text measurement (line height,
// line count, autowrap) is driven by the attached Font (e.g. a DynamicFont
// that rasterizes TTF glyphs). The actual pixel rendering (draw) is not
// implemented (API only).
class Label : public Control {
public:
    Label() = default;
    virtual ~Label() = default;

    String get_class_name() const override { return "Label"; }

    // --- Member enums (Godot 3.6) ---
    enum Align {
        ALIGN_LEFT = 0,
        ALIGN_CENTER = 1,
        ALIGN_RIGHT = 2,
        ALIGN_FILL = 3
    };
    enum VAlign {
        VALIGN_TOP = 0,
        VALIGN_CENTER = 1,
        VALIGN_BOTTOM = 2,
        VALIGN_FILL = 3
    };

    // --- Own properties (Godot 3.6) ---

    // align (default ALIGN_LEFT = 0)
    void set_align(Align p_align) { align = p_align; }
    Align get_align() const { return align; }

    // autowrap (default false)
    void set_autowrap(bool p_autowrap) { autowrap = p_autowrap; }
    bool is_autowrap() const { return autowrap; }

    // clip_text (default false)
    void set_clip_text(bool p_clip_text) { clip_text = p_clip_text; }
    bool is_clip_text() const { return clip_text; }

    // lines_skipped (default 0)
    void set_lines_skipped(int p_lines_skipped) { lines_skipped = p_lines_skipped; }
    int get_lines_skipped() const { return lines_skipped; }

    // max_lines_visible (default -1)
    void set_max_lines_visible(int p_max_lines_visible) { max_lines_visible = p_max_lines_visible; }
    int get_max_lines_visible() const { return max_lines_visible; }

    // percent_visible (default 1.0)
    void set_percent_visible(float p_percent_visible) { percent_visible = p_percent_visible; }
    float get_percent_visible() const { return percent_visible; }

    // text (default "")
    void set_text(const String& p_text) { text = p_text; }
    String get_text() const { return text; }

    // font (default null) - the Font used to render/measure the text. In Godot
    // 3.6 this defaults to the theme's default font; here it is null until set.
    void set_font(const Ref<Font>& p_font) { font = p_font; }
    Ref<Font> get_font() const { return font; }

    // uppercase (default false)
    void set_uppercase(bool p_uppercase) { uppercase = p_uppercase; }
    bool is_uppercase() const { return uppercase; }

    // valign (default VALIGN_TOP = 0)
    void set_valign(VAlign p_valign) { valign = p_valign; }
    VAlign get_valign() const { return valign; }

    // visible_characters (default -1)
    void set_visible_characters(int p_visible_characters) { visible_characters = p_visible_characters; }
    int get_visible_characters() const { return visible_characters; }

    // --- Line / character counting (API only) ---
    int get_line_count() const;
    int get_line_height() const;
    int get_total_character_count() const;
    int get_visible_line_count() const;

protected:
    Align align{ALIGN_LEFT};
    bool autowrap{false};
    bool clip_text{false};
    int lines_skipped{0};
    int max_lines_visible{-1};
    float percent_visible{1.0f};
    String text;
    Ref<Font> font;
    bool uppercase{false};
    VAlign valign{VALIGN_TOP};
    int visible_characters{-1};
};

} // namespace godot

#endif // GODOTPP_LABEL_HPP
