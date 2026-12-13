// Demo 08 - Label / Control (CanvasItem -> Control -> Label).
//
// Demonstrates the UI hierarchy: a Control (panel) with a Label child,
// setting their properties (position, size, anchors, text, alignment,
// wrapping). The label uses a TTF-based DynamicFont (as in Godot, where the
// label falls back to the theme's default font), so all text measurement
// (line height, string size, autowrap) is driven by the real font's metrics.
// This port is API-only for the canvas: the Control and Label are added to
// the scene tree but are not drawn (there is no canvas rendering). The
// property values are printed to show the API works end to end.
//
// Usage: ./build/demo_08_label [path/to/font.ttf]
// (default: test_data/DejaVuSerif-Bold.ttf; run from the repo root)

#include <iostream>

#include "godotpp/engine.hpp"
#include "godotpp/scene/node.hpp"
#include "godotpp/scene/camera.hpp"
#include "godotpp/scene/control.hpp"
#include "godotpp/scene/label.hpp"
#include "godotpp/scene/dynamic_font.hpp"
#include "godotpp/scene/dynamic_font_data.hpp"

using namespace godot;

int main(int argc, char* argv[]) {
    std::cout << "=== GodotPP demo 08: Label / Control (CanvasItem -> Control -> Label) ===" << std::endl;

    // TTF font: load the font file into a DynamicFontData and wrap it in a
    // DynamicFont (the Godot 3.6 way of getting text rendering from a TTF).
    const String font_path = (argc > 1) ? String(argv[1]) : String("test_data/DejaVuSerif-Bold.ttf");
    Ref<DynamicFontData> font_data(new DynamicFontData());
    font_data->set_font_path(font_path);
    Ref<DynamicFont> font(new DynamicFont());
    font->set_font_data(font_data);
    font->set_size(16);
    if (font->get_height() <= 0.0f) {
        std::cerr << "Warning: font failed to load (check the path: " << font_path.utf8() << ")" << std::endl;
    }

    Node* root = new Node();
    root->set_name("Scene");

    // A Control (panel) acting as the UI container.
    Control* panel = new Control();
    panel->set_name("Panel");
    panel->set_position(Vector2(100.0f, 100.0f));
    panel->set_size(Vector2(320.0f, 120.0f));
    panel->set_anchors_preset(Control::PRESET_TOP_LEFT);
    root->add_child(panel);

    // A Label inside the panel, using the TTF font.
    Label* label = new Label();
    label->set_name("Label");
    label->set_text("Hello, GodotPP!");
    label->set_align(Label::ALIGN_CENTER);
    label->set_valign(Label::VALIGN_CENTER);
    label->set_autowrap(true);
    label->set_font(font);
    label->set_position(Vector2(0.0f, 0.0f));
    label->set_size(Vector2(320.0f, 120.0f));
    panel->add_child(label);

    // A camera so the engine renders a frame (nothing to draw, but the render
    // path is exercised and the Control/Label in the tree are safely ignored).
    Camera* cam = new Camera();
    cam->set_name("Camera");
    cam->set_fov(70.0f);
    cam->set_position(Vector3(0.0f, 0.0f, -5.0f));
    root->add_child(cam);

    // Show the API by reading the values back.
    std::cout << "Panel:  position=(" << panel->get_position().x << ", " << panel->get_position().y
              << ") size=(" << panel->get_size().x << ", " << panel->get_size().y << ")" << std::endl;
    std::cout << "Panel:  anchor_left=" << panel->get_anchor(MARGIN_LEFT)
              << " anchor_top=" << panel->get_anchor(MARGIN_TOP) << std::endl;
    std::cout << "Label:  text=\"" << label->get_text().utf8() << "\" (font: " << font_path.utf8() << ")" << std::endl;
    std::cout << "Label:  align=" << label->get_align()
              << " valign=" << label->get_valign()
              << " autowrap=" << (label->is_autowrap() ? "true" : "false") << std::endl;
    std::cout << "Font:   ascent=" << font->get_ascent()
              << " descent=" << font->get_descent()
              << " height=" << font->get_height() << std::endl;
    std::cout << "Label:  line_count=" << label->get_line_count()
              << " char_count=" << label->get_total_character_count()
              << " line_height=" << label->get_line_height() << std::endl;
    const Vector2 str_size = font->get_string_size(label->get_text());
    std::cout << "Label:  string_size=(" << str_size.x << ", " << str_size.y << ")" << std::endl;

    Engine engine;
    engine.set_window_title("GodotPP - 08 label / control");
    engine.set_window_size(800, 600);
    engine.set_render_fps(60);
    engine.set_physics_step(1.0f / 60.0f);
    engine.set_thread_model(Engine::SINGLE);
    engine.set_root(root);
    engine.run();

    std::cout << "Bye." << std::endl;
    return 0;
}
