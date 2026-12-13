#include "godotpp/scene/control.hpp"
#include "godotpp/scene/node.hpp"
#include "godotpp/containers/variant.hpp"

namespace godot {

// --- Size / rect behavior ---

void Control::set_position(const Vector2& p_position, bool p_keep_margins) {
    (void)p_keep_margins; // Layout (margin preservation) is not implemented (API only).
    rect_position = p_position;
}

void Control::set_size(const Vector2& p_size, bool p_keep_margins) {
    (void)p_keep_margins; // Layout (margin preservation) is not implemented (API only).
    rect_size = p_size;
}

Rect2 Control::get_global_rect() const {
    // Global rect = local rect transformed by the global transform. API only:
    // return the local rect (no transform applied).
    return Rect2(rect_position, rect_size);
}

void Control::set_global_position(const Vector2& p_position, bool p_keep_margins) {
    (void)p_keep_margins; // Layout (margin preservation) is not implemented (API only).
    rect_global_position = p_position;
}

void Control::set_begin(const Vector2& p_position) {
    rect_position = p_position;
}

void Control::set_end(const Vector2& p_position) {
    rect_size = p_position - rect_position;
}

Vector2 Control::get_parent_area_size() const {
    Control* parent = get_parent_control();
    if (parent) return parent->get_size();
    return Vector2(0, 0);
}

Vector2 Control::get_combined_minimum_size() const {
    // API only: no children are tracked, so the combined minimum size is the
    // control's own minimum size.
    return _get_minimum_size();
}

// --- Anchors / margins ---

void Control::set_anchor(Margin p_margin, float p_anchor, bool p_keep_margin, bool p_push_opposite_anchor) {
    (void)p_keep_margin; (void)p_push_opposite_anchor; // Layout not implemented (API only).
    switch (p_margin) {
        case MARGIN_LEFT: anchor_left = p_anchor; break;
        case MARGIN_TOP: anchor_top = p_anchor; break;
        case MARGIN_RIGHT: anchor_right = p_anchor; break;
        case MARGIN_BOTTOM: anchor_bottom = p_anchor; break;
    }
}

float Control::get_anchor(Margin p_margin) const {
    switch (p_margin) {
        case MARGIN_LEFT: return anchor_left;
        case MARGIN_TOP: return anchor_top;
        case MARGIN_RIGHT: return anchor_right;
        case MARGIN_BOTTOM: return anchor_bottom;
    }
    return 0.0f;
}

void Control::set_margin(Margin p_margin, float p_offset) {
    switch (p_margin) {
        case MARGIN_LEFT: margin_left = p_offset; break;
        case MARGIN_TOP: margin_top = p_offset; break;
        case MARGIN_RIGHT: margin_right = p_offset; break;
        case MARGIN_BOTTOM: margin_bottom = p_offset; break;
    }
}

float Control::get_margin(Margin p_margin) const {
    switch (p_margin) {
        case MARGIN_LEFT: return margin_left;
        case MARGIN_TOP: return margin_top;
        case MARGIN_RIGHT: return margin_right;
        case MARGIN_BOTTOM: return margin_bottom;
    }
    return 0.0f;
}

void Control::set_anchor_and_margin(Margin p_margin, float p_anchor, float p_offset, bool p_push_opposite_anchor) {
    (void)p_push_opposite_anchor; // Layout not implemented (API only).
    set_anchor(p_margin, p_anchor, false, false);
    set_margin(p_margin, p_offset);
}

void Control::set_anchors_preset(LayoutPreset p_preset, bool p_keep_margins) {
    (void)p_keep_margins; // Layout not implemented (API only).
    float left = 0.0f, top = 0.0f, right = 0.0f, bottom = 0.0f;
    switch (p_preset) {
        case PRESET_TOP_LEFT:
            left = 0.0f; top = 0.0f; right = 0.0f; bottom = 0.0f; break;
        case PRESET_TOP_RIGHT:
            left = 1.0f; top = 0.0f; right = 1.0f; bottom = 0.0f; break;
        case PRESET_BOTTOM_LEFT:
            left = 0.0f; top = 1.0f; right = 0.0f; bottom = 1.0f; break;
        case PRESET_BOTTOM_RIGHT:
            left = 1.0f; top = 1.0f; right = 1.0f; bottom = 1.0f; break;
        case PRESET_CENTER_LEFT:
            left = 0.0f; top = 0.0f; right = 0.0f; bottom = 1.0f; break;
        case PRESET_CENTER_TOP:
            left = 0.0f; top = 0.0f; right = 1.0f; bottom = 0.0f; break;
        case PRESET_CENTER_RIGHT:
            left = 1.0f; top = 0.0f; right = 1.0f; bottom = 0.0f; break;
        case PRESET_CENTER_BOTTOM:
            left = 0.0f; top = 1.0f; right = 1.0f; bottom = 1.0f; break;
        case PRESET_CENTER:
            left = 0.0f; top = 0.0f; right = 1.0f; bottom = 1.0f; break;
        case PRESET_LEFT_WIDE:
        case PRESET_TOP_WIDE:
        case PRESET_RIGHT_WIDE:
        case PRESET_BOTTOM_WIDE:
        case PRESET_VCENTER_WIDE:
        case PRESET_HCENTER_WIDE:
        case PRESET_WIDE:
            left = 0.0f; top = 0.0f; right = 1.0f; bottom = 1.0f; break;
    }
    set_anchor(MARGIN_LEFT, left, false, false);
    set_anchor(MARGIN_TOP, top, false, false);
    set_anchor(MARGIN_RIGHT, right, false, false);
    set_anchor(MARGIN_BOTTOM, bottom, false, false);
}

void Control::set_margins_preset(LayoutPreset p_preset, LayoutPresetMode p_resize_mode, int p_margin) {
    (void)p_preset; (void)p_resize_mode; // Layout not implemented (API only).
    margin_left = (float)p_margin;
    margin_top = (float)p_margin;
    margin_right = (float)p_margin;
    margin_bottom = (float)p_margin;
}

void Control::set_anchors_and_margins_preset(LayoutPreset p_preset, LayoutPresetMode p_resize_mode, int p_margin) {
    (void)p_resize_mode; // Layout not implemented (API only).
    set_anchors_preset(p_preset, false);
    margin_left = (float)p_margin;
    margin_top = (float)p_margin;
    margin_right = (float)p_margin;
    margin_bottom = (float)p_margin;
}

// --- Theme / overrides ---

Color Control::get_color(const String& p_name, const String& p_theme_type) const {
    (void)p_theme_type;
    auto it = color_overrides.find(p_name);
    if (it != color_overrides.end()) return it->second;
    return Color(1.0f, 1.0f, 1.0f, 1.0f); // default white
}

int Control::get_constant(const String& p_name, const String& p_theme_type) const {
    (void)p_theme_type;
    auto it = constant_overrides.find(p_name);
    if (it != constant_overrides.end()) return it->second;
    return 0;
}

Ref<Font> Control::get_font(const String& p_name, const String& p_theme_type) const {
    (void)p_theme_type;
    auto it = font_overrides.find(p_name);
    if (it != font_overrides.end()) return it->second;
    return Ref<Font>();
}

Ref<Texture> Control::get_icon(const String& p_name, const String& p_theme_type) const {
    (void)p_theme_type;
    auto it = icon_overrides.find(p_name);
    if (it != icon_overrides.end()) return it->second;
    return Ref<Texture>();
}

Ref<StyleBox> Control::get_stylebox(const String& p_name, const String& p_theme_type) const {
    (void)p_theme_type;
    auto it = stylebox_overrides.find(p_name);
    if (it != stylebox_overrides.end()) return it->second;
    return Ref<StyleBox>();
}

Ref<Font> Control::get_theme_default_font() const {
    return Ref<Font>();
}

bool Control::has_color(const String& p_name, const String& p_theme_type) const {
    (void)p_theme_type;
    return color_overrides.find(p_name) != color_overrides.end();
}

bool Control::has_constant(const String& p_name, const String& p_theme_type) const {
    (void)p_theme_type;
    return constant_overrides.find(p_name) != constant_overrides.end();
}

bool Control::has_font(const String& p_name, const String& p_theme_type) const {
    (void)p_theme_type;
    return font_overrides.find(p_name) != font_overrides.end();
}

bool Control::has_icon(const String& p_name, const String& p_theme_type) const {
    (void)p_theme_type;
    return icon_overrides.find(p_name) != icon_overrides.end();
}

bool Control::has_stylebox(const String& p_name, const String& p_theme_type) const {
    (void)p_theme_type;
    return stylebox_overrides.find(p_name) != stylebox_overrides.end();
}

void Control::add_color_override(const String& p_name, const Color& p_color) { color_overrides[p_name] = p_color; }
void Control::remove_color_override(const String& p_name) { color_overrides.erase(p_name); }
void Control::add_constant_override(const String& p_name, int p_constant) { constant_overrides[p_name] = p_constant; }
void Control::remove_constant_override(const String& p_name) { constant_overrides.erase(p_name); }
void Control::add_font_override(const String& p_name, const Ref<Font>& p_font) { font_overrides[p_name] = p_font; }
void Control::remove_font_override(const String& p_name) { font_overrides.erase(p_name); }
void Control::add_icon_override(const String& p_name, const Ref<Texture>& p_texture) { icon_overrides[p_name] = p_texture; }
void Control::remove_icon_override(const String& p_name) { icon_overrides.erase(p_name); }
void Control::add_shader_override(const String& p_name, const Ref<Shader>& p_shader) { shader_overrides[p_name] = p_shader; }
void Control::remove_shader_override(const String& p_name) { shader_overrides.erase(p_name); }
void Control::add_stylebox_override(const String& p_name, const Ref<StyleBox>& p_stylebox) { stylebox_overrides[p_name] = p_stylebox; }
void Control::remove_stylebox_override(const String& p_name) { stylebox_overrides.erase(p_name); }

bool Control::has_color_override(const String& p_name) const { return color_overrides.find(p_name) != color_overrides.end(); }
bool Control::has_constant_override(const String& p_name) const { return constant_overrides.find(p_name) != constant_overrides.end(); }
bool Control::has_font_override(const String& p_name) const { return font_overrides.find(p_name) != font_overrides.end(); }
bool Control::has_icon_override(const String& p_name) const { return icon_overrides.find(p_name) != icon_overrides.end(); }
bool Control::has_shader_override(const String& p_name) const { return shader_overrides.find(p_name) != shader_overrides.end(); }
bool Control::has_stylebox_override(const String& p_name) const { return stylebox_overrides.find(p_name) != stylebox_overrides.end(); }

// --- Focus ---

NodePath Control::get_focus_neighbour(Margin p_margin) const {
    switch (p_margin) {
        case MARGIN_LEFT: return focus_neighbour_left;
        case MARGIN_TOP: return focus_neighbour_top;
        case MARGIN_RIGHT: return focus_neighbour_right;
        case MARGIN_BOTTOM: return focus_neighbour_bottom;
    }
    return NodePath();
}

void Control::set_focus_neighbour(Margin p_margin, const NodePath& p_neighbour) {
    switch (p_margin) {
        case MARGIN_LEFT: focus_neighbour_left = p_neighbour; break;
        case MARGIN_TOP: focus_neighbour_top = p_neighbour; break;
        case MARGIN_RIGHT: focus_neighbour_right = p_neighbour; break;
        case MARGIN_BOTTOM: focus_neighbour_bottom = p_neighbour; break;
    }
}

void Control::grab_focus() {
    if (focus_mode != FOCUS_NONE) focus_owner = this;
}

void Control::release_focus() {
    if (focus_owner == this) focus_owner = nullptr;
}

void Control::grab_click_focus() {
    focus_owner = this;
}

Control* Control::find_next_valid_focus() const {
    // API only: no focus traversal.
    return nullptr;
}

Control* Control::find_prev_valid_focus() const {
    // API only: no focus traversal.
    return nullptr;
}

// --- Parent ---

Control* Control::get_parent_control() const {
    Node* parent = get_parent();
    if (parent) return dynamic_cast<Control*>(parent);
    return nullptr;
}

// --- Input / drag ---

bool Control::can_drop_data(const Vector2& p_position, const Variant& p_data) {
    (void)p_position; (void)p_data;
    return false;
}

void Control::drop_data(const Vector2& p_position, const Variant& p_data) {
    (void)p_position; (void)p_data;
}

Variant Control::get_drag_data(const Vector2& p_position) {
    (void)p_position;
    return Variant();
}

void Control::force_drag(const Variant& p_data, Control* p_preview) {
    (void)p_data; (void)p_preview;
}

void Control::_gui_input(const InputEvent& p_event) {
    (void)p_event;
}

bool Control::_clips_input() {
    return false;
}

Control* Control::_make_custom_tooltip(const String& p_for_text) {
    (void)p_for_text;
    return nullptr;
}

void Control::set_drag_forwarding(Control* p_target) { drag_forwarding = p_target; }
void Control::set_drag_preview(Control* p_control) { drag_preview = p_control; }
bool Control::is_drag_successful() const { return false; }
void Control::minimum_size_changed() {}

// --- Misc ---

Control::CursorShape Control::get_cursor_shape(const Vector2& p_position) const {
    (void)p_position;
    return mouse_default_cursor_shape;
}

String Control::get_tooltip(const Vector2& p_at_position) const {
    (void)p_at_position;
    return hint_tooltip;
}

void Control::show_modal(bool p_exclusive) {
    (void)p_exclusive; // Modal handling not implemented (API only).
}

void Control::warp_mouse(const Vector2& p_to_position) {
    (void)p_to_position; // Mouse warping not implemented (API only).
}

void Control::accept_event() {}

} // namespace godot
