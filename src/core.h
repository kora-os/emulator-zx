/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef GOZX_CORE_H
#define GOZX_CORE_H

#include <libretro.h>

#define ZX_ROM_SIZE 16384
#define ZX_MEDIA_LIMIT (8u * 1024u * 1024u)

bool zx_core_start(const unsigned char *rom, const struct retro_game_info *game,
                   retro_video_refresh_t video, retro_audio_sample_batch_t audio,
                   retro_input_state_t input);
void zx_core_stop(void);
bool zx_media_valid(const char *path, const unsigned char *data, size_t size);
unsigned char *zx_read_file(const char *path, size_t limit, size_t *size);

#endif
