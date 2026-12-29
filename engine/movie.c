/* Playback of Gold's disc movies. The streams on V1.006 are 320 by 240
 * MPEG-1 pictures and stereo 44.1 kHz ADX, interleaved one packet per
 * sector. The two cursors run independently so even a very long ending
 * never has to fit in memory. Nothing is extracted to the file system.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "game.h"
#include "movie.h"
#include "mkg_cinema.h"
#include "kr/kr_disc.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

enum {
    WIDTH = 320, HEIGHT = 240, SAMPLES = 44100 / 60,
    SECTOR = 2048, SOUND = 0xC0, VIDEO = 0xE0
};
struct stream {
    uint32_t lba, remaining;
    unsigned channel, pos, end;
    uint8_t sector[SECTOR];
};
static uint32_t be16(const uint8_t *s) { return (uint32_t)s[0] << 8 | s[1]; }
static uint32_t be32(const uint8_t *s) { return be16(s) << 16 | be16(s + 2); }

/* Each MPEG-1 pack has its own system time. Skip its 12-byte pack header
 * and select the next payload of this channel, dropping any stuffing,
 * buffer size and optional presentation / decoding timestamps. */
static int packet(struct stream *input) {
    uint8_t *s = input->sector;
    while (input->remaining) {
        unsigned n = input->remaining < SECTOR ? input->remaining : SECTOR;
        if (kr_disc_read(input->lba, 1, s) != 1) return 0;
        input->remaining -= n;
        input->lba++;
        if (n < 19 || be32(s) != 0x1BA || be32(s + 12) != (0x100 | input->channel)) continue;
        unsigned end = 18 + be16(s + 16);
        if (end > n) return 0;
        unsigned k = 18;
        while (k < end && s[k] == 0xFF) k++;
        if (k < end && (s[k] & 0xC0) == 0x40) k += 2;
        if (k >= end) return 0;
        if (s[k] == 0x0F) k++;
        else if (s[k] >> 4 == 2) k += 5;
        else if (s[k] >> 4 == 3) k += 10;
        else return 0;
        if (k >= end) return 0;
        input->pos = k;
        input->end = end;
        return 1;
    }
    return 0;
}
static int read_bytes(struct stream *input, uint8_t *out, unsigned size) {
    while (size) {
        if (input->pos == input->end && !packet(input)) return 0;
        unsigned n = input->end - input->pos;
        if (n > size) n = size;
        memcpy(out, input->sector + input->pos, n);
        input->pos += n;
        out += n;
        size -= n;
    }
    return 1;
}

struct soundtrack {
    struct stream input;
    uint32_t samples;
    int coeff[2], last[2], older[2];
    unsigned pos;
    int16_t block[32][2];
};
static int audio_open(struct soundtrack *a, uint32_t lba, uint32_t bytes) {
    a->input = (struct stream){.lba = lba, .remaining = bytes, .channel = SOUND};
    uint8_t header[20];
    if (!read_bytes(&a->input, header, sizeof header) || be16(header) != 0x8000 ||
            header[4] != 3 || header[5] != 18 || header[6] != 4 || header[7] != 2 ||
            be32(header + 8) != 44100 || header[18] != 3) return 0;
    unsigned first = 4 + be16(header + 2);
    if (first < sizeof header || first > a->input.end - a->input.pos + sizeof header) return 0;
    a->input.pos += first - sizeof header;
    a->samples = be32(header + 12);
    if (!a->samples || a->samples > (bytes / 36) * 32) return 0;

    /* A second-order predictor with the high-pass cutoff stored in ADX. */
    double f = be16(header + 16) * (6.283185307179586 / 44100.0);
    double b = sqrt(2.0) - 1.0, z = sqrt(2.0) - cos(f);
    double p = (z - sqrt((z + b) * (z - b))) / b;
    a->coeff[0] = (int)(8192.0 * p);
    a->coeff[1] = (int)(-4096.0 * p * p);
    a->pos = 32;
    return 1;
}

static int audio_block(struct soundtrack *a) {
    uint8_t bytes[36];
    if (!read_bytes(&a->input, bytes, sizeof bytes)) return 0;
    for (unsigned ch = 0; ch < 2; ++ch) {
        const uint8_t *s = bytes + 18 * ch;
        int scale = (int)be16(s);
        if (scale & 0x8000) return 0;
        for (unsigned i = 0; i < 32; ++i) {
            int delta = (s[2 + i / 2] >> ((i & 1) ? 0 : 4)) & 15;
            if (delta >= 8) delta -= 16;
            int predicted = (a->last[ch] * a->coeff[0] + a->older[ch] * a->coeff[1]) >> 12;
            int value = predicted + scale * delta;
            if (value < -32768) value = -32768;
            if (value > 32767) value = 32767;
            a->older[ch] = a->last[ch];
            a->last[ch] = value;
            a->block[i][ch] = (int16_t)value;
        }
    }
    a->pos = 0;
    return 1;
}

/* Always submit a full video tick. A few clips end a fraction of a
 * millisecond early, so their final audio tick ends in digital silence. */
static int audio_tick(struct soundtrack *a, int16_t *out, unsigned left) {
    for (unsigned i = 0; i < SAMPLES; ++i) {
        if (i >= left) {
            memset(out + 2 * i, 0, 2 * (SAMPLES - i) * sizeof *out);
            break;
        }
        if (a->pos == 32 && !audio_block(a)) return 0;
        out[2 * i] = a->block[a->pos][0];
        out[2 * i + 1] = a->block[a->pos][1];
        a->pos++;
    }
    return 1;
}

#include "mkg_mpeg.h"

static unsigned starts(void) {
    /* Keep separate bits. Start on one pad must still register if the
     * other player has been holding it since before the movie. */
    return (mkg_pad_held(0) & 8) | ((mkg_pad_held(1) & 8) << 1);
}
struct screen {
    struct video video;
    uint32_t pixels[LUMA];
    int16_t stereo[2 * SAMPLES];
    struct mkg_cinema *pack;
    const uint32_t *hd;
    int preview;
};

static int present(struct screen *screen, struct soundtrack *audio, int can_skip) {
    unsigned held = starts();
    unsigned ticks = (audio->samples + SAMPLES - 1) / SAMPLES;
    for (unsigned i = 0; i < ticks; ++i) {
        if (screen) {
            if (!(i & 1)) {
                const struct image *picture = next_picture(&screen->video);
                if (!picture) break;
                /* Keep the small disc decoder at the same picture for
                 * immediate recovery if a later block fails validation. */
#ifndef MKG_HEADLESS
                screen->hd = mkg_cinema_picture(screen->pack, i / 2);
#endif
                if (!screen->hd || screen->preview)
                    convert(picture, screen->pixels, mkg_movie_refined());
            }
            if (!audio_tick(audio, screen->stereo, audio->samples - i * SAMPLES)) break;
        }
        const uint32_t *hd = screen ? screen->hd : NULL;
        /* Only in the Setup preview, hold A (Space or the bottom face
         * button) to compare the same picture with the disc decoder.
         * The two streams and the audio clock continue uninterrupted. */
        if (hd && screen->preview && ((mkg_pad_held(0) | mkg_pad_held(1)) & 4)) hd = NULL;
        if (!mkg_movie_present(hd ? hd : screen ? screen->pixels : NULL,
                               hd ? MKG_CINEMA_WIDTH : WIDTH, hd ? MKG_CINEMA_HEIGHT : HEIGHT,
                               screen ? screen->stereo : NULL, screen ? SAMPLES : 0)) break;
        unsigned now = starts();
        if (can_skip && (now & ~held)) return 1;
        held = now;
    }
    return 0;
}

static struct screen *open_screen(const char *name, uint32_t lba, uint32_t bytes,
                                  unsigned samples, const char *preview) {
    struct screen *screen = calloc(1, sizeof *screen);
    if (!screen) return NULL;
    screen->video.input = (struct stream){.lba = lba, .remaining = bytes, .channel = VIDEO};
    if (!video_open(&screen->video)) { free(screen); return NULL; }
#ifndef MKG_HEADLESS
    unsigned count = (samples + 2 * SAMPLES - 1) / (2 * SAMPLES);
    screen->preview = preview != NULL;
    screen->pack = mkg_cinema_open(name, bytes, count, NULL, preview);
#else
    (void)name; (void)samples; (void)preview;
#endif
    return screen;
}

static void close_screen(struct screen *screen) {
#ifndef MKG_HEADLESS
    if (screen) mkg_cinema_close(screen->pack);
#endif
    free(screen);
}

#ifndef MKG_HEADLESS
int mkg_preview_intro(const char *profile) {
    uint32_t lba, bytes;
    struct soundtrack audio = {0};
    if (!kr_disc_find("MVINTRO.SFD", &lba, &bytes) || !audio_open(&audio, lba, bytes)) return 0;
    struct screen *screen = open_screen("MVINTRO.SFD", lba, bytes, audio.samples, profile);
    int ok = screen && screen->pack;
    if (ok) {
        present(screen, &audio, 1);
        ok = screen->hd != NULL;
    }
    close_screen(screen);
    return ok;
}
#endif

GAME(8c05e320, mkg_play_movie) {
    uint32_t index = c->r[4];
    int can_skip = c->r[5] != 0;
    c->r[0] = 0;
    if (index >= 49) return;
    uint32_t address = REGISTER(0x8C21F050u + index * 4);
    if (!address) return;                           /* no film assigned */
    const char *name = port_view(address);
    size_t available = 0x1000000u - (address & 0xFFFFFFu);
    if (!memchr(name, 0, available < 64 ? available : 64)) return;
    uint32_t lba, bytes;
    if (!kr_disc_find(name, &lba, &bytes)) return;
    struct soundtrack audio = {0};
    if (!audio_open(&audio, lba, bytes)) return;

    /* Headless runs need only the ADX header. They use exactly the same
     * timebase and pad edges without decompressing pictures or samples. */
    struct screen *screen = NULL;
    if (!mkg_movie_headless()) {
        screen = open_screen(name, lba, bytes, audio.samples, NULL);
        if (!screen) return;
    }
    kr_call(c, 0x8C060920u);                       /* clears effects and pauses disc audio */
    REGISTER(0x8C2F2188u) = REGISTER(0x8C2F218Cu) = UINT32_MAX;
    REGISTER(0x8C21F048u) = 1;
    c->r[0] = (uint32_t)present(screen, &audio, can_skip);
    REGISTER(0x8C21F04Cu) = REGISTER(0x8C21F048u) = 0;
    close_screen(screen);
}
