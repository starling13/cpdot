#include "godotpp/scene/spatial.hpp"
#include <iostream>

namespace godot {

Spatial::Spatial() : transform(Transform3D::identity()) {
    global_transform = Transform3D::identity();
}

Transform3D Spatial::get_transform() const {
    return transform;
}

Vector3 Spatial::get_position() const {
    return transform.origin;
}

void Spatial::set_transform(const Transform3D& p_transform) {
    _set_transform_no_signal(p_transform);
    _update_global_transform();
    if (notify_local_transform) {
        // In a full implementation, emit signal here
    }
}

void Spatial::set_position(const Vector3& p_position) {
    transform.origin = p_position;
    _update_global_transform();
}

void Spatial::set_rotation(const Vector3& p_rotation) {
    transform.basis = Basis::from_euler(p_rotation);
    _update_global_transform();
}

Vector3 Spatial::get_rotation() const {
    return transform.get_euler();
}

void Spatial::set_rotation_degrees(const Vector3& p_rotation_degrees) {
    set_rotation(p_rotation_degrees * DEG_TO_RAD);
}

Vector3 Spatial::get_rotation_degrees() const {
    return get_rotation() * RAD_TO_DEG;
}

void Spatial::set_scale(const Vector3& p_scale) {
    Basis rotated = transform.basis.get_rotation_scaled();
    transform.basis = rotated.scaled(p_scale);
    _update_global_transform();
}

Vector3 Spatial::get_scale() const {
    return transform.basis.get_scale();
}

void Spatial::set_global_transform(const Transform3D& p_transform) {
    if (toplevel) {
        _set_transform_no_signal(p_transform);
    } else {
        Spatial* parent_spatial = get_parent_spatial();
        if (parent_spatial) {
            _set_transform_no_signal(parent_spatial->global_transform.affined_inverted() * p_transform);
        } else {
            _set_transform_no_signal(p_transform);
        }
    }
    global_transform = p_transform;
    global_transform_dirty = false;
    _propagate_transform();
}

Transform3D Spatial::get_global_transform() const {
    if (global_transform_dirty) {
        // Calculate from parent
        Spatial* parent_spatial = get_parent_spatial();
        if (parent_spatial) {
            // Parent's global transform multiplied by local transform
            Transform3D parent_gt = parent_spatial->get_global_transform();
            Transform3D result;
            result.basis = parent_gt.basis * transform.basis;
            result.origin = parent_gt.basis * transform.origin + parent_gt.origin;
            return result;
        } else {
            return transform;
        }
    }
    return global_transform;
}

Vector3 Spatial::get_global_position() const {
    Transform3D gt = get_global_transform();
    return gt.origin;
}

Vector3 Spatial::get_global_rotation() const {
    return get_global_transform().get_euler();
}

void Spatial::translate(const Vector3& p_offset) {
    transform.origin += p_offset;
    _update_global_transform();
}

void Spatial::global_translate(const Vector3& p_offset) {
    if (toplevel) {
        transform.origin += p_offset;
    } else {
        Spatial* parent_spatial = get_parent_spatial();
        if (parent_spatial) {
            transform.origin += parent_spatial->global_transform.basis.inverted() * p_offset;
        } else {
            transform.origin += p_offset;
        }
    }
    _update_global_transform();
}

void Spatial::rotate(const Vector3& p_axis, float p_angle) {
    transform.basis = transform.basis.rotated(p_axis, p_angle);
    _update_global_transform();
}

void Spatial::global_rotate(const Vector3& p_axis, float p_angle) {
    if (toplevel) {
        transform.basis = transform.basis.rotated(p_axis, p_angle);
    } else {
        Spatial* parent_spatial = get_parent_spatial();
        if (parent_spatial) {
            Transform3D gt = get_global_transform();
            gt.basis = gt.basis.rotated(p_axis, p_angle);
            set_global_transform(gt);
        } else {
            transform.basis = transform.basis.rotated(p_axis, p_angle);
        }
    }
    _update_global_transform();
}

void Spatial::rotate_x(float p_angle) {
    rotate(Vector3::AXIS_X, p_angle);
}

void Spatial::rotate_y(float p_angle) {
    rotate(Vector3::AXIS_Y, p_angle);
}

void Spatial::rotate_z(float p_angle) {
    rotate(Vector3::AXIS_Z, p_angle);
}

void Spatial::rotate_object_local(const Vector3& p_axis, float p_angle) {
    transform.basis = transform.basis.rotated(p_axis, p_angle);
    _update_global_transform();
}

void Spatial::scale_object_local(const Vector3& p_scale) {
    transform.basis = transform.basis.scaled(p_scale);
    _update_global_transform();
}

void Spatial::look_at(const Vector3& p_target, const Vector3& p_up) {
    // Godot convention: the node's -Z axis points at the target (global space).
    Transform3D gt = get_global_transform();
    Vector3 f = (p_target - gt.origin).normalized();
    if (f.length_squared() < CMP_EPSILON_SQ) return; // target coincides with position
    Vector3 z = -f;
    Vector3 x = p_up.cross(z);
    if (x.length_squared() < CMP_EPSILON_SQ) {
        // forward parallel to up: any perpendicular axis works as right
        x = (std::abs(p_up.y) > 0.99f) ? Vector3(1, 0, 0) : p_up.cross(Vector3(0, 1, 0));
    }
    x = x.normalized();
    Vector3 y = z.cross(x);
    set_global_transform(Transform3D(Basis(x, y, z), gt.origin));
}

void Spatial::look_at_from_position(const Vector3& p_position, const Vector3& p_target, const Vector3& p_up) {
    set_position(p_position);
    look_at(p_target, p_up);
}

void Spatial::set_visible(bool p_visible) {
    visible = p_visible;
}

void Spatial::show() {
    visible = true;
}

void Spatial::hide() {
    visible = false;
}

bool Spatial::is_visible_in_tree() const {
    if (!visible) return false;
    if (!inside_tree) return false;
    
    const Node* parent = get_parent();
    while (parent) {
        const Spatial* spatial_parent = dynamic_cast<const Spatial*>(parent);
        if (spatial_parent && !spatial_parent->visible) {
            return false;
        }
        parent = parent->get_parent();
    }
    return true;
}

void Spatial::set_as_toplevel(bool p_enable) {
    toplevel = p_enable;
    if (toplevel) {
        _update_global_transform();
    }
}

void Spatial::set_notify_transform(bool p_enable) {
    notify_transform = p_enable;
}

void Spatial::set_notify_local_transform(bool p_enable) {
    notify_local_transform = p_enable;
}

void Spatial::set_lod_range(float p_range) {
    lod_range = p_range;
}

void Spatial::set_merging_mode(MergingMode p_mode) {
    merging_mode = p_mode;
}

Spatial* Spatial::get_parent_spatial() const {
    Node* parent = get_parent();
    while (parent) {
        Spatial* spatial_parent = dynamic_cast<Spatial*>(parent);
        if (spatial_parent) {
            return spatial_parent;
        }
        parent = parent->get_parent();
    }
    return nullptr;
}

Vector3 Spatial::to_global(const Vector3& p_local_point) const {
    return get_global_transform() * p_local_point;
}

Vector3 Spatial::to_local(const Vector3& p_global_point) const {
    return get_global_transform().affined_inverted() * p_global_point;
}

void Spatial::set_identity() {
    transform = Transform3D::identity();
    _update_global_transform();
}

void Spatial::_update_global_transform() {
    if (toplevel) {
        global_transform = transform;
    } else {
        Spatial* parent_spatial = get_parent_spatial();
        if (parent_spatial) {
            global_transform = parent_spatial->get_global_transform() * transform;
        } else {
            global_transform = transform;
        }
    }
    global_transform_dirty = false;
    _propagate_transform();
}

void Spatial::_propagate_transform() {
    for (auto& child : children) {
        Spatial* spatial_child = dynamic_cast<Spatial*>(child);
        if (spatial_child) {
            spatial_child->global_transform_dirty = true;
        }
    }
}

void Spatial::_set_transform_no_signal(const Transform3D& p_transform) {
    transform = p_transform;
}

} // namespace godot
