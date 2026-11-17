#ifndef GODOTPP_TEXTURE_HPP
#define GODOTPP_TEXTURE_HPP

#include "godotpp/scene/resource.hpp"
#include "godotpp/scene/image.hpp"
#include "godotpp/core/math.hpp"

namespace godot {

// Texture - base class for all textures (Godot 3.x: scene/resources/texture.h).
// A texture is a Resource that wraps an Image and is uploaded to the GPU by the
// renderer. The GPU upload is owned by the renderer (which holds the GL context);
// the Texture itself just holds the image and size metadata.
class Texture : public Resource {
public:
    Texture() = default;
    virtual ~Texture() = default;

    String get_class_name() const override { return "Texture"; }

    // Texture flags (Godot: int, default 4). Bit 0 = filter, bit 1 = mipmaps.
    // Kept for faithfulness; the renderer uses linear filtering regardless.
    int get_flags() const { return flags; }
    void set_flags(int p_flags) { flags = p_flags; }

    // Size in pixels (from the underlying image).
    Vector2 get_size() const { return image.get_ptr() ? image.get_ptr()->get_size() : Vector2(0, 0); }
    int get_width() const { return image.get_ptr() ? image.get_ptr()->get_width() : 0; }
    int get_height() const { return image.get_ptr() ? image.get_ptr()->get_height() : 0; }
    bool has_alpha() const { return true; } // RGBA data

    // The image this texture wraps (only meaningful for ImageTexture).
    const Image* get_image_ptr() const { return image.get_ptr(); }

protected:
    int flags{4};
    Ref<Image> image;
};

// ImageTexture - a Texture based on an Image (Godot 3.x:
// scene/resources/image_texture.h). This is the texture type the engine uses for
// 2D/3D textures. create_from_image() / set_data() attach an Image; the renderer
// uploads it to a GL texture on demand (cached by image pointer + version).
class ImageTexture : public Texture {
public:
    ImageTexture() = default;
    virtual ~ImageTexture() = default;

    String get_class_name() const override { return "ImageTexture"; }

    // Create an empty texture of the given size (backed by a fresh Image).
    void create(int p_width, int p_height, int p_flags = 4) {
        set_flags(p_flags);
        image = Ref<Image>(new Image());
        image->create(p_width, p_height);
    }

    // Attach an existing Image (Godot's create_from_image).
    void create_from_image(const Ref<Image>& p_image, int p_flags = 4) {
        set_flags(p_flags);
        image = p_image;
    }

    // Replace the underlying image (Godot's set_data).
    void set_data(const Ref<Image>& p_image) {
        image = p_image;
    }

    const Ref<Image>& get_image() const { return image; }

    // Lossy compression quality (Godot default 0.7) and storage (default 0).
    // Kept for faithfulness; not used by this renderer.
    float get_lossy_quality() const { return lossy_quality; }
    void set_lossy_quality(float p_quality) { lossy_quality = p_quality; }
    int get_storage() const { return storage; }
    void set_storage(int p_storage) { storage = p_storage; }

    // Size override (Godot's set_size_override) - ignored by this renderer.
    void set_size_override(const Vector2& p_size) { (void)p_size; }

protected:
    float lossy_quality{0.7f};
    int storage{0};
};

} // namespace godot

#endif // GODOTPP_TEXTURE_HPP
