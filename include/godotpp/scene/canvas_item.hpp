#ifndef GODOTPP_CANVAS_ITEM_HPP
#define GODOTPP_CANVAS_ITEM_HPP

#include "godotpp/scene/node.hpp"
#include "godotpp/core/math.hpp"
#include "godotpp/core/refcounted.hpp"
#include "godotpp/scene/material.hpp"
#include "godotpp/core/input_event.hpp"
#include "godotpp/core/rid.hpp"
#include <vector>

namespace godot {

// Forward declarations (only used by const reference in the draw_* API, so the
// full types are not required here; they are included in the .cpp).
class Mesh;
class MultiMesh;
class StyleBox;
class Font;
class Texture;
class World2D;

// Pool arrays (Godot's PoolVector2Array / PoolColorArray) - simplified as
// std::vector for this API-only port.
using PoolVector2Array = std::vector<Vector2>;
using PoolColorArray = std::vector<Color>;

// CanvasItem - base class for all canvas items (Godot 3.6: scene/canvas_item.h).
// A CanvasItem is a Node that can be drawn on the canvas. The draw_* methods
// are part of the API but are no-ops in this port (API only, no rendering).
class CanvasItem : public Node {
public:
    CanvasItem() = default;
    virtual ~CanvasItem() = default;

    String get_class_name() const override { return "CanvasItem"; }

    // --- Own properties (Godot 3.6) ---

    // visible (default true)
    void set_visible(bool p_visible) { visible = p_visible; }
    bool is_visible() const { return visible; }

    // light_mask (default 1)
    void set_light_mask(int p_light_mask) { light_mask = p_light_mask; }
    int get_light_mask() const { return light_mask; }

    // material (default null)
    void set_material(const Ref<Material>& p_material) { material = p_material; }
    Ref<Material> get_material() const { return material; }

    // modulate (default white)
    void set_modulate(const Color& p_modulate) { modulate = p_modulate; }
    Color get_modulate() const { return modulate; }

    // self_modulate (default white)
    void set_self_modulate(const Color& p_self_modulate) { self_modulate = p_self_modulate; }
    Color get_self_modulate() const { return self_modulate; }

    // show_behind_parent (default false)
    void set_show_behind_parent(bool p_show_behind_parent) { show_behind_parent = p_show_behind_parent; }
    bool is_show_behind_parent() const { return show_behind_parent; }

    // show_on_top (default false)
    void set_show_on_top(bool p_show_on_top) { show_on_top = p_show_on_top; }
    bool is_show_on_top() const { return show_on_top; }

    // use_parent_material (default false)
    void set_use_parent_material(bool p_use_parent_material) { use_parent_material = p_use_parent_material; }
    bool is_use_parent_material() const { return use_parent_material; }

    // --- Draw methods (no-ops, API only) ---
    virtual void _draw();
    void draw_arc(const Vector2& p_center, float p_radius, float p_start_angle, float p_end_angle, int p_point_count, const Color& p_color, float p_width = 1.0f, bool p_antialiased = false);
    float draw_char(const Ref<Font>& p_font, const Vector2& p_position, const String& p_char, const String& p_next, const Color& p_modulate = Color(1, 1, 1, 1));
    void draw_circle(const Vector2& p_position, float p_radius, const Color& p_color);
    void draw_colored_polygon(const PoolVector2Array& p_points, const Color& p_color, const PoolVector2Array& p_uvs = PoolVector2Array(), const Ref<Texture>& p_texture = Ref<Texture>(), const Ref<Texture>& p_normal_map = Ref<Texture>(), bool p_antialiased = false);
    void draw_line(const Vector2& p_from, const Vector2& p_to, const Color& p_color, float p_width = 1.0f, bool p_antialiased = false);
    void draw_mesh(const Ref<Mesh>& p_mesh, const Ref<Texture>& p_texture, const Ref<Texture>& p_normal_map = Ref<Texture>(), const Transform2D& p_transform = Transform2D(), const Color& p_modulate = Color(1, 1, 1, 1));
    void draw_multiline(const PoolVector2Array& p_points, const Color& p_color, float p_width = 1.0f, bool p_antialiased = false);
    void draw_multiline_colors(const PoolVector2Array& p_points, const PoolColorArray& p_colors, float p_width = 1.0f, bool p_antialiased = false);
    void draw_multimesh(const Ref<MultiMesh>& p_multimesh, const Ref<Texture>& p_texture, const Ref<Texture>& p_normal_map = Ref<Texture>());
    void draw_polygon(const PoolVector2Array& p_points, const PoolColorArray& p_colors, const PoolVector2Array& p_uvs = PoolVector2Array(), const Ref<Texture>& p_texture = Ref<Texture>(), const Ref<Texture>& p_normal_map = Ref<Texture>(), bool p_antialiased = false);
    void draw_polyline(const PoolVector2Array& p_points, const Color& p_color, float p_width = 1.0f, bool p_antialiased = false);
    void draw_polyline_colors(const PoolVector2Array& p_points, const PoolColorArray& p_colors, float p_width = 1.0f, bool p_antialiased = false);
    void draw_primitive(const PoolVector2Array& p_points, const PoolColorArray& p_colors, const PoolVector2Array& p_uvs, const Ref<Texture>& p_texture = Ref<Texture>(), float p_width = 1.0f, const Ref<Texture>& p_normal_map = Ref<Texture>());
    void draw_rect(const Rect2& p_rect, const Color& p_color, bool p_filled = true, float p_width = 1.0f, bool p_antialiased = false);
    void draw_set_transform(const Vector2& p_position, float p_rotation, const Vector2& p_scale);
    void draw_set_transform_matrix(const Transform2D& p_xform);
    void draw_string(const Ref<Font>& p_font, const Vector2& p_position, const String& p_text, const Color& p_modulate = Color(1, 1, 1, 1), int p_clip_w = -1);
    void draw_style_box(const StyleBox& p_stylebox, const Rect2& p_rect);
    void draw_texture(const Ref<Texture>& p_texture, const Vector2& p_position, const Color& p_modulate = Color(1, 1, 1, 1), const Ref<Texture>& p_normal_map = Ref<Texture>());
    void draw_texture_rect(const Ref<Texture>& p_texture, const Rect2& p_rect, bool p_tile, const Color& p_modulate = Color(1, 1, 1, 1), bool p_transpose = false, const Ref<Texture>& p_normal_map = Ref<Texture>());
    void draw_texture_rect_region(const Ref<Texture>& p_texture, const Rect2& p_rect, const Rect2& p_src_rect, const Color& p_modulate = Color(1, 1, 1, 1), bool p_transpose = false, const Ref<Texture>& p_normal_map = Ref<Texture>(), bool p_clip_uv = true);

    // --- Transform / canvas / world ---
    void force_update_transform();
    RID get_canvas() const;
    RID get_canvas_item() const;
    Transform2D get_canvas_transform() const;
    Vector2 get_global_mouse_position() const;
    Transform2D get_global_transform() const;
    Transform2D get_global_transform_with_canvas() const;
    Vector2 get_local_mouse_position() const;
    Transform2D get_transform() const;
    Rect2 get_viewport_rect() const;
    Transform2D get_viewport_transform() const;
    World2D* get_world_2d() const;

    // --- Visibility / state ---
    void hide();
    bool is_local_transform_notification_enabled() const;
    bool is_set_as_toplevel() const;
    bool is_transform_notification_enabled() const;
    bool is_visible_in_tree() const;
    Vector2 make_canvas_position_local(const Vector2& p_screen_point) const;
    InputEvent make_input_local(InputEvent p_event) const;
    void set_as_toplevel(bool p_enable);
    void set_notify_local_transform(bool p_enable);
    void set_notify_transform(bool p_enable);
    void show();
    void update();

protected:
    bool visible{true};
    int light_mask{1};
    Ref<Material> material;
    Color modulate{1.0f, 1.0f, 1.0f, 1.0f};
    Color self_modulate{1.0f, 1.0f, 1.0f, 1.0f};
    bool show_behind_parent{false};
    bool show_on_top{false};
    bool use_parent_material{false};

    // Transform / notification state (internal; not part of the public
    // property list).
    Transform2D canvas_transform;
    Transform2D global_transform;
    bool toplevel{false};
    bool notify_local_transform{false};
    bool notify_transform{false};
};

} // namespace godot

#endif // GODOTPP_CANVAS_ITEM_HPP
