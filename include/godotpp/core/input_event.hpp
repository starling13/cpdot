#ifndef GODOTPP_INPUT_EVENT_HPP
#define GODOTPP_INPUT_EVENT_HPP

#include "godotpp/containers/string.hpp"

namespace godot {

// InputEvent - a generic input event (Godot 3.6: core/input_event.h). The full
// Godot InputEvent is a large polymorphic type with many subtypes; this is a
// minimal faithful placeholder that exposes the basic fields so the
// CanvasItem/Control API that takes it (by value in make_input_local, by
// const reference elsewhere) can be implemented. The methods that use it are
// no-ops (API only, no rendering).
class InputEvent {
public:
    InputEvent() = default;
    InputEvent(const InputEvent&) = default;
    InputEvent& operator=(const InputEvent&) = default;
    InputEvent(InputEvent&&) = default;
    InputEvent& operator=(InputEvent&&) = default;

    // Timestamp of the event (Godot's get_timestamp).
    float get_timestamp() const { return timestamp; }
    void set_timestamp(float p_timestamp) { timestamp = p_timestamp; }

    // Event type (Godot's get_type).
    int get_type() const { return type; }
    void set_type(int p_type) { type = p_type; }

private:
    float timestamp{0.0f};
    int type{0};
};

} // namespace godot

#endif // GODOTPP_INPUT_EVENT_HPP
