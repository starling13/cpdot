#include "godotpp/containers/variant.hpp"
#include "godotpp/core/object.hpp"

namespace godot {

Variant::Variant(Object* p_obj) : type(VARIANT_OBJECT) {
    obj_val = p_obj;
    if (p_obj) p_obj->ref();
}

Variant::Variant(const Variant& other) : type(other.type) {
    switch (type) {
        case VARIANT_BOOL:
            bool_val = other.bool_val;
            break;
        case VARIANT_INT:
            int_val = other.int_val;
            break;
        case VARIANT_FLOAT:
            float_val = other.float_val;
            break;
        case VARIANT_STRING:
            str_val = other.str_val;
            break;
        case VARIANT_VECTOR2:
            vec2_val = other.vec2_val;
            break;
        case VARIANT_VECTOR3:
            vec3_val = other.vec3_val;
            break;
        case VARIANT_QUATERNION:
            quat_val = other.quat_val;
            break;
        case VARIANT_TRANSFORM3D:
            xform_val = other.xform_val;
            break;
        case VARIANT_OBJECT:
            obj_val = other.obj_val;
            if (obj_val) obj_val->ref();
            break;
        default:
            break;
    }
}

Variant::Variant(Variant&& other) noexcept : type(other.type) {
    switch (type) {
        case VARIANT_BOOL:
            bool_val = other.bool_val;
            break;
        case VARIANT_INT:
            int_val = other.int_val;
            break;
        case VARIANT_FLOAT:
            float_val = other.float_val;
            break;
        case VARIANT_STRING:
            str_val = ::std::move(other.str_val);
            break;
        case VARIANT_VECTOR2:
            vec2_val = other.vec2_val;
            break;
        case VARIANT_VECTOR3:
            vec3_val = other.vec3_val;
            break;
        case VARIANT_QUATERNION:
            quat_val = other.quat_val;
            break;
        case VARIANT_TRANSFORM3D:
            xform_val = other.xform_val;
            break;
        case VARIANT_OBJECT:
            obj_val = other.obj_val;
            other.obj_val = nullptr;
            break;
        default:
            break;
    }
    other.type = VARIANT_NIL;
}

Variant& Variant::operator=(const Variant& other) {
    if (this == &other) return *this;
    
    // Unref current object if any
    if (type == VARIANT_OBJECT && obj_val) {
        obj_val->unref();
    }
    
    type = other.type;

    switch (type) {
        case VARIANT_BOOL:
            bool_val = other.bool_val;
            break;
        case VARIANT_INT:
            int_val = other.int_val;
            break;
        case VARIANT_FLOAT:
            float_val = other.float_val;
            break;
        case VARIANT_STRING:
            str_val = other.str_val;
            break;
        case VARIANT_VECTOR2:
            vec2_val = other.vec2_val;
            break;
        case VARIANT_VECTOR3:
            vec3_val = other.vec3_val;
            break;
        case VARIANT_QUATERNION:
            quat_val = other.quat_val;
            break;
        case VARIANT_TRANSFORM3D:
            xform_val = other.xform_val;
            break;
        case VARIANT_OBJECT:
            obj_val = other.obj_val;
            if (obj_val) obj_val->ref();
            break;
        default:
            break;
    }
    
    return *this;
}

Variant& Variant::operator=(Variant&& other) noexcept {
    if (this == &other) return *this;
    
    // Unref current object if any
    if (type == VARIANT_OBJECT && obj_val) {
        obj_val->unref();
    }
    
    type = other.type;

    switch (type) {
        case VARIANT_BOOL:
            bool_val = other.bool_val;
            break;
        case VARIANT_INT:
            int_val = other.int_val;
            break;
        case VARIANT_FLOAT:
            float_val = other.float_val;
            break;
        case VARIANT_STRING:
            str_val = ::std::move(other.str_val);
            break;
        case VARIANT_VECTOR2:
            vec2_val = other.vec2_val;
            break;
        case VARIANT_VECTOR3:
            vec3_val = other.vec3_val;
            break;
        case VARIANT_QUATERNION:
            quat_val = other.quat_val;
            break;
        case VARIANT_TRANSFORM3D:
            xform_val = other.xform_val;
            break;
        case VARIANT_OBJECT:
            obj_val = other.obj_val;
            other.obj_val = nullptr;
            break;
        default:
            break;
    }
    
    other.type = VARIANT_NIL;
    return *this;
}

Variant::~Variant() {
    if (type == VARIANT_OBJECT && obj_val) {
        obj_val->unref();
    }
}

bool Variant::operator==(const Variant& other) const {
    if (type != other.type) return false;
    
    switch (type) {
        case VARIANT_BOOL:
            return bool_val == other.bool_val;
        case VARIANT_INT:
            return int_val == other.int_val;
        case VARIANT_FLOAT:
            return float_val == other.float_val;
        case VARIANT_STRING:
            return str_val == other.str_val;
        case VARIANT_VECTOR2:
            return vec2_val == other.vec2_val;
        case VARIANT_VECTOR3:
            return vec3_val == other.vec3_val;
        case VARIANT_QUATERNION:
            return quat_val.x == other.quat_val.x && 
                   quat_val.y == other.quat_val.y &&
                   quat_val.z == other.quat_val.z &&
                   quat_val.w == other.quat_val.w;
        case VARIANT_TRANSFORM3D:
            return xform_val.origin == other.xform_val.origin &&
                   xform_val.basis[0] == other.xform_val.basis[0] &&
                   xform_val.basis[1] == other.xform_val.basis[1] &&
                   xform_val.basis[2] == other.xform_val.basis[2];
        case VARIANT_OBJECT:
            return obj_val == other.obj_val;
        default:
            return true;
    }
}

bool Variant::operator<(const Variant& other) const {
    if (type != other.type) return type < other.type;
    
    switch (type) {
        case VARIANT_BOOL:
            return bool_val < other.bool_val;
        case VARIANT_INT:
            return int_val < other.int_val;
        case VARIANT_FLOAT:
            return float_val < other.float_val;
        case VARIANT_STRING:
            return str_val < other.str_val;
        case VARIANT_VECTOR2:
            return vec2_val < other.vec2_val;
        case VARIANT_VECTOR3:
            return vec3_val < other.vec3_val;
        default:
            return false;
    }
}

String Variant::string() const {
    switch (type) {
        case VARIANT_NIL:
            return String("Nil");
        case VARIANT_BOOL:
            return String(bool_val ? "true" : "false");
        case VARIANT_INT:
            return String::num_int64(int_val);
        case VARIANT_FLOAT:
            return String::num(float_val);
        case VARIANT_STRING:
            return str_val;
        case VARIANT_VECTOR2:
            return "(" + String::num(vec2_val.x) + ", " + String::num(vec2_val.y) + ")";
        case VARIANT_VECTOR3:
            return "(" + String::num(vec3_val.x) + ", " + String::num(vec3_val.y) + ", " + String::num(vec3_val.z) + ")";
        case VARIANT_QUATERNION:
            return "(" + String::num(quat_val.x) + ", " + String::num(quat_val.y) + ", " + String::num(quat_val.z) + ", " + String::num(quat_val.w) + ")";
        case VARIANT_OBJECT:
            return obj_val ? obj_val->get_class_name() : String("Null");
        default:
            return String("???");
    }
}

size_t Variant::hash() const {
    switch (type) {
        case VARIANT_NIL:
            return 0;
        case VARIANT_BOOL:
            return bool_val ? 1 : 0;
        case VARIANT_INT:
            return ::std::hash<int>{}(int_val);
        case VARIANT_FLOAT:
            return ::std::hash<float>{}(float_val);
        case VARIANT_STRING:
            return str_val.hash();
        case VARIANT_VECTOR2:
            return ::std::hash<float>{}(vec2_val.x) ^ (::std::hash<float>{}(vec2_val.y) << 1);
        case VARIANT_VECTOR3:
            return ::std::hash<float>{}(vec3_val.x) ^ (::std::hash<float>{}(vec3_val.y) << 1) ^ (::std::hash<float>{}(vec3_val.z) << 2);
        case VARIANT_OBJECT:
            return ::std::hash<uint64_t>{}(obj_val ? obj_val->get_instance_id() : 0);
        default:
            return 0;
    }
}

} // namespace godot
