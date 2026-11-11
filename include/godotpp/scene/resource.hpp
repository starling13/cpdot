#ifndef GODOTPP_RESOURCE_HPP
#define GODOTPP_RESOURCE_HPP

#include "godotpp/core/refcounted.hpp"

namespace godot {

// Resource - base class for all resources (Godot: core/io + scene/resources)
// Reference-counted data objects that can be shared between nodes.
class Resource : public RefCounted {
public:
    String get_class_name() const override { return "Resource"; }

    // Human-readable name of the resource (Godot's 'resource_name')
    void set_resource_name(const String& p_name) { resource_name = p_name; }
    String get_resource_name() const { return resource_name; }

protected:
    Resource() = default;
    ~Resource() override = default;

private:
    String resource_name;
};

} // namespace godot

#endif // GODOTPP_RESOURCE_HPP
