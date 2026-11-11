#ifndef GODOTPP_OBJECT_HPP
#define GODOTPP_OBJECT_HPP

#include "godotpp/containers/string.hpp"
#include <atomic>
#include <cstdint>

namespace godot {

// Object - root class for all engine objects (Godot: core/object.h)
//
// Like in Godot 3.x, the reference-counting machinery lives on Object itself
// so that any object can be held by a Variant. Only instances of RefCounted
// subclasses are actually deleted when their refcount reaches zero; plain
// Objects (e.g. Nodes) have reference counting disabled and are owned by
// their parent / scene tree instead, which is what keeps queue_free() and
// tree teardown safe from double frees.
class Object {
public:
    // Class name for type identification (each derived class overrides)
    virtual String get_class_name() const { return "Object"; }

    // Instance ID (unique per object)
    static uint64_t get_next_instance_id() {
        static uint64_t next_id = 1;
        return next_id++;
    }

    uint64_t get_instance_id() const { return instance_id; }

    // Type checking against the class name
    bool is_class(const String& p_class) const;

    // Reference counting (enabled only for RefCounted and below)
    void ref();
    void unref();
    int get_reference_count() const {
        return _reference.load(::std::memory_order_relaxed);
    }

protected:
    Object() : instance_id(get_next_instance_id()) {}
    virtual ~Object() = default;

    // Prevent copying
    Object(const Object&) = delete;
    Object& operator=(const Object&) = delete;

    uint64_t instance_id;

    ::std::atomic<int> _reference{0};
    bool reference_counting_enabled{false};
};

} // namespace godot

#endif // GODOTPP_OBJECT_HPP
