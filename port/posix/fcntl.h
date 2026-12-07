/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef GOZX_FCNTL_H
#define GOZX_FCNTL_H
#include "libk/koraos.h"
#define FNDELAY 0x40000000
#define F_SETFL 4
int fcntl(int fd, int command, ...);
#endif
