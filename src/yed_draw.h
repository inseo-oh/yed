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

namespace yed {

int draw_measure_text_width(std::string const &text);
int draw_get_line_height(void);
void draw_text(SDL_Renderer *renderer, std::string const &text, int x, int y, SDL_Color color);
void draw_filled_rect(SDL_Renderer *renderer, SDL_FRect const *rect, SDL_Color const *color);
YED_MUST_USE bool draw_init(void);
void draw_deinit();

}