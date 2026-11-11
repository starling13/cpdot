#ifndef GODOTPP_SHAPE_HPP
#define GODOTPP_SHAPE_HPP

#include "godotpp/core/math.hpp"
#include "godotpp/scene/resource.hpp"

namespace godot {

// Shape - base class for collision shapes (Godot 3.6: scene/resources/shape.h).
// Shapes are resources, so one shape can be shared by several RigidBody nodes.
class Shape : public Resource {
public:
    String get_class_name() const override { return "Shape"; }
};

// BoxShape - box collision shape (Godot 3.6: scene/resources/shapes/box_shape.h).
class BoxShape : public Shape {
public:
    // The box's half extents; the full width, height and depth of the shape is
    // twice the extents. Default Vector3(1, 1, 1) - a 2x2x2 box.
    void set_extents(const Vector3& p_extents) { extents = p_extents; }
    const Vector3& get_extents() const { return extents; }

    String get_class_name() const override { return "BoxShape"; }

private:
    Vector3 extents{1.0f, 1.0f, 1.0f};
};

// SphereShape - sphere collision shape (Godot 3.6: scene/resources/shapes/sphere_shape.h).
class SphereShape : public Shape {
public:
    // The sphere's radius; the shape's diameter is double the radius. Default 1.0.
    void set_radius(float p_radius) { radius = p_radius; }
    float get_radius() const { return radius; }

    String get_class_name() const override { return "SphereShape"; }

private:
    float radius{1.0f};
};

// CapsuleShape - capsule collision shape (Godot 3.6: scene/resources/shapes/capsule_shape.h).
class CapsuleShape : public Shape {
public:
    // The capsule's height - the length of its cylindrical middle section; the
    // total height is height + 2 * radius (same convention as CapsuleMesh's
    // mid_height). Default 1.0.
    void set_height(float p_height) { height = p_height; }
    float get_height() const { return height; }

    // The capsule's radius. Default 1.0.
    void set_radius(float p_radius) { radius = p_radius; }
    float get_radius() const { return radius; }

    String get_class_name() const override { return "CapsuleShape"; }

private:
    float height{1.0f};
    float radius{1.0f};
};

} // namespace godot

#endif // GODOTPP_SHAPE_HPP
