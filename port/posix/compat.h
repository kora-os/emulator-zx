/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef GOZX_POSIX_COMPAT_H
#define GOZX_POSIX_COMPAT_H
#include <strings.h>
#include <stdio.h>
int fileno(FILE *stream);
char *strdup(const char *text);
#endif
