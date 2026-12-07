/* SPDX-License-Identifier: GPL-3.0-or-later */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vfs/vfs_implementation.h>

#include "libk/koraos.h"

libretro_vfs_implementation_file *retro_vfs_file_open_impl(const char *path, unsigned mode,
                                                           unsigned hints) {
    (void)hints;
    struct stat info;
    if (mode != RETRO_VFS_FILE_ACCESS_READ || stat(path, &info) != 0 || info.is_dir) {
        return NULL;
    }
    size_t size = strlen(path) + 1;
    libretro_vfs_implementation_file *file = malloc(sizeof(*file) + size);
    if (file == NULL) {
        return NULL;
    }
    file->fp = fopen(path, "rb");
    if (file->fp == NULL) {
        free(file);
        return NULL;
    }
    file->size = (int64_t)info.size;
    file->orig_path = (char *)(file + 1);
    memcpy(file->orig_path, path, size);
    return file;
}

int retro_vfs_file_close_impl(libretro_vfs_implementation_file *file) {
    int result = fclose(file->fp);
    free(file);
    return result;
}

int retro_vfs_file_error_impl(libretro_vfs_implementation_file *file) {
    return ferror(file->fp);
}

int64_t retro_vfs_file_size_impl(libretro_vfs_implementation_file *file) {
    return file->size;
}

int64_t retro_vfs_file_tell_impl(libretro_vfs_implementation_file *file) {
    return ftell(file->fp);
}

int64_t retro_vfs_file_seek_impl(libretro_vfs_implementation_file *file, int64_t offset, int mode) {
    int whence;
    switch (mode) {
    case RETRO_VFS_SEEK_POSITION_START: whence = SEEK_SET; break;
    case RETRO_VFS_SEEK_POSITION_CURRENT: whence = SEEK_CUR; break;
    case RETRO_VFS_SEEK_POSITION_END: whence = SEEK_END; break;
    default: return -1;
    }
    return fseek(file->fp, offset, whence) == 0 ? ftell(file->fp) : -1;
}

int64_t retro_vfs_file_read_impl(libretro_vfs_implementation_file *file, void *data, uint64_t len) {
    size_t got = fread(data, 1, len, file->fp);
    return ferror(file->fp) ? -1 : (int64_t)got;
}

const char *retro_vfs_file_get_path_impl(libretro_vfs_implementation_file *file) {
    return file->orig_path;
}

/* The pilot never opens host files for writes, renames or deletion. */
int64_t retro_vfs_file_truncate_impl(libretro_vfs_implementation_file *file, int64_t length) {
    (void)file;
    (void)length;
    return -1;
}

int64_t retro_vfs_file_write_impl(libretro_vfs_implementation_file *file, const void *data,
                                  uint64_t len) {
    (void)file;
    (void)data;
    (void)len;
    return -1;
}

int retro_vfs_file_flush_impl(libretro_vfs_implementation_file *file) {
    (void)file;
    return -1;
}

int retro_vfs_file_remove_impl(const char *path) {
    (void)path;
    return -1;
}

int retro_vfs_file_rename_impl(const char *old_path, const char *new_path) {
    (void)old_path;
    (void)new_path;
    return -1;
}

int retro_vfs_stat_impl(const char *path, int32_t *size) {
    struct stat info;
    if (stat(path, &info) != 0) {
        return 0;
    }
    if (size != NULL) {
        *size = (int32_t)info.size;
    }
    return RETRO_VFS_STAT_IS_VALID | (info.is_dir ? RETRO_VFS_STAT_IS_DIRECTORY : 0);
}

int retro_vfs_mkdir_impl(const char *path) {
    (void)path;
    return -1;
}

int retro_vfs_stat_64_impl(const char *path, int64_t *size) {
    struct stat info;
    if (stat(path, &info) != 0) {
        return 0;
    }
    if (size != NULL) {
        *size = (int64_t)info.size;
    }
    return RETRO_VFS_STAT_IS_VALID | (info.is_dir ? RETRO_VFS_STAT_IS_DIRECTORY : 0);
}
