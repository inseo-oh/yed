// Copyright (c) 2026, Oh Inseo
// SPDX-License-Identifier: BSD-2-Clause
// See LICENSE for details.
#include "thirdparty/stb_ds.h"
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

//==============================================================================
// Line management
//==============================================================================
typedef struct {
    char *contents;
} LINE;
static LINE *s_lines;

YED_MUST_USE static bool line_insert(char const *initial_text, long at) {
    LINE line;
    line.contents = yed_str_dup(initial_text);
    if (line.contents == NULL) {
        return false;
    }
    arrins(s_lines, at, line);
    return true;
}
YED_MUST_USE static bool line_add(char const *initial_text) {
    LINE line;
    line.contents = yed_str_dup(initial_text);
    if (line.contents == NULL) {
        return false;
    }
    arrpush(s_lines, line);
    return true;
}
static void line_clear() {
    for (long i = 0; i < arrlen(s_lines); i++) {
        free(s_lines[i].contents);
    }
    arrclear(s_lines);
}
YED_MUST_USE static bool line_load_from_string(char const *str) {
    line_clear();
    char const *line_start = str;
    while (*line_start != 0) {
        char const *line_end = strchr(line_start, '\n');
        if (line_end == NULL) {
            line_end = &line_start[strlen(line_start)];
        }
        size_t len = line_end - line_start;
        char *temp = calloc(len + 1, sizeof(*temp));
        if (temp == NULL) {
            goto fail;
        }
        memcpy(temp, line_start, len);
        if (!line_add(temp)) {
            free(temp);
            goto fail;
        }
        free(temp);
        line_start = line_end;
        if (*line_start == '\n') {
            line_start++;
        }
    }
    return true;
fail:
    line_clear();
    return false;
}

//==============================================================================
// Cursor
//==============================================================================
typedef struct {
    long line, column;
} CURSOR;
static void cursor_move_column_to_valid_range(CURSOR *self) {
    long len = strlen(s_lines[self->line].contents);
    if (self->column <= len) {
        return;
    }
    self->column = len;
}
static bool cursor_next_line(CURSOR *self) {
    self->line++;
    if (arrlen(s_lines) <= self->line) {
        self->line = arrlen(s_lines) - 1;
        return false;
    }
    cursor_move_column_to_valid_range(self);
    return true;
}
static bool cursor_prev_line(CURSOR *self) {
    self->line--;
    if (self->line < 0) {
        self->line++;
        return false;
    }
    cursor_move_column_to_valid_range(self);
    return true;
}
static bool cursor_forward(CURSOR *self) {
    self->column++;
    if (0 < self->column && s_lines[self->line].contents[self->column - 1] == 0) {
        if (!cursor_next_line(self)) {
            self->column--;
            return false;
        }
        self->column = 0;
        return false;
    }
    return true;
}
static bool cursor_backward(CURSOR *self) {
    self->column--;
    if (self->column < 0) {
        if (!cursor_prev_line(self)) {
            self->column++;
            return false;
        }
        self->column = strlen(s_lines[self->line].contents);
    }
    return true;
}

//==============================================================================
// Rendering
//==============================================================================
static const int FONT_SIZE = 16;
static TTF_Font *s_font = NULL;
static CURSOR s_cursor;

static int measure_text_width(const char *text) {
    int count, extent;
    if (TTF_MeasureUTF8(s_font, text, INT_MAX, &extent, &count) < 0) {
        return 0;
    }
    return extent;
}
static void draw_text(SDL_Renderer *renderer, const char *text, int x, int y, SDL_Color color) {
    if (text[0] == 0) {
        return;
    }
    SDL_Surface *surface = TTF_RenderUTF8_Blended(s_font, text, color);
    SDL_Texture *texture;
    SDL_Rect dest;
    if (surface == NULL) {
        yed_msg("TTF_RenderUTF8_Blended() failed: %s", TTF_GetError());
        return;
    }
    texture = SDL_CreateTextureFromSurface(renderer, surface);
    dest.x = x;
    dest.y = y;
    dest.w = surface->w;
    dest.h = surface->h;
    SDL_FreeSurface(surface);
    if (texture == NULL) {
        yed_msg("SDL_CreateTextureFromSurface() failed: %s", SDL_GetError());
        return;
    }
    SDL_RenderCopy(renderer, texture, NULL, &dest);
    SDL_DestroyTexture(texture);
}
static const long LINE_NUMBER_PADDING = 10;

static long compute_line_number_area_width() {
    char num_str[21];
    snprintf(num_str, sizeof(num_str), "%ld", (long)arrlen(s_lines));
    return measure_text_width(num_str) + (LINE_NUMBER_PADDING * 2);
}
static CURSOR mouse_pos_to_cursor(int mouse_x, int mouse_y) {
    mouse_x -= compute_line_number_area_width();
    if (mouse_x < 0) {
        mouse_x = 0;
    }
    long line_height = TTF_FontLineSkip(s_font);
    long cursor_line = mouse_y / line_height;
    if (arrlen(s_lines) <= cursor_line) {
        cursor_line = arrlen(s_lines) - 1;
    }
    LINE const *line = &s_lines[cursor_line];
    long pos = 0;
    long cursor_column;
    for (cursor_column = 0; pos < mouse_x; cursor_column++) {
        char tmp_str[] = {line->contents[cursor_column], 0};
        if (tmp_str[0] == 0) {
            break;
        }
        long width = measure_text_width(tmp_str);
        pos += width;
    }
    CURSOR cursor;
    cursor.column = cursor_column;
    cursor.line = cursor_line;
    return cursor;
}
static void render_frame(SDL_Renderer *renderer) {
    SDL_Color bg_color = {0, 0, 0, 0};
    SDL_Color current_line_bg_color = {89, 89, 89, 255};
    SDL_Color text_color = {255, 255, 255, 255};
    SDL_Color active_line_num_color = {202, 202, 202, 255};
    SDL_Color inactive_line_num_color = {150, 150, 150, 255};

    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    long line_height = TTF_FontLineSkip(s_font);

    int cursor_column = s_cursor.column;
    int cursor_line = s_cursor.line;
    long cursor_width = 1;

    // Draw line numbers =======================================================
    char num_str[21];
    long line_number_area_width = compute_line_number_area_width();
    for (long i = 0; i < arrlen(s_lines); i++) {
        snprintf(num_str, sizeof(num_str), "%ld", i + 1);
        long num_width = measure_text_width(num_str);
        SDL_Rect box_rect = {0, i * line_height, line_number_area_width, line_height};
        SDL_SetRenderDrawColor(renderer, bg_color.r, bg_color.g, bg_color.b, bg_color.a);
        SDL_RenderFillRect(renderer, &box_rect);
        draw_text(renderer, num_str, line_number_area_width - LINE_NUMBER_PADDING - num_width, i * line_height, (i == cursor_line) ? active_line_num_color : inactive_line_num_color);
    }

    int render_width;
    if (SDL_GetRendererOutputSize(renderer, &render_width, NULL) != 0) {
        yed_msg("SDL_GetRendererOutputSize() failed: %s", SDL_GetError());
        return;
    }
    // Draw lines ==============================================================
    for (long i = 0; i < arrlen(s_lines); i++) {
        if (i == cursor_line) {
            // Draw line background ============================================
            SDL_SetRenderDrawColor(renderer, current_line_bg_color.r, current_line_bg_color.g, current_line_bg_color.b, current_line_bg_color.a);
            SDL_Rect box_rect = {line_number_area_width, i * line_height, render_width - line_number_area_width, line_height};
            SDL_RenderFillRect(renderer, &box_rect);
        }
        draw_text(renderer, s_lines[i].contents, line_number_area_width, i * line_height, text_color);
        if (i == cursor_line && time(NULL) % 2 == 0) {
            // Draw cursor =====================================================
            SDL_SetRenderDrawColor(renderer, text_color.r, text_color.g, text_color.b, text_color.a);
            char *substr = yed_str_substr(s_lines[i].contents, 0, cursor_column);
            if (substr == NULL) {
                yed_msg("Ran out of memory - skipping drawing cursor");
                break;
            }
            SDL_Rect cursor_rect = {line_number_area_width + measure_text_width(substr), i * line_height, cursor_width, line_height};
            free(substr);
            SDL_RenderFillRect(renderer, &cursor_rect);
        }
    }

    SDL_RenderPresent(renderer);
}

////////////////////////////////////////////////////////////////////////////////

#define WINDOW_WIDTH 640
#define WINDOW_HEIGHT 480

static SDL_Window *s_window = NULL;
static SDL_Renderer *s_renderer = NULL;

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
        case SDL_KEYDOWN:
            // NOTE: We also accept KP inputs, because Safari loves to do them for *some reason*.
            switch (event.key.keysym.sym) {
            case SDLK_RIGHT:
            case SDLK_KP_6:
                cursor_forward(&s_cursor);
                break;
            case SDLK_LEFT:
            case SDLK_KP_4:
                cursor_backward(&s_cursor);
                break;
            case SDLK_DOWN:
            case SDLK_KP_2:
                cursor_next_line(&s_cursor);
                break;
            case SDLK_UP:
            case SDLK_KP_8:
                cursor_prev_line(&s_cursor);
                break;
            case SDLK_BACKSPACE:
                if (0 < s_cursor.column) {
                    if (!yed_str_remove(&s_lines[s_cursor.line].contents, s_cursor.column - 1)) {
                        goto oom;
                    }
                    cursor_backward(&s_cursor);
                } else if (0 < s_cursor.line) {
                    long new_cursor_column = strlen(s_lines[s_cursor.line - 1].contents);
                    if (!yed_str_push(&s_lines[s_cursor.line - 1].contents, s_lines[s_cursor.line].contents)) {
                        goto oom;
                    }
                    arrdel(s_lines, s_cursor.line);
                    cursor_prev_line(&s_cursor);
                    s_cursor.column = new_cursor_column;
                }
                break;
            case SDLK_RETURN: {
                char *substr_after = yed_str_substr_from(s_lines[s_cursor.line].contents, s_cursor.column);
                char *substr_before = yed_str_substr(s_lines[s_cursor.line].contents, 0, s_cursor.column);
                if (substr_after == NULL || substr_before == NULL) {
                    free(substr_after);
                    free(substr_before);
                    goto oom;
                }
                if (!line_insert(substr_after, s_cursor.line + 1)) {
                    free(substr_after);
                    free(substr_before);
                    goto oom;
                }
                free(s_lines[s_cursor.line].contents);
                s_lines[s_cursor.line].contents = substr_before;
                cursor_next_line(&s_cursor);
                s_cursor.column = 0;
                break;
            }
            }
            break;
        case SDL_TEXTINPUT:
            if (!yed_str_insert(&s_lines[s_cursor.line].contents, s_cursor.column, event.text.text)) {
                goto oom;
            }
            cursor_forward(&s_cursor);
            break;
        case SDL_MOUSEBUTTONDOWN: {
            s_cursor = mouse_pos_to_cursor(event.button.x, event.button.y);
            break;
        }
        }
        continue;
    oom:
        yed_msg("Ran out of memory - text operations could not be applied");
    }

    render_frame(s_renderer);
}
int main(int argc, char **argv) {
    int res = 1;

    yed_msg("Welcome to YED");
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        yed_msg("SDL_Init() failed: %s", SDL_GetError());
        goto out;
    }
    if (TTF_Init() != 0) {
        yed_msg("TTF_Init() failed: %s", TTF_GetError());
        goto out;
    }
    s_window = SDL_CreateWindow("YED", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, WINDOW_WIDTH, WINDOW_HEIGHT, SDL_WINDOW_SHOWN);
    if (s_window == NULL) {
        yed_msg("SDL_CreateWindow() failed: %s", SDL_GetError());
        goto out;
    }
    s_renderer = SDL_CreateRenderer(s_window, -1, SDL_RENDERER_ACCELERATED);
    if (s_renderer == NULL) {
        s_renderer = SDL_CreateRenderer(s_window, -1, SDL_RENDERER_SOFTWARE);
    }
    if (s_renderer == NULL) {
        yed_msg("SDL_CreateRenderer() failed: %s", SDL_GetError());
        goto out;
    }

    if (!line_load_from_string(
            "window.onload = () => {\n"
            "    console.log(\"hello, world!\");\n"
            "}\n")) {
        yed_msg("Could not load default contents");
        goto out;
    }

    s_font = TTF_OpenFontIndex("/assets/NotoSansMono-Regular.ttf", FONT_SIZE, 0);
    if (s_font == NULL) {
        yed_msg("TTF_OpenFontIndex() failed: %s", TTF_GetError());
        goto out;
    }
    emscripten_set_main_loop(main_loop, 0, 1);
    res = 0;
out:
    TTF_CloseFont(s_font);
    SDL_DestroyRenderer(s_renderer);
    SDL_DestroyWindow(s_window);
    TTF_Quit();
    SDL_Quit();
    return res;
}
