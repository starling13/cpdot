#ifndef GODOTPP_SPATIAL_HPP
#define GODOTPP_SPATIAL_HPP

#include "godotpp/scene/node.hpp"
#include "godotpp/core/math.hpp"

namespace godot {

// Spatial - base class for all 3D nodes
class Spatial : public Node {
    friend class Node; // Allow Node to access protected members for transform propagation
public:
    // Merging mode
    enum MergingMode {
        MERGE_DISABLED = 0,
        MERGE_ENABLED = 1,
        MERGE_ALWAYS = 2
    };

    // Constructors
    Spatial();
    virtual ~Spatial() = default;

    // Get class name
    String get_class_name() const override { return "Spatial"; }

    // Transform (local)
    void set_transform(const Transform3D& p_transform);
    Transform3D get_transform() const;
    
    // Position
    void set_position(const Vector3& p_position);
    Vector3 get_position() const;
    
    // Rotation (Euler angles in radians)
    void set_rotation(const Vector3& p_rotation);
    Vector3 get_rotation() const;
    
    // Rotation in degrees
    void set_rotation_degrees(const Vector3& p_rotation_degrees);
    Vector3 get_rotation_degrees() const;
    
    // Scale
    void set_scale(const Vector3& p_scale);
    Vector3 get_scale() const;

    // Global transform
    void set_global_transform(const Transform3D& p_transform);
    Transform3D get_global_transform() const;
    
    // Global position
    Vector3 get_global_position() const;
    
    // Global rotation
    Vector3 get_global_rotation() const;

    // Transform manipulation
    void translate(const Vector3& p_offset);
    void global_translate(const Vector3& p_offset);
    
    void rotate(const Vector3& p_axis, float p_angle);
    void global_rotate(const Vector3& p_axis, float p_angle);
    
    void rotate_x(float p_angle);
    void rotate_y(float p_angle);
    void rotate_z(float p_angle);
    
    void rotate_object_local(const Vector3& p_axis, float p_angle);
    
    void scale_object_local(const Vector3& p_scale);
    
    void look_at(const Vector3& p_target, const Vector3& p_up = Vector3::AXIS_Y);
    void look_at_from_position(const Vector3& p_position, const Vector3& p_target, const Vector3& p_up = Vector3::AXIS_Y);

    // Visibility
    void set_visible(bool p_visible);
    bool is_visible() const { return visible; }
    
    void show();
    void hide();
    
    bool is_visible_in_tree() const;

    // Top-level mode (transform in global coordinates)
    void set_as_toplevel(bool p_enable);
    bool is_set_as_toplevel() const { return toplevel; }

    // Transform notification
    void set_notify_transform(bool p_enable);
    bool is_transform_notification_enabled() const { return notify_transform; }
    
    void set_notify_local_transform(bool p_enable);
    bool is_local_transform_notification_enabled() const { return notify_local_transform; }

    // LOD
    void set_lod_range(float p_range);
    float get_lod_range() const { return lod_range; }

    // Merging mode
    void set_merging_mode(MergingMode p_mode);
    MergingMode get_merging_mode() const { return merging_mode; }

    // Spatial-specific methods
    Spatial* get_parent_spatial() const;
    
    // Convert between local and global coordinates
    Vector3 to_global(const Vector3& p_local_point) const;
    Vector3 to_local(const Vector3& p_global_point) const;

    // Reset transform
    void set_identity();

protected:
    Transform3D transform;
    bool visible{true};
    bool toplevel{false};
    bool notify_transform{false};
    bool notify_local_transform{false};
    float lod_range{10.0f};
    MergingMode merging_mode{MERGE_DISABLED};
    
    // Cached global transform
    Transform3D global_transform;
    bool global_transform_dirty{true};

private:
    void _update_global_transform();
    void _propagate_transform();
    void _set_transform_no_signal(const Transform3D& p_transform);
};

} // namespace godot

#endif // GODOTPP_SPATIAL_HPP
