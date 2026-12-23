// Copyright (c) 2026, Oh Inseo
// SPDX-License-Identifier: BSD-2-Clause
// See LICENSE for details.

#pragma once
#include <SDL_pixels.h>

#define EDITOR_LINE_NUMBER_PADDING 10 // Padding around line numbers on the left
#define EDITOR_CURSOR_WIDTH 1         // Width of the cursor

static const SDL_Color EDITOR_BG_COLOR = {0, 0, 0, 0};                       // Background color of the editor (default)
static const SDL_Color EDITOR_CURRENT_LINE_BG_COLOR = {89, 89, 89, 255};     // Background color of the editor (current line)
static const SDL_Color EDITOR_SELECTED_BG_COLOR = {92, 92, 0, 255};          // Background color of the editor (selected area)
static const SDL_Color EDITOR_TEXT_COLOR = {255, 255, 255, 255};             // Color of the text
static const SDL_Color EDITOR_LINE_NUM_COLOR = {150, 150, 150, 255};         // Color of the line number (default)
static const SDL_Color EDITOR_CURRENT_LINE_NUM_COLOR = {202, 202, 202, 255}; // Color of the line number (active)
