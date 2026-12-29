// Copyright (c) 2026, Oh Inseo
// SPDX-License-Identifier: BSD-2-Clause
// See LICENSE for details.
#include "yed_editor.h"
#include "yed_draw.h"
#include "yed_menu.h"
#include "yed_prefs.h"
#include "yed_util.h"
#include <SDL3/SDL_clipboard.h>
#include <SDL3/SDL_error.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_keycode.h>
#include <SDL3/SDL_mouse.h>
#include <SDL3/SDL_rect.h>
#include <SDL3/SDL_render.h>
#include <SDL3/SDL_stdinc.h>
#include <ctype.h>
#include <sstream>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <time.h>
#include <vector>

//==============================================================================
// Line management
//==============================================================================
void yed::EDITOR::line_insert(std::string const &initial_text, long at) {
    LINE line;
    line.contents = initial_text;
    this->lines.insert(this->lines.begin() + at, line);
}
void yed::EDITOR::line_add(std::string const &initial_text) {
    LINE line;
    line.contents = initial_text;
    this->lines.push_back(line);
}
void yed::EDITOR::line_clear() {
    this->lines.clear();
}
void yed::EDITOR::load_string(std::string const &str) {
    yed::EDITOR loaded;
    int line_start = 0;
    while (line_start < str.length()) {
        size_t line_end = str.find('\n', line_start);
        if (line_end == std::string::npos) {
            line_end = str.length();
        }
        size_t len = line_end - line_start;
        std::string temp = str.substr(line_start, len);
        loaded.line_add(temp);
        line_start = line_end;
        if (line_start < str.length() && str[line_start] == '\n') {
            line_start++;
        }
    }
    if (line_start != 0 && str[line_start - 1] == '\n') {
        loaded.line_add("");
    }
    if (loaded.lines.size() == 0) {
        loaded.line_add("");
    }
    this->line_clear();
    this->lines = loaded.lines;
    this->cursor = (yed::EDITOR_CURSOR){0, 0};
    this->select_cursor_start = (yed::EDITOR_CURSOR){0, 0};
    this->select_cursor_end = (yed::EDITOR_CURSOR){0, 0};
    this->mouse_button_down = false;
    this->is_selected = false;
}

//==============================================================================
// Cursor
//==============================================================================
void yed::EDITOR_CURSOR::move_column_to_valid_range(yed::EDITOR const &editor) {
    long len = editor.lines[this->line].contents.length();
    if (this->column <= len) {
        return;
    }
    this->column = len;
}
bool yed::EDITOR_CURSOR::next_line(yed::EDITOR const &editor) {
    this->line++;
    if (editor.lines.size() <= this->line) {
        this->line = editor.lines.size() - 1;
        return false;
    }
    this->move_column_to_valid_range(editor);
    return true;
}
bool yed::EDITOR_CURSOR::prev_line(yed::EDITOR const &editor) {
    this->line--;
    if (this->line < 0) {
        this->line++;
        return false;
    }
    this->move_column_to_valid_range(editor);
    return true;
}
bool yed::EDITOR_CURSOR::forward(yed::EDITOR const &editor) {
    this->column++;
    if (0 < this->column && editor.lines[this->line].contents[this->column - 1] == 0) {
        if (!this->next_line(editor)) {
            this->column--;
            return false;
        }
        this->column = 0;
        return false;
    }
    return true;
}
bool yed::EDITOR_CURSOR::backward(yed::EDITOR const &editor) {
    this->column--;
    if (this->column < 0) {
        if (!this->prev_line(editor)) {
            this->column++;
            return false;
        }
        this->column = editor.lines[this->line].contents.length();
    }
    return true;
}
bool yed::EDITOR_CURSOR::is_before(yed::EDITOR_CURSOR const &before) const {
    if (this->line != before.line) {
        return this->line < before.line;
    }
    return this->column < before.column;
}
bool yed::EDITOR_CURSOR::is_after(yed::EDITOR_CURSOR const &after) const {
    if (this->line != after.line) {
        return this->line > after.line;
    }
    return after.column < this->column;
}
yed::EDITOR_CURSOR const &yed::EDITOR_CURSOR::min(yed::EDITOR_CURSOR const &a, yed::EDITOR_CURSOR const &b) {
    if (a.is_before(b)) {
        return a;
    }
    return b;
}
yed::EDITOR_CURSOR const &yed::EDITOR_CURSOR::max(yed::EDITOR_CURSOR const &a, yed::EDITOR_CURSOR const &b) {
    if (a.is_after(b)) {
        return a;
    }
    return b;
}
bool yed::EDITOR_CURSOR::is_in_range(yed::EDITOR_CURSOR const &a, yed::EDITOR_CURSOR const &b) {
    if (this->column == a.column && this->line == a.line) {
        return true;
    }
    if (this->column == b.column && this->line == b.line) {
        return true;
    }
    yed::EDITOR_CURSOR const &first = this->min(a, b);
    yed::EDITOR_CURSOR const &last = this->max(a, b);
    return this->is_after(first) && this->is_before(last);
}

//==============================================================================
// Selection
//==============================================================================

yed::EDITOR_CURSOR const &yed::EDITOR::select_cursor_first() const {
    return yed::EDITOR_CURSOR::min(this->select_cursor_start, this->select_cursor_end);
}
yed::EDITOR_CURSOR const &yed::EDITOR::select_cursor_last() const {
    return yed::EDITOR_CURSOR::max(this->select_cursor_start, this->select_cursor_end);
}
void yed::EDITOR::remove_selected_chars() {
    yed::EDITOR_CURSOR const &first = this->select_cursor_first();
    yed::EDITOR_CURSOR const &last = this->select_cursor_last();
    this->cursor = first;
    if (first.line == last.line) {
        this->lines[first.line].contents.erase(first.column, last.column - first.column + 1);
        return;
    }
    // Remove from first line
    this->lines[first.line].contents.erase(first.column, this->lines[first.line].contents.length() - first.column);
    // Append last line's contents to first line
    std::string substr;
    if (last.column == this->lines[last.line].contents.length()) {
        substr = this->lines[last.line].contents.substr(last.column);
    } else {
        substr = this->lines[last.line].contents.substr(last.column + 1);
    }
    this->lines[first.line].contents += substr;
    // Remove last and in-between lines
    long lines_to_remove = last.line - first.line;
    for (long i = 0; i < lines_to_remove; i++) {
        this->lines.erase(this->lines.begin() + first.line + 1);
    }
}
std::string yed::EDITOR::get_selected_chars() const {
    yed::EDITOR_CURSOR const &first = this->select_cursor_first();
    yed::EDITOR_CURSOR const &last = this->select_cursor_last();
    if (first.line == last.line) {
        return this->lines[first.line].contents.substr(first.column, last.column - first.column + 1);
    }
    // Get first line's contents
    std::stringstream ss(this->lines[first.line].contents.substr(first.column, this->lines[first.line].contents.length() - first.column));
    ss << '\n';
    // Append in-between lines
    long lines_to_add = last.line - first.line - 1;
    for (long i = 0; i < lines_to_add; i++) {
        ss << this->lines[first.line + 1 + i].contents;
        ss << '\n';
    }
    // Append last line
    ss << this->lines[last.line].contents.substr(0, last.column + 1);
    return ss.str();
}

//==============================================================================
// Rendering
//==============================================================================
long yed::EDITOR::compute_line_number_area_width() const {
    char num_str[21];
    snprintf(num_str, sizeof(num_str), "%ld", (long)this->lines.size());
    return yed::draw_measure_text_width(num_str) + (EDITOR_LINE_NUMBER_PADDING * 2);
}
yed::EDITOR_CURSOR yed::EDITOR::mouse_pos_to_cursor(int mouse_x, int mouse_y) const {
    mouse_x -= this->compute_line_number_area_width();
    if (mouse_x < 0) {
        mouse_x = 0;
    }
    long line_height = yed::draw_get_line_height();
    long cursor_line = mouse_y / line_height;
    if (this->lines.size() <= cursor_line) {
        cursor_line = this->lines.size() - 1;
    }
    LINE const *line = &this->lines[cursor_line];
    long pos = 0;
    long cursor_column;
    for (cursor_column = 0; pos < mouse_x; cursor_column++) {
        char tmp_str[] = {line->contents[cursor_column], 0};
        if (tmp_str[0] == 0) {
            break;
        }
        long width = yed::draw_measure_text_width(tmp_str);
        pos += width;
    }
    yed::EDITOR_CURSOR cursor;
    cursor.column = cursor_column;
    cursor.line = cursor_line;
    return cursor;
}
long yed::EDITOR::cursor_pos_to_pixel_left(yed::EDITOR_CURSOR const &cursor) const {
    std::string substr = this->lines[cursor.line].contents.substr(0, cursor.column);
    long line_number_area_width = this->compute_line_number_area_width();
    long pixel_left = line_number_area_width + yed::draw_measure_text_width(substr);
    return pixel_left;
}
void yed::EDITOR::render(SDL_Renderer *renderer) {
    long line_height = yed::draw_get_line_height();

    int cursor_line = this->cursor.line;

    // Draw line numbers =======================================================
    char num_str[21];
    long line_number_area_width = this->compute_line_number_area_width();
    for (long i = 0; i < this->lines.size(); i++) {
        snprintf(num_str, sizeof(num_str), "%ld", i + 1);
        long num_width = yed::draw_measure_text_width(num_str);
        SDL_FRect box_rect = {0, i * line_height, line_number_area_width, line_height};
        yed::draw_filled_rect(renderer, &box_rect, &EDITOR_BG_COLOR);
        yed::draw_text(renderer, num_str, line_number_area_width - EDITOR_LINE_NUMBER_PADDING - num_width, i * line_height, (i == cursor_line) ? EDITOR_LINE_NUM_COLOR : EDITOR_CURRENT_LINE_NUM_COLOR);
    }

    SDL_Rect viewport;
    if (!SDL_GetRenderViewport(renderer, &viewport)) {
        yed_msg("SDL_GetRenderViewport() failed: %s", SDL_GetError());
        return;
    }
    // Draw lines ==============================================================
    for (long i = 0; i < this->lines.size(); i++) {
        if (i == cursor_line) {
            // Draw line background ============================================
            SDL_FRect box_rect = {line_number_area_width, i * line_height, viewport.w - line_number_area_width, line_height};
            yed::draw_filled_rect(renderer, &box_rect, &EDITOR_CURRENT_LINE_BG_COLOR);
        }

        if (this->is_selected) {
            // Draw selection background =======================================
            yed::EDITOR_CURSOR const &first = this->select_cursor_first();
            yed::EDITOR_CURSOR const &last = this->select_cursor_last();
            yed::EDITOR_CURSOR after_last = last;
            after_last.column++;
            if (first.line <= i && i <= last.line) {
                SDL_FRect sel_rect;
                if (i == first.line && i == last.line) {
                    long cursor_left = this->cursor_pos_to_pixel_left(first);
                    long cursor_right = this->cursor_pos_to_pixel_left(after_last);
                    if (cursor_left < 0 || cursor_right < 0) {
                        break;
                    }
                    SDL_FRect r = {cursor_left, i * line_height, cursor_right - cursor_left, line_height};
                    sel_rect = r;
                } else if (i == first.line) {
                    long cursor_left = this->cursor_pos_to_pixel_left(first);
                    if (cursor_left < 0) {
                        break;
                    }
                    yed::EDITOR_CURSOR cursor_end = {first.line, this->lines[i].contents.length()};
                    long cursor_right = this->cursor_pos_to_pixel_left(cursor_end);
                    if (cursor_right < 0) {
                        break;
                    }
                    SDL_FRect r = {cursor_left, i * line_height, cursor_right - cursor_left, line_height};
                    sel_rect = r;
                } else if (i == last.line) {
                    long cursor_right = this->cursor_pos_to_pixel_left(after_last);
                    if (cursor_right < 0) {
                        break;
                    }
                    SDL_FRect r = {line_number_area_width, i * line_height, cursor_right - line_number_area_width, line_height};
                    sel_rect = r;
                } else {
                    SDL_FRect r = {line_number_area_width, i * line_height, yed::draw_measure_text_width(this->lines[i].contents), line_height};
                    sel_rect = r;
                }
                if (sel_rect.w == 0) {
                    sel_rect.w = yed::draw_measure_text_width(" ") / 2;
                }
                yed::draw_filled_rect(renderer, &sel_rect, &EDITOR_SELECTED_BG_COLOR);
            }
        }

        yed::draw_text(renderer, this->lines[i].contents, line_number_area_width, i * line_height, EDITOR_TEXT_COLOR);
        if (i == cursor_line && time(NULL) % 2 == 0) {
            // Draw cursor =====================================================
            long cursor_left = this->cursor_pos_to_pixel_left(this->cursor);
            if (cursor_left < 0) {
                break;
            }
            SDL_FRect cursor_rect = {cursor_left, i * line_height, EDITOR_CURSOR_WIDTH, line_height};
            yed::draw_filled_rect(renderer, &cursor_rect, &EDITOR_TEXT_COLOR);
        }
    }
}

//==============================================================================
// Event handling
//==============================================================================

static yed::EDITOR *s_active_editor;
static void copy_action(void) {
    if (!s_active_editor->is_selected) {
        return;
    }
    std::string s = s_active_editor->get_selected_chars();
    if (!SDL_SetClipboardText(s.c_str())) {
        yed_msg("SDL_SetClipboardText() failed: %s", SDL_GetError());
        return;
    }
}
static void cut_action(void) {
    if (!s_active_editor->is_selected) {
        return;
    }
    std::string s = s_active_editor->get_selected_chars();
    if (!SDL_SetClipboardText(s.c_str())) {
        yed_msg("SDL_SetClipboardText() failed: %s", SDL_GetError());
        return;
    }
    s_active_editor->is_selected = false;
    s_active_editor->remove_selected_chars();
}
static void paste_action(void) {
    std::vector<std::string> lines;
    char *text_raw = SDL_GetClipboardText();
    std::string text;
    std::string first_line_suffix;
    long line_index, column;
    yed::EDITOR *editor = s_active_editor;
    std::string first_line_text;
    int line_start;

    if (editor == NULL) {
        goto fail;
    }
    if (text_raw == NULL) {
        yed_msg("SDL_GetClipboardText() failed: %s", SDL_GetError());
        goto fail;
    }
    text = text_raw;
    if (editor->is_selected) {
        editor->is_selected = false;
        editor->remove_selected_chars();
    }
    if (text.length() == 0) {
        goto fail;
    }
    line_index = editor->cursor.line;
    column = editor->cursor.column;
    first_line_suffix = editor->lines[line_index].contents.substr(column);
    line_start = 0;
    while (1) {
        int line_end = text.find('\n', line_start);
        bool has_newline = line_end != std::string::npos;
        if (!has_newline) {
            line_end = text.length();
        }
        size_t len = line_end - line_start;
        std::string line = text.substr(line_start, len);
        lines.push_back(line);
        if (!has_newline) {
            break;
        }
        line_start = line_end + 1;
    }

    first_line_text = editor->lines[line_index].contents.substr(0, column);
    first_line_text += lines[0];
    if (lines.size() == 1) {
        first_line_text += first_line_suffix;
    }
    lines[lines.size() - 1] += first_line_suffix;
    editor->lines[line_index].contents = first_line_text;
    for (long i = 1; i < lines.size(); i++) {
        editor->line_insert(lines[i], line_index + i);
    }
    if (lines.size() == 1) {
        editor->cursor.line = line_index;
        editor->cursor.column = column + lines[0].length();
    } else {
        editor->cursor.line = line_index + lines.size() - 1;
        editor->cursor.column = lines[lines.size() - 1].length() - first_line_suffix.length();
    }
    lines.clear();
    SDL_free(text_raw);
    return;
fail:
    lines.clear();
    SDL_free(text_raw);
}

const yed::MENU_ITEM yed::MENU_ITEM_COPY = {"Copy", yed::MENU_ACTION_EXECUTE, copy_action, SDLK_C, SDL_KMOD_CTRL};
const yed::MENU_ITEM yed::MENU_ITEM_CUT = {"Cut", yed::MENU_ACTION_EXECUTE, cut_action, SDLK_X, SDL_KMOD_CTRL};
const yed::MENU_ITEM yed::MENU_ITEM_PASTE = {"Paste", yed::MENU_ACTION_EXECUTE, paste_action, SDLK_V, SDL_KMOD_CTRL};

static yed::MENU_ITEM const RMB_MENU_ITEMS[] = {
    {"Copy", yed::MENU_ACTION_EXECUTE, copy_action, SDLK_C, SDL_KMOD_CTRL},
    {"Cut", yed::MENU_ACTION_EXECUTE, cut_action, SDLK_X, SDL_KMOD_CTRL},
    {"Paste", yed::MENU_ACTION_EXECUTE, paste_action, SDLK_V, SDL_KMOD_CTRL},
};
static yed::MENU const RMB_MENU = {RMB_MENU_ITEMS, sizeof(RMB_MENU_ITEMS) / sizeof(*RMB_MENU_ITEMS)};

void yed::EDITOR::handle_event(SDL_Event const *event, SDL_Point viewport_origin) {
    s_active_editor = this;
    switch (event->type) {
    case SDL_EVENT_KEY_DOWN:
        // NOTE: We also accept KP inputs, because Safari loves to do them for *some reason*.
        switch (event->key.key) {
        case SDLK_RIGHT:
        case SDLK_KP_6:
            this->cursor.forward(*this);
            break;
        case SDLK_LEFT:
        case SDLK_KP_4:
            this->cursor.backward(*this);
            break;
        case SDLK_DOWN:
        case SDLK_KP_2:
            this->cursor.next_line(*this);
            break;
        case SDLK_UP:
        case SDLK_KP_8:
            this->cursor.prev_line(*this);
            break;
        case SDLK_BACKSPACE:
            if (this->is_selected) {
                this->is_selected = false;
                this->remove_selected_chars();
            } else if (0 < this->cursor.column) {
                this->lines[this->cursor.line].contents.erase(this->cursor.column - 1, 1);
                this->cursor.backward(*this);
            } else if (0 < this->cursor.line) {
                long new_cursor_column = this->lines[this->cursor.line - 1].contents.length();
                this->lines[this->cursor.line - 1].contents += this->lines[this->cursor.line].contents;
                this->lines.erase(this->lines.begin() + this->cursor.line);
                this->cursor.prev_line(*this);
                this->cursor.column = new_cursor_column;
            }
            break;
        case SDLK_RETURN: {
            std::string substr_after = this->lines[this->cursor.line].contents.substr(this->cursor.column);
            std::string substr_before = this->lines[this->cursor.line].contents.substr(0, this->cursor.column);
            this->line_insert(substr_after, this->cursor.line + 1);
            this->lines[this->cursor.line].contents = substr_before;
            this->cursor.next_line(*this);
            this->cursor.column = 0;
            break;
        }
        }
        break;
    case SDL_EVENT_TEXT_INPUT:
        if (this->is_selected) {
            this->is_selected = false;
            this->remove_selected_chars();
        }
        this->lines[this->cursor.line].contents.insert(this->cursor.column, event->text.text);
        this->cursor.forward(*this);
        break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
        this->cursor = this->mouse_pos_to_cursor(event->button.x, event->button.y);
        if (event->button.button == SDL_BUTTON_RIGHT) {
            menu_open(&RMB_MENU, event->button.x + viewport_origin.x, event->button.y + viewport_origin.y);
        } else if (event->button.clicks == 1) {
            this->select_cursor_start = this->cursor;
            this->select_cursor_end = this->cursor;
            this->is_selected = false;
            this->mouse_button_down = true;
        } else {
            // Select the word around it
            std::string const &line = this->lines[this->cursor.line].contents;
            long word_first_pos = this->cursor.column, word_last_pos = this->cursor.column;
            for (long i = this->cursor.column; isalpha(line[i]) || isdigit(line[i]) || line[i] == '_'; i--) {
                word_first_pos = i;
            }
            for (long i = this->cursor.column; isalpha(line[i]) || isdigit(line[i]) || line[i] == '_'; i++) {
                word_last_pos = i;
            }
            this->select_cursor_start.column = word_first_pos;
            this->select_cursor_start.line = this->cursor.line;
            this->select_cursor_end.column = word_last_pos;
            this->select_cursor_end.line = this->cursor.line;
            this->is_selected = true;
        }
        break;
    case SDL_EVENT_MOUSE_BUTTON_UP:
        this->mouse_button_down = false;
        break;
    case SDL_EVENT_MOUSE_MOTION:
        if (this->mouse_button_down) {
            this->select_cursor_end = this->mouse_pos_to_cursor(event->motion.x, event->motion.y);
            this->is_selected = true;
        }
        break;
    }
    return;
}
