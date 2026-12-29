// Copyright (c) 2026, Oh Inseo
// SPDX-License-Identifier: BSD-2-Clause
// See LICENSE for details.
#include "yed_menu.h"
#include "yed_draw.h"
#include "yed_prefs.h"
#include "yed_util.h"
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_keycode.h>
#include <SDL3/SDL_rect.h>
#include <SDL3/SDL_render.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>

static char *shortcut_key_to_string(YED_MENU_ITEM const *item) {
    char *s = yed_str_dup("");
    if (s == NULL) {
        goto fail;
    }
    if (item->shortcut_key_mod & SDL_KMOD_CTRL) {
        if (!yed_str_push(&s, "Ctrl+")) {
            goto fail;
        }
    }
    if (item->shortcut_key_mod & SDL_KMOD_SHIFT) {
        if (!yed_str_push(&s, "Shift+")) {
            goto fail;
        }
    }
    if (item->shortcut_key_mod & SDL_KMOD_ALT) {
        if (!yed_str_push(&s, "Alt+")) {
            goto fail;
        }
    }
    // Unlikely, but do it for completeness.
    if (item->shortcut_key_mod & SDL_KMOD_GUI) {
        if (!yed_str_push(&s, "GUI+")) {
            goto fail;
        }
    }

    if (item->shortcut_key != 0) {
        if (!yed_str_push(&s, SDL_GetKeyName(item->shortcut_key))) {
            goto fail;
        }
    }
    return s;
fail:
    free(s);
    return NULL;
}
static long get_menu_width(YED_MENU const *menu) {
    long name_max_width = 0;
    long shortcut_max_width = 0;
    for (size_t i = 0; i < menu->len; i++) {
        YED_MENU_ITEM const *menu_item = &menu->items[i];
        long w = yed_draw_measure_text_width(menu_item->name);
        char *shortcut_key = shortcut_key_to_string(menu_item);
        if (shortcut_key != NULL) {
            long w = yed_draw_measure_text_width(shortcut_key);
            if (shortcut_max_width < w) {
                shortcut_max_width = w;
            }
            free(shortcut_key);
        }
        if (name_max_width < w) {
            name_max_width = w;
        }
    }
    long menu_width = (name_max_width + shortcut_max_width) + (MENU_PADDING * 2);
    if (shortcut_max_width != 0) {
        menu_width += MENU_SPACE_BETWEEN_NAME_AND_SHORTCUT;
    }
    return menu_width;
}
static long get_menu_height(YED_MENU const *menu) {
    return menu->len * yed_draw_get_line_height();
}

static long s_menu_left = 10;
static long s_menu_top = 10;
static long s_selected_menu_idx = -1;
static YED_MENU const *s_active_menu = NULL;

static SDL_FRect get_menu_rect() {
    long menu_width = get_menu_width(s_active_menu);
    long menu_height = get_menu_height(s_active_menu);
    SDL_FRect rect = {s_menu_left, s_menu_top, menu_width, menu_height};
    return rect;
}
static long mouse_pos_to_menu_idx(long mouse_x, long mouse_y) {
    if (s_active_menu == NULL) {
        return -1;
    }
    SDL_FRect menu_rect = get_menu_rect();
    SDL_FPoint mouse_point = {mouse_x, mouse_y};
    if (!SDL_PointInRectFloat(&mouse_point, &menu_rect)) {
        return -1;
    }
    for (size_t i = 0; i < s_active_menu->len; i++) {
        SDL_FRect rect = {s_menu_left, s_menu_top + (i * yed_draw_get_line_height()), menu_rect.w, yed_draw_get_line_height()};
        if (SDL_PointInRectFloat(&mouse_point, &rect)) {
            return i;
        }
    }
    return -1;
}

void yed_menu_open(YED_MENU const *menu, long left, long top) {
    s_active_menu = menu;
    s_menu_left = left;
    s_menu_top = top;
    s_selected_menu_idx = -1;
}
void yed_menu_render(SDL_Renderer *renderer) {
    if (s_active_menu == NULL) {
        return;
    }
    SDL_FRect menu_rect = get_menu_rect();
    yed_draw_filled_rect(renderer, &menu_rect, &MENU_BG_COLOR);
    for (size_t i = 0; i < s_active_menu->len; i++) {
        YED_MENU_ITEM const *menu_item = &s_active_menu->items[i];
        if (s_selected_menu_idx == i) {
            SDL_FRect rect = {s_menu_left, s_menu_top + (i * yed_draw_get_line_height()), menu_rect.w, yed_draw_get_line_height()};
            yed_draw_filled_rect(renderer, &rect, &MENU_SELECTED_BG_COLOR);
        }
        yed_draw_text(renderer, menu_item->name, s_menu_left + MENU_PADDING, s_menu_top + (i * yed_draw_get_line_height()), MENU_TEXT_COLOR);
        char *shortcut_key = shortcut_key_to_string(menu_item);
        if (shortcut_key != NULL) {
            long w = yed_draw_measure_text_width(shortcut_key);
            yed_draw_text(renderer, shortcut_key, s_menu_left + menu_rect.w - MENU_PADDING - w, s_menu_top + (i * yed_draw_get_line_height()), MENU_SHORTCUT_COLOR);
            free(shortcut_key);
        }
    }
}
void yed_menu_perform_action(YED_MENU_ITEM const *item) {
    yed_msg("Perform action for menu item: %s", item->name);
    switch (item->action_type) {
    case YED_MENU_ACTION_EXECUTE:
        item->action_value();
        break;
    }
}
bool yed_menu_handle_event(SDL_Event const *event) {
    switch (event->type) {
    case SDL_EVENT_MOUSE_BUTTON_DOWN: {
        long menu_idx = mouse_pos_to_menu_idx(event->button.x, event->button.y);
        if (menu_idx != -1) {
            YED_MENU_ITEM const *item = &s_active_menu->items[menu_idx];
            yed_menu_perform_action(item);
            s_active_menu = NULL;
            return true;
        }
        s_active_menu = NULL;
        return false;
    }
    case SDL_EVENT_MOUSE_MOTION:
        s_selected_menu_idx = mouse_pos_to_menu_idx(event->motion.x, event->motion.y);
        return false;
    }
    return false;
}
