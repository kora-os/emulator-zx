/* SPDX-License-Identifier: GPL-3.0-or-later */
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <strings.h>
#include <sys/time.h>
#include <unistd.h>

int strncasecmp(const char *a, const char *b, size_t limit) {
    while (limit-- != 0) {
        int left = tolower((unsigned char)*a++);
        int right = tolower((unsigned char)*b++);
        if (left != right || left == 0) {
            return left - right;
        }
    }
    return 0;
}

int strcasecmp(const char *a, const char *b) {
    return strncasecmp(a, b, (size_t)-1);
}

char *strdup(const char *text) {
    size_t size = strlen(text) + 1;
    char *copy = malloc(size);
    return copy == NULL ? NULL : memcpy(copy, text, size);
}

int access(const char *path, int mode) {
    struct stat status;
    return (mode == F_OK || mode == R_OK) && stat(path, &status) == 0 ? 0 : -1;
}

/* Fuse uses time differences only. KoraOS exposes a monotonic clock. */
int gettimeofday(struct timeval *time, void *zone) {
    (void)zone;
    unsigned long us = uptime_us();
    time->tv_sec = (long)(us / 1000000);
    time->tv_usec = (long)(us % 1000000);
    return 0;
}

/* The disabled Interface 1 serial peripherals cannot set host fd modes. */
int fcntl(int fd, int command, ...) {
    (void)fd;
    (void)command;
    errno = ENOSYS;
    return -1;
}

/* The core's getopt_long stub never consumes the synthetic argument vector. */
int optind = 1;

/* Flex uses this only to select its interactive lexer mode. */
int fileno(FILE *stream) {
    (void)stream;
    errno = EBADF;
    return -1;
}

/* Required by bzip2's buffer-only build for internal invariant failures. */
void bz_internal_error(int code) {
    fprintf(stderr, "gozx: bzip2 internal error %d\n", code);
    abort();
}
