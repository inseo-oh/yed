// Copyright (c) 2026, Oh Inseo
// SPDX-License-Identifier: BSD-2-Clause
// See LICENSE for details.
#pragma once
#include "yed_menu.h"
#include <SDL3/SDL.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_rect.h>
#include <SDL3/SDL_render.h>
#include <stdbool.h>
#include <string>
#include <vector>

namespace yed {

struct EDITOR;
struct EDITOR_CURSOR {
    long line, column;

    bool next_line(EDITOR const &editor);
    bool prev_line(EDITOR const &editor);
    bool forward(EDITOR const &editor);
    bool backward(EDITOR const &editor);
    bool is_before(EDITOR_CURSOR const &before) const;
    bool is_after(EDITOR_CURSOR const &after) const;
    static EDITOR_CURSOR const &min(EDITOR_CURSOR const &a, EDITOR_CURSOR const &b);
    static EDITOR_CURSOR const &max(EDITOR_CURSOR const &a, EDITOR_CURSOR const &b);
    bool is_in_range(EDITOR_CURSOR const &a, EDITOR_CURSOR const &b);

private:
    void move_column_to_valid_range(EDITOR const &editor);
};

struct EDITOR {
private:
    struct LINE {
        std::string contents;
    };

public:
    std::vector<LINE> lines;
    EDITOR_CURSOR cursor;
    bool is_selected : 1;
    bool mouse_button_down : 1;

    void load_string(std::string const &str);
    void render(SDL_Renderer *renderer);
    void handle_event(SDL_Event const *event, SDL_Point viewport_origin);
    void line_add(std::string const &initial_text);
    void line_insert(std::string const &initial_text, long at);
    void line_clear();
    std::string get_selected_chars() const;
    void remove_selected_chars();

private:
    EDITOR_CURSOR select_cursor_start;
    EDITOR_CURSOR select_cursor_end;

    EDITOR_CURSOR const &select_cursor_first() const;
    EDITOR_CURSOR const &select_cursor_last() const;
    long compute_line_number_area_width() const;
    EDITOR_CURSOR mouse_pos_to_cursor(int mouse_x, int mouse_y) const;
    long cursor_pos_to_pixel_left(EDITOR_CURSOR const &cursor) const;
};

extern const MENU_ITEM MENU_ITEM_COPY;
extern const MENU_ITEM MENU_ITEM_CUT;
extern const MENU_ITEM MENU_ITEM_PASTE;

} // namespace yed