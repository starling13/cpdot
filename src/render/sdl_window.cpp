#include "godotpp/render/sdl_window.hpp"

#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h> // glGetString only - window + context creation is SDL's job
#include <SDL.h>

#include <cstdio>
#include <iostream>

namespace godot {

SDLWindow::SDLWindow() = default;

SDLWindow::~SDLWindow() {
    destroy();
}

bool SDLWindow::try_create(const String& p_title, int p_width, int p_height, bool p_request_modern) {
    // GL attributes are process-global and sticky - reset on every attempt.
    SDL_GL_ResetAttributes();
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    if (p_request_modern) {
        // 3.x is the minimum that guarantees modern shader dialects; drivers
        // commonly grant a newer version. No profile mask: core or compatibility
        // both work for this renderer's shaders.
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 2);
    }

    window = SDL_CreateWindow(
            p_title.utf8(),
            SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
            p_width > 0 ? p_width : 1280, p_height > 0 ? p_height : 720,
            SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
    if (!window) {
        std::cerr << "[sdl_window] window creation failed: " << SDL_GetError() << std::endl;
        return false;
    }

    gl_context = SDL_GL_CreateContext(window);
    if (!gl_context) {
        std::cerr << "[sdl_window] GL context creation failed: " << SDL_GetError() << std::endl;
        SDL_DestroyWindow(window);
        window = nullptr;
        return false;
    }

    const char* version_str = (const char*)glGetString(GL_VERSION);
    if (!version_str) {
        std::cerr << "[sdl_window] context has no version string" << std::endl;
        gl_context = nullptr; // DestroyWindow below takes the context with it
        SDL_DestroyWindow(window);
        window = nullptr;
        return false;
    }

    int major = 0, minor = 0;
    if (sscanf(version_str, "%d.%d", &major, &minor) != 2) {
        major = 0; // unparseable version -> report as unknown
    }
    gl_major = major;
    gl_minor = minor;
    gl_version_str = version_str;

    const char* renderer_str = (const char*)glGetString(GL_RENDERER);
    if (renderer_str) {
        gl_renderer_str = renderer_str;
    }

    int actual_w = 0, actual_h = 0;
    SDL_GetWindowSize(window, &actual_w, &actual_h); // may differ slightly from the request
    width = actual_w > 0 ? actual_w : p_width;
    height = actual_h > 0 ? actual_h : p_height;

    return true;
}

bool SDLWindow::create(const String& p_title, int p_width, int p_height) {
    destroy();

    if (SDL_WasInit(SDL_INIT_VIDEO) == 0) {
        if (SDL_InitSubSystem(SDL_INIT_VIDEO) != 0) {
            std::cerr << "[sdl_window] SDL video init failed: " << SDL_GetError() << std::endl;
            return false;
        }
        video_initialized_by_us = true;
    }

    width = p_width;
    height = p_height;

    // Best available first, then fall back to a legacy context
    if (try_create(p_title, p_width, p_height, true)) {
        return true;
    }
    bool ok = try_create(p_title, p_width, p_height, false);
    if (!ok && video_initialized_by_us) {
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
        video_initialized_by_us = false;
    }
    return ok;
}

void SDLWindow::destroy() {
    if (window) {
        // The window owns its GL context on the major SDL backends: DestroyWindow
        // tears it down. An extra SDL_GL_DeleteContext double-frees it - observed
        // here as a GLXBadContext protocol error at exit that makes Xlib call
        // exit(1). Verified empirically against this build (2026-11).
        SDL_DestroyWindow(window);
        window = nullptr;
    }
    gl_context = nullptr;
    if (video_initialized_by_us) {
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
        video_initialized_by_us = false;
    }
    width = 0;
    height = 0;
    gl_major = 0;
    gl_minor = 0;
    gl_version_str.clear();
    gl_renderer_str.clear();
}

SDLWindow::InputState SDLWindow::poll_events() {
    InputState state;
    if (!window) return state;

    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        switch (event.type) {
            case SDL_QUIT:
                state.quit = true;
                break;
            case SDL_WINDOWEVENT:
                if (event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED ||
                    event.window.event == SDL_WINDOWEVENT_RESIZED) {
                    width = event.window.data1;
                    height = event.window.data2;
                    state.width = width;
                    state.height = height;
                }
                break;
            case SDL_MOUSEMOTION:
                // xrel/yrel are the deltas since the previous motion event -
                // exactly what orbit controls need
                state.mouse_dx += (float)event.motion.xrel;
                state.mouse_dy += (float)event.motion.yrel;
                break;
            case SDL_KEYDOWN:
                if (event.key.keysym.sym == SDLK_ESCAPE) {
                    state.quit = true;
                }
                break;
            default:
                break;
        }
    }

    // Current held-down keys (SDL_GetKeyboardState gives a live snapshot,
    // independent of whether the key event was consumed).
    const Uint8* kb = SDL_GetKeyboardState(nullptr);
    state.key_w = kb[SDL_SCANCODE_W];
    state.key_a = kb[SDL_SCANCODE_A];
    state.key_s = kb[SDL_SCANCODE_S];
    state.key_d = kb[SDL_SCANCODE_D];
    state.key_space = kb[SDL_SCANCODE_SPACE];
    state.key_shift = kb[SDL_SCANCODE_LSHIFT];
    state.key_up = kb[SDL_SCANCODE_UP];
    state.key_down = kb[SDL_SCANCODE_DOWN];
    state.key_left = kb[SDL_SCANCODE_LEFT];
    state.key_right = kb[SDL_SCANCODE_RIGHT];

    return state;
}

void SDLWindow::swap_buffers() {
    if (window) {
        SDL_GL_SwapWindow(window);
    }
}

} // namespace godot
