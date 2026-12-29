// Copyright (c) 2026, Oh Inseo
// SPDX-License-Identifier: BSD-2-Clause
// See LICENSE for details.
#include "thirdparty/stb_ds.h"
#include "yed_draw.h"
#include "yed_editor.h"
#include "yed_menu.h"
#include "yed_topmenu.h"
#include "yed_util.h"
#include <SDL3/SDL_dialog.h>
#include <SDL3/SDL_error.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_iostream.h>
#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_keycode.h>
#include <SDL3/SDL_messagebox.h>
#include <SDL3/SDL_properties.h>
#include <SDL3/SDL_rect.h>
#include <SDL3/SDL_render.h>
#include <SDL3/SDL_stdinc.h>
#include <SDL3/SDL_version.h>
#include <SDL3/SDL_video.h>
#include <stdbool.h>
#include <stdint.h>
#include <time.h>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

static SDL_Window *s_window = NULL;
static YED_EDITOR s_editor;
#ifndef __EMSCRIPTEN__
static Uint32 s_file_loaded_event;
#endif

#ifndef __EMSCRIPTEN__
static void queue_file_load_result(char *contents) {
    SDL_Event event = {0};
    event.type = s_file_loaded_event;
    event.user.data1 = contents;
    if (!SDL_PushEvent(&event)) {
        SDL_free(contents);
        yed_msg("SDL_PushEvent() failed while loading file: %s", SDL_GetError());
    }
}

static void open_dialog_callback(void *userdata, const char *const *filelist, int filter) {
    if (filelist == NULL) {
        queue_file_load_result(NULL);
        return;
    }
    if (filelist[0] == NULL) {
        yed_msg("SDL_ShowOpenFileDialog() canceled by user");
        return;
    }
    yed_msg("Selected file: %s", filelist[0]);
    size_t buf_len;
    char *buf = SDL_LoadFile(filelist[0], &buf_len);
    if (buf == NULL) {
        queue_file_load_result(NULL);
        return;
    }
    size_t str_len = 0;
    for (size_t i = 0; i < buf_len; i++) {
        if (buf[i] == '\r' && i + 1 < buf_len && buf[i + 1] == '\n') {
            i++;
        }
        buf[str_len++] = buf[i];
    }
    buf[str_len] = '\0';
    queue_file_load_result(buf);
}

static void action_open() {
    SDL_ShowOpenFileDialog(open_dialog_callback, NULL, s_window, NULL, 0, NULL, false);
}
static YED_MENU_ITEM FILE_MENU_ITEMS[] = {
    {"Open file...", YED_MENU_ACTION_EXECUTE, action_open, SDLK_O, SDL_KMOD_CTRL},
};
static YED_MENU const FILE_MENU = {FILE_MENU_ITEMS, sizeof(FILE_MENU_ITEMS) / sizeof(*FILE_MENU_ITEMS)};
#endif

static YED_MENU_ITEM EDIT_MENU_ITEMS[3];
static YED_MENU const EDIT_MENU = {EDIT_MENU_ITEMS, sizeof(EDIT_MENU_ITEMS) / sizeof(*EDIT_MENU_ITEMS)};

static YED_TOPMENU_ITEM const TOPMENU_ITEMS[] = {
#ifndef __EMSCRIPTEN__
    {"File", &FILE_MENU},
#endif
    {"Edit", &EDIT_MENU},
};
static YED_TOPMENU const TOPMENU = {TOPMENU_ITEMS, sizeof(TOPMENU_ITEMS) / sizeof(*TOPMENU_ITEMS)};

#define WINDOW_WIDTH 640
#define WINDOW_HEIGHT 480

static SDL_Renderer *s_renderer = NULL;
#ifndef __EMSCRIPTEN__
static bool s_run = true;
#endif

static SDL_Rect compute_topmenu_viewport(SDL_Renderer *renderer) {
    int render_width = 0;
    int render_height = 0;
    if (!SDL_GetCurrentRenderOutputSize(renderer, &render_width, &render_height)) {
        yed_msg("SDL_GetRendererOutputSize() failed: %s", SDL_GetError());
    }
    SDL_Rect v = {0, 0, render_width, yed_draw_get_line_height()};
    return v;
}
static SDL_Rect compute_editor_viewport(SDL_Renderer *renderer) {
    int render_width = 0;
    int render_height = 0;
    if (!SDL_GetCurrentRenderOutputSize(renderer, &render_width, &render_height)) {
        yed_msg("SDL_GetRendererOutputSize() failed: %s", SDL_GetError());
    }
    SDL_Rect topmenu_viewport = compute_topmenu_viewport(renderer);
    SDL_Rect v = {0, topmenu_viewport.h, render_width, render_height - topmenu_viewport.h};
    return v;
}

static void render_frame(SDL_Renderer *renderer) {
    int render_width;
    int render_height;
    if (!SDL_GetCurrentRenderOutputSize(renderer, &render_width, &render_height)) {
        yed_msg("SDL_GetRendererOutputSize() failed: %s", SDL_GetError());
        return;
    }
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);

    // Top menu ================================================================
    SDL_Rect topmenu_viewport = compute_topmenu_viewport(renderer);
    SDL_SetRenderViewport(renderer, &topmenu_viewport);
    yed_topmenu_render(&TOPMENU, renderer);
    // Editor ==================================================================
    SDL_Rect editor_viewport = compute_editor_viewport(renderer);
    SDL_SetRenderViewport(renderer, &editor_viewport);
    yed_editor_render(&s_editor, renderer);
    // Menu ====================================================================
    SDL_SetRenderViewport(renderer, NULL);
    yed_menu_render(renderer);
}

static void main_loop(void) {
    SDL_Event event;

    while (SDL_PollEvent(&event)) {
        switch (event.type) {
        case SDL_EVENT_QUIT:
#ifdef __EMSCRIPTEN__
            emscripten_cancel_main_loop();
#else
            s_run = false;
#endif
            return;
        case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
#ifdef __EMSCRIPTEN__
            emscripten_cancel_main_loop();
#else
            s_run = false;
#endif
            return;
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
        case SDL_EVENT_MOUSE_BUTTON_UP:
            if (!yed_menu_handle_event(&event)) {
                SDL_Rect topmenu_viewport = compute_topmenu_viewport(s_renderer);
                SDL_Rect editor_viewport = compute_editor_viewport(s_renderer);
                SDL_Point point = {event.button.x, event.button.y};
                bool is_editor_release = event.type == SDL_EVENT_MOUSE_BUTTON_UP && s_editor.mouse_button_down;
                yed_topmenu_handle_event(&TOPMENU, &topmenu_viewport, &event);
                if (SDL_PointInRect(&point, &editor_viewport) || is_editor_release) {
                    event.button.x -= editor_viewport.x;
                    event.button.y -= editor_viewport.y;
                    SDL_Point viewport_origin = {editor_viewport.x, editor_viewport.y};
                    yed_editor_handle_event(&s_editor, &event, viewport_origin);
                }
            }
            break;
        case SDL_EVENT_MOUSE_MOTION:
            if (!yed_menu_handle_event(&event)) {
                SDL_Rect topmenu_viewport = compute_topmenu_viewport(s_renderer);
                SDL_Rect editor_viewport = compute_editor_viewport(s_renderer);
                SDL_Point point = {event.motion.x, event.motion.y};
                yed_topmenu_handle_event(&TOPMENU, &topmenu_viewport, &event);
                if (SDL_PointInRect(&point, &editor_viewport) || s_editor.mouse_button_down) {
                    event.motion.x -= editor_viewport.x;
                    event.motion.y -= editor_viewport.y;
                    if (event.motion.y < 0) {
                        event.motion.y = 0;
                    }
                    SDL_Point viewport_origin = {editor_viewport.x, editor_viewport.y};
                    yed_editor_handle_event(&s_editor, &event, viewport_origin);
                }
            }
            break;
        default:
#ifndef __EMSCRIPTEN__
            if (event.type == s_file_loaded_event) {
                char *contents = event.user.data1;
                if (contents == NULL) {
                    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Could not open file", "Could not read the selected file", s_window);
                } else if (!yed_editor_load_string(&s_editor, contents)) {
                    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Could not load file contents", "Not enough memory", s_window);
                }
                SDL_free(contents);
            } else
#endif
                if (!yed_menu_handle_event(&event)) {
                SDL_Rect topmenu_viewport = compute_topmenu_viewport(s_renderer);
                yed_topmenu_handle_event(&TOPMENU, &topmenu_viewport, &event);
                yed_editor_handle_event(&s_editor, &event, (SDL_Point){0, 0});
            }
        }
        render_frame(s_renderer);
        SDL_RenderPresent(s_renderer);
    }
}

#define SHOW_DISPLAY_MODE(_prefix, _mode)      \
    yed_msg(_prefix "%dx%d@%gHz (pixfmt %#x)", \
            (_mode)->w, (_mode)->h, (_mode)->refresh_rate, (_mode)->format);

#define SHOW_DISPLAY(_prefix, _dsp)                                                                    \
    do {                                                                                               \
        SDL_Rect bounds = {0};                                                                         \
        SDL_Rect usable_bounds = {0};                                                                  \
        float content_scale = SDL_GetDisplayContentScale(_dsp);                                        \
        if (!SDL_GetDisplayBounds(_dsp, &bounds)) {                                                    \
            yed_msg("SDL_GetDisplayBounds() failed on display %u: %s", _dsp, SDL_GetError());          \
        }                                                                                              \
        if (!SDL_GetDisplayUsableBounds(_dsp, &usable_bounds)) {                                       \
            yed_msg("SDL_GetDisplayUsableBounds() failed on display %u: %s", _dsp, SDL_GetError());    \
        }                                                                                              \
        yed_msg(                                                                                       \
            _prefix "Display %u: %s: bounds(%d,%d %dx%d) usable_bounds(%d,%d %dx%d)",                  \
            _dsp, SDL_GetDisplayName(_dsp),                                                            \
            bounds.x, bounds.y, bounds.w, bounds.h,                                                    \
            usable_bounds.x, usable_bounds.y, usable_bounds.w, usable_bounds.h);                       \
        yed_msg(_prefix "Content scale: %g", content_scale);                                           \
        SDL_DisplayOrientation orient = SDL_GetCurrentDisplayOrientation(_dsp);                        \
        char const *orient_str = "UNKNOWN";                                                            \
        switch (orient) {                                                                              \
        case SDL_ORIENTATION_UNKNOWN:                                                                  \
            orient_str = "UNKNOWN";                                                                    \
            break;                                                                                     \
        case SDL_ORIENTATION_LANDSCAPE:                                                                \
            orient_str = "LANDSCAPE";                                                                  \
            break;                                                                                     \
        case SDL_ORIENTATION_LANDSCAPE_FLIPPED:                                                        \
            orient_str = "LANDSCAPE_FLIPPED";                                                          \
            break;                                                                                     \
        case SDL_ORIENTATION_PORTRAIT:                                                                 \
            orient_str = "PORTRAIT";                                                                   \
            break;                                                                                     \
        case SDL_ORIENTATION_PORTRAIT_FLIPPED:                                                         \
            orient_str = "PORTRAIT_FLIPPED";                                                           \
            break;                                                                                     \
        }                                                                                              \
        yed_msg(_prefix "Orientation: %s", orient_str);                                                \
        yed_msg(_prefix ":: Display modes");                                                           \
        int mode_count = 0;                                                                            \
        SDL_DisplayMode **modes = SDL_GetFullscreenDisplayModes(_dsp, &mode_count);                    \
        if (modes == NULL) {                                                                           \
            yed_msg("SDL_GetFullscreenDisplayModes() failed on display %u: %s", _dsp, SDL_GetError()); \
        } else {                                                                                       \
            for (int mod = 0; mod < mode_count; mod++) {                                               \
                SHOW_DISPLAY_MODE(_prefix "  ", modes[mod]);                                           \
            }                                                                                          \
            SDL_free(modes);                                                                           \
        }                                                                                              \
        SDL_DisplayMode const *mode = SDL_GetDesktopDisplayMode(_dsp);                                 \
        if (mode == NULL) {                                                                            \
            yed_msg("SDL_GetDesktopDisplayMode() failed on display %u: %s", _dsp, SDL_GetError());     \
        } else {                                                                                       \
            SHOW_DISPLAY_MODE(_prefix "Desktop display mode: ", mode);                                 \
        }                                                                                              \
        mode = SDL_GetCurrentDisplayMode(_dsp);                                                        \
        if (mode == NULL) {                                                                            \
            yed_msg("SDL_GetCurrentDisplayMode() failed on display %u: %s", _dsp, SDL_GetError());     \
        } else {                                                                                       \
            SHOW_DISPLAY_MODE(_prefix "Current display mode: ", mode);                                 \
        }                                                                                              \
    } while (0)
#define SHOW_RENDERER(_prefix, _renderer)                                                           \
    do {                                                                                            \
        SDL_PropertiesID properties = SDL_GetRendererProperties(_renderer);                         \
        Sint64 max_texture_size = SDL_GetNumberProperty(                                            \
            properties, SDL_PROP_RENDERER_MAX_TEXTURE_SIZE_NUMBER, 0);                              \
        Sint64 vsync = SDL_GetNumberProperty(properties, SDL_PROP_RENDERER_VSYNC_NUMBER, 0);        \
        yed_msg(_prefix "Driver %s: vsync=%lld", SDL_GetRendererName(_renderer), (long long)vsync); \
        if (max_texture_size != 0) {                                                                \
            yed_msg(_prefix "       Max texture size: %lldx%lld",                                   \
                    (long long)max_texture_size, (long long)max_texture_size);                      \
        } else {                                                                                    \
            yed_msg(_prefix "       Max texture size: No known limit");                             \
        }                                                                                           \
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
    int display_count = 0;
    SDL_DisplayID *displays = SDL_GetDisplays(&display_count);
    if (displays == NULL) {
        yed_msg("SDL_GetDisplays() failed: %s", SDL_GetError());
    } else {
        for (int i = 0; i < display_count; i++) {
            SHOW_DISPLAY(" > ", displays[i]);
        }
        SDL_free(displays);
    }
    yed_msg(":: Available render drivers");
    for (int i = 0; i < SDL_GetNumRenderDrivers(); i++) {
        yed_msg(" > Driver %s", SDL_GetRenderDriver(i));
    }
}
static void show_window_info(SDL_Window *window) {
    yed_msg("================================================================");
    yed_msg("= Window information");
    yed_msg("================================================================");

    SDL_DisplayID dsp = SDL_GetDisplayForWindow(window);
    if (dsp == 0) {
        yed_msg("SDL_GetDisplayForWindow() failed: %s", SDL_GetError());
    } else {
        yed_msg(":: Associated display");
        SHOW_DISPLAY(" > ", dsp);
    }

    SDL_DisplayMode const *mode = SDL_GetWindowFullscreenMode(window);
    if (mode == NULL) {
        yed_msg("SDL_GetWindowFullscreenMode() failed: %s", SDL_GetError());
    } else {
        SHOW_DISPLAY_MODE(":: Current window display mode: ", mode);
    }
}
static void show_renderer_info(SDL_Renderer *renderer) {
    yed_msg("================================================================");
    yed_msg("= Renderer information");
    yed_msg("================================================================");

    SHOW_RENDERER("", renderer);
}

int main(int argc, char **argv) {
    int res = 1;
    EDIT_MENU_ITEMS[0] = YED_MENU_ITEM_COPY;
    EDIT_MENU_ITEMS[1] = YED_MENU_ITEM_CUT;
    EDIT_MENU_ITEMS[2] = YED_MENU_ITEM_PASTE;
    yed_msg("Welcome to YED");

    int ver_info = SDL_GetVersion();
    yed_msg("SDL version (compiled): %d.%d.%d", SDL_MAJOR_VERSION, SDL_MINOR_VERSION, SDL_MICRO_VERSION);
    yed_msg("SDL version (runtime):  %d.%d.%d", SDL_VERSIONNUM_MAJOR(ver_info), SDL_VERSIONNUM_MINOR(ver_info), SDL_VERSIONNUM_MICRO(ver_info));
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        yed_msg("SDL_Init() failed: %s", SDL_GetError());
        goto out;
    }
    yed_msg("SDL_Init() OK");
#ifndef __EMSCRIPTEN__
    s_file_loaded_event = SDL_RegisterEvents(1);
    if (s_file_loaded_event == 0) {
        yed_msg("SDL_RegisterEvents() failed: %s", SDL_GetError());
        goto out;
    }
#endif
    show_system_info();

    s_window = SDL_CreateWindow("YED", WINDOW_WIDTH, WINDOW_HEIGHT, 0);
    if (s_window == NULL) {
        yed_msg("SDL_CreateWindow() failed: %s", SDL_GetError());
        goto out;
    }
    yed_msg("SDL_CreateWindow() OK");
    if (!SDL_StartTextInput(s_window)) {
        yed_msg("SDL_StartTextInput() failed: %s", SDL_GetError());
        goto out;
    }
    show_window_info(s_window);

    s_renderer = SDL_CreateRenderer(s_window, NULL);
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
    if (s_window != NULL) {
        SDL_StopTextInput(s_window);
    }
    SDL_DestroyRenderer(s_renderer);
    SDL_DestroyWindow(s_window);
    SDL_Quit();
    yed_msg("Bye");
    return res;
}
