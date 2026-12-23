// Copyright (c) 2026, Oh Inseo
// SPDX-License-Identifier: BSD-2-Clause
// See LICENSE for details.
#include "thirdparty/stb_ds.h"
#include "yed_draw.h"
#include "yed_editor.h"
#include "yed_util.h"
#include <SDL.h>
#include <SDL_events.h>
#include <SDL_keycode.h>
#include <SDL_render.h>
#include <SDL_stdinc.h>
#include <SDL_ttf.h>
#include <SDL_video.h>
#include <emscripten.h>
#include <limits.h>
#include <time.h>

#define WINDOW_WIDTH 640
#define WINDOW_HEIGHT 480

static YED_EDITOR s_editor;
static SDL_Window *s_window = NULL;
static SDL_Renderer *s_renderer = NULL;

static void render_frame(SDL_Renderer *renderer) {
    yed_editor_render(&s_editor, renderer);
}

static void main_loop(void) {
    SDL_Event event;

    while (SDL_PollEvent(&event)) {
        switch (event.type) {
        case SDL_QUIT:
            emscripten_cancel_main_loop();
            return;
        case SDL_WINDOWEVENT:
            switch (event.window.event) {
            case SDL_WINDOWEVENT_CLOSE:
                emscripten_cancel_main_loop();
                return;
            }
            break;
        default:
            yed_editor_handle_event(&s_editor, &event);
        }
        render_frame(s_renderer);
    }
}
int main(int argc, char **argv) {
    int res = 1;

    yed_msg("Welcome to YED");
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        yed_msg("SDL_Init() failed: %s", SDL_GetError());
        goto out;
    }
    s_window = SDL_CreateWindow("YED", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, WINDOW_WIDTH, WINDOW_HEIGHT, SDL_WINDOW_SHOWN);
    if (s_window == NULL) {
        yed_msg("SDL_CreateWindow() failed: %s", SDL_GetError());
        goto out;
    }
    s_renderer = SDL_CreateRenderer(s_window, -1, SDL_RENDERER_ACCELERATED);
    if (s_renderer == NULL) {
        yed_msg("SDL_CreateRenderer() failed with H/W accel: %s - Trying again without one", SDL_GetError());
        s_renderer = SDL_CreateRenderer(s_window, -1, SDL_RENDERER_SOFTWARE);
    }
    if (s_renderer == NULL) {
        yed_msg("SDL_CreateRenderer() failed: %s", SDL_GetError());
        goto out;
    }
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
    emscripten_set_main_loop(main_loop, 0, 1);
    res = 0;
out:
    yed_draw_deinit();
    SDL_DestroyRenderer(s_renderer);
    SDL_DestroyWindow(s_window);
    SDL_Quit();
    return res;
}
