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

    // View matrix - world coordinates in camera space.
    // The inverse is exact while the camera transform has no non-uniform scale.
    Transform3D get_view_transform() const;

    // Projection matrix for the current settings and viewport aspect (w/h)
    Matrix get_projection_matrix(float p_aspect) const;

protected:
    ProjectionType projection{PROJECTION_PERSPECTIVE};
    float fov{75.0f};        // Godot's default vertical FOV, degrees
    float near_clip{0.05f};  // Godot's default
    float far_clip{100.0f};  // Godot's default
    float ortho_size{2.0f};  // Godot's default ortho size
};

} // namespace godot

#endif // GODOTPP_CAMERA_HPP
