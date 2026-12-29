// Copyright (c) 2026, Oh Inseo
// SPDX-License-Identifier: BSD-2-Clause
// See LICENSE for details.
#include "yed_util.h"
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>

void yed::msg_impl(char const *func, char const *file, int line, char const *fmt, ...) {
    fprintf(stdout, "%s(%s:%d): ", func, file, line);

    va_list ap;
    va_start(ap, fmt);
    vfprintf(stdout, fmt, ap);
    va_end(ap);

    fprintf(stdout, "\n");
    fflush(stdout);
}
