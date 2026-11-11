#include "godotpp/core/object.hpp"

namespace godot {

bool Object::is_class(const String& p_class) const {
    return get_class_name() == p_class;
}

void Object::ref() {
    _reference.fetch_add(1, ::std::memory_order_relaxed);
}

void Object::unref() {
    int previous = _reference.fetch_sub(1, ::std::memory_order_acq_rel);
    if (previous == 1 && reference_counting_enabled) {
        delete this;
    }
}

} // namespace godot
