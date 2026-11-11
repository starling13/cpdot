#include "godotpp/scene/camera.hpp"

namespace godot {

Camera::Camera() {
}

void Camera::set_projection(ProjectionType p_type) {
    projection = p_type;
}

Transform3D Camera::get_view_transform() const {
    // Inverse of the camera's global transform (world -> camera space).
    // Exact for rotation/translation-only cameras, which is the normal case.
    return get_global_transform().affined_inverted();
}

Matrix Camera::get_projection_matrix(float p_aspect) const {
    if (projection == PROJECTION_ORTHOGONAL) {
        return Matrix::ortho(ortho_size, p_aspect, near_clip, far_clip);
    }
    return Matrix::perspective(fov * DEG_TO_RAD, p_aspect, near_clip, far_clip);
}

} // namespace godot
