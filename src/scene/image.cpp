#include "godotpp/scene/image.hpp"

#include <png.h>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <vector>

namespace godot {

int Image::clamp_x(int p_x) const {
    if (p_x < 0) return 0;
    if (p_x >= width) return width - 1;
    return p_x;
}

int Image::clamp_y(int p_y) const {
    if (p_y < 0) return 0;
    if (p_y >= height) return height - 1;
    return p_y;
}

void Image::create(int p_width, int p_height) {
    width = p_width > 0 ? p_width : 0;
    height = p_height > 0 ? p_height : 0;
    data.assign(static_cast<size_t>(width) * height * 4, 0);
    _bump_version();
}

void Image::fill(const Color& p_color) {
    if (data.empty()) {
        return;
    }
    for (size_t i = 0; i < data.size(); i += 4) {
        data[i] = static_cast<uint8_t>(p_color.r * 255.0f + 0.5f);
        data[i + 1] = static_cast<uint8_t>(p_color.g * 255.0f + 0.5f);
        data[i + 2] = static_cast<uint8_t>(p_color.b * 255.0f + 0.5f);
        data[i + 3] = static_cast<uint8_t>(p_color.a * 255.0f + 0.5f);
    }
    _bump_version();
}

void Image::set_pixel(int p_x, int p_y, const Color& p_color) {
    if (data.empty()) {
        return;
    }
    int x = clamp_x(p_x);
    int y = clamp_y(p_y);
    size_t i = static_cast<size_t>(y) * width * 4 + static_cast<size_t>(x) * 4;
    data[i] = static_cast<uint8_t>(p_color.r * 255.0f + 0.5f);
    data[i + 1] = static_cast<uint8_t>(p_color.g * 255.0f + 0.5f);
    data[i + 2] = static_cast<uint8_t>(p_color.b * 255.0f + 0.5f);
    data[i + 3] = static_cast<uint8_t>(p_color.a * 255.0f + 0.5f);
    _bump_version();
}

Color Image::get_pixel(int p_x, int p_y) const {
    if (data.empty()) {
        return Color(0, 0, 0, 1);
    }
    int x = clamp_x(p_x);
    int y = clamp_y(p_y);
    size_t i = static_cast<size_t>(y) * width * 4 + static_cast<size_t>(x) * 4;
    return Color(data[i] / 255.0f, data[i + 1] / 255.0f, data[i + 2] / 255.0f,
                 data[i + 3] / 255.0f);
}

void Image::set_pixelv(const Vector2& p_dst, const Color& p_color) {
    set_pixel(static_cast<int>(p_dst.x), static_cast<int>(p_dst.y), p_color);
}

Color Image::get_pixelv(const Vector2& p_src) const {
    return get_pixel(static_cast<int>(p_src.x), static_cast<int>(p_src.y));
}

void Image::flip_x() {
    if (data.empty() || width <= 1) {
        return;
    }
    std::vector<uint8_t> tmp = data;
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width / 2; ++x) {
            size_t a = static_cast<size_t>(y) * width * 4 + static_cast<size_t>(x) * 4;
            size_t b = static_cast<size_t>(y) * width * 4 + static_cast<size_t>(width - 1 - x) * 4;
            for (int c = 0; c < 4; ++c) {
                std::swap(data[a + c], data[b + c]);
            }
        }
    }
    _bump_version();
}

void Image::flip_y() {
    if (data.empty() || height <= 1) {
        return;
    }
    std::vector<uint8_t> tmp = data;
    for (int y = 0; y < height / 2; ++y) {
        for (int x = 0; x < width; ++x) {
            size_t a = static_cast<size_t>(y) * width * 4 + static_cast<size_t>(x) * 4;
            size_t b = static_cast<size_t>(height - 1 - y) * width * 4 + static_cast<size_t>(x) * 4;
            for (int c = 0; c < 4; ++c) {
                std::swap(data[a + c], data[b + c]);
            }
        }
    }
    _bump_version();
}

Error Image::load_png(const String& p_path) {
    // Distinguish "missing file" from corrupt data up front: the libpng
    // simplified API reports both as a plain failure.
    FILE* probe = std::fopen(p_path.utf8(), "rb");
    if (!probe) {
        return ERR_FILE_NOT_FOUND;
    }
    std::fclose(probe);

    // libpng's simplified API decodes every PNG color type and bit depth to a
    // single 8-bit RGBA buffer in one call (interlaced images included).
    png_image image;
    std::memset(&image, 0, sizeof(image));
    image.version = PNG_IMAGE_VERSION;

    if (!png_image_begin_read_from_file(&image, p_path.utf8())) {
        return ERR_INVALID_DATA;
    }

    std::vector<uint8_t> pixels(static_cast<size_t>(image.width) * image.height * 4);
    // Row stride 0 = the default (width * 4 for RGBA).
    if (!png_image_finish_read(&image, nullptr, pixels.data(), 0, nullptr)) {
        return ERR_INVALID_DATA;
    }

    create(image.width, image.height);
    data = std::move(pixels);
    _bump_version();
    return OK;
}

} // namespace godot
