#ifndef GODOTPP_VARIANT_HPP
#define GODOTPP_VARIANT_HPP

#include "godotpp/core/error.hpp"
#include "godotpp/containers/string.hpp"
#include "godotpp/core/math.hpp"
#include <memory>
#include <functional>
#include <typeinfo>

namespace godot {

// Variant type enum
enum VariantType {
    VARIANT_NIL = 0,
    VARIANT_BOOL,
    VARIANT_INT,
    VARIANT_FLOAT,
    VARIANT_STRING,
    VARIANT_VECTOR2,
    VARIANT_VECTOR3,
    VARIANT_QUATERNION,
    VARIANT_TRANSFORM3D,
    VARIANT_OBJECT,
    VARIANT_DICTIONARY,
    VARIANT_ARRAY,
    VARIANT_MAX
};

// Forward declaration
class Object;

// Variant class - can hold any type
class Variant {
public:
    Variant() : type(VARIANT_NIL), int_val(0) {}
    
    explicit Variant(bool p_val) : type(VARIANT_BOOL) { bool_val = p_val; }
    explicit Variant(int p_val) : type(VARIANT_INT), int_val(p_val) {}
    explicit Variant(float p_val) : type(VARIANT_FLOAT) { float_val = p_val; }
    explicit Variant(double p_val) : type(VARIANT_FLOAT) { float_val = static_cast<float>(p_val); }
    explicit Variant(const String& p_val) : type(VARIANT_STRING) { str_val = p_val; }
    explicit Variant(const char* p_val) : type(VARIANT_STRING) { str_val = p_val; }
    explicit Variant(const Vector2& p_val) : type(VARIANT_VECTOR2) { vec2_val = p_val; }
    explicit Variant(const Vector3& p_val) : type(VARIANT_VECTOR3) { vec3_val = p_val; }
    explicit Variant(const Quaternion& p_val) : type(VARIANT_QUATERNION) { quat_val = p_val; }
    explicit Variant(const Transform3D& p_val) : type(VARIANT_TRANSFORM3D) { xform_val = p_val; }
    explicit Variant(Object* p_obj);
    
    // Copy constructor
    Variant(const Variant& other);
    
    // Move constructor
    Variant(Variant&& other) noexcept;
    
    // Assignment
    Variant& operator=(const Variant& other);
    Variant& operator=(Variant&& other) noexcept;
    
    // Type assignment
    Variant& operator=(bool p_val) { type = VARIANT_BOOL; bool_val = p_val; return *this; }
    Variant& operator=(int p_val) { type = VARIANT_INT; int_val = p_val; return *this; }
    Variant& operator=(float p_val) { type = VARIANT_FLOAT; float_val = p_val; return *this; }
    Variant& operator=(double p_val) { type = VARIANT_FLOAT; float_val = static_cast<float>(p_val); return *this; }
    Variant& operator=(const String& p_val) { type = VARIANT_STRING; str_val = p_val; return *this; }
    Variant& operator=(const char* p_val) { type = VARIANT_STRING; str_val = p_val; return *this; }
    Variant& operator=(const Vector2& p_val) { type = VARIANT_VECTOR2; vec2_val = p_val; return *this; }
    Variant& operator=(const Vector3& p_val) { type = VARIANT_VECTOR3; vec3_val = p_val; return *this; }
    Variant& operator=(const Quaternion& p_val) { type = VARIANT_QUATERNION; quat_val = p_val; return *this; }
    Variant& operator=(const Transform3D& p_val) { type = VARIANT_TRANSFORM3D; xform_val = p_val; return *this; }
    
    // Destructor
    ~Variant();
    
    // Type info
    VariantType get_type() const { return type; }
    bool is_nil() const { return type == VARIANT_NIL; }
    bool is_valid() const { return type != VARIANT_NIL || bool_val == false; }
    
    // Type checks
    bool is_bool() const { return type == VARIANT_BOOL; }
    bool is_int() const { return type == VARIANT_INT; }
    bool is_float() const { return type == VARIANT_FLOAT; }
    bool is_string() const { return type == VARIANT_STRING; }
    bool is_vector2() const { return type == VARIANT_VECTOR2; }
    bool is_vector3() const { return type == VARIANT_VECTOR3; }
    bool is_quaternion() const { return type == VARIANT_QUATERNION; }
    bool is_transform3d() const { return type == VARIANT_TRANSFORM3D; }
    bool is_object() const { return type == VARIANT_OBJECT; }
    
    // Conversion operators (C++ style - no return type)
    operator bool() const {
        if (type == VARIANT_BOOL) return bool_val;
        if (type == VARIANT_INT) return int_val != 0;
        if (type == VARIANT_FLOAT) return float_val != 0;
        return false;
    }
    
    // Explicit getters (avoid conversion operator issues)
    int to_int() const {
        if (type == VARIANT_INT) return int_val;
        if (type == VARIANT_FLOAT) return static_cast<int>(float_val);
        if (type == VARIANT_BOOL) return bool_val ? 1 : 0;
        return 0;
    }
    
    float to_float() const {
        if (type == VARIANT_FLOAT) return float_val;
        if (type == VARIANT_INT) return static_cast<float>(int_val);
        if (type == VARIANT_BOOL) return bool_val ? 1.0f : 0.0f;
        return 0;
    }
    
    const String& to_string() const {
        if (type == VARIANT_STRING) return str_val;
        return String::empty();
    }
    
    // Explicit getters
    bool as_bool() const { return type == VARIANT_BOOL ? bool_val : false; }
    int as_int() const { return type == VARIANT_INT ? int_val : 0; }
    float as_float() const { return type == VARIANT_FLOAT ? float_val : 0; }
    const String& as_string() const { return type == VARIANT_STRING ? str_val : String::empty(); }
    Vector2 as_vector2() const { return type == VARIANT_VECTOR2 ? vec2_val : Vector2(); }
    Vector3 as_vector3() const { return type == VARIANT_VECTOR3 ? vec3_val : Vector3(); }
    Quaternion as_quaternion() const { return type == VARIANT_QUATERNION ? quat_val : Quaternion(); }
    Transform3D as_transform3d() const { return type == VARIANT_TRANSFORM3D ? xform_val : Transform3D(); }
    Object* as_object() const { return type == VARIANT_OBJECT ? obj_val : nullptr; }
    
    // Comparison
    bool operator==(const Variant& other) const;
    bool operator!=(const Variant& other) const { return !(*this == other); }
    bool operator<(const Variant& other) const;
    
    // String representation
    String string() const;
    
    // Hash
    size_t hash() const;
    
private:
    VariantType type;

    union {
        bool bool_val;
        int int_val;
        float float_val;
        Vector2 vec2_val;
        Vector3 vec3_val;
        Quaternion quat_val;
        Transform3D xform_val;
        Object* obj_val;
    };

    // Kept outside the union: String is non-trivially destructible, so as a
    // union member it would be left uninitialized whenever the variant holds a
    // different type (assigning to it would be undefined behavior). As a normal
    // member it is always constructed and destroyed.
    String str_val;
};

} // namespace godot

// Hash support - must be outside godot namespace to specialize std::hash
namespace std {
template <>
struct hash<godot::Variant> {
    size_t operator()(const godot::Variant& v) const {
        return v.hash();
    }
};
}

#endif // GODOTPP_VARIANT_HPP
