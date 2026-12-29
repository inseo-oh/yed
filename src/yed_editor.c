// Copyright (c) 2026, Oh Inseo
// SPDX-License-Identifier: BSD-2-Clause
// See LICENSE for details.
#include "yed_editor.h"
#include "thirdparty/stb_ds.h"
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
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

//==============================================================================
// Line management
//==============================================================================
YED_MUST_USE static bool line_insert(YED_EDITOR *self, char const *initial_text, long at) {
    YED_EDITOR_LINE line;
    line.contents = yed_str_dup(initial_text);
    if (line.contents == NULL) {
        return false;
    }
    arrins(self->lines, at, line);
    return true;
}
YED_MUST_USE static bool line_add(YED_EDITOR *self, char const *initial_text) {
    YED_EDITOR_LINE line;
    line.contents = yed_str_dup(initial_text);
    if (line.contents == NULL) {
        return false;
    }
    arrpush(self->lines, line);
    return true;
}
static void line_clear(YED_EDITOR *self) {
    for (long i = 0; i < arrlen(self->lines); i++) {
        free(self->lines[i].contents);
    }
    arrfree(self->lines);
}
bool yed_editor_load_string(YED_EDITOR *self, char const *str) {
    YED_EDITOR loaded = {0};
    char const *line_start = str;
    while (*line_start != 0) {
        char const *line_end = strchr(line_start, '\n');
        if (line_end == NULL) {
            line_end = &line_start[strlen(line_start)];
        }
        size_t len = line_end - line_start;
        char *temp = calloc(len + 1, sizeof(*temp));
        if (temp == NULL) {
            goto fail;
        }
        memcpy(temp, line_start, len);
        if (!line_add(&loaded, temp)) {
            free(temp);
            goto fail;
        }
        free(temp);
        line_start = line_end;
        if (*line_start == '\n') {
            line_start++;
        }
    }
    if (line_start > str && line_start[-1] == '\n' && !line_add(&loaded, "")) {
        goto fail;
    }
    if (arrlen(loaded.lines) == 0 && !line_add(&loaded, "")) {
        goto fail;
    }
    line_clear(self);
    self->lines = loaded.lines;
    self->cursor = (YED_EDITOR_CURSOR){0, 0};
    self->select_cursor_start = (YED_EDITOR_CURSOR){0, 0};
    self->select_cursor_end = (YED_EDITOR_CURSOR){0, 0};
    self->mouse_button_down = false;
    self->is_selected = false;
    return true;
fail:
    line_clear(&loaded);
    return false;
}

//==============================================================================
// Cursor
//==============================================================================
static void cursor_move_column_to_valid_range(YED_EDITOR_CURSOR *self, YED_EDITOR *editor) {
    long len = strlen(editor->lines[self->line].contents);
    if (self->column <= len) {
        return;
    }
    self->column = len;
}
static bool cursor_next_line(YED_EDITOR_CURSOR *self, YED_EDITOR *editor) {
    self->line++;
    if (arrlen(editor->lines) <= self->line) {
        self->line = arrlen(editor->lines) - 1;
        return false;
    }
    cursor_move_column_to_valid_range(self, editor);
    return true;
}
static bool cursor_prev_line(YED_EDITOR_CURSOR *self, YED_EDITOR *editor) {
    self->line--;
    if (self->line < 0) {
        self->line++;
        return false;
    }
    cursor_move_column_to_valid_range(self, editor);
    return true;
}
static bool cursor_forward(YED_EDITOR_CURSOR *self, YED_EDITOR *editor) {
    self->column++;
    if (0 < self->column && editor->lines[self->line].contents[self->column - 1] == 0) {
        if (!cursor_next_line(self, editor)) {
            self->column--;
            return false;
        }
        self->column = 0;
        return false;
    }
    return true;
}
static bool cursor_backward(YED_EDITOR_CURSOR *self, YED_EDITOR *editor) {
    self->column--;
    if (self->column < 0) {
        if (!cursor_prev_line(self, editor)) {
            self->column++;
            return false;
        }
        self->column = strlen(editor->lines[self->line].contents);
    }
    return true;
}
static bool cursor_is_before(YED_EDITOR_CURSOR const *self, YED_EDITOR_CURSOR const *before) {
    if (self->line != before->line) {
        return self->line < before->line;
    }
    return self->column < before->column;
}
static bool cursor_is_after(YED_EDITOR_CURSOR const *self, YED_EDITOR_CURSOR const *after) {
    if (self->line != after->line) {
        return self->line > after->line;
    }
    return after->column < self->column;
}
static YED_EDITOR_CURSOR const *cursor_min(YED_EDITOR_CURSOR const *a, YED_EDITOR_CURSOR const *b) {
    if (cursor_is_before(a, b)) {
        return a;
    }
    return b;
}
static YED_EDITOR_CURSOR const *cursor_max(YED_EDITOR_CURSOR const *a, YED_EDITOR_CURSOR const *b) {
    if (cursor_is_after(a, b)) {
        return a;
    }
    return b;
}
static bool cursor_is_in_range(YED_EDITOR_CURSOR const *self, YED_EDITOR_CURSOR const *a, YED_EDITOR_CURSOR const *b) {
    if (self->column == a->column && self->line == a->line) {
        return true;
    }
    if (self->column == b->column && self->line == b->line) {
        return true;
    }
    YED_EDITOR_CURSOR const *first = cursor_min(a, b);
    YED_EDITOR_CURSOR const *last = cursor_max(a, b);
    return cursor_is_after(self, first) && cursor_is_before(self, last);
}

//==============================================================================
// Selection
//==============================================================================

static YED_EDITOR_CURSOR const *select_cursor_first(YED_EDITOR const *self) {
    return cursor_min(&self->select_cursor_start, &self->select_cursor_end);
}
static YED_EDITOR_CURSOR const *select_cursor_last(YED_EDITOR const *self) {
    return cursor_max(&self->select_cursor_start, &self->select_cursor_end);
}
YED_MUST_USE static bool remove_selected_chars(YED_EDITOR *self) {
    YED_EDITOR_CURSOR const *first = select_cursor_first(self);
    YED_EDITOR_CURSOR const *last = select_cursor_last(self);
    self->cursor = *first;
    if (first->line == last->line) {
        if (!yed_str_remove(&self->lines[first->line].contents, first->column, last->column - first->column + 1)) {
            return false;
        }
        return true;
    }
    // Remove from first line
    if (!yed_str_remove(&self->lines[first->line].contents, first->column, strlen(self->lines[first->line].contents) - first->column)) {
        return false;
    }
    // Append last line's contents to first line
    char *substr;
    if (last->column == strlen(self->lines[last->line].contents)) {
        substr = yed_str_substr_from(self->lines[last->line].contents, last->column);
    } else {
        substr = yed_str_substr_from(self->lines[last->line].contents, last->column + 1);
    }
    if (substr == NULL) {
        return false;
    }
    if (!yed_str_push(&self->lines[first->line].contents, substr)) {
        free(substr);
        return false;
    }
    free(substr);
    // Remove last and in-between lines
    long lines_to_remove = last->line - first->line;
    for (long i = 0; i < lines_to_remove; i++) {
        free(self->lines[first->line + 1].contents);
        arrdel(self->lines, first->line + 1);
    }
    return true;
}
YED_MUST_USE static char *get_selected_chars(YED_EDITOR *self) {
    YED_EDITOR_CURSOR const *first = select_cursor_first(self);
    YED_EDITOR_CURSOR const *last = select_cursor_last(self);
    if (first->line == last->line) {
        return yed_str_substr(self->lines[first->line].contents, first->column, last->column - first->column + 1);
    }
    // Get first line's contents
    char *s = yed_str_substr(self->lines[first->line].contents, first->column, strlen(self->lines[first->line].contents) - first->column);
    if (s == NULL) {
        goto fail;
    }
    if (!yed_str_push_char(&s, '\n')) {
        goto fail;
    }
    // Append in-between lines
    long lines_to_add = last->line - first->line - 1;
    for (long i = 0; i < lines_to_add; i++) {
        if (!yed_str_push(&s, self->lines[first->line + 1 + i].contents)) {
            goto fail;
        }
        if (!yed_str_push_char(&s, '\n')) {
            goto fail;
        }
    }
    // Append last line
    char *temp = yed_str_substr(self->lines[last->line].contents, 0, last->column + 1);
    if (temp == NULL) {
        goto fail;
    }
    if (!yed_str_push(&s, temp)) {
        free(temp);
        goto fail;
    }
    free(temp);
    return s;
fail:
    free(s);
    return NULL;
}

//==============================================================================
// Rendering
//==============================================================================
static long compute_line_number_area_width(YED_EDITOR *self) {
    char num_str[21];
    snprintf(num_str, sizeof(num_str), "%ld", (long)arrlen(self->lines));
    return yed_draw_measure_text_width(num_str) + (EDITOR_LINE_NUMBER_PADDING * 2);
}
static YED_EDITOR_CURSOR mouse_pos_to_cursor(YED_EDITOR *self, int mouse_x, int mouse_y) {
    mouse_x -= compute_line_number_area_width(self);
    if (mouse_x < 0) {
        mouse_x = 0;
    }
    long line_height = yed_draw_get_line_height();
    long cursor_line = mouse_y / line_height;
    if (arrlen(self->lines) <= cursor_line) {
        cursor_line = arrlen(self->lines) - 1;
    }
    YED_EDITOR_LINE const *line = &self->lines[cursor_line];
    long pos = 0;
    long cursor_column;
    for (cursor_column = 0; pos < mouse_x; cursor_column++) {
        char tmp_str[] = {line->contents[cursor_column], 0};
        if (tmp_str[0] == 0) {
            break;
        }
        long width = yed_draw_measure_text_width(tmp_str);
        pos += width;
    }
    YED_EDITOR_CURSOR cursor;
    cursor.column = cursor_column;
    cursor.line = cursor_line;
    return cursor;
}
static long cursor_pos_to_pixel_left(YED_EDITOR *self, YED_EDITOR_CURSOR const *cursor) {
    char *substr = yed_str_substr(self->lines[cursor->line].contents, 0, cursor->column);
    if (substr == NULL) {
        yed_msg("Ran out of memory while trying to compute pixel left");
        return -1;
    }
    long line_number_area_width = compute_line_number_area_width(self);
    long pixel_left = line_number_area_width + yed_draw_measure_text_width(substr);
    free(substr);
    return pixel_left;
}
void yed_editor_render(YED_EDITOR *self, SDL_Renderer *renderer) {
    long line_height = yed_draw_get_line_height();

    int cursor_line = self->cursor.line;

    // Draw line numbers =======================================================
    char num_str[21];
    long line_number_area_width = compute_line_number_area_width(self);
    for (long i = 0; i < arrlen(self->lines); i++) {
        snprintf(num_str, sizeof(num_str), "%ld", i + 1);
        long num_width = yed_draw_measure_text_width(num_str);
        SDL_FRect box_rect = {0, i * line_height, line_number_area_width, line_height};
        yed_draw_filled_rect(renderer, &box_rect, &EDITOR_BG_COLOR);
        yed_draw_text(renderer, num_str, line_number_area_width - EDITOR_LINE_NUMBER_PADDING - num_width, i * line_height, (i == cursor_line) ? EDITOR_LINE_NUM_COLOR : EDITOR_CURRENT_LINE_NUM_COLOR);
    }

    SDL_Rect viewport;
    if (!SDL_GetRenderViewport(renderer, &viewport)) {
        yed_msg("SDL_GetRenderViewport() failed: %s", SDL_GetError());
        return;
    }
    // Draw lines ==============================================================
    for (long i = 0; i < arrlen(self->lines); i++) {
        if (i == cursor_line) {
            // Draw line background ============================================
            SDL_FRect box_rect = {line_number_area_width, i * line_height, viewport.w - line_number_area_width, line_height};
            yed_draw_filled_rect(renderer, &box_rect, &EDITOR_CURRENT_LINE_BG_COLOR);
        }

        if (self->is_selected) {
            // Draw selection background =======================================
            YED_EDITOR_CURSOR const *first = select_cursor_first(self);
            YED_EDITOR_CURSOR const *last = select_cursor_last(self);
            YED_EDITOR_CURSOR after_last = *last;
            after_last.column++;
            if (first->line <= i && i <= last->line) {
                SDL_FRect sel_rect;
                if (i == first->line && i == last->line) {
                    long cursor_left = cursor_pos_to_pixel_left(self, first);
                    long cursor_right = cursor_pos_to_pixel_left(self, &after_last);
                    if (cursor_left < 0 || cursor_right < 0) {
                        break;
                    }
                    SDL_FRect r = {cursor_left, i * line_height, cursor_right - cursor_left, line_height};
                    sel_rect = r;
                } else if (i == first->line) {
                    long cursor_left = cursor_pos_to_pixel_left(self, first);
                    if (cursor_left < 0) {
                        break;
                    }
                    YED_EDITOR_CURSOR cursor_end = {first->line, strlen(self->lines[i].contents)};
                    long cursor_right = cursor_pos_to_pixel_left(self, &cursor_end);
                    if (cursor_right < 0) {
                        break;
                    }
                    SDL_FRect r = {cursor_left, i * line_height, cursor_right - cursor_left, line_height};
                    sel_rect = r;
                } else if (i == last->line) {
                    long cursor_right = cursor_pos_to_pixel_left(self, &after_last);
                    if (cursor_right < 0) {
                        break;
                    }
                    SDL_FRect r = {line_number_area_width, i * line_height, cursor_right - line_number_area_width, line_height};
                    sel_rect = r;
                } else {
                    SDL_FRect r = {line_number_area_width, i * line_height, yed_draw_measure_text_width(self->lines[i].contents), line_height};
                    sel_rect = r;
                }
                if (sel_rect.w == 0) {
                    sel_rect.w = yed_draw_measure_text_width(" ") / 2;
                }
                yed_draw_filled_rect(renderer, &sel_rect, &EDITOR_SELECTED_BG_COLOR);
            }
        }

        yed_draw_text(renderer, self->lines[i].contents, line_number_area_width, i * line_height, EDITOR_TEXT_COLOR);
        if (i == cursor_line && time(NULL) % 2 == 0) {
            // Draw cursor =====================================================
            long cursor_left = cursor_pos_to_pixel_left(self, &self->cursor);
            if (cursor_left < 0) {
                break;
            }
            SDL_FRect cursor_rect = {cursor_left, i * line_height, EDITOR_CURSOR_WIDTH, line_height};
            yed_draw_filled_rect(renderer, &cursor_rect, &EDITOR_TEXT_COLOR);
        }
    }
}

//==============================================================================
// Event handling
//==============================================================================

static YED_EDITOR *s_active_editor;
static void copy_action(void) {
    if (!s_active_editor->is_selected) {
        return;
    }
    char *s = get_selected_chars(s_active_editor);
    if (s == NULL) {
        yed_msg("Ran out of memory - could not get selected characters");
        return;
    }
    if (!SDL_SetClipboardText(s)) {
        yed_msg("SDL_SetClipboardText() failed: %s", SDL_GetError());
        free(s);
        return;
    }
    free(s);
}
static void cut_action(void) {
    if (!s_active_editor->is_selected) {
        return;
    }
    char *s = get_selected_chars(s_active_editor);
    if (s == NULL) {
        yed_msg("Ran out of memory - could not get selected characters");
        return;
    }
    if (!SDL_SetClipboardText(s)) {
        yed_msg("SDL_SetClipboardText() failed: %s", SDL_GetError());
        free(s);
        return;
    }
    free(s);
    s_active_editor->is_selected = false;
    if (!remove_selected_chars(s_active_editor)) {
        yed_msg("Ran out of memory - could not remove characters");
    }
}
static void paste_action(void) {
    char **lines = NULL;
    char *text = SDL_GetClipboardText();
    char *first_line_suffix = NULL;
    if (text == NULL) {
        yed_msg("SDL_GetClipboardText() failed: %s", SDL_GetError());
        goto fail;
    }
    YED_EDITOR *editor = s_active_editor;
    if (editor == NULL) {
        goto fail;
    }
    if (editor->is_selected) {
        editor->is_selected = false;
        if (!remove_selected_chars(editor)) {
            yed_msg("Ran out of memory - could not remove selection");
            goto fail;
        }
    }
    if (*text == 0) {
        goto fail;
    }

    long line_index = editor->cursor.line;
    long column = editor->cursor.column;
    first_line_suffix = yed_str_substr_from(editor->lines[line_index].contents, column);
    if (first_line_suffix == NULL) {
        yed_msg("Ran out of memory - could not paste clipboard text");
        goto fail;
    }
    char const *line_start = text;
    while (1) {
        char const *line_end = strchr(line_start, '\n');
        bool has_newline = line_end != NULL;
        if (!has_newline) {
            line_end = &line_start[strlen(line_start)];
        }
        size_t len = line_end - line_start;
        char *line = calloc(len + 1, sizeof(*line));
        if (line == NULL) {
            yed_msg("Ran out of memory - could not paste clipboard text");
            goto fail;
        }
        memcpy(line, line_start, len);
        arrpush(lines, line);
        if (!has_newline) {
            break;
        }
        line_start = line_end + 1;
    }

    char *first_line_text = yed_str_substr(editor->lines[line_index].contents, 0, column);
    if (first_line_text == NULL || !yed_str_push(&first_line_text, lines[0])) {
        yed_msg("Ran out of memory - could not paste clipboard text");
        free(first_line_text);
        goto fail;
    }
    if (arrlen(lines) == 1) {
        if (!yed_str_push(&first_line_text, first_line_suffix)) {
            yed_msg("Ran out of memory - could not paste clipboard text");
            free(first_line_text);
            goto fail;
        }
    } else if (!yed_str_push(&lines[arrlen(lines) - 1], first_line_suffix)) {
        yed_msg("Ran out of memory - could not paste clipboard text");
        free(first_line_text);
        goto fail;
    }
    free(editor->lines[line_index].contents);
    editor->lines[line_index].contents = first_line_text;
    for (long i = 1; i < arrlen(lines); i++) {
        if (!line_insert(editor, lines[i], line_index + i)) {
            yed_msg("Ran out of memory - could not paste clipboard text");
            break;
        }
    }
    if (arrlen(lines) == 1) {
        editor->cursor.line = line_index;
        editor->cursor.column = column + strlen(lines[0]);
    } else {
        editor->cursor.line = line_index + arrlen(lines) - 1;
        editor->cursor.column = strlen(lines[arrlen(lines) - 1]) - strlen(first_line_suffix);
    }
    for (long i = 0; i < arrlen(lines); i++) {
        free(lines[i]);
    }
    arrfree(lines);
    free(first_line_suffix);
    SDL_free(text);
    return;
fail:
    for (long i = 0; i < arrlen(lines); i++) {
        free(lines[i]);
    }
    arrfree(lines);
    free(first_line_suffix);
    SDL_free(text);
}

const YED_MENU_ITEM YED_MENU_ITEM_COPY = {"Copy", YED_MENU_ACTION_EXECUTE, copy_action, SDLK_C, SDL_KMOD_CTRL};
const YED_MENU_ITEM YED_MENU_ITEM_CUT = {"Cut", YED_MENU_ACTION_EXECUTE, cut_action, SDLK_X, SDL_KMOD_CTRL};
const YED_MENU_ITEM YED_MENU_ITEM_PASTE = {"Paste", YED_MENU_ACTION_EXECUTE, paste_action, SDLK_V, SDL_KMOD_CTRL};

static YED_MENU_ITEM const RMB_MENU_ITEMS[] = {
    {"Copy", YED_MENU_ACTION_EXECUTE, copy_action, SDLK_C, SDL_KMOD_CTRL},
    {"Cut", YED_MENU_ACTION_EXECUTE, cut_action, SDLK_X, SDL_KMOD_CTRL},
    {"Paste", YED_MENU_ACTION_EXECUTE, paste_action, SDLK_V, SDL_KMOD_CTRL},
};
static YED_MENU const RMB_MENU = {RMB_MENU_ITEMS, sizeof(RMB_MENU_ITEMS) / sizeof(*RMB_MENU_ITEMS)};

void yed_editor_handle_event(YED_EDITOR *self, SDL_Event const *event, SDL_Point viewport_origin) {
    s_active_editor = self;
    switch (event->type) {
    case SDL_EVENT_KEY_DOWN:
        // NOTE: We also accept KP inputs, because Safari loves to do them for *some reason*.
        switch (event->key.key) {
        case SDLK_RIGHT:
        case SDLK_KP_6:
            cursor_forward(&self->cursor, self);
            break;
        case SDLK_LEFT:
        case SDLK_KP_4:
            cursor_backward(&self->cursor, self);
            break;
        case SDLK_DOWN:
        case SDLK_KP_2:
            cursor_next_line(&self->cursor, self);
            break;
        case SDLK_UP:
        case SDLK_KP_8:
            cursor_prev_line(&self->cursor, self);
            break;
        case SDLK_BACKSPACE:
            if (self->is_selected) {
                self->is_selected = false;
                if (!remove_selected_chars(self)) {
                    goto oom;
                }
            } else if (0 < self->cursor.column) {
                if (!yed_str_remove_char(&self->lines[self->cursor.line].contents, self->cursor.column - 1)) {
                    goto oom;
                }
                cursor_backward(&self->cursor, self);
            } else if (0 < self->cursor.line) {
                long new_cursor_column = strlen(self->lines[self->cursor.line - 1].contents);
                if (!yed_str_push(&self->lines[self->cursor.line - 1].contents, self->lines[self->cursor.line].contents)) {
                    goto oom;
                }
                arrdel(self->lines, self->cursor.line);
                cursor_prev_line(&self->cursor, self);
                self->cursor.column = new_cursor_column;
            }
            break;
        case SDLK_RETURN: {
            char *substr_after = yed_str_substr_from(self->lines[self->cursor.line].contents, self->cursor.column);
            char *substr_before = yed_str_substr(self->lines[self->cursor.line].contents, 0, self->cursor.column);
            if (substr_after == NULL || substr_before == NULL) {
                free(substr_after);
                free(substr_before);
                goto oom;
            }
            if (!line_insert(self, substr_after, self->cursor.line + 1)) {
                free(substr_after);
                free(substr_before);
                goto oom;
            }
            free(self->lines[self->cursor.line].contents);
            self->lines[self->cursor.line].contents = substr_before;
            cursor_next_line(&self->cursor, self);
            self->cursor.column = 0;
            break;
        }
        }
        break;
    case SDL_EVENT_TEXT_INPUT:
        if (self->is_selected) {
            self->is_selected = false;
            if (!remove_selected_chars(self)) {
                goto oom;
            }
        }
        if (!yed_str_insert(&self->lines[self->cursor.line].contents, self->cursor.column, event->text.text)) {
            goto oom;
        }
        cursor_forward(&self->cursor, self);
        break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
        self->cursor = mouse_pos_to_cursor(self, event->button.x, event->button.y);
        if (event->button.button == SDL_BUTTON_RIGHT) {
            yed_menu_open(&RMB_MENU, event->button.x + viewport_origin.x, event->button.y + viewport_origin.y);
        } else if (event->button.clicks == 1) {
            self->select_cursor_start = self->cursor;
            self->select_cursor_end = self->cursor;
            self->is_selected = false;
            self->mouse_button_down = true;
        } else {
            // Select the word around it
            char const *line = self->lines[self->cursor.line].contents;
            long word_first_pos = self->cursor.column, word_last_pos = self->cursor.column;
            for (long i = self->cursor.column; isalpha(line[i]) || isdigit(line[i]) || line[i] == '_'; i--) {
                word_first_pos = i;
            }
            for (long i = self->cursor.column; isalpha(line[i]) || isdigit(line[i]) || line[i] == '_'; i++) {
                word_last_pos = i;
            }
            self->select_cursor_start.column = word_first_pos;
            self->select_cursor_start.line = self->cursor.line;
            self->select_cursor_end.column = word_last_pos;
            self->select_cursor_end.line = self->cursor.line;
            self->is_selected = true;
        }
        break;
    case SDL_EVENT_MOUSE_BUTTON_UP:
        self->mouse_button_down = false;
        break;
    case SDL_EVENT_MOUSE_MOTION:
        if (self->mouse_button_down) {
            self->select_cursor_end = mouse_pos_to_cursor(self, event->motion.x, event->motion.y);
            self->is_selected = true;
        }
        break;
    }
    return;
oom:
    yed_msg("Ran out of memory - text operations could not be applied");
}
