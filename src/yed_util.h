// Copyright (c) 2026, Oh Inseo
// SPDX-License-Identifier: BSD-2-Clause
// See LICENSE for details.
#pragma once
#include <stdbool.h>

#define YED_NO_RETURN __attribute__((noreturn))
#define YED_MUST_USE __attribute__((warn_unused_result))

namespace yed {

void msg_impl(char const *func, char const *file, int line, char const *fmt, ...);
#define yed_msg(...) yed::msg_impl(__func__, __FILE__, __LINE__, __VA_ARGS__)

} // namespace yed