#ifndef GODOTPP_RID_HPP
#define GODOTPP_RID_HPP

#include <cstdint>

namespace godot {

// RID - a resource ID (Godot 3.6: core/rid.h). A lightweight handle to a
// resource, represented by a 64-bit id. id == 0 means null.
class RID {
public:
    RID(uint64_t p_id = 0) : id(p_id) {}

    uint64_t get_id() const { return id; }
    bool is_null() const { return id == 0; }
    bool is_valid() const { return id != 0; }

    bool operator==(const RID& p_r) const { return id == p_r.id; }
    bool operator!=(const RID& p_r) const { return id != p_r.id; }

    uint64_t id;
};

} // namespace godot

#endif // GODOTPP_RID_HPP
