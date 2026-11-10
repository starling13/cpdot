#include "godotpp/core/object.hpp"

namespace godot {

bool Object::is_class(const String& p_class) const {
    String current_class = get_class_name();
    while (!current_class.is_empty()) {
        if (current_class == p_class) {
            return true;
        }
        // In a full implementation, this would walk the inheritance chain
        break;
    }
    return false;
}

} // namespace godot
