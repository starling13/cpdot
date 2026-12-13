#include "godotpp/scene/canvas_item.hpp"
#include "godotpp/scene/mesh.hpp"
#include "godotpp/scene/multimesh.hpp"
#include "godotpp/scene/style_box.hpp"
#include "godotpp/scene/font.hpp"
#include "godotpp/scene/texture.hpp"

namespace godot {

// --- Draw methods (no-ops; API only, no rendering) ---

void CanvasItem::_draw() {}

void CanvasItem::draw_arc(const Vector2& p_center, float p_radius, float p_start_angle, float p_end_angle, int p_point_count, const Color& p_color, float p_width, bool p_antialiased) {
    (void)p_center; (void)p_radius; (void)p_start_angle; (void)p_end_angle; (void)p_point_count; (void)p_color; (void)p_width; (void)p_antialiased;
}

float CanvasItem::draw_char(const Ref<Font>& p_font, const Vector2& p_position, const String& p_char, const String& p_next, const Color& p_modulate) {
    (void)p_font; (void)p_position; (void)p_char; (void)p_next; (void)p_modulate;
    return 0.0f;
}

void CanvasItem::draw_circle(const Vector2& p_position, float p_radius, const Color& p_color) {
    (void)p_position; (void)p_radius; (void)p_color;
}

void CanvasItem::draw_colored_polygon(const PoolVector2Array& p_points, const Color& p_color, const PoolVector2Array& p_uvs, const Ref<Texture>& p_texture, const Ref<Texture>& p_normal_map, bool p_antialiased) {
    (void)p_points; (void)p_color; (void)p_uvs; (void)p_texture; (void)p_normal_map; (void)p_antialiased;
}

void CanvasItem::draw_line(const Vector2& p_from, const Vector2& p_to, const Color& p_color, float p_width, bool p_antialiased) {
    (void)p_from; (void)p_to; (void)p_color; (void)p_width; (void)p_antialiased;
}

void CanvasItem::draw_mesh(const Ref<Mesh>& p_mesh, const Ref<Texture>& p_texture, const Ref<Texture>& p_normal_map, const Transform2D& p_transform, const Color& p_modulate) {
    (void)p_mesh; (void)p_texture; (void)p_normal_map; (void)p_transform; (void)p_modulate;
}

void CanvasItem::draw_multiline(const PoolVector2Array& p_points, const Color& p_color, float p_width, bool p_antialiased) {
    (void)p_points; (void)p_color; (void)p_width; (void)p_antialiased;
}

void CanvasItem::draw_multiline_colors(const PoolVector2Array& p_points, const PoolColorArray& p_colors, float p_width, bool p_antialiased) {
    (void)p_points; (void)p_colors; (void)p_width; (void)p_antialiased;
}

void CanvasItem::draw_multimesh(const Ref<MultiMesh>& p_multimesh, const Ref<Texture>& p_texture, const Ref<Texture>& p_normal_map) {
    (void)p_multimesh; (void)p_texture; (void)p_normal_map;
}

void CanvasItem::draw_polygon(const PoolVector2Array& p_points, const PoolColorArray& p_colors, const PoolVector2Array& p_uvs, const Ref<Texture>& p_texture, const Ref<Texture>& p_normal_map, bool p_antialiased) {
    (void)p_points; (void)p_colors; (void)p_uvs; (void)p_texture; (void)p_normal_map; (void)p_antialiased;
}

void CanvasItem::draw_polyline(const PoolVector2Array& p_points, const Color& p_color, float p_width, bool p_antialiased) {
    (void)p_points; (void)p_color; (void)p_width; (void)p_antialiased;
}

void CanvasItem::draw_polyline_colors(const PoolVector2Array& p_points, const PoolColorArray& p_colors, float p_width, bool p_antialiased) {
    (void)p_points; (void)p_colors; (void)p_width; (void)p_antialiased;
}

void CanvasItem::draw_primitive(const PoolVector2Array& p_points, const PoolColorArray& p_colors, const PoolVector2Array& p_uvs, const Ref<Texture>& p_texture, float p_width, const Ref<Texture>& p_normal_map) {
    (void)p_points; (void)p_colors; (void)p_uvs; (void)p_texture; (void)p_width; (void)p_normal_map;
}

void CanvasItem::draw_rect(const Rect2& p_rect, const Color& p_color, bool p_filled, float p_width, bool p_antialiased) {
    (void)p_rect; (void)p_color; (void)p_filled; (void)p_width; (void)p_antialiased;
}

void CanvasItem::draw_set_transform(const Vector2& p_position, float p_rotation, const Vector2& p_scale) {
    (void)p_position; (void)p_rotation; (void)p_scale;
}

void CanvasItem::draw_set_transform_matrix(const Transform2D& p_xform) {
    (void)p_xform;
}

void CanvasItem::draw_string(const Ref<Font>& p_font, const Vector2& p_position, const String& p_text, const Color& p_modulate, int p_clip_w) {
    (void)p_font; (void)p_position; (void)p_text; (void)p_modulate; (void)p_clip_w;
}

void CanvasItem::draw_style_box(const StyleBox& p_stylebox, const Rect2& p_rect) {
    (void)p_stylebox; (void)p_rect;
}

void CanvasItem::draw_texture(const Ref<Texture>& p_texture, const Vector2& p_position, const Color& p_modulate, const Ref<Texture>& p_normal_map) {
    (void)p_texture; (void)p_position; (void)p_modulate; (void)p_normal_map;
}

void CanvasItem::draw_texture_rect(const Ref<Texture>& p_texture, const Rect2& p_rect, bool p_tile, const Color& p_modulate, bool p_transpose, const Ref<Texture>& p_normal_map) {
    (void)p_texture; (void)p_rect; (void)p_tile; (void)p_modulate; (void)p_transpose; (void)p_normal_map;
}

void CanvasItem::draw_texture_rect_region(const Ref<Texture>& p_texture, const Rect2& p_rect, const Rect2& p_src_rect, const Color& p_modulate, bool p_transpose, const Ref<Texture>& p_normal_map, bool p_clip_uv) {
    (void)p_texture; (void)p_rect; (void)p_src_rect; (void)p_modulate; (void)p_transpose; (void)p_normal_map; (void)p_clip_uv;
}

// --- Transform / canvas / world ---

void CanvasItem::force_update_transform() {}

RID CanvasItem::get_canvas() const { return RID(0); }
RID CanvasItem::get_canvas_item() const { return RID(0); }
Transform2D CanvasItem::get_canvas_transform() const { return canvas_transform; }
Vector2 CanvasItem::get_global_mouse_position() const { return Vector2(0, 0); }
Transform2D CanvasItem::get_global_transform() const { return global_transform; }
Transform2D CanvasItem::get_global_transform_with_canvas() const { return global_transform; }
Vector2 CanvasItem::get_local_mouse_position() const { return Vector2(0, 0); }
Transform2D CanvasItem::get_transform() const { return canvas_transform; }
Rect2 CanvasItem::get_viewport_rect() const { return Rect2(); }
Transform2D CanvasItem::get_viewport_transform() const { return Transform2D(); }
World2D* CanvasItem::get_world_2d() const { return nullptr; }

// --- Visibility / state ---

void CanvasItem::hide() { visible = false; }
bool CanvasItem::is_local_transform_notification_enabled() const { return notify_local_transform; }
bool CanvasItem::is_set_as_toplevel() const { return toplevel; }
bool CanvasItem::is_transform_notification_enabled() const { return notify_transform; }
bool CanvasItem::is_visible_in_tree() const { return is_inside_tree() && visible; }
Vector2 CanvasItem::make_canvas_position_local(const Vector2& p_screen_point) const { return p_screen_point; }
InputEvent CanvasItem::make_input_local(InputEvent p_event) const { return p_event; }
void CanvasItem::set_as_toplevel(bool p_enable) { toplevel = p_enable; }
void CanvasItem::set_notify_local_transform(bool p_enable) { notify_local_transform = p_enable; }
void CanvasItem::set_notify_transform(bool p_enable) { notify_transform = p_enable; }
void CanvasItem::show() { visible = true; }
void CanvasItem::update() {}

} // namespace godot
