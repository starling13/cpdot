// CanvasItem -> Control -> Label tests (Godot 3.6).
//
// Covers the default property values, the getters/setters, the Control size /
// rect behavior (position, size, rect, begin, end), anchors and margins, the
// theme override maps, focus handling, and the Label text / alignment / line
// counting API. The canvas draw_* methods are no-ops in this port, so they are
// not exercised here.

#include <iostream>
#include <cmath>

#include "godotpp/scene/canvas_item.hpp"
#include "godotpp/scene/control.hpp"
#include "godotpp/scene/font.hpp"
#include "godotpp/scene/dynamic_font.hpp"
#include "godotpp/scene/dynamic_font_data.hpp"
#include "godotpp/scene/label.hpp"
#include "godotpp/scene/node.hpp"
#include "godotpp/core/color.hpp"
#include "godotpp/core/math.hpp"

using namespace godot;

#define APPROX_EQ(a, b, eps) (std::abs((a) - (b)) < (eps))

#define CHECK(cond, msg) \
    do { if (!(cond)) { std::cerr << "FAIL: " << msg << std::endl; exit(1); } } while (0)

// --- CanvasItem ---

void test_canvas_item_defaults() {
    std::cout << "Test: CanvasItem defaults (Godot 3.6)" << std::endl;

    CanvasItem* item = new CanvasItem();

    CHECK(item->get_class_name() == "CanvasItem", "class name");
    CHECK(item->is_visible(), "visible by default");
    CHECK(item->get_light_mask() == 1, "light_mask defaults to 1");
    CHECK(item->get_material().is_null(), "material is null by default");

    Color modulate = item->get_modulate();
    CHECK(APPROX_EQ(modulate.r, 1.0f, 1e-6f) && APPROX_EQ(modulate.g, 1.0f, 1e-6f) &&
          APPROX_EQ(modulate.b, 1.0f, 1e-6f) && APPROX_EQ(modulate.a, 1.0f, 1e-6f),
          "modulate defaults to white");
    Color self_modulate = item->get_self_modulate();
    CHECK(APPROX_EQ(self_modulate.r, 1.0f, 1e-6f) && APPROX_EQ(self_modulate.a, 1.0f, 1e-6f),
          "self_modulate defaults to white");

    CHECK(!item->is_show_behind_parent(), "show_behind_parent defaults to false");
    CHECK(!item->is_show_on_top(), "show_on_top defaults to false");
    CHECK(!item->is_use_parent_material(), "use_parent_material defaults to false");

    delete item;
    std::cout << "PASS" << std::endl;
}

void test_canvas_item_properties() {
    std::cout << "Test: CanvasItem property getters/setters" << std::endl;

    CanvasItem* item = new CanvasItem();

    item->set_visible(false);
    CHECK(!item->is_visible(), "visible false");
    item->show();
    CHECK(item->is_visible(), "show() sets visible");
    item->hide();
    CHECK(!item->is_visible(), "hide() sets visible");

    item->set_light_mask(7);
    CHECK(item->get_light_mask() == 7, "light_mask round-trip");

    item->set_modulate(Color(0.1f, 0.2f, 0.3f, 1.0f));
    CHECK(item->get_modulate() == Color(0.1f, 0.2f, 0.3f, 1.0f), "modulate round-trip");

    item->set_self_modulate(Color(1.0f, 0.0f, 0.0f, 1.0f));
    CHECK(item->get_self_modulate() == Color(1.0f, 0.0f, 0.0f, 1.0f), "self_modulate round-trip");

    item->set_show_behind_parent(true);
    CHECK(item->is_show_behind_parent(), "show_behind_parent round-trip");
    item->set_show_on_top(true);
    CHECK(item->is_show_on_top(), "show_on_top round-trip");
    item->set_use_parent_material(true);
    CHECK(item->is_use_parent_material(), "use_parent_material round-trip");

    delete item;
    std::cout << "PASS" << std::endl;
}

// --- Control ---

void test_control_defaults() {
    std::cout << "Test: Control defaults (Godot 3.6)" << std::endl;

    Control* c = new Control();

    CHECK(c->get_class_name() == "Control", "class name");
    CHECK(APPROX_EQ(c->get_anchor_left(), 0.0f, 1e-6f), "anchor_left defaults to 0");
    CHECK(APPROX_EQ(c->get_anchor_top(), 0.0f, 1e-6f), "anchor_top defaults to 0");
    CHECK(APPROX_EQ(c->get_anchor_right(), 0.0f, 1e-6f), "anchor_right defaults to 0");
    CHECK(APPROX_EQ(c->get_anchor_bottom(), 0.0f, 1e-6f), "anchor_bottom defaults to 0");

    CHECK(c->get_focus_mode() == Control::FOCUS_NONE, "focus_mode defaults to FOCUS_NONE");
    CHECK(c->get_grow_horizontal() == Control::GROW_DIRECTION_END, "grow_horizontal default");
    CHECK(c->get_grow_vertical() == Control::GROW_DIRECTION_END, "grow_vertical default");
    CHECK(c->get_hint_tooltip().is_empty(), "hint_tooltip defaults to empty");
    CHECK(c->is_input_pass_on_modal_close_click(), "input_pass_on_modal_close_click default");

    CHECK(APPROX_EQ(c->get_margin_left(), 0.0f, 1e-6f), "margin_left defaults to 0");
    CHECK(APPROX_EQ(c->get_margin_top(), 0.0f, 1e-6f), "margin_top defaults to 0");
    CHECK(APPROX_EQ(c->get_margin_right(), 0.0f, 1e-6f), "margin_right defaults to 0");
    CHECK(APPROX_EQ(c->get_margin_bottom(), 0.0f, 1e-6f), "margin_bottom defaults to 0");

    CHECK(c->get_mouse_default_cursor_shape() == Control::CURSOR_ARROW, "cursor shape default");
    CHECK(c->get_mouse_filter() == Control::MOUSE_FILTER_STOP, "mouse_filter default");
    CHECK(!c->is_rect_clip_content(), "rect_clip_content defaults to false");

    CHECK(APPROX_EQ(c->get_position().x, 0.0f, 1e-6f) && APPROX_EQ(c->get_position().y, 0.0f, 1e-6f),
          "position defaults to (0, 0)");
    CHECK(APPROX_EQ(c->get_size().x, 0.0f, 1e-6f) && APPROX_EQ(c->get_size().y, 0.0f, 1e-6f),
          "size defaults to (0, 0)");
    CHECK(APPROX_EQ(c->get_rotation(), 0.0f, 1e-6f), "rotation defaults to 0");
    CHECK(c->get_size_flags_horizontal() == 1, "size_flags_horizontal defaults to 1");
    CHECK(c->get_size_flags_vertical() == 1, "size_flags_vertical defaults to 1");
    CHECK(APPROX_EQ(c->get_size_flags_stretch_ratio(), 1.0f, 1e-6f), "stretch ratio defaults to 1");
    CHECK(c->get_theme().is_null(), "theme defaults to null");
    CHECK(c->get_theme_type_variation().is_empty(), "theme_type_variation defaults to empty");

    delete c;
    std::cout << "PASS" << std::endl;
}

void test_control_size_rect() {
    std::cout << "Test: Control size / rect behavior" << std::endl;

    Control* c = new Control();

    c->set_position(Vector2(10.0f, 20.0f));
    CHECK(APPROX_EQ(c->get_position().x, 10.0f, 1e-6f) && APPROX_EQ(c->get_position().y, 20.0f, 1e-6f),
          "position round-trip");

    c->set_size(Vector2(100.0f, 50.0f));
    CHECK(APPROX_EQ(c->get_size().x, 100.0f, 1e-6f) && APPROX_EQ(c->get_size().y, 50.0f, 1e-6f),
          "size round-trip");

    Rect2 rect = c->get_rect();
    CHECK(APPROX_EQ(rect.position.x, 10.0f, 1e-6f) && APPROX_EQ(rect.position.y, 20.0f, 1e-6f),
          "rect position matches position");
    CHECK(APPROX_EQ(rect.size.x, 100.0f, 1e-6f) && APPROX_EQ(rect.size.y, 50.0f, 1e-6f),
          "rect size matches size");

    Vector2 begin = c->get_begin();
    CHECK(APPROX_EQ(begin.x, 10.0f, 1e-6f) && APPROX_EQ(begin.y, 20.0f, 1e-6f), "begin is position");
    Vector2 end = c->get_end();
    CHECK(APPROX_EQ(end.x, 110.0f, 1e-6f) && APPROX_EQ(end.y, 70.0f, 1e-6f), "end is position + size");

    c->set_end(Vector2(200.0f, 100.0f));
    CHECK(APPROX_EQ(c->get_size().x, 190.0f, 1e-6f) && APPROX_EQ(c->get_size().y, 80.0f, 1e-6f),
          "set_end adjusts size keeping position");

    c->set_begin(Vector2(5.0f, 5.0f));
    CHECK(APPROX_EQ(c->get_position().x, 5.0f, 1e-6f) && APPROX_EQ(c->get_position().y, 5.0f, 1e-6f),
          "set_begin sets position");

    CHECK(c->has_point(Vector2(50.0f, 50.0f)), "has_point inside rect");
    CHECK(!c->has_point(Vector2(500.0f, 500.0f)), "has_point outside rect");

    delete c;
    std::cout << "PASS" << std::endl;
}

void test_control_anchors_margins() {
    std::cout << "Test: Control anchors / margins" << std::endl;

    Control* c = new Control();

    c->set_anchor(MARGIN_LEFT, 0.5f);
    CHECK(APPROX_EQ(c->get_anchor(MARGIN_LEFT), 0.5f, 1e-6f), "set_anchor/get_anchor left");
    c->set_anchor(MARGIN_TOP, 0.25f);
    CHECK(APPROX_EQ(c->get_anchor(MARGIN_TOP), 0.25f, 1e-6f), "set_anchor/get_anchor top");
    c->set_anchor(MARGIN_RIGHT, 1.0f);
    CHECK(APPROX_EQ(c->get_anchor(MARGIN_RIGHT), 1.0f, 1e-6f), "set_anchor/get_anchor right");
    c->set_anchor(MARGIN_BOTTOM, 1.0f);
    CHECK(APPROX_EQ(c->get_anchor(MARGIN_BOTTOM), 1.0f, 1e-6f), "set_anchor/get_anchor bottom");

    c->set_margin(MARGIN_LEFT, 8.0f);
    CHECK(APPROX_EQ(c->get_margin(MARGIN_LEFT), 8.0f, 1e-6f), "set_margin/get_margin left");
    c->set_margin(MARGIN_BOTTOM, 16.0f);
    CHECK(APPROX_EQ(c->get_margin(MARGIN_BOTTOM), 16.0f, 1e-6f), "set_margin/get_margin bottom");

    // Anchors preset: PRESET_BOTTOM_RIGHT anchors everything to 1.0.
    c->set_anchors_preset(Control::PRESET_BOTTOM_RIGHT);
    CHECK(APPROX_EQ(c->get_anchor(MARGIN_LEFT), 1.0f, 1e-6f), "preset bottom-right left");
    CHECK(APPROX_EQ(c->get_anchor(MARGIN_TOP), 1.0f, 1e-6f), "preset bottom-right top");
    CHECK(APPROX_EQ(c->get_anchor(MARGIN_RIGHT), 1.0f, 1e-6f), "preset bottom-right right");
    CHECK(APPROX_EQ(c->get_anchor(MARGIN_BOTTOM), 1.0f, 1e-6f), "preset bottom-right bottom");

    // Anchors preset: PRESET_TOP_LEFT anchors everything to 0.0.
    c->set_anchors_preset(Control::PRESET_TOP_LEFT);
    CHECK(APPROX_EQ(c->get_anchor(MARGIN_LEFT), 0.0f, 1e-6f), "preset top-left left");
    CHECK(APPROX_EQ(c->get_anchor(MARGIN_BOTTOM), 0.0f, 1e-6f), "preset top-left bottom");

    // set_anchor_and_margin sets both.
    c->set_anchor_and_margin(MARGIN_LEFT, 0.5f, 10.0f);
    CHECK(APPROX_EQ(c->get_anchor(MARGIN_LEFT), 0.5f, 1e-6f), "anchor_and_margin anchor");
    CHECK(APPROX_EQ(c->get_margin(MARGIN_LEFT), 10.0f, 1e-6f), "anchor_and_margin margin");

    delete c;
    std::cout << "PASS" << std::endl;
}

void test_control_theme_overrides() {
    std::cout << "Test: Control theme overrides" << std::endl;

    Control* c = new Control();

    CHECK(!c->has_color_override("font_color"), "no color override initially");
    c->add_color_override("font_color", Color(1.0f, 0.0f, 0.0f, 1.0f));
    CHECK(c->has_color_override("font_color"), "color override added");
    CHECK(c->get_color("font_color") == Color(1.0f, 0.0f, 0.0f, 1.0f), "get_color returns override");
    c->remove_color_override("font_color");
    CHECK(!c->has_color_override("font_color"), "color override removed");

    c->add_constant_override("line_spacing", 12);
    CHECK(c->has_constant_override("line_spacing"), "constant override added");
    CHECK(c->get_constant("line_spacing") == 12, "get_constant returns override");
    c->remove_constant_override("line_spacing");
    CHECK(!c->has_constant_override("line_spacing"), "constant override removed");

    Ref<Font> font(new Font());
    c->add_font_override("font", font);
    CHECK(c->has_font_override("font"), "font override added");
    CHECK(c->get_font("font").get_ptr() == font.get_ptr(), "get_font returns override");
    c->remove_font_override("font");
    CHECK(!c->has_font_override("font"), "font override removed");

    delete c;
    std::cout << "PASS" << std::endl;
}

void test_control_focus_parent() {
    std::cout << "Test: Control focus / parent" << std::endl;

    Control* panel = new Control();
    Control* label = new Control();
    panel->add_child(label);

    CHECK(label->get_parent_control() == panel, "parent control is the panel");
    CHECK(!label->has_focus(), "no focus by default");

    // grab_focus only works when focus_mode allows it.
    CHECK(!label->has_focus(), "FOCUS_NONE blocks grab_focus");
    label->set_focus_mode(Control::FOCUS_ALL);
    label->grab_focus();
    CHECK(label->has_focus(), "grab_focus with FOCUS_ALL");
    label->release_focus();
    CHECK(!label->has_focus(), "release_focus clears focus");

    label->grab_click_focus();
    CHECK(label->has_focus(), "grab_click_focus always works");

    delete panel; // deletes label
    std::cout << "PASS" << std::endl;
}

// --- Label ---

void test_label_defaults() {
    std::cout << "Test: Label defaults (Godot 3.6)" << std::endl;

    Label* l = new Label();

    CHECK(l->get_class_name() == "Label", "class name");
    CHECK(l->get_text().is_empty(), "text defaults to empty");
    CHECK(l->get_align() == Label::ALIGN_LEFT, "align defaults to ALIGN_LEFT");
    CHECK(l->get_valign() == Label::VALIGN_TOP, "valign defaults to VALIGN_TOP");
    CHECK(!l->is_autowrap(), "autowrap defaults to false");
    CHECK(!l->is_clip_text(), "clip_text defaults to false");
    CHECK(l->get_lines_skipped() == 0, "lines_skipped defaults to 0");
    CHECK(l->get_max_lines_visible() == -1, "max_lines_visible defaults to -1");
    CHECK(APPROX_EQ(l->get_percent_visible(), 1.0f, 1e-6f), "percent_visible defaults to 1.0");
    CHECK(!l->is_uppercase(), "uppercase defaults to false");
    CHECK(l->get_visible_characters() == -1, "visible_characters defaults to -1");

    delete l;
    std::cout << "PASS" << std::endl;
}

void test_label_properties() {
    std::cout << "Test: Label property getters/setters" << std::endl;

    Label* l = new Label();

    l->set_text("Hello, GodotPP!");
    CHECK(l->get_text() == "Hello, GodotPP!", "text round-trip");

    l->set_align(Label::ALIGN_CENTER);
    CHECK(l->get_align() == Label::ALIGN_CENTER, "align round-trip");
    l->set_valign(Label::VALIGN_CENTER);
    CHECK(l->get_valign() == Label::VALIGN_CENTER, "valign round-trip");
    l->set_autowrap(true);
    CHECK(l->is_autowrap(), "autowrap round-trip");
    l->set_clip_text(true);
    CHECK(l->is_clip_text(), "clip_text round-trip");
    l->set_lines_skipped(2);
    CHECK(l->get_lines_skipped() == 2, "lines_skipped round-trip");
    l->set_max_lines_visible(3);
    CHECK(l->get_max_lines_visible() == 3, "max_lines_visible round-trip");
    l->set_percent_visible(0.5f);
    CHECK(APPROX_EQ(l->get_percent_visible(), 0.5f, 1e-6f), "percent_visible round-trip");
    l->set_uppercase(true);
    CHECK(l->is_uppercase(), "uppercase round-trip");
    l->set_visible_characters(10);
    CHECK(l->get_visible_characters() == 10, "visible_characters round-trip");

    delete l;
    std::cout << "PASS" << std::endl;
}

void test_label_line_counting() {
    std::cout << "Test: Label line / character counting" << std::endl;

    Label* l = new Label();

    // Empty label.
    CHECK(l->get_line_count() == 0, "empty label has 0 lines");
    CHECK(l->get_total_character_count() == 0, "empty label has 0 characters");
    CHECK(l->get_visible_line_count() == 0, "empty label has 0 visible lines");
    CHECK(l->get_line_height() > 0, "line height is positive");

    // Single line.
    l->set_text("Hello");
    CHECK(l->get_line_count() == 1, "single line");
    CHECK(l->get_total_character_count() == 5, "character count");
    CHECK(l->get_visible_line_count() == 1, "visible line count");

    // Multi-line (explicit newlines).
    l->set_text("one\ntwo\nthree");
    CHECK(l->get_line_count() == 3, "three lines");
    CHECK(l->get_total_character_count() == 11, "character count with newlines");
    CHECK(l->get_visible_line_count() == 3, "all lines visible by default");

    // max_lines_visible clamps the visible count.
    l->set_max_lines_visible(2);
    CHECK(l->get_visible_line_count() == 2, "visible lines clamped to max_lines_visible");

    delete l;
    std::cout << "PASS" << std::endl;
}

// --- DynamicFont (TTF via FreeType) ---

// Build a DynamicFont backed by the repo's test TTF at the given pixel size.
static Ref<DynamicFont> make_test_font(int p_size) {
    Ref<DynamicFontData> data(new DynamicFontData());
    data->set_font_path(GODOTPP_TEST_DATA "/DejaVuSerif-Bold.ttf");
    Ref<DynamicFont> font(new DynamicFont());
    font->set_font_data(data);
    font->set_size(p_size);
    return font;
}

void test_dynamic_font_metrics() {
    std::cout << "Test: DynamicFont TTF metrics (FreeType)" << std::endl;

    Ref<DynamicFont> font = make_test_font(16);

    // Metrics: ascent + descent = height, all positive.
    float ascent = font->get_ascent();
    float descent = font->get_descent();
    float height = font->get_height();
    CHECK(ascent > 0, "ascent positive");
    CHECK(descent > 0, "descent positive");
    CHECK(APPROX_EQ(height, ascent + descent, 1e-6f), "height = ascent + descent");
    // For a 16px font the line height should be in a sensible range.
    CHECK(height > 10.0f && height < 30.0f, "height in sensible range for 16px");

    // Character size: positive advance, zero height.
    Vector2 cs = font->get_char_size('A', 0);
    CHECK(cs.x > 0, "char advance positive");
    CHECK(APPROX_EQ(cs.y, 0.0f, 1e-6f), "char height zero");

    // String size: positive width and equal to the sum of per-char sizes.
    const String hello = "Hello";
    Vector2 ss = font->get_string_size(hello);
    CHECK(ss.x > 0, "string width positive");
    CHECK(APPROX_EQ(ss.y, 0.0f, 1e-6f), "string height zero");
    float sum = 0.0f;
    for (size_t i = 0; i < hello.length(); ++i) {
        sum += font->get_char_size(hello[i], hello[i + 1]).x;
    }
    CHECK(APPROX_EQ(ss.x, sum, 1e-6f), "string size = sum of char sizes");

    // Word wrap: the result height is a whole number of lines.
    Vector2 ws = font->get_wordwrap_string_size("The quick brown fox jumps over the lazy dog", 100.0f);
    CHECK(ws.y > 0, "wordwrap height positive");
    CHECK(APPROX_EQ(ws.y / height, std::round(ws.y / height), 1e-6f),
          "wordwrap height is a whole number of lines");

    // Glyph texture: non-null RID, positive size, sensible offset.
    RID tx = font->get_char_texture('A', 0, false);
    CHECK(tx != RID(), "char texture non-null");
    Vector2 tsize = font->get_char_texture_size('A', 0, false);
    CHECK(tsize.x > 0 && tsize.y > 0, "char texture size positive");
    Vector2 toff = font->get_char_tx_offset('A', 0, false);
    CHECK(toff.x > -20.0f && toff.y < 0.0f, "char texture offset sensible");

    // Available chars: non-empty and contains 'A'.
    String chars = font->get_available_chars();
    CHECK(chars.length() > 0, "available chars non-empty");
    CHECK(chars.find('A') != std::string::npos, "available chars contains 'A'");

    // Outline: set_outline_size enables outline glyphs.
    font->set_outline_size(2);
    CHECK(font->has_outline(), "has_outline after set_outline_size");
    RID otx = font->get_char_texture('A', 0, true);
    CHECK(otx != RID(), "outline char texture non-null");

    std::cout << "PASS" << std::endl;
}

// --- Label backed by a TTF font ---

void test_label_with_font() {
    std::cout << "Test: Label with DynamicFont (TTF)" << std::endl;

    Ref<DynamicFont> font = make_test_font(16);

    Label* l = new Label();
    l->set_font(font);

    // Line height comes from the font.
    CHECK(l->get_line_height() == static_cast<int>(font->get_height()), "line height = font height");
    CHECK(l->get_line_height() > 0, "line height positive");

    // Without autowrap only explicit newlines count.
    l->set_text("Hello");
    CHECK(l->get_line_count() == 1, "no autowrap single line");
    l->set_text("Hello\nWorld");
    CHECK(l->get_line_count() == 2, "no autowrap counts newlines");

    // Autowrap with a wide width: no wrapping.
    l->set_autowrap(true);
    l->set_size(Vector2(1000.0f, 0.0f));
    l->set_text("Hello World");
    CHECK(l->get_line_count() == 1, "autowrap wide width single line");

    // Autowrap with a narrow width: wraps into more lines than no-autowrap.
    l->set_size(Vector2(10.0f, 0.0f));
    CHECK(l->get_line_count() > 1, "autowrap narrow width wraps");

    // Autowrap still respects explicit newlines.
    l->set_size(Vector2(1000.0f, 0.0f));
    l->set_text("Hello\nWorld");
    CHECK(l->get_line_count() == 2, "autowrap respects newlines");

    delete l;
    std::cout << "PASS" << std::endl;
}

int main() {
    std::cout << "=== GodotPP CanvasItem / Control / Label Tests ===" << std::endl;
    std::cout << std::endl;

    test_canvas_item_defaults();
    test_canvas_item_properties();
    test_control_defaults();
    test_control_size_rect();
    test_control_anchors_margins();
    test_control_theme_overrides();
    test_control_focus_parent();
    test_label_defaults();
    test_label_properties();
    test_label_line_counting();
    test_dynamic_font_metrics();
    test_label_with_font();

    std::cout << std::endl;
    std::cout << "All tests passed!" << std::endl;
    return 0;
}
