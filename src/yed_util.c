// Copyright (c) 2026, Oh Inseo
// SPDX-License-Identifier: BSD-2-Clause
// See LICENSE for details.
#include "yed_util.h"
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void yed_msg_impl(char const *func, char const *file, int line, char const *fmt, ...) {
    fprintf(stdout, "%s(%s:%d): ", func, file, line);

    va_list ap;
    va_start(ap, fmt);
    vfprintf(stdout, fmt, ap);
    va_end(ap);

    fprintf(stdout, "\n");
    fflush(stdout);
}

char *yed_str_dup(char const *str) {
    size_t str_len = strlen(str);
    size_t new_sz = str_len + 1;
    char *new_str = calloc(new_sz, sizeof(*new_str));
    if (new_str == NULL) {
        return NULL;
    }
    memcpy(new_str, str, str_len);
    new_str[str_len] = 0;
    return new_str;
}
bool yed_str_push(char **str, char const *piece) {
    size_t old_len = strlen(*str);
    size_t piece_len = strlen(piece);
    size_t new_sz = old_len + piece_len + 1;
    char *new_str = realloc(*str, new_sz * sizeof(*new_str));
    if (new_str == NULL) {
        return false;
    }
    memcpy(&new_str[old_len], piece, piece_len);
    new_str[new_sz - 1] = 0;
    *str = new_str;
    return true;
}
bool yed_str_push_char(char **str, char ch) {
    char s[] = {ch, 0};
    return yed_str_push(str, s);
}
bool yed_str_insert(char **str, int pos, char const *piece) {
    size_t old_len = strlen(*str);
    size_t piece_len = strlen(piece);
    size_t new_sz = old_len + piece_len + 1;
    char *new_str = calloc(new_sz, sizeof(*new_str));
    if (new_str == NULL) {
        return false;
    }
    snprintf(new_str, new_sz, "%.*s%s%s", pos, *str, piece, &(*str)[pos]);
    free(*str);
    *str = new_str;
    return true;
}
bool yed_str_insert_char(char **str, int at, char ch) {
    char temp_str[] = {ch, 0};
    return yed_str_insert(str, at, temp_str);
}
bool yed_str_remove(char **str, int from, int len) {
    size_t old_len = strlen(*str);
    size_t new_sz = old_len;
    char *new_str = calloc(new_sz, sizeof(*new_str));
    if (new_str == NULL) {
        return false;
    }
    snprintf(new_str, new_sz, "%.*s%s", from, *str, &(*str)[from + len]);
    free(*str);
    *str = new_str;
    return true;
}
bool yed_str_remove_char(char **str, int at) {
    return yed_str_remove(str, at, 1);
}
char *yed_str_substr(char const *str, int from, int len) {
    size_t new_sz = len + 1;
    char *new_str = calloc(new_sz, sizeof(*new_str));
    if (new_str == NULL) {
        return NULL;
    }
    snprintf(new_str, new_sz, "%.*s", len, &str[from]);
    return new_str;
}
char *yed_str_substr_from(char const *str, int from) {
    int len = strlen(str) - from;
    size_t new_sz = len + 1;
    char *new_str = calloc(new_sz, sizeof(*new_str));
    if (new_str == NULL) {
        return NULL;
    }
    snprintf(new_str, new_sz, "%s", &str[from]);
    return new_str;
}
