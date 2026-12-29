// Copyright (c) 2026, Oh Inseo
// SPDX-License-Identifier: BSD-2-Clause
// See LICENSE for details.
#pragma once
#include <SDL3/SDL.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_keycode.h>
#include <SDL3/SDL_rect.h>
#include <SDL3/SDL_render.h>
#include <stdbool.h>
#include <stddef.h>
#include <string>

enum YED_MENU_ACTION_TYPE {
    YED_MENU_ACTION_EXECUTE,
};
struct YED_MENU_ITEM {
    std::string name;
    YED_MENU_ACTION_TYPE action_type;
    void (*action_value)(void);
    SDL_Keycode shortcut_key;
    SDL_Keymod shortcut_key_mod;
    void perform_action() const;
};
struct YED_MENU {
    YED_MENU_ITEM const *items;
    size_t len;
};

void yed_menu_open(YED_MENU const *menu, long left, long top);
void yed_menu_render(SDL_Renderer *renderer);
bool yed_menu_handle_event(SDL_Event const *event); // Returns whether further event handling should be stopped.
