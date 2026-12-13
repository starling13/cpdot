#include "godotpp/scene/label.hpp"
#include "godotpp/containers/string.hpp"

namespace godot {

// Number of lines in the text. An empty label has no lines. Without autowrap
// each explicit newline starts a new line. With autowrap (and a font set) the
// text is word-wrapped to the control's width using the font's per-character
// advance widths, matching Godot 3.6.
int Label::get_line_count() const {
    if (text.is_empty()) return 0;

    if (!autowrap || !font) {
        int count = 1;
        for (size_t i = 0; i < text.length(); ++i) {
            if (text[i] == '\n') ++count;
        }
        return count;
    }

    // Autowrap: wrap each line's words to fit within the control width.
    const float wrap_width = get_size().x;
    int line_count = 0;
    float current_line_width = 0.0f;
    bool line_started = false;

    auto end_line = [&]() {
        if (line_started) ++line_count;
        current_line_width = 0.0f;
        line_started = false;
    };

    int i = 0;
    const int len = static_cast<int>(text.length());
    while (i < len) {
        const char c = text[i];
        if (c == '\n') {
            end_line();
            ++i;
            continue;
        }
        if (c == ' ') {
            ++i;
            if (!line_started) continue; // skip leading spaces on a new line
            const float space_width = font->get_char_size(' ', 0).x;
            if (current_line_width + space_width > wrap_width) {
                end_line(); // wrap before the space
                continue;
            }
            current_line_width += space_width;
            line_started = true;
            continue;
        }
        // A word: scan to the next space or newline and measure it.
        const int word_start = i;
        while (i < len && text[i] != ' ' && text[i] != '\n') ++i;
        float word_width = 0.0f;
        for (int k = word_start; k < i; ++k) {
            word_width += font->get_char_size(text[k], text[k + 1]).x;
        }
        if (!line_started) {
            current_line_width = word_width;
            line_started = true;
        } else if (current_line_width + word_width > wrap_width) {
            end_line(); // wrap before this word
            current_line_width = word_width;
            line_started = true;
        } else {
            current_line_width += word_width;
        }
    }
    end_line();
    return line_count;
}

// Height of a single line of text. When a font is set, the font's height
// (ascent + descent) is used; otherwise a constant representative line height
// (matching the default font size) is returned.
int Label::get_line_height() const {
    if (font) return static_cast<int>(font->get_height());
    return 16;
}

// Total number of printable characters in the text (excluding spaces and
// newlines), matching Godot 3.6's get_total_character_count.
int Label::get_total_character_count() const {
    int count = 0;
    for (size_t i = 0; i < text.length(); ++i) {
        char c = text[i];
        if (c == ' ' || c == '\n' || c == '\r') continue;
        ++count;
    }
    return count;
}

// Number of lines actually shown: the line count clamped by max_lines_visible
// when it is set to a positive value (-1 means unlimited).
int Label::get_visible_line_count() const {
    int total = get_line_count();
    if (max_lines_visible > 0 && total > max_lines_visible) return max_lines_visible;
    return total;
}

} // namespace godot
