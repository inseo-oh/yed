// Copyright (c) 2026, Oh Inseo
// SPDX-License-Identifier: BSD-2-Clause
// See LICENSE for details.
#pragma once
#include "yed_menu.h"
#include "yed_util.h"
#include <SDL3/SDL.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_render.h>
#include <stdbool.h>

typedef struct {
    char *contents;
} YED_EDITOR_LINE;
typedef struct {
    long line, column;
} YED_EDITOR_CURSOR;

typedef struct {
    YED_EDITOR_LINE *lines;
    YED_EDITOR_CURSOR cursor;
    YED_EDITOR_CURSOR select_cursor_start;
    YED_EDITOR_CURSOR select_cursor_end;

    bool mouse_button_down : 1;
    bool is_selected : 1;
} YED_EDITOR;

YED_MUST_USE bool yed_editor_load_string(YED_EDITOR *self, char const *str);
void yed_editor_render(YED_EDITOR *self, SDL_Renderer *renderer);
void yed_editor_handle_event(YED_EDITOR *self, SDL_Event const *event, SDL_Point viewport_origin);

extern const YED_MENU_ITEM YED_MENU_ITEM_COPY;
extern const YED_MENU_ITEM YED_MENU_ITEM_CUT;
extern const YED_MENU_ITEM YED_MENU_ITEM_PASTE;
