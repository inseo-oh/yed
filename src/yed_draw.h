// Copyright (c) 2026, Oh Inseo
// SPDX-License-Identifier: BSD-2-Clause
// See LICENSE for details.
#pragma once
#include "yed_util.h"
#include <SDL.h>
#include <SDL_render.h>
#include <stdbool.h>

int yed_draw_measure_text_width(const char *text);
int yed_draw_get_line_height(void);
void yed_draw_text(SDL_Renderer *renderer, const char *text, int x, int y, SDL_Color color);
void yed_draw_filled_rect(SDL_Renderer *renderer, SDL_Rect const *rect, SDL_Color const *color);
YED_MUST_USE bool yed_draw_init(void);
void yed_draw_deinit();
