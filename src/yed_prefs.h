// Copyright (c) 2026, Oh Inseo
// SPDX-License-Identifier: BSD-2-Clause
// See LICENSE for details.

#pragma once
#include <SDL3/SDL_pixels.h>

namespace yed {

static const int EDITOR_LINE_NUMBER_PADDING = 10; // Padding around line numbers on the left
static const int EDITOR_CURSOR_WIDTH = 1;         // Width of the cursor

static const int MENU_PADDING = 20;                         // Padding around the context menu
static const int MENU_SPACE_BETWEEN_NAME_AND_SHORTCUT = 20; // Space between name and shortcut text

static const SDL_Color EDITOR_BG_COLOR = {24, 26, 31, 255};                  // Background color of the editor (default)
static const SDL_Color EDITOR_CURRENT_LINE_BG_COLOR = {41, 45, 53, 255};     // Background color of the editor (current line)
static const SDL_Color EDITOR_SELECTED_BG_COLOR = {53, 77, 112, 255};        // Background color of the editor (selected area)
static const SDL_Color EDITOR_TEXT_COLOR = {224, 226, 230, 255};             // Color of the text
static const SDL_Color EDITOR_LINE_NUM_COLOR = {119, 126, 138, 255};         // Color of the line number (default)
static const SDL_Color EDITOR_CURRENT_LINE_NUM_COLOR = {210, 214, 222, 255}; // Color of the line number (active)

static const SDL_Color MENU_BG_COLOR = {48, 52, 59, 255};           // Background color of menu
static const SDL_Color MENU_SELECTED_BG_COLOR = {119, 45, 53, 255}; // Background color of menu
static const SDL_Color MENU_SHORTCUT_COLOR = {229, 192, 123, 255};  // Shortcut text color of menu
static const SDL_Color MENU_TEXT_COLOR = {224, 226, 230, 255};      // Text color of menu

} // namespace yed