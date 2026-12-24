// Copyright (c) 2026, Oh Inseo
// SPDX-License-Identifier: BSD-2-Clause
// See LICENSE for details.
#pragma once
#include <stdbool.h>

#define YED_NO_RETURN __attribute__((noreturn))
#define YED_MUST_USE __attribute__((warn_unused_result))

void yed_msg_impl(char const *func, char const *file, int line, char const *fmt, ...);
#define yed_msg(...) yed_msg_impl(__func__, __FILE__, __LINE__, __VA_ARGS__)

YED_MUST_USE char *yed_str_dup(char const *str);
YED_MUST_USE bool yed_str_push(char **str, char const *piece);
YED_MUST_USE bool yed_str_push_char(char **str, char ch);
YED_MUST_USE bool yed_str_insert(char **str, int pos, char const *piece);
YED_MUST_USE bool yed_str_insert_char(char **str, int at, char ch);
YED_MUST_USE bool yed_str_remove(char **str, int from, int len);
YED_MUST_USE bool yed_str_remove_char(char **str, int at);
YED_MUST_USE char *yed_str_substr(char const *str, int from, int len);
YED_MUST_USE char *yed_str_substr_from(char const *str, int from);