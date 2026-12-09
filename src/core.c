/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "core.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const unsigned char *gozx_rom;

static void poll_input(void) {
    /* The platform drains its event queue before each retro_run(). */
}

static bool environment(unsigned command, void *data) {
    switch (command) {
    case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT:
        return *(const enum retro_pixel_format *)data == RETRO_PIXEL_FORMAT_RGB565;
    case RETRO_ENVIRONMENT_GET_VARIABLE: {
        struct retro_variable *variable = data;
        if (!strcmp(variable->key, "fuse_machine")) {
            variable->value = "Spectrum 48K";
        } else if (!strcmp(variable->key, "fuse_auto_machine")) {
            variable->value = "disabled";
        } else if (!strcmp(variable->key, "fuse_fast_load")) {
            variable->value = "enabled";
        } else {
            return false;
        }
        return true;
    }
    case RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE:
        *(bool *)data = false;
        return true;
    case RETRO_ENVIRONMENT_SET_SUPPORT_NO_GAME:
    case RETRO_ENVIRONMENT_SET_GEOMETRY:
        return true;
    default:
        return false;
    }
}

bool zx_core_start(const unsigned char *rom, const struct retro_game_info *game,
                   retro_video_refresh_t video, retro_audio_sample_batch_t audio,
                   retro_input_state_t input) {
    if (retro_api_version() != RETRO_API_VERSION) {
        return false;
    }
    gozx_rom = rom;
    retro_set_environment(environment);
    retro_set_video_refresh(video);
    retro_set_audio_sample_batch(audio);
    retro_set_input_poll(poll_input);
    retro_set_input_state(input);
    retro_init();
    if (!retro_load_game(game)) {
        retro_deinit();
        gozx_rom = NULL;
        return false;
    }
    return true;
}

void zx_core_stop(void) {
    retro_unload_game();
    retro_deinit();
    gozx_rom = NULL;
}

static bool suffix_matches(const char *suffix, const char *expected) {
    while (*suffix && (tolower((unsigned char)*suffix) == *expected)) {
        suffix++;
        expected++;
    }
    return !*suffix && !*expected;
}

bool zx_media_valid(const char *path, const unsigned char *data, size_t size) {
    const char *suffix = strrchr(path, '.');
    if (suffix == NULL) {
        return false;
    }
    if (suffix_matches(suffix, ".tap")) {
        size_t offset = 0;
        while (offset + 2 <= size) {
            size_t block = data[offset] | ((size_t)data[offset + 1] << 8);
            offset += 2;
            if (block < 2 || block > size - offset) {
                return false;
            }
            offset += block;
        }
        return size != 0 && offset == size;
    }
    if (suffix_matches(suffix, ".tzx")) {
        return size > 10 && !memcmp(data, "ZXTape!\032", 8);
    }
    if (suffix_matches(suffix, ".z80") && size > 30) {
        if (data[6] || data[7]) {
            return true; /* Version 1 has a PC in the base header and is 48K. */
        }
        if (size <= 35) {
            return false;
        }
        unsigned extended = data[30] | ((unsigned)data[31] << 8);
        return (extended == 23 || extended == 54 || extended == 55) &&
               size > 32 + extended && data[34] == 0 && !(data[37] & 0x80);
    }
    return false;
}

unsigned char *zx_read_file(const char *path, size_t limit, size_t *size) {
    FILE *file = fopen(path, "rb");
    if (file == NULL) {
        return NULL;
    }
    unsigned char *data = NULL;
    if (fseek(file, 0, SEEK_END) == 0) {
        long length = ftell(file);
        if (length > 0 && (unsigned long)length <= limit && fseek(file, 0, SEEK_SET) == 0) {
            data = malloc((size_t)length);
            if (data != NULL && fread(data, 1, (size_t)length, file) == (size_t)length) {
                *size = (size_t)length;
            } else {
                free(data);
                data = NULL;
            }
        }
    }
    fclose(file);
    return data;
}
