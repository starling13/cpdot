#ifndef GODOTPP_CONTROL_HPP
#define GODOTPP_CONTROL_HPP

#include "godotpp/scene/canvas_item.hpp"
#include "godotpp/scene/theme.hpp"
#include "godotpp/scene/style_box.hpp"
#include "godotpp/scene/font.hpp"
#include "godotpp/scene/shader.hpp"
#include "godotpp/scene/texture.hpp"
#include "godotpp/core/math.hpp"
#include "godotpp/containers/string.hpp"
#include "godotpp/containers/variant.hpp"
#include <map>

namespace godot {

// Margin - global enum (Godot 3.6: @globalscope). Identifies which margin
// (left/top/right/bottom) an anchor, margin or focus-neighbour refers to.
enum Margin {
    MARGIN_LEFT = 0,
    MARGIN_TOP = 1,
    MARGIN_RIGHT = 2,
    MARGIN_BOTTOM = 3
};

// Control - base class for all UI controls (Godot 3.6: scene/control.h).
// A Control is a CanvasItem that manages its own position, size, anchors and
// margins. Layout/rendering is not implemented (API only); the properties and
// getters/setters are faithful to Godot 3.6.
class Control : public CanvasItem {
public:
    Control() = default;
    virtual ~Control() = default;

    String get_class_name() const override { return "Control"; }

    // --- Member enums (Godot 3.6) ---
    enum FocusMode {
        FOCUS_NONE = 0,
        FOCUS_CLICK = 1,
        FOCUS_ALL = 2
    };
    enum CursorShape {
        CURSOR_ARROW = 0,
        CURSOR_IBEAM = 1,
        CURSOR_POINTING_HAND = 2,
        CURSOR_CROSS = 3,
        CURSOR_WAIT = 4,
        CURSOR_BUSY = 5,
        CURSOR_DRAG = 6,
        CURSOR_CAN_DROP = 7,
        CURSOR_FORBIDDEN = 8,
        CURSOR_VSIZE = 9,
        CURSOR_HSIZE = 10,
        CURSOR_BDIAGSIZE = 11,
        CURSOR_FDIAGSIZE = 12,
        CURSOR_MOVE = 13,
        CURSOR_VSPLIT = 14,
        CURSOR_HSPLIT = 15,
        CURSOR_HELP = 16
    };
    enum LayoutPreset {
        PRESET_TOP_LEFT = 0,
        PRESET_TOP_RIGHT = 1,
        PRESET_BOTTOM_LEFT = 2,
        PRESET_BOTTOM_RIGHT = 3,
        PRESET_CENTER_LEFT = 4,
        PRESET_CENTER_TOP = 5,
        PRESET_CENTER_RIGHT = 6,
        PRESET_CENTER_BOTTOM = 7,
        PRESET_CENTER = 8,
        PRESET_LEFT_WIDE = 9,
        PRESET_TOP_WIDE = 10,
        PRESET_RIGHT_WIDE = 11,
        PRESET_BOTTOM_WIDE = 12,
        PRESET_VCENTER_WIDE = 13,
        PRESET_HCENTER_WIDE = 14,
        PRESET_WIDE = 15
    };
    enum LayoutPresetMode {
        PRESET_MODE_MINSIZE = 0,
        PRESET_MODE_KEEP_WIDTH = 1,
        PRESET_MODE_KEEP_HEIGHT = 2,
        PRESET_MODE_KEEP_SIZE = 3
    };
    enum SizeFlags {
        SIZE_FILL = 1,
        SIZE_EXPAND = 2,
        SIZE_EXPAND_FILL = 3,
        SIZE_SHRINK_CENTER = 4,
        SIZE_SHRINK_END = 8
    };
    enum MouseFilter {
        MOUSE_FILTER_STOP = 0,
        MOUSE_FILTER_PASS = 1,
        MOUSE_FILTER_IGNORE = 2
    };
    enum GrowDirection {
        GROW_DIRECTION_BEGIN = 0,
        GROW_DIRECTION_END = 1,
        GROW_DIRECTION_BOTH = 2
    };

    // --- Own properties (Godot 3.6) ---

    // Anchors (default 0.0)
    void set_anchor_left(float p_anchor) { anchor_left = p_anchor; }
    float get_anchor_left() const { return anchor_left; }
    void set_anchor_top(float p_anchor) { anchor_top = p_anchor; }
    float get_anchor_top() const { return anchor_top; }
    void set_anchor_right(float p_anchor) { anchor_right = p_anchor; }
    float get_anchor_right() const { return anchor_right; }
    void set_anchor_bottom(float p_anchor) { anchor_bottom = p_anchor; }
    float get_anchor_bottom() const { return anchor_bottom; }

    // Focus mode (default FOCUS_NONE)
    void set_focus_mode(FocusMode p_mode) { focus_mode = p_mode; }
    FocusMode get_focus_mode() const { return focus_mode; }

    // Focus neighbours (default empty NodePath)
    void set_focus_neighbour_left(const NodePath& p_path) { focus_neighbour_left = p_path; }
    NodePath get_focus_neighbour_left() const { return focus_neighbour_left; }
    void set_focus_neighbour_top(const NodePath& p_path) { focus_neighbour_top = p_path; }
    NodePath get_focus_neighbour_top() const { return focus_neighbour_top; }
    void set_focus_neighbour_right(const NodePath& p_path) { focus_neighbour_right = p_path; }
    NodePath get_focus_neighbour_right() const { return focus_neighbour_right; }
    void set_focus_neighbour_bottom(const NodePath& p_path) { focus_neighbour_bottom = p_path; }
    NodePath get_focus_neighbour_bottom() const { return focus_neighbour_bottom; }

    // Focus next / previous (default empty NodePath)
    void set_focus_next(const NodePath& p_path) { focus_next = p_path; }
    NodePath get_focus_next() const { return focus_next; }
    void set_focus_previous(const NodePath& p_path) { focus_previous = p_path; }
    NodePath get_focus_previous() const { return focus_previous; }

    // Grow direction (default GROW_DIRECTION_END)
    void set_grow_horizontal(GrowDirection p_dir) { grow_horizontal = p_dir; }
    GrowDirection get_grow_horizontal() const { return grow_horizontal; }
    void set_grow_vertical(GrowDirection p_dir) { grow_vertical = p_dir; }
    GrowDirection get_grow_vertical() const { return grow_vertical; }

    // Hint tooltip (default "")
    void set_hint_tooltip(const String& p_hint) { hint_tooltip = p_hint; }
    String get_hint_tooltip() const { return hint_tooltip; }

    // Input pass on modal close click (default true)
    void set_input_pass_on_modal_close_click(bool p_enable) { input_pass_on_modal_close_click = p_enable; }
    bool is_input_pass_on_modal_close_click() const { return input_pass_on_modal_close_click; }

    // Margins (default 0.0)
    void set_margin_left(float p_offset) { margin_left = p_offset; }
    float get_margin_left() const { return margin_left; }
    void set_margin_top(float p_offset) { margin_top = p_offset; }
    float get_margin_top() const { return margin_top; }
    void set_margin_right(float p_offset) { margin_right = p_offset; }
    float get_margin_right() const { return margin_right; }
    void set_margin_bottom(float p_offset) { margin_bottom = p_offset; }
    float get_margin_bottom() const { return margin_bottom; }

    // Mouse default cursor shape (default CURSOR_ARROW)
    void set_mouse_default_cursor_shape(CursorShape p_shape) { mouse_default_cursor_shape = p_shape; }
    CursorShape get_mouse_default_cursor_shape() const { return mouse_default_cursor_shape; }

    // Mouse filter (default MOUSE_FILTER_STOP)
    void set_mouse_filter(MouseFilter p_filter) { mouse_filter = p_filter; }
    MouseFilter get_mouse_filter() const { return mouse_filter; }

    // Rect clip content (default false)
    void set_rect_clip_content(bool p_enable) { rect_clip_content = p_enable; }
    bool is_rect_clip_content() const { return rect_clip_content; }

    // Rect global position (default (0, 0))
    void set_rect_global_position(const Vector2& p_position) { rect_global_position = p_position; }
    Vector2 get_rect_global_position() const { return rect_global_position; }

    // Rect min size (default (0, 0))
    void set_rect_min_size(const Vector2& p_size) { rect_min_size = p_size; }
    Vector2 get_rect_min_size() const { return rect_min_size; }

    // Rect pivot offset (default (0, 0))
    void set_rect_pivot_offset(const Vector2& p_offset) { rect_pivot_offset = p_offset; }
    Vector2 get_rect_pivot_offset() const { return rect_pivot_offset; }

    // Rect position (default (0, 0))
    void set_rect_position(const Vector2& p_position) { rect_position = p_position; }
    Vector2 get_rect_position() const { return rect_position; }

    // Rect rotation (default 0.0)
    void set_rect_rotation(float p_rotation) { rect_rotation = p_rotation; }
    float get_rect_rotation() const { return rect_rotation; }

    // Rect scale (default (1, 1))
    void set_rect_scale(const Vector2& p_scale) { rect_scale = p_scale; }
    Vector2 get_rect_scale() const { return rect_scale; }

    // Rect size (default (0, 0))
    void set_rect_size(const Vector2& p_size) { rect_size = p_size; }
    Vector2 get_rect_size() const { return rect_size; }

    // Size flags horizontal (default 1)
    void set_size_flags_horizontal(int p_flags) { size_flags_horizontal = p_flags; }
    int get_size_flags_horizontal() const { return size_flags_horizontal; }

    // Size flags stretch ratio (default 1.0)
    void set_size_flags_stretch_ratio(float p_ratio) { size_flags_stretch_ratio = p_ratio; }
    float get_size_flags_stretch_ratio() const { return size_flags_stretch_ratio; }

    // Size flags vertical (default 1)
    void set_size_flags_vertical(int p_flags) { size_flags_vertical = p_flags; }
    int get_size_flags_vertical() const { return size_flags_vertical; }

    // Theme (default null)
    void set_theme(const Ref<Theme>& p_theme) { theme = p_theme; }
    Ref<Theme> get_theme() const { return theme; }

    // Theme type variation (default "")
    void set_theme_type_variation(const String& p_variation) { theme_type_variation = p_variation; }
    String get_theme_type_variation() const { return theme_type_variation; }

    // --- Size / rect behavior ---
    void set_position(const Vector2& p_position, bool p_keep_margins = false);
    Vector2 get_position() const { return rect_position; }
    void set_size(const Vector2& p_size, bool p_keep_margins = false);
    Vector2 get_size() const { return rect_size; }
    Rect2 get_rect() const { return Rect2(rect_position, rect_size); }
    Rect2 get_global_rect() const;
    void set_global_position(const Vector2& p_position, bool p_keep_margins = false);
    Vector2 get_begin() const { return rect_position; }
    Vector2 get_end() const { return rect_position + rect_size; }
    void set_begin(const Vector2& p_position);
    void set_end(const Vector2& p_position);
    Vector2 get_parent_area_size() const;
    Vector2 get_combined_minimum_size() const;
    Vector2 _get_minimum_size() const { return Vector2(0, 0); }
    bool has_point(const Vector2& p_point) const { return get_rect().has_point(p_point); }

    // Anchors / margins
    void set_anchor(Margin p_margin, float p_anchor, bool p_keep_margin = false, bool p_push_opposite_anchor = true);
    float get_anchor(Margin p_margin) const;
    void set_margin(Margin p_margin, float p_offset);
    float get_margin(Margin p_margin) const;
    void set_anchor_and_margin(Margin p_margin, float p_anchor, float p_offset, bool p_push_opposite_anchor = false);
    void set_anchors_preset(LayoutPreset p_preset, bool p_keep_margins = false);
    void set_margins_preset(LayoutPreset p_preset, LayoutPresetMode p_resize_mode = PRESET_MODE_MINSIZE, int p_margin = 0);
    void set_anchors_and_margins_preset(LayoutPreset p_preset, LayoutPresetMode p_resize_mode = PRESET_MODE_MINSIZE, int p_margin = 0);

    // Rotation
    void set_rotation(float p_radians) { rect_rotation = p_radians; }
    float get_rotation() const { return rect_rotation; }

    // --- Theme / overrides ---
    Color get_color(const String& p_name, const String& p_theme_type = "") const;
    int get_constant(const String& p_name, const String& p_theme_type = "") const;
    Ref<Font> get_font(const String& p_name, const String& p_theme_type = "") const;
    Ref<Texture> get_icon(const String& p_name, const String& p_theme_type = "") const;
    Ref<StyleBox> get_stylebox(const String& p_name, const String& p_theme_type = "") const;
    Ref<Font> get_theme_default_font() const;
    bool has_color(const String& p_name, const String& p_theme_type = "") const;
    bool has_constant(const String& p_name, const String& p_theme_type = "") const;
    bool has_font(const String& p_name, const String& p_theme_type = "") const;
    bool has_icon(const String& p_name, const String& p_theme_type = "") const;
    bool has_stylebox(const String& p_name, const String& p_theme_type = "") const;
    void add_color_override(const String& p_name, const Color& p_color);
    void remove_color_override(const String& p_name);
    void add_constant_override(const String& p_name, int p_constant);
    void remove_constant_override(const String& p_name);
    void add_font_override(const String& p_name, const Ref<Font>& p_font);
    void remove_font_override(const String& p_name);
    void add_icon_override(const String& p_name, const Ref<Texture>& p_texture);
    void remove_icon_override(const String& p_name);
    void add_shader_override(const String& p_name, const Ref<Shader>& p_shader);
    void remove_shader_override(const String& p_name);
    void add_stylebox_override(const String& p_name, const Ref<StyleBox>& p_stylebox);
    void remove_stylebox_override(const String& p_name);
    bool has_color_override(const String& p_name) const;
    bool has_constant_override(const String& p_name) const;
    bool has_font_override(const String& p_name) const;
    bool has_icon_override(const String& p_name) const;
    bool has_shader_override(const String& p_name) const;
    bool has_stylebox_override(const String& p_name) const;

    // --- Focus ---
    NodePath get_focus_neighbour(Margin p_margin) const;
    void set_focus_neighbour(Margin p_margin, const NodePath& p_neighbour);
    Control* get_focus_owner() const { return focus_owner; }
    bool has_focus() const { return focus_owner == this; }
    void grab_focus();
    void release_focus();
    void grab_click_focus();
    Control* find_next_valid_focus() const;
    Control* find_prev_valid_focus() const;

    // --- Parent ---
    Control* get_parent_control() const;

    // --- Input / drag ---
    virtual bool can_drop_data(const Vector2& p_position, const Variant& p_data);
    virtual void drop_data(const Vector2& p_position, const Variant& p_data);
    virtual Variant get_drag_data(const Vector2& p_position);
    void force_drag(const Variant& p_data, Control* p_preview);
    virtual void _gui_input(const InputEvent& p_event);
    virtual bool _clips_input();
    virtual Control* _make_custom_tooltip(const String& p_for_text);
    void set_drag_forwarding(Control* p_target);
    void set_drag_preview(Control* p_control);
    bool is_drag_successful() const;
    void minimum_size_changed();

    // --- Misc ---
    CursorShape get_cursor_shape(const Vector2& p_position = Vector2(0, 0)) const;
    String get_tooltip(const Vector2& p_at_position = Vector2(0, 0)) const;
    void show_modal(bool p_exclusive = false);
    void warp_mouse(const Vector2& p_to_position);
    void accept_event();

protected:
    // Anchors
    float anchor_left{0.0f}, anchor_top{0.0f}, anchor_right{0.0f}, anchor_bottom{0.0f};
    // Focus
    FocusMode focus_mode{FOCUS_NONE};
    NodePath focus_neighbour_left, focus_neighbour_top, focus_neighbour_right, focus_neighbour_bottom;
    NodePath focus_next, focus_previous;
    Control* focus_owner{nullptr};
    // Grow
    GrowDirection grow_horizontal{GROW_DIRECTION_END};
    GrowDirection grow_vertical{GROW_DIRECTION_END};
    // Hint
    String hint_tooltip;
    bool input_pass_on_modal_close_click{true};
    // Margins
    float margin_left{0.0f}, margin_top{0.0f}, margin_right{0.0f}, margin_bottom{0.0f};
    // Mouse
    CursorShape mouse_default_cursor_shape{CURSOR_ARROW};
    MouseFilter mouse_filter{MOUSE_FILTER_STOP};
    // Rect
    bool rect_clip_content{false};
    Vector2 rect_global_position;
    Vector2 rect_min_size;
    Vector2 rect_pivot_offset;
    Vector2 rect_position;
    float rect_rotation{0.0f};
    Vector2 rect_scale{Vector2(1, 1)};
    Vector2 rect_size;
    int size_flags_horizontal{1};
    float size_flags_stretch_ratio{1.0f};
    int size_flags_vertical{1};
    // Theme
    Ref<Theme> theme;
    String theme_type_variation;
    // Overrides
    std::map<String, Color> color_overrides;
    std::map<String, int> constant_overrides;
    std::map<String, Ref<Font>> font_overrides;
    std::map<String, Ref<Texture>> icon_overrides;
    std::map<String, Ref<Shader>> shader_overrides;
    std::map<String, Ref<StyleBox>> stylebox_overrides;
    // Drag
    Control* drag_forwarding{nullptr};
    Control* drag_preview{nullptr};
};

} // namespace godot

#endif // GODOTPP_CONTROL_HPP
