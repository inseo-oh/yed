// Copyright (c) 2026, Oh Inseo
// SPDX-License-Identifier: BSD-2-Clause
// See LICENSE for details.
#pragma once
#include "yed_menu.h"
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_rect.h>
#include <SDL3/SDL_render.h>
#include <string.h>

#define YED_TOPMENU_ITEM_PADDING 5

typedef struct {
    char const *name;
    YED_MENU const *menu;
} YED_TOPMENU_ITEM;
typedef struct {
    YED_TOPMENU_ITEM const *items;
    size_t len;
} YED_TOPMENU;

void yed_topmenu_render(YED_TOPMENU const *self, SDL_Renderer *renderer);
void yed_topmenu_handle_event(YED_TOPMENU const *self, SDL_Rect const *viewport, SDL_Event const *event);