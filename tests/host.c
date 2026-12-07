/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "../src/core.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned frames;
static unsigned width;
static unsigned height;
static size_t samples;
static uint16_t border;

static void video(const void *pixels, unsigned w, unsigned h, size_t pitch) {
    if (pixels != NULL && w >= 256 && h >= 192 && pitch >= 2 * w) {
        frames++;
        width = w;
        height = h;
        border = *(const uint16_t *)pixels;
    }
}

static size_t audio(const int16_t *pcm, size_t count) {
    if (pcm != NULL) {
        samples += count;
    }
    return count;
}

static int16_t input(unsigned port, unsigned device, unsigned index, unsigned id) {
    (void)port;
    (void)device;
    (void)index;
    (void)id;
    return 0;
}

int main(int argc, char **argv) {
    if (argc != 2 && argc != 3) {
        return 2;
    }
    size_t size = 0;
    unsigned char *rom = zx_read_file(argv[1], ZX_ROM_SIZE, &size);
    struct retro_game_info game = {0};
    if (argc == 3) {
        game.path = argv[2];
        game.data = zx_read_file(game.path, ZX_MEDIA_LIMIT, &game.size);
    }
    bool loaded = rom != NULL && size == ZX_ROM_SIZE &&
        (argc == 2 || (game.data != NULL && zx_media_valid(game.path, game.data, game.size))) &&
        zx_core_start(rom, argc == 3 ? &game : NULL, video, audio, input);
    if (loaded) {
        struct retro_system_av_info info;
        retro_get_system_av_info(&info);
        for (unsigned frame = 0; frame < (argc == 3 ? 500u : 100u); frame++) {
            retro_run();
        }
        loaded = frames > 0 && samples > 0 && info.timing.fps == 50 && info.timing.sample_rate == 44100;
        if (argc == 3) {
            unsigned red = (border >> 11) & 31;
            unsigned green = (border >> 5) & 63;
            bool snapshot = !strcmp(strrchr(game.path, '.'), ".z80");
            loaded = loaded && (snapshot ? green > 24 && red < 5 : red > 12 && green < 5);
        }
        zx_core_stop();
    }
    free((void *)game.data);
    free(rom);
    if (loaded) {
        printf("%ux%u, %u drawn frames, %zu stereo samples\n", width, height, frames, samples);
    } else {
        fprintf(stderr, "unexpected frame, timing or audio (border %#06x)\n", (unsigned)border);
    }
    return loaded ? 0 : 1;
}
