// Copyright (c) 2026, Oh Inseo
// SPDX-License-Identifier: BSD-2-Clause
// See LICENSE for details.
#include "thirdparty/stb_ds.h"
#include "yed_draw.h"
#include "yed_editor.h"
#include "yed_menu.h"
#include "yed_util.h"
#include <SDL.h>
#include <SDL_error.h>
#include <SDL_events.h>
#include <SDL_keyboard.h>
#include <SDL_keycode.h>
#include <SDL_mouse.h>
#include <SDL_rect.h>
#include <SDL_render.h>
#include <SDL_stdinc.h>
#include <SDL_ttf.h>
#include <SDL_version.h>
#include <SDL_video.h>
#include <stdbool.h>
#include <time.h>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

static YED_MENU_ITEM const SAMPLE_MENU_ITEMS[] = {
    {"Copy", SDLK_c, KMOD_CTRL},
    {"Cut", SDLK_x, KMOD_CTRL},
    {"Paste", SDLK_v, KMOD_CTRL},
};
static YED_MENU const SAMPLE_MENU = {SAMPLE_MENU_ITEMS, sizeof(SAMPLE_MENU_ITEMS) / sizeof(*SAMPLE_MENU_ITEMS)};

#define WINDOW_WIDTH 640
#define WINDOW_HEIGHT 480

static YED_EDITOR s_editor;
static SDL_Window *s_window = NULL;
static SDL_Renderer *s_renderer = NULL;
#ifndef __EMSCRIPTEN__
static bool s_run = true;
#endif

static void render_frame(SDL_Renderer *renderer) {
    yed_editor_render(&s_editor, renderer);
    yed_menu_render(renderer);
}

static void main_loop(void) {
    SDL_Event event;

    while (SDL_PollEvent(&event)) {
        switch (event.type) {
        case SDL_QUIT:
#ifdef __EMSCRIPTEN__
            emscripten_cancel_main_loop();
#else
            s_run = false;
#endif
            return;
        case SDL_WINDOWEVENT:
            switch (event.window.event) {
            case SDL_WINDOWEVENT_CLOSE:
#ifdef __EMSCRIPTEN__
                emscripten_cancel_main_loop();
#else
                s_run = false;
#endif
                return;
            }
            break;
        default:
            if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_RIGHT) {
                yed_menu_open(&SAMPLE_MENU, event.button.x, event.button.y);
            } else if (!yed_menu_handle_event(&event)) {
                yed_editor_handle_event(&s_editor, &event);
            }
        }
        render_frame(s_renderer);
        SDL_RenderPresent(s_renderer);
    }
}

#define SHOW_DISPLAY_MODE(_prefix, _mode)      \
    yed_msg(_prefix "%dx%d@%dHz (pixfmt %#x)", \
            (_mode)->w, (_mode)->h, (_mode)->refresh_rate, (_mode)->format);

#define SHOW_DISPLAY(_prefix, _dsp)                                                                           \
    do {                                                                                                      \
        SDL_Rect bounds = {0};                                                                                \
        SDL_Rect usable_bounds = {0};                                                                         \
        float diagonal_dpi = 0, horizontal_dpi = 0, vertical_dpi = 0;                                         \
        if (SDL_GetDisplayBounds(_dsp, &bounds) != 0) {                                                       \
            yed_msg("SDL_GetDisplayBounds() failed on display %d: %s", _dsp, SDL_GetError());                 \
        }                                                                                                     \
        if (SDL_GetDisplayUsableBounds(_dsp, &usable_bounds) != 0) {                                          \
            yed_msg("SDL_GetDisplayUsableBounds() failed on display %d: %s", _dsp, SDL_GetError());           \
        }                                                                                                     \
        if (SDL_GetDisplayDPI(_dsp, &diagonal_dpi, &horizontal_dpi, &vertical_dpi) != 0) {                    \
            yed_msg("SDL_GetDisplayDPI() failed on display %d: %s", _dsp, SDL_GetError());                    \
        }                                                                                                     \
        yed_msg(                                                                                              \
            _prefix "Display %d: %s: bounds(%d,%d %dx%d) usable_bounds(%d,%d %dx%d)",                         \
            _dsp, SDL_GetDisplayName(_dsp),                                                                   \
            bounds.x, bounds.y, bounds.w, bounds.h,                                                           \
            usable_bounds.x, usable_bounds.y, usable_bounds.w, usable_bounds.h);                              \
        yed_msg(_prefix "dpi(diagnoal %g, horizontal %g, vertical %g)",                                       \
                diagonal_dpi, horizontal_dpi, vertical_dpi);                                                  \
        SDL_DisplayOrientation orient = SDL_GetDisplayOrientation(_dsp);                                      \
        char const *orient_str;                                                                               \
        switch (orient) {                                                                                     \
        case SDL_ORIENTATION_UNKNOWN:                                                                         \
            orient_str = "UNKNOWN";                                                                           \
            break;                                                                                            \
        case SDL_ORIENTATION_LANDSCAPE:                                                                       \
            orient_str = "LANDSCAPE";                                                                         \
            break;                                                                                            \
        case SDL_ORIENTATION_LANDSCAPE_FLIPPED:                                                               \
            orient_str = "LANDSCAPE_FLIPPED";                                                                 \
            break;                                                                                            \
        case SDL_ORIENTATION_PORTRAIT:                                                                        \
            orient_str = "PORTRAIT";                                                                          \
            break;                                                                                            \
        case SDL_ORIENTATION_PORTRAIT_FLIPPED:                                                                \
            orient_str = "PORTRAIT_FLIPPED";                                                                  \
            break;                                                                                            \
        }                                                                                                     \
        yed_msg(_prefix "orientation %s", orient_str);                                                        \
        yed_msg(_prefix ":: Display modes");                                                                  \
        SDL_DisplayMode mode = {0};                                                                           \
        for (int mod = 0; mod < SDL_GetNumDisplayModes(_dsp); mod++) {                                        \
            if (SDL_GetDisplayMode(_dsp, mod, &mode) != 0) {                                                  \
                yed_msg("SDL_GetDisplayMode() failed on display %d, mode %d: %s", _dsp, mod, SDL_GetError()); \
                continue;                                                                                     \
            }                                                                                                 \
            SHOW_DISPLAY_MODE(_prefix "  ", &mode);                                                           \
        }                                                                                                     \
        if (SDL_GetDesktopDisplayMode(_dsp, &mode) != 0) {                                                    \
            yed_msg("SDL_GetDesktopDisplayMode() failed on display %d: %s", _dsp, SDL_GetError());            \
            continue;                                                                                         \
        }                                                                                                     \
        SHOW_DISPLAY_MODE(_prefix "Desktop display mode: ", &mode);                                           \
        if (SDL_GetCurrentDisplayMode(_dsp, &mode) != 0) {                                                    \
            yed_msg("SDL_GetCurrentDisplayMode() failed on display %d: %s", _dsp, SDL_GetError());            \
            continue;                                                                                         \
        }                                                                                                     \
        SHOW_DISPLAY_MODE(_prefix "Current display mode: ", &mode);                                           \
    } while (0)
#define SHOW_RENDERER(_prefix, _renderer)                                                                                       \
    do {                                                                                                                        \
        yed_msg(_prefix "Driver %s: SOFTWARE=%d ACCELERATED=%d PRESENTVSYNC=%d TARGETTEXTURE=%d",                               \
                (_renderer)->name,                                                                                              \
                !!((_renderer)->flags & SDL_RENDERER_SOFTWARE),                                                                 \
                !!((_renderer)->flags & SDL_RENDERER_ACCELERATED),                                                              \
                !!((_renderer)->flags & SDL_RENDERER_PRESENTVSYNC),                                                             \
                !!((_renderer)->flags & SDL_RENDERER_TARGETTEXTURE));                                                           \
        if ((_renderer)->max_texture_width != 0 || (_renderer)->max_texture_height != 0) {                                      \
            yed_msg(_prefix "       Max texture size: %dx%d", (_renderer)->max_texture_width, (_renderer)->max_texture_height); \
        } else {                                                                                                                \
            yed_msg(_prefix "       Max texture size: No known limit");                                                         \
        }                                                                                                                       \
    } while (0)

static void show_system_info(void) {
    yed_msg("================================================================");
    yed_msg("= System information");
    yed_msg("================================================================");
    yed_msg(":: Available video drivers");
    for (int i = 0; i < SDL_GetNumVideoDrivers(); i++) {
        yed_msg(" - %s", SDL_GetVideoDriver(i));
    }
    yed_msg(":: Current video driver: %s", SDL_GetCurrentVideoDriver());
    yed_msg(":: Available displays");
    for (int dsp = 0; dsp < SDL_GetNumVideoDisplays(); dsp++) {
        SHOW_DISPLAY(" > ", dsp);
    }
    yed_msg(":: Available render drivers");
    for (int i = 0; i < SDL_GetNumRenderDrivers(); i++) {
        SDL_RendererInfo info;
        if (SDL_GetRenderDriverInfo(i, &info) != 0) {
            yed_msg("SDL_GetRenderDriverInfo() failed for driver %d: %s", i, SDL_GetError());
            continue;
        }
        SHOW_RENDERER(" > ", &info);
    }
}
static void show_window_info(SDL_Window *window) {
    yed_msg("================================================================");
    yed_msg("= Window information");
    yed_msg("================================================================");

    int dsp = SDL_GetWindowDisplayIndex(window);
    if (dsp < 0) {
        yed_msg("SDL_GetWindowDisplayIndex() failed: %s", SDL_GetError());
    } else {
        yed_msg(":: Associated display");
        SHOW_DISPLAY(" > ", dsp);
    }

    SDL_DisplayMode mode = {0};
    if (SDL_GetWindowDisplayMode(window, &mode) != 0) {
        yed_msg("SDL_GetWindowDisplayMode() failed: %s", SDL_GetError());
    } else {
        SHOW_DISPLAY_MODE(":: Current window display mode: ", &mode);
    }
}
static void show_renderer_info(SDL_Renderer *renderer) {
    yed_msg("================================================================");
    yed_msg("= Renderer information");
    yed_msg("================================================================");

    SDL_RendererInfo info;
    if (SDL_GetRendererInfo(renderer, &info) != 0) {
        yed_msg("SDL_GetRendererInfo() failed: %s", SDL_GetError());
        return;
    }
    SHOW_RENDERER("", &info);
}

int main(int argc, char **argv) {
    int res = 1;
    yed_msg("Welcome to YED");

    SDL_version ver_info;
    SDL_GetVersion(&ver_info);
    yed_msg("SDL version (compiled): %d.%d.%d", SDL_MAJOR_VERSION, SDL_MINOR_VERSION, SDL_PATCHLEVEL);
    yed_msg("SDL version (runtime):  %d.%d.%d", ver_info.major, ver_info.minor, ver_info.patch);
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        yed_msg("SDL_Init() failed: %s", SDL_GetError());
        goto out;
    }
    yed_msg("SDL_Init() OK");
    show_system_info();

    s_window = SDL_CreateWindow("YED", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, WINDOW_WIDTH, WINDOW_HEIGHT, SDL_WINDOW_SHOWN);
    if (s_window == NULL) {
        yed_msg("SDL_CreateWindow() failed: %s", SDL_GetError());
        goto out;
    }
    yed_msg("SDL_CreateWindow() OK");
    show_window_info(s_window);

    s_renderer = SDL_CreateRenderer(s_window, -1, SDL_RENDERER_ACCELERATED);
    if (s_renderer == NULL) {
        yed_msg("SDL_CreateRenderer() failed with H/W accel: %s - Trying again without one", SDL_GetError());
        s_renderer = SDL_CreateRenderer(s_window, -1, SDL_RENDERER_SOFTWARE);
    }
    if (s_renderer == NULL) {
        yed_msg("SDL_CreateRenderer() failed: %s", SDL_GetError());
        goto out;
    }
    yed_msg("SDL_CreateRenderer() OK");
    show_renderer_info(s_renderer);
    if (!yed_editor_load_string(
            &s_editor,
            "window.onload = () => {\n"
            "    console.log(\"hello, world!\");\n"
            "}\n")) {
        yed_msg("Could not load default contents");
        goto out;
    }
    if (!yed_draw_init()) {
        goto out;
    }
    yed_msg("System is ready for use");
#ifdef __EMSCRIPTEN__
    emscripten_set_main_loop(main_loop, 0, 1);
#else
    while (s_run) {
        main_loop();
    }
#endif
    res = 0;
out:
    yed_msg("Shutting down editor system");
    yed_draw_deinit();
    SDL_DestroyRenderer(s_renderer);
    SDL_DestroyWindow(s_window);
    SDL_Quit();
    yed_msg("Bye");
    return res;
}
