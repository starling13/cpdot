#ifndef GODOTPP_SDL_WINDOW_HPP
#define GODOTPP_SDL_WINDOW_HPP

#include "godotpp/containers/string.hpp"

struct SDL_Window;

namespace godot {

// SDLWindow - window + OpenGL context owner (the OS/display-server layer).
// All windowing and GL context management goes through SDL2: it requests a
// modern 3.x context first, falls back to whatever legacy/compatibility
// context the driver provides, then reports the real version so
// Renderer::create() can pick the matching backend. Presentation (swap)
// belongs here, not in renderers.
class SDLWindow {
public:
    struct InputState {
        bool quit{false};
        float mouse_dx{0.0f};   // accumulated motion since last poll
        float mouse_dy{0.0f};
        int width{-1};          // set when the window was resized this frame
        int height{-1};

        // Keys currently held down (queried via SDL_GetKeyboardState each poll).
        bool key_w{false};
        bool key_a{false};
        bool key_s{false};
        bool key_d{false};
        bool key_space{false};
        bool key_shift{false};
        bool key_up{false};
        bool key_down{false};
        bool key_left{false};
        bool key_right{false};
    };

    SDLWindow();
    ~SDLWindow();

    SDLWindow(const SDLWindow&) = delete;
    SDLWindow& operator=(const SDLWindow&) = delete;

    // Create the window with a GL context. Returns false if no display is
    // available or no usable (shader-capable) context could be created.
    bool create(const String& p_title, int p_width, int p_height);

    void destroy();

    bool is_valid() const { return window != nullptr; }

    // Current context version (valid after a successful create)
    int get_gl_major_version() const { return gl_major; }
    int get_gl_minor_version() const { return gl_minor; }
    String get_gl_version_string() const { return gl_version_str; }
    String get_gl_renderer_string() const { return gl_renderer_str; }

    // Window size in pixels (updated on resize)
    int get_width() const { return width; }
    int get_height() const { return height; }

    // Consume queued events, accumulate per-frame input. Returns the state.
    InputState poll_events();

    // Present the back buffer - call once after rendering a frame
    void swap_buffers();

private:
    bool try_create(const String& p_title, int p_width, int p_height, bool p_request_modern);

    struct SDL_Window* window{nullptr};
    void* gl_context{nullptr}; // SDL_GLContext (opaque)
    bool video_initialized_by_us{false};

    int width{0};
    int height{0};
    int gl_major{0};
    int gl_minor{0};
    String gl_version_str;
    String gl_renderer_str;
};

} // namespace godot

#endif // GODOTPP_SDL_WINDOW_HPP
