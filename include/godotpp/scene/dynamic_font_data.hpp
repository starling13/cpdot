#ifndef GODOTPP_DYNAMIC_FONT_DATA_HPP
#define GODOTPP_DYNAMIC_FONT_DATA_HPP

#include "godotpp/scene/resource.hpp"
#include "godotpp/containers/string.hpp"

namespace godot {

// DynamicFontData - the data that drives a DynamicFont (Godot 3.6:
// scene/resources/dynamic_font_data.h). A Resource holding the path to a TTF
// file plus the rasterization options (antialiasing, hinting, oversampling).
class DynamicFontData : public Resource {
public:
    // Hinting (Godot 3.6: enum Hinting)
    enum Hinting {
        HINTING_NONE = 0,   // Disables font hinting (smoother but less crisp).
        HINTING_LIGHT = 1,  // Enables a light hinting (recommended for most fonts).
        HINTING_NORMAL = 2  // Enables the normal hinting (recommended for most fonts).
    };

    DynamicFontData() = default;
    virtual ~DynamicFontData() = default;

    String get_class_name() const override { return "DynamicFontData"; }

    // font_path (default "")
    void set_font_path(const String& p_font_path) { font_path = p_font_path; }
    String get_font_path() const { return font_path; }

    // antialiased (default true)
    void set_antialiased(bool p_antialiased) { antialiased = p_antialiased; }
    bool is_antialiased() const { return antialiased; }

    // hinting (default HINTING_NORMAL = 2)
    void set_hinting(Hinting p_hinting) { hinting = p_hinting; }
    Hinting get_hinting() const { return hinting; }

    // override_oversampling (default 0.0). If greater than 0, the font is
    // rasterized at this size and then scaled to the actual font size.
    void set_override_oversampling(float p_override_oversampling) { override_oversampling = p_override_oversampling; }
    float get_override_oversampling() const { return override_oversampling; }

protected:
    String font_path;
    bool antialiased{true};
    Hinting hinting{HINTING_NORMAL};
    float override_oversampling{0.0f};
};

} // namespace godot

#endif // GODOTPP_DYNAMIC_FONT_DATA_HPP
