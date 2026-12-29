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
#include <sstream>
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
#include <string>

void yed::MENU_ITEM::perform_action() const {
    yed_msg("Perform action for menu item: %s", this->name.c_str());
    switch (this->action_type) {
    case yed::MENU_ACTION_EXECUTE:
        this->action_value();
        break;
    }
}

static std::string shortcut_key_to_string(yed::MENU_ITEM const *item) {
    std::stringstream ss;
    if (item->shortcut_key_mod & SDL_KMOD_CTRL) {
        ss << "Ctrl+";
    }
    if (item->shortcut_key_mod & SDL_KMOD_SHIFT) {
        ss << "Shift+";
    }
    if (item->shortcut_key_mod & SDL_KMOD_ALT) {
        ss << "Alt+";
    }
    // Unlikely, but do it for completeness.
    if (item->shortcut_key_mod & SDL_KMOD_GUI) {
        ss << "GUI+";
    }
    if (item->shortcut_key != 0) {
        ss << SDL_GetKeyName(item->shortcut_key);
    }
    return ss.str();
}
static long get_menu_width(yed::MENU const *menu) {
    long name_max_width = 0;
    long shortcut_max_width = 0;
    for (size_t i = 0; i < menu->len; i++) {
        yed::MENU_ITEM const *menu_item = &menu->items[i];
        long w = yed::draw_measure_text_width(menu_item->name);
        std::string shortcut_key = shortcut_key_to_string(menu_item);
        if (menu_item->shortcut_key) {
            long w = yed::draw_measure_text_width(shortcut_key);
            if (shortcut_max_width < w) {
                shortcut_max_width = w;
            }
        }
        if (name_max_width < w) {
            name_max_width = w;
        }
    }
    long menu_width = (name_max_width + shortcut_max_width) + (yed::MENU_PADDING * 2);
    if (shortcut_max_width != 0) {
        menu_width += yed::MENU_SPACE_BETWEEN_NAME_AND_SHORTCUT;
    }
    return menu_width;
}
static long get_menu_height(yed::MENU const *menu) {
    return menu->len * yed::draw_get_line_height();
}

static long s_menu_left = 10;
static long s_menu_top = 10;
static long s_selected_menu_idx = -1;
static yed::MENU const *s_active_menu = NULL;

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
        SDL_FRect rect = {s_menu_left, s_menu_top + (i * yed::draw_get_line_height()), menu_rect.w, yed::draw_get_line_height()};
        if (SDL_PointInRectFloat(&mouse_point, &rect)) {
            return i;
        }
    }
    return -1;
}

void yed::menu_open(yed::MENU const *menu, long left, long top) {
    s_active_menu = menu;
    s_menu_left = left;
    s_menu_top = top;
    s_selected_menu_idx = -1;
}
void yed::menu_render(SDL_Renderer *renderer) {
    if (s_active_menu == NULL) {
        return;
    }
    SDL_FRect menu_rect = get_menu_rect();
    yed::draw_filled_rect(renderer, &menu_rect, &yed::MENU_BG_COLOR);
    for (size_t i = 0; i < s_active_menu->len; i++) {
        yed::MENU_ITEM const *menu_item = &s_active_menu->items[i];
        if (s_selected_menu_idx == i) {
            SDL_FRect rect = {s_menu_left, s_menu_top + (i * yed::draw_get_line_height()), menu_rect.w, yed::draw_get_line_height()};
            yed::draw_filled_rect(renderer, &rect, &yed::MENU_SELECTED_BG_COLOR);
        }
        yed::draw_text(renderer, menu_item->name, s_menu_left + yed::MENU_PADDING, s_menu_top + (i * yed::draw_get_line_height()), yed::MENU_TEXT_COLOR);
        std::string shortcut_key = shortcut_key_to_string(menu_item);
        if (menu_item->shortcut_key) {
            long w = yed::draw_measure_text_width(shortcut_key);
            yed::draw_text(renderer, shortcut_key, s_menu_left + menu_rect.w - yed::MENU_PADDING - w, s_menu_top + (i * yed::draw_get_line_height()), yed::MENU_SHORTCUT_COLOR);
        }
    }
}
bool yed::menu_handle_event(SDL_Event const *event) {
    switch (event->type) {
    case SDL_EVENT_MOUSE_BUTTON_DOWN: {
        long menu_idx = mouse_pos_to_menu_idx(event->button.x, event->button.y);
        if (menu_idx != -1) {
            s_active_menu->items[menu_idx].perform_action();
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
