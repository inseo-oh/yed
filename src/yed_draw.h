// Copyright (c) 2026, Oh Inseo
// SPDX-License-Identifier: BSD-2-Clause
// See LICENSE for details.
#pragma once
#include "yed_util.h"
#include <SDL3/SDL.h>
#include <SDL3/SDL_pixels.h>
#include <SDL3/SDL_rect.h>
#include <SDL3/SDL_render.h>
#include <stdbool.h>
#include <string>

int yed_draw_measure_text_width(std::string const &text);
int yed_draw_get_line_height(void);
void yed_draw_text(SDL_Renderer *renderer, std::string const &text, int x, int y, SDL_Color color);
void yed_draw_filled_rect(SDL_Renderer *renderer, SDL_FRect const *rect, SDL_Color const *color);
YED_MUST_USE bool yed_draw_init(void);
void yed_draw_deinit();
