// Copyright (c) 2026, Oh Inseo
// SPDX-License-Identifier: BSD-2-Clause
// See LICENSE for details.
#include "yed_topmenu.h"
#include "yed_draw.h"
#include "yed_menu.h"
#include "yed_prefs.h"
#include "yed_util.h"
#include <SDL3/SDL_error.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_keycode.h>
#include <SDL3/SDL_rect.h>
#include <SDL3/SDL_render.h>
#include <string.h>

static long s_selected_topmenu_idx = -1;

void yed::TOPMENU::render(SDL_Renderer *renderer) const {
    SDL_Rect viewport;
    if (!SDL_GetRenderViewport(renderer, &viewport)) {
        yed_msg("SDL_GetRenderViewport() failed: %s", SDL_GetError());
        return;
    }
    SDL_FRect rect = {0, 0, viewport.w, viewport.h};
    yed::draw_filled_rect(renderer, &rect, &MENU_BG_COLOR);
    long left = 0;
    for (size_t i = 0; i < this->len; i++) {
        long item_width = yed::draw_measure_text_width(this->items[i].name) + yed::TOPMENU_ITEM_PADDING * 2;
        SDL_FRect rect = {left, 0, item_width, viewport.h};
        if (i == s_selected_topmenu_idx) {
            yed::draw_filled_rect(renderer, &rect, &MENU_SELECTED_BG_COLOR);
        } else {
            yed::draw_filled_rect(renderer, &rect, &MENU_BG_COLOR);
        }
        yed::draw_text(renderer, this->items[i].name, left + yed::TOPMENU_ITEM_PADDING, 0, MENU_TEXT_COLOR);
        left += item_width;
    }
}
void yed::TOPMENU::handle_event(SDL_Rect const *viewport, SDL_Event const *event) const {
    SDL_Point point;
    switch (event->type) {
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
    case SDL_EVENT_MOUSE_BUTTON_UP:
        point.x = event->button.x;
        point.y = event->button.y;
        break;
    case SDL_EVENT_MOUSE_MOTION:
        point.x = event->motion.x;
        point.y = event->motion.y;
        break;
    case SDL_EVENT_KEY_DOWN:
        for (long i = 0; i < this->len; i++) {
            MENU const *menu = this->items[i].menu;
            for (long j = 0; j < menu->len; j++) {
                if (menu->items[j].shortcut_key == event->key.key && (menu->items[j].shortcut_key_mod & (SDL_KMOD_CTRL | SDL_KMOD_ALT | SDL_KMOD_SHIFT)) & event->key.mod) {
                    menu->items[j].perform_action();
                }
            }
        }
        return;
    default:
        return;
    }
    long left = 0;
    s_selected_topmenu_idx = -1;
    for (size_t i = 0; i < this->len; i++) {
        long item_width = yed::draw_measure_text_width(this->items[i].name) + yed::TOPMENU_ITEM_PADDING * 2;
        SDL_Rect rect = {left, 0, item_width, viewport->h};
        if (SDL_PointInRect(&point, &rect)) {
            switch (event->type) {
            case SDL_EVENT_MOUSE_BUTTON_DOWN:
                menu_open(this->items[i].menu, viewport->x + rect.x, viewport->y + viewport->h);
                s_selected_topmenu_idx = i;
                break;
            case SDL_EVENT_MOUSE_BUTTON_UP:
                s_selected_topmenu_idx = i;
                break;
            case SDL_EVENT_MOUSE_MOTION:
                s_selected_topmenu_idx = i;
                break;
            }
        }
        left += item_width;
    }
}