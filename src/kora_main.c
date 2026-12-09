/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "core.h"
#include "libscreen/screen.h"

#define ZX_ROOT "emulators:zx/"
#define PCM_CAPACITY 2048

static screen_t *screen;
static bool failed;
static bool keys[256];
static bool pressed[256];
static bool sound_enabled;
static short pcm[PCM_CAPACITY * 2];
static size_t pcm_frames;
static unsigned audio_phase;

static unsigned rgb565(uint16_t pixel) {
    unsigned r = (pixel >> 11) & 31;
    unsigned g = (pixel >> 5) & 63;
    unsigned b = pixel & 31;
    return ((r << 3 | r >> 2) << 16) | ((g << 2 | g >> 4) << 8) | (b << 3 | b >> 2);
}

static void video(const void *pixels, unsigned width, unsigned height, size_t pitch) {
    if (pixels == NULL || failed) {
        return;
    }
    if (screen->width != width || screen->height != height) {
        if (screen_resize(screen, width, height) != 0) {
            failed = true;
            return;
        }
    }
    for (unsigned y = 0; y < height; y++) {
        const uint16_t *src = (const uint16_t *)((const unsigned char *)pixels + y * pitch);
        unsigned *dst = screen->pixels + y * (screen->pitch / sizeof(*dst));
        for (unsigned x = 0; x < width; x++) {
            dst[x] = rgb565(src[x]);
        }
    }
    screen_damage(screen, 0, 0, (int)width, (int)height);
}

static size_t audio(const int16_t *samples, size_t frames) {
    if (sound_enabled) {
        /* 48000 / 44100 = 160 / 147. Carry the phase across callbacks. */
        for (size_t i = 0; i < frames; i++) {
            audio_phase += 160;
            while (audio_phase >= 147) {
                audio_phase -= 147;
                if (pcm_frames < PCM_CAPACITY) {
                    pcm[2 * pcm_frames] = samples[2 * i];
                    pcm[2 * pcm_frames + 1] = samples[2 * i + 1];
                    pcm_frames++;
                }
            }
        }
    }
    return frames;
}

static void play_audio(void) {
    if (pcm_frames != 0) {
        struct sound_info info;
        if (sound_info(&info) == 0 && info.queued_frames < info.queue_frames) {
            size_t available = info.queue_frames - info.queued_frames;
            size_t count = pcm_frames < available ? pcm_frames : available;
            if (sound_write(pcm, count) < 0) {
                sound_enabled = false;
            }
        }
        pcm_frames = 0;
    }
}

static bool down(unsigned hid) {
    return keys[hid] || pressed[hid];
}

static int16_t input(unsigned port, unsigned device, unsigned index, unsigned id) {
    /* Fuse assigns its physical Spectrum keyboard to the third port. */
    if (port != 2 || device != RETRO_DEVICE_KEYBOARD || index != 0) {
        return 0;
    }
    if (id >= RETROK_a && id <= RETROK_z) {
        return down(KEY_A + id - RETROK_a);
    }
    if (id >= RETROK_1 && id <= RETROK_9) {
        return down(0x1e + id - RETROK_1);
    }
    switch (id) {
    case RETROK_0: return down(0x27);
    case RETROK_RETURN: return down(KEY_ENTER);
    case RETROK_BACKSPACE: return down(0x2a);
    case RETROK_SPACE: return down(0x2c);
    case RETROK_SEMICOLON: return down(0x33);
    case RETROK_QUOTE: return down(0x34);
    case RETROK_COMMA: return down(0x36);
    case RETROK_PERIOD: return down(0x37);
    case RETROK_SLASH: return down(0x38);
    case RETROK_RIGHT: return down(0x4f);
    case RETROK_LEFT: return down(0x50);
    case RETROK_DOWN: return down(0x51);
    case RETROK_UP: return down(0x52);
    case RETROK_LCTRL: return down(KEY_LEFT_CTRL);
    case RETROK_RCTRL: return down(0xe4);
    case RETROK_LSHIFT: return down(0xe1);
    case RETROK_RSHIFT: return down(0xe5);
    default: return 0;
    }
}

static bool events(void) {
    struct input_event event;
    while (screen_event(screen, &event)) {
        if (event.type == SCREEN_EVENT_FOCUS_LOST) {
            memset(keys, 0, sizeof(keys));
            memset(pressed, 0, sizeof(pressed));
        } else if (event.keycode < sizeof(keys) && event.type == INPUT_EVENT_KEY_UP) {
            keys[event.keycode] = false;
        } else if (event.keycode < sizeof(keys) && event.type == INPUT_EVENT_KEY_DOWN &&
                   !(event.flags & INPUT_FLAG_REPEAT)) {
            if (event.keycode == KEY_ESCAPE) {
                return false;
            }
            keys[event.keycode] = pressed[event.keycode] = true;
        }
    }
    return true;
}

static unsigned char *read_asset(const char **path, const char *directory, size_t limit,
                                 size_t *size) {
    unsigned char *bytes = zx_read_file(*path, limit, size);
    if (bytes != NULL || strpbrk(*path, ":/") != NULL) {
        return bytes;
    }
    static char installed[KORA_PATH_MAX];
    int len = snprintf(installed, sizeof(installed), ZX_ROOT "%s/%s", directory, *path);
    if (len < 0 || (size_t)len >= sizeof(installed)) {
        return NULL;
    }
    *path = installed;
    return zx_read_file(*path, limit, size);
}

static void usage(FILE *stream) {
    fputs("Usage: gozx [--rom original|opense|PATH] [--mute] [IMAGE]\n", stream);
}

int main(int argc, char **argv) {
    const char *rom_path = ZX_ROOT "roms/original.rom";
    const char *image = NULL;
    bool mute = false;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--help") == 0) {
            usage(stdout);
            return 0;
        }
        if (strcmp(argv[i], "--mute") == 0) {
            mute = true;
        } else if (strcmp(argv[i], "--rom") == 0 && i + 1 < argc) {
            const char *rom = argv[++i];
            if (strcmp(rom, "opense") == 0) {
                rom_path = ZX_ROOT "roms/opense.rom";
            } else if (strcmp(rom, "original") == 0) {
                rom_path = ZX_ROOT "roms/original.rom";
            } else {
                rom_path = rom;
            }
        } else if (argv[i][0] != '-' && image == NULL) {
            image = argv[i];
        } else {
            usage(stderr);
            return 2;
        }
    }

    size_t rom_size = 0;
    unsigned char *rom = read_asset(&rom_path, "roms", ZX_ROM_SIZE, &rom_size);
    if (rom == NULL || rom_size != ZX_ROM_SIZE) {
        fprintf(stderr, "gozx: cannot read a 16 KiB ROM from %s\n", rom_path);
        free(rom);
        return 1;
    }
    struct retro_game_info game = {0};
    if (image != NULL) {
        game.data = read_asset(&image, "images", ZX_MEDIA_LIMIT, &game.size);
        game.path = image;
        if (game.data == NULL || !zx_media_valid(image, game.data, game.size)) {
            fprintf(stderr, "gozx: cannot use 48K TAP, TZX or Z80 image %s\n", image);
            free((void *)game.data);
            free(rom);
            return 1;
        }
    }

    int status = 1;
    struct sound_info info;
    sound_enabled = !mute && sound_info(&info) == 0 && info.channels == 2 && info.rate == 48000;
    if (!zx_core_start(rom, image != NULL ? &game : NULL, video, audio, input)) {
        fputs("gozx: Fuse could not start\n", stderr);
        goto done;
    }
    struct retro_system_av_info av;
    retro_get_system_av_info(&av);
    screen = screen_open_size("ZX Spectrum", av.geometry.base_width, av.geometry.base_height);
    if (screen == NULL || screen_watch_focus(screen) != 0) {
        fputs("gozx: a screen manager with keyboard focus events is required\n", stderr);
    } else {
        unsigned long frame_us = (unsigned long)(1000000.0 / av.timing.fps + 0.5);
        unsigned long next = uptime_us();
        while (!screen_gone(screen) && events() && !failed) {
            retro_run();
            play_audio();
            memset(pressed, 0, sizeof(pressed));
            next += frame_us;
            unsigned long now = uptime_us();
            if (next > now) {
                msleep((next - now + 999) / 1000);
            } else if (now - next > frame_us * 2) {
                next = now;
                msleep(0);
            }
        }
        status = failed || screen_gone(screen) ? 1 : 0;
    }
    zx_core_stop();
    if (screen != NULL) {
        screen_close(screen);
    }
done:
    free((void *)game.data);
    free(rom);
    return status;
}
