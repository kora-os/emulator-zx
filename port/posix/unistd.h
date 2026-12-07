/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef GOZX_UNISTD_H
#define GOZX_UNISTD_H
#include <sys/types.h>
#define F_OK 0
#define R_OK 4
int access(const char *path, int mode);
char *realpath(const char *path, char *resolved);
#endif
