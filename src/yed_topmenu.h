// Copyright (c) 2026, Oh Inseo
// SPDX-License-Identifier: BSD-2-Clause
// See LICENSE for details.
#pragma once
#include "yed_menu.h"
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_rect.h>
#include <SDL3/SDL_render.h>
#include <string.h>
#include <string>

namespace yed {

static const int TOPMENU_ITEM_PADDING = 5;

struct TOPMENU_ITEM {
    std::string name;
    MENU const *menu;
};

struct TOPMENU {
    TOPMENU_ITEM const *items;
    size_t len;

    void render(SDL_Renderer *renderer) const;
    void handle_event(SDL_Rect const *viewport, SDL_Event const *event) const;
};

} // namespace yed