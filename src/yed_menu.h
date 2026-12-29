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

namespace yed {

enum MENU_ACTION_TYPE {
    MENU_ACTION_EXECUTE,
};
struct MENU_ITEM {
    std::string name;
    MENU_ACTION_TYPE action_type;
    void (*action_value)(void);
    SDL_Keycode shortcut_key;
    SDL_Keymod shortcut_key_mod;
    void perform_action() const;
};
struct MENU {
    MENU_ITEM const *items;
    size_t len;
};

void menu_open(MENU const *menu, long left, long top);
void menu_render(SDL_Renderer *renderer);
bool menu_handle_event(SDL_Event const *event); // Returns whether further event handling should be stopped.

} // namespace yed