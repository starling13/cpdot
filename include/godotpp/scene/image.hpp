#ifndef GODOTPP_IMAGE_HPP
#define GODOTPP_IMAGE_HPP

#include "godotpp/scene/resource.hpp"
#include "godotpp/core/error.hpp"
#include "godotpp/core/color.hpp"
#include "godotpp/core/math.hpp"

#include <cstdint>
#include <vector>

namespace godot {

// Image - native image datatype (Godot 3.x: core/image.h). Stores RGBA pixel
// data on the CPU. A Texture (specifically an ImageTexture) wraps an Image and
// uploads it to the GPU. This port stores raw RGBA bytes; file loading is
// limited to PNG via load_png() (libpng), which mirrors Godot's own
// Image::load_png(). Pixels are kept as-is - this engine has no color
// management, so no sRGB-to-linear conversion is applied.
class Image : public Resource {
public:
    Image() = default;
    virtual ~Image() override = default;

    String get_class_name() const override { return "Image"; }

    // Load a PNG file (Godot's Image::load_png). Decodes every PNG color type
    // and bit depth to 8-bit RGBA. Returns OK on success, ERR_FILE_NOT_FOUND
    // when the file cannot be opened, or ERR_INVALID_DATA for corrupt data.
    Error load_png(const String& p_path);

    // Create/resize the image to p_width x p_height (clears existing data).
    void create(int p_width, int p_height);

    // Clear the image to a single color.
    void fill(const Color& p_color);

    // Pixel accessors (x, y in [0, width) x [0, height)). Out-of-range access
    // is clamped to the nearest valid pixel rather than crashing.
    void set_pixel(int p_x, int p_y, const Color& p_color);
    Color get_pixel(int p_x, int p_y) const;
    void set_pixelv(const Vector2& p_dst, const Color& p_color);
    Color get_pixelv(const Vector2& p_src) const;

    // Size / emptiness.
    int get_width() const { return width; }
    int get_height() const { return height; }
    Vector2 get_size() const { return Vector2(width, height); }
    bool is_empty() const { return width <= 0 || height <= 0; }
    bool is_invisible() const { return is_empty(); }

    // Raw RGBA data for GPU upload (4 bytes per pixel, row-major, top-to-bottom).
    const uint8_t* get_data() const { return data.data(); }
    size_t get_data_size() const { return data.size(); }
    int get_bytes_per_pixel() const { return 4; }

    // Cache-invalidation version (bumped on every mutation) so the renderer can
    // re-upload when the image changes.
    int get_version() const { return version; }

    // Geometry helpers (Godot parity, simplified).
    void flip_x();
    void flip_y();

private:
    void _bump_version() { ++version; }

    int width{0};
    int height{0};
    std::vector<uint8_t> data; // RGBA, row-major, top row first
    int version{0};

    int clamp_x(int p_x) const;
    int clamp_y(int p_y) const;
};

} // namespace godot

#endif // GODOTPP_IMAGE_HPP
