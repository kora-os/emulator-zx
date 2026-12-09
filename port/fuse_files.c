/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Fuse's auxiliary files for the 48K port. The frontend owns both the ROM
 * and the selected image, and Fuse owns its copy of the image. */
#include <stdlib.h>
#include <string.h>

#include "externs.h"
#include "compat.h"
#include "utils.h"
#include "fuse/lib/compressed/tape_48.h"

extern const unsigned char *gozx_rom;

typedef struct {
    const unsigned char *cursor;
    size_t size;
    size_t remaining;
} MemoryFile;

const compat_fd COMPAT_FILE_OPEN_FAILED = NULL;

static const unsigned char *asset(const char *path, size_t *size) {
    if (path[0] == '*' && tape_data != NULL && !strcmp(path, tape_wildcard)) {
        *size = tape_size;
        return tape_data;
    }
    if (!strcmp(path, "48.rom")) {
        *size = 16384;
        return gozx_rom;
    }
    if (!strcmp(path, "tape_48.szx")) {
        *size = sizeof(fuse_lib_compressed_tape_48_szx);
        return fuse_lib_compressed_tape_48_szx;
    }
    return NULL;
}

compat_fd compat_file_open(const char *path, int write) {
    size_t size;
    const unsigned char *data = write ? NULL : asset(path, &size);
    if (data == NULL) {
        return COMPAT_FILE_OPEN_FAILED;
    }
    MemoryFile *file = malloc(sizeof(*file));
    if (file != NULL) {
        *file = (MemoryFile){data, size, size};
    }
    return (compat_fd)file;
}

int compat_file_exists(const char *path) {
    size_t size;
    return asset(path, &size) != NULL;
}

off_t compat_file_get_length(compat_fd handle) {
    MemoryFile *file = (MemoryFile *)handle;
    return (off_t)file->size;
}

int compat_file_read(compat_fd handle, utils_file *result) {
    MemoryFile *file = (MemoryFile *)handle;
    if (result->length > file->remaining) {
        return 1;
    }
    memcpy(result->buffer, file->cursor, result->length);
    file->cursor += result->length;
    file->remaining -= result->length;
    return 0;
}

int compat_file_write(compat_fd handle, const unsigned char *bytes, size_t size) {
    (void)handle;
    (void)bytes;
    (void)size;
    return 1;
}

int compat_file_close(compat_fd handle) {
    free(handle);
    return 0;
}
