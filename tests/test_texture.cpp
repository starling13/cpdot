// Texture tests: Image pixel access / size / version, and ImageTexture wrapping
// an Image (create / create_from_image / set_data / size).

#include <iostream>
#include <cmath>

#include "godotpp/scene/image.hpp"
#include "godotpp/scene/texture.hpp"

using namespace godot;

#define APPROX_EQ(a, b, eps) (std::abs((a) - (b)) < (eps))

void test_image() {
    std::cout << "Test: Image pixel access and size" << std::endl;

    Image* img = new Image();

    // Empty image before create()
    if (!img->is_empty()) {
        std::cerr << "FAIL: new Image must be empty" << std::endl;
        delete img;
        exit(1);
    }

    img->create(4, 3);
    if (img->get_width() != 4 || img->get_height() != 3) {
        std::cerr << "FAIL: Image size not 4x3 after create" << std::endl;
        delete img;
        exit(1);
    }
    if (!APPROX_EQ(img->get_size().x, 4.0f, 0.001f) ||
        !APPROX_EQ(img->get_size().y, 3.0f, 0.001f)) {
        std::cerr << "FAIL: Image get_size incorrect" << std::endl;
        delete img;
        exit(1);
    }

    // fill to a known color. The Image stores RGBA as uint8_t (round-half-up),
    // so a round-trip carries up to ~1/255 of quantization error; use a
    // tolerance that absorbs it.
    img->fill(Color(1.0f, 0.5f, 0.0f, 1.0f));
    for (int x = 0; x < 4; ++x) {
        for (int y = 0; y < 3; ++y) {
            Color c = img->get_pixel(x, y);
            if (!APPROX_EQ(c.r, 1.0f, 0.01f) ||
                !APPROX_EQ(c.g, 0.5f, 0.01f) ||
                !APPROX_EQ(c.b, 0.0f, 0.01f) ||
                !APPROX_EQ(c.a, 1.0f, 0.01f)) {
                std::cerr << "FAIL: fill color incorrect at (" << x << ", " << y
                          << ")" << std::endl;
                delete img;
                exit(1);
            }
        }
    }

    // set_pixel / get_pixel round-trip
    img->set_pixel(2, 1, Color(0.0f, 1.0f, 0.5f, 1.0f));
    Color p = img->get_pixel(2, 1);
    if (!APPROX_EQ(p.r, 0.0f, 0.01f) ||
        !APPROX_EQ(p.g, 1.0f, 0.01f) ||
        !APPROX_EQ(p.b, 0.5f, 0.01f)) {
        std::cerr << "FAIL: set_pixel/get_pixel round-trip failed" << std::endl;
        delete img;
        exit(1);
    }

    // Raw data: 4 bytes per pixel, row-major, top row first.
    if (img->get_bytes_per_pixel() != 4) {
        std::cerr << "FAIL: bytes per pixel must be 4" << std::endl;
        delete img;
        exit(1);
    }
    if (img->get_data_size() != static_cast<size_t>(4 * 3 * 4)) {
        std::cerr << "FAIL: data size must be width*height*4 = "
                  << (4 * 3 * 4) << std::endl;
        delete img;
        exit(1);
    }
    const uint8_t* data = img->get_data();
    // Pixel (0, 0) is at offset 0. Recompute the stored bytes the same way the
    // implementation does (round-half-up to 8 bits) so the check is exact.
    int expected_g = static_cast<int>(0.5f * 255.0f + 0.5f);
    if (data[0] != 255 || data[1] != expected_g || data[2] != 0 || data[3] != 255) {
        std::cerr << "FAIL: raw pixel (0,0) RGBA incorrect (got G=" << (int)data[1]
                  << " expected " << expected_g << ")" << std::endl;
        delete img;
        exit(1);
    }

    // version bumps on every mutation
    int v0 = img->get_version();
    img->set_pixel(0, 0, Color::BLACK);
    if (img->get_version() == v0) {
        std::cerr << "FAIL: set_pixel did not bump version" << std::endl;
        delete img;
        exit(1);
    }

    // flip_x: mirror horizontally. Set a distinctive pixel, flip, check it moved.
    img->fill(Color::BLACK);
    img->set_pixel(3, 0, Color::RED);
    img->flip_x();
    Color moved = img->get_pixel(0, 0);
    if (!APPROX_EQ(moved.r, 1.0f, 0.001f) ||
        !APPROX_EQ(moved.g, 0.0f, 0.001f) ||
        !APPROX_EQ(moved.b, 0.0f, 0.001f)) {
        std::cerr << "FAIL: flip_x did not move the pixel to (0,0)" << std::endl;
        delete img;
        exit(1);
    }

    delete img;
    std::cout << "PASS" << std::endl;
}

void test_image_texture() {
    std::cout << "Test: ImageTexture wrapping an Image" << std::endl;

    // create() builds a fresh Image
    ImageTexture* tex = new ImageTexture();
    tex->create(8, 6);
    if (tex->get_image().is_null()) {
        std::cerr << "FAIL: ImageTexture create() must back with an Image" << std::endl;
        delete tex;
        exit(1);
    }
    if (tex->get_width() != 8 || tex->get_height() != 6) {
        std::cerr << "FAIL: created texture size not 8x6" << std::endl;
        delete tex;
        exit(1);
    }
    if (tex->get_class_name() != String("ImageTexture")) {
        std::cerr << "FAIL: ImageTexture class name incorrect" << std::endl;
        delete tex;
        exit(1);
    }

    // create_from_image attaches an existing Image
    Ref<Image> img(new Image());
    img->create(3, 2);
    img->fill(Color(1.0f, 0.0f, 0.0f, 1.0f));
    ImageTexture* tex2 = new ImageTexture();
    tex2->create_from_image(img);
    if (!tex2->get_image().is_null() && tex2->get_image().get_ptr() != img.get_ptr()) {
        std::cerr << "FAIL: create_from_image did not attach the image" << std::endl;
        delete tex;
        delete tex2;
        exit(1);
    }
    if (tex2->get_width() != 3 || tex2->get_height() != 2) {
        std::cerr << "FAIL: texture size from image not 3x2" << std::endl;
        delete tex;
        delete tex2;
        exit(1);
    }

    // set_data replaces the underlying image
    Ref<Image> img2(new Image());
    img2->create(5, 5);
    tex2->set_data(img2);
    if (tex2->get_image().get_ptr() != img2.get_ptr()) {
        std::cerr << "FAIL: set_data did not replace the image" << std::endl;
        delete tex;
        delete tex2;
        exit(1);
    }
    if (tex2->get_width() != 5 || tex2->get_height() != 5) {
        std::cerr << "FAIL: texture size after set_data not 5x5" << std::endl;
        delete tex;
        delete tex2;
        exit(1);
    }

    // A base Texture with no image reports zero size
    // (ImageTexture always has an image; the base class is the null case).
    Texture* base = new Texture();
    if (base->get_width() != 0 || base->get_height() != 0 ||
        base->get_image_ptr() != nullptr) {
        std::cerr << "FAIL: base Texture must report zero size / null image" << std::endl;
        delete base;
        exit(1);
    }

    delete base;
    delete tex;
    delete tex2;
    std::cout << "PASS" << std::endl;
}

int main() {
    std::cout << "=== GodotPP Texture Tests ===" << std::endl;
    std::cout << std::endl;

    test_image();
    test_image_texture();

    std::cout << std::endl;
    std::cout << "All tests passed!" << std::endl;
    return 0;
}
