// Material tests (Godot 3.6 simplified StandardMaterial3D).
//
// Covers the default property values, the albedo / metallic / roughness /
// specular / emissive getters and setters, the albedo texture, and the flag
// bitmask (set_flag / get_flag). Material has a protected destructor, so it is
// always handled through a Ref<Material> (reference counting).

#include <iostream>
#include <cmath>

#include "godotpp/scene/material.hpp"
#include "godotpp/scene/image.hpp"
#include "godotpp/scene/texture.hpp"
#include "godotpp/core/color.hpp"

using namespace godot;

#define APPROX_EQ(a, b, eps) (std::abs((a) - (b)) < (eps))

#define CHECK(cond, msg) \
    do { if (!(cond)) { std::cerr << "FAIL: " << msg << std::endl; exit(1); } } while (0)

void test_defaults() {
    std::cout << "Test: Material defaults (Godot 3.6)" << std::endl;

    Ref<Material> m(new Material());
    CHECK(m.get_ptr()->get_class_name() == "Material", "class name");

    Color albedo = m->get_albedo();
    CHECK(APPROX_EQ(albedo.r, 1.0f, 1e-6f) && APPROX_EQ(albedo.g, 1.0f, 1e-6f) &&
          APPROX_EQ(albedo.b, 1.0f, 1e-6f) && APPROX_EQ(albedo.a, 1.0f, 1e-6f),
          "default albedo is white");

    CHECK(APPROX_EQ(m->get_metallic(), 0.0f, 1e-6f), "default metallic is 0");
    CHECK(APPROX_EQ(m->get_roughness(), 1.0f, 1e-6f), "default roughness is 1");
    CHECK(APPROX_EQ(m->get_metallic_specular(), 0.5f, 1e-6f), "default metallic_specular is 0.5");

    Color emissive = m->get_emissive();
    CHECK(APPROX_EQ(emissive.r, 0.0f, 1e-6f) && APPROX_EQ(emissive.g, 0.0f, 1e-6f) &&
          APPROX_EQ(emissive.b, 0.0f, 1e-6f), "default emissive is black");
    CHECK(APPROX_EQ(m->get_emission_energy(), 1.0f, 1e-6f), "default emission_energy is 1");
    CHECK(!m->is_emission_enabled(), "emission disabled by default");
    CHECK(m->get_flags() == 0, "default flags are 0");
    CHECK(m->get_albedo_texture().is_null(), "default albedo texture is null");

    std::cout << "PASS" << std::endl;
}

void test_properties() {
    std::cout << "Test: Material property getters/setters" << std::endl;

    Ref<Material> m(new Material());

    m->set_albedo(Color(0.2f, 0.4f, 0.6f, 1.0f));
    CHECK(m->get_albedo() == Color(0.2f, 0.4f, 0.6f, 1.0f), "albedo round-trip");

    m->set_metallic(0.8f);
    CHECK(APPROX_EQ(m->get_metallic(), 0.8f, 1e-6f), "metallic round-trip");

    m->set_roughness(0.3f);
    CHECK(APPROX_EQ(m->get_roughness(), 0.3f, 1e-6f), "roughness round-trip");

    m->set_metallic_specular(0.7f);
    CHECK(APPROX_EQ(m->get_metallic_specular(), 0.7f, 1e-6f), "metallic_specular round-trip");

    m->set_emissive(Color(1.0f, 0.0f, 0.0f, 1.0f));
    CHECK(m->get_emissive() == Color(1.0f, 0.0f, 0.0f, 1.0f), "emissive round-trip");

    m->set_emission_energy(2.5f);
    CHECK(APPROX_EQ(m->get_emission_energy(), 2.5f, 1e-6f), "emission_energy round-trip");

    m->set_emission_enabled(true);
    CHECK(m->is_emission_enabled(), "emission enabled");
    m->set_emission_enabled(false);
    CHECK(!m->is_emission_enabled(), "emission disabled");

    std::cout << "PASS" << std::endl;
}

void test_albedo_texture() {
    std::cout << "Test: Material albedo texture" << std::endl;

    Ref<Material> m(new Material());
    CHECK(m->get_albedo_texture().is_null(), "starts with null texture");

    Ref<Image> img(new Image());
    img->create(4, 4);
    Ref<ImageTexture> tex(new ImageTexture());
    tex->create_from_image(img);

    m->set_albedo_texture(tex);
    CHECK(!m->get_albedo_texture().is_null(), "texture set");
    CHECK(m->get_albedo_texture().get_ptr() == tex.get_ptr(), "texture pointer matches");

    // Dropping the local ref must not free the texture (the material holds it).
    tex.clear();
    CHECK(!m->get_albedo_texture().is_null(), "material keeps the texture alive");

    std::cout << "PASS" << std::endl;
}

void test_flags() {
    std::cout << "Test: Material flags (bitmask)" << std::endl;

    Ref<Material> m(new Material());

    // set_flag/get_flag operate on 1 << flag.
    m->set_flag(Material::FLAG_USE_VERTEX_LIGHTING, true);
    CHECK(m->get_flag(Material::FLAG_USE_VERTEX_LIGHTING), "flag set");
    CHECK(m->get_flags() == (1 << Material::FLAG_USE_VERTEX_LIGHTING), "flags bitmask");

    m->set_flag(Material::FLAG_DISABLE_DEPTH_TEST, true);
    CHECK(m->get_flag(Material::FLAG_DISABLE_DEPTH_TEST), "second flag set");
    CHECK(m->get_flags() == ((1 << Material::FLAG_USE_VERTEX_LIGHTING) | (1 << Material::FLAG_DISABLE_DEPTH_TEST)),
          "flags bitmask combined");

    m->set_flag(Material::FLAG_USE_VERTEX_LIGHTING, false);
    CHECK(!m->get_flag(Material::FLAG_USE_VERTEX_LIGHTING), "flag cleared");
    CHECK(m->get_flag(Material::FLAG_DISABLE_DEPTH_TEST), "other flag still set");
    CHECK(m->get_flags() == (1 << Material::FLAG_DISABLE_DEPTH_TEST), "flags after clear");

    // set_flags replaces the whole bitmask. 0x03 = bits 0 and 1 only.
    m->set_flags(0x03);
    CHECK(m->get_flags() == 0x03, "set_flags raw");
    CHECK(m->get_flag(Material::FLAG_UNSHADED), "bit 0 set");
    CHECK(m->get_flag(Material::FLAG_USE_VERTEX_LIGHTING), "bit 1 set");
    CHECK(!m->get_flag(Material::FLAG_DISABLE_DEPTH_TEST), "bit 2 not set");

    std::cout << "PASS" << std::endl;
}

int main() {
    std::cout << "=== GodotPP Material Tests ===" << std::endl;
    std::cout << std::endl;

    test_defaults();
    test_properties();
    test_albedo_texture();
    test_flags();

    std::cout << std::endl;
    std::cout << "All tests passed!" << std::endl;
    return 0;
}
