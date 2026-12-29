// Copyright (c) 2026, Oh Inseo
// SPDX-License-Identifier: BSD-2-Clause
// See LICENSE for details.
#include "yed_draw.h"
#include "yed_util.h"
#include <SDL3/SDL_error.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_pixels.h>
#include <SDL3/SDL_rect.h>
#include <SDL3/SDL_render.h>
#include <SDL3/SDL_surface.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <stdbool.h>
#include <stddef.h>
#include <string>

static const int FONT_SIZE = 16;
static TTF_Font *s_font = NULL;

int yed::draw_measure_text_width(std::string const &text) {
    int extent;
    if (!TTF_MeasureString(s_font, text.c_str(), 0, 0, &extent, NULL)) {
        return 0;
    }
    return extent;
}
int yed::draw_get_line_height(void) {
    return TTF_GetFontLineSkip(s_font);
}
void yed::draw_text(SDL_Renderer *renderer, std::string const &text, int x, int y, SDL_Color color) {
    if (text[0] == 0) {
        return;
    }
    SDL_Surface *surface = TTF_RenderText_Blended(s_font, text.c_str(), 0, color);
    SDL_Texture *texture;
    SDL_FRect dest;
    if (surface == NULL) {
        yed_msg("TTF_RenderUTF8_Blended() failed: %s", SDL_GetError());
        return;
    }
    texture = SDL_CreateTextureFromSurface(renderer, surface);
    dest.x = x;
    dest.y = y;
    dest.w = surface->w;
    dest.h = surface->h;
    SDL_DestroySurface(surface);
    if (texture == NULL) {
        yed_msg("SDL_CreateTextureFromSurface() failed: %s", SDL_GetError());
        return;
    }
    SDL_RenderTexture(renderer, texture, NULL, &dest);
    SDL_DestroyTexture(texture);
}
void yed::draw_filled_rect(SDL_Renderer *renderer, SDL_FRect const *rect, SDL_Color const *color) {
    SDL_SetRenderDrawColor(renderer, color->r, color->g, color->b, color->a);
    SDL_RenderFillRect(renderer, rect);
}
bool yed::draw_init(void) {
    if (!TTF_Init()) {
        yed_msg("TTF_Init() failed: %s", SDL_GetError());
        goto out;
    }
    s_font = TTF_OpenFont("./assets/NotoSansMono-Regular.ttf", FONT_SIZE);
    if (s_font == NULL) {
        yed_msg("TTF_OpenFontIndex() failed: %s", SDL_GetError());
        goto out;
    }
    return true;
out:
    TTF_CloseFont(s_font);
    TTF_Quit();
    SDL_Quit();
    return false;
}
void yed::draw_deinit() {
    TTF_CloseFont(s_font);
    TTF_Quit();
}