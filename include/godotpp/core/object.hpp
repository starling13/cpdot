#ifndef GODOTPP_OBJECT_HPP
#define GODOTPP_OBJECT_HPP

#include "godotpp/core/refcounted.hpp"
#include "godotpp/containers/string.hpp"

namespace godot {

// Forward declaration
class Object;

// Object base class - all scene objects inherit from this
class Object : public RefCounted {
public:
    // Class name for type identification
    virtual String get_class_name() const = 0;
    
    // Instance ID (unique per object)
    static uint64_t get_next_instance_id() {
        static uint64_t next_id = 1;
        return next_id++;
    }
    
    uint64_t get_instance_id() const { return instance_id; }
    
    // Type checking
    bool is_class(const String& p_class) const;
    
protected:
    Object() : instance_id(get_next_instance_id()) {}
    virtual ~Object() = default;
    
    // Prevent copying
    Object(const Object&) = delete;
    Object& operator=(const Object&) = delete;
    
    uint64_t instance_id;
};

} // namespace godot

#endif // GODOTPP_OBJECT_HPP
