#ifndef GODOTPP_CAMERA_HPP
#define GODOTPP_CAMERA_HPP

#include "godotpp/scene/spatial.hpp"
#include "godotpp/core/math.hpp"

namespace godot {

// Camera - defines the viewpoint used by a Viewport (Godot: scene/3d/camera.h)
class Camera : public Spatial {
public:
    enum ProjectionType {
        PROJECTION_PERSPECTIVE = 0,
        PROJECTION_ORTHOGONAL = 1
    };

    Camera();
    ~Camera() override = default;

    String get_class_name() const override { return "Camera"; }

    // Projection mode
    void set_projection(ProjectionType p_type);
    ProjectionType get_projection() const { return projection; }

    // Vertical field of view in degrees (perspective mode, Godot's 'fov')
    void set_fov(float p_fov_degrees) { fov = p_fov_degrees; }
    float get_fov() const { return fov; }

    // Near/far clipping planes (Godot's 'near' / 'far')
    void set_near(float p_near) { near_clip = p_near; }
    float get_near() const { return near_clip; }
    void set_far(float p_far) { far_clip = p_far; }
    float get_far() const { return far_clip; }

    // Vertical extent of the visible area (ortho mode, Godot's 'size')
    void set_size(float p_size) { ortho_size = p_size; }
    float get_size() const { return ortho_size; }

    // Whether the camera affects the LOD of its children (Godot's 'affect_lod')
    void set_affect_lod(bool p_enabled) { affect_lod = p_enabled; }
    bool is_affect_lod() const { return affect_lod; }

    // Collision mask the camera uses for picking (Godot's 'cull_mask')
    void set_cull_mask(int p_mask) { cull_mask = p_mask; }
    int get_cull_mask() const { return cull_mask; }

    // Whether this camera is the current one for its viewport (Godot's 'current')
    void set_current(bool p_current) { current = p_current; }
    bool is_current() const { return current; }

    // Doppler tracking mode (Godot's 'doppler_tracking'); 0 = disabled
    void set_doppler_tracking(int p_mode) { doppler_tracking = p_mode; }
    int get_doppler_tracking() const { return doppler_tracking; }

    // Frustum offset in NDC (Godot's 'frustum_offset')
    void set_frustum_offset(const Vector2& p_offset) { frustum_offset = p_offset; }
    Vector2 get_frustum_offset() const { return frustum_offset; }

    // Horizontal offset of the view (Godot's 'h_offset')
    void set_h_offset(float p_offset) { h_offset = p_offset; }
    float get_h_offset() const { return h_offset; }

    // Vertical offset of the view (Godot's 'v_offset')
    void set_v_offset(float p_offset) { v_offset = p_offset; }
    float get_v_offset() const { return v_offset; }

    // Keep aspect ratio when the viewport is resized (Godot's 'keep_aspect'); 1 = yes
    void set_keep_aspect(int p_mode) { keep_aspect = p_mode; }
    int get_keep_aspect() const { return keep_aspect; }

    // View matrix - world coordinates in camera space.
    // The inverse is exact while the camera transform has no non-uniform scale.
    Transform3D get_view_transform() const;

    // Projection matrix for the current settings and viewport aspect (w/h)
    Matrix get_projection_matrix(float p_aspect) const;

protected:
    ProjectionType projection{PROJECTION_PERSPECTIVE};
    float fov{70.0f};        // Godot's default vertical FOV, degrees
    float near_clip{0.05f};  // Godot's default
    float far_clip{100.0f};  // Godot's default
    float ortho_size{1.0f};  // Godot's default ortho size

    // Additional Godot 3.6 properties (stored; the renderer uses the core
    // projection parameters above).
    bool affect_lod{true};
    int cull_mask{1048575};
    bool current{false};
    int doppler_tracking{0};
    Vector2 frustum_offset{Vector2(0.0f, 0.0f)};
    float h_offset{0.0f};
    float v_offset{0.0f};
    int keep_aspect{1};
};

} // namespace godot

#endif // GODOTPP_CAMERA_HPP
