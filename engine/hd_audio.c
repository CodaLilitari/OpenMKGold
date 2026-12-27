/* Disc pack for voices and effects. The stereo soundtrack has its own
 * streaming converter. It never needs to be ripped to prepare this pack.
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKG_HEADLESS
#include "hd_assets.h"
#include "mkg_robot_speech.h"
#include "kr/kr.h"
#include "kr/kr_mixer.h"

#include <SDL3/SDL.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

enum { OUTPUT = 48000, RADIUS = 80, TAPS = 2 * RADIUS, MAX_PCM = 131072, CUES = 14 };

/* The exact phase counts at 11025, 22050 and 31250 Hz are 640, 320
 * and 192. Store the first two in one table. No accumulated time error,
 * no per-clip setup cost and no processing delay added to the files. */
struct hd_audio {
    double kernel[640 + 192][TAPS];
    uint8_t keys[HD_SOUND_COUNT][32];
    unsigned used;
    int16_t pcm[MAX_PCM];
};

struct hd_audio *hd_sound_start(void) {
    struct hd_audio *audio = calloc(1, sizeof *audio);
    if (!audio) return NULL;
    const double pi = 3.141592653589793;
    for (int p = 0; p < 640 + 192; p++) {
        double fraction = p < 640 ? p / 640.0 : (p - 640) / 192.0;
        double *row = audio->kernel[p], sum = 0;
        for (int k = 0; k < TAPS; ++k) {
            double t = pi * (k - (RADIUS - 1) - fraction);
            double w = 0.42 + 0.5 * cos(t / RADIUS) + 0.08 * cos(2 * t / RADIUS);
            row[k] = (t == 0 ? 1.0 : sin(t) / t) * w;
            sum += row[k];
        }
        for (int k = 0; k < TAPS; ++k) row[k] /= sum;
    }
    return audio;
}

static void put16(uint8_t *p, unsigned n) {
    p[0] = (uint8_t)n;
    p[1] = (uint8_t)(n >> 8);
}

static void put32(uint8_t *p, uint32_t n) {
    put16(p, n);
    put16(p + 2, n >> 16);
}

/* Match the player's strict, mono PCM16 pack format. A narrow, continuous
 * knee leaves normal levels alone while catching intersample overshoot. */
static int wave(const char *path, struct hd_audio *audio, unsigned n, unsigned rate) {
    unsigned frames = (unsigned)(((uint64_t)n * OUTPUT + rate / 2) / rate);
    size_t size = 44u + frames * 2u;
    uint8_t *bytes = malloc(size);
    if (!bytes) return 0;
    memcpy(bytes, "RIFF", 4);
    put32(bytes + 4, (uint32_t)(size - 8));
    memcpy(bytes + 8, "WAVEfmt ", 8);
    put32(bytes + 16, 16);
    put16(bytes + 20, 1);
    put16(bytes + 22, 1);
    put32(bytes + 24, OUTPUT);
    put32(bytes + 28, OUTPUT * 2);
    put16(bytes + 32, 2);
    put16(bytes + 34, 16);
    memcpy(bytes + 36, "data", 4);
    put32(bytes + 40, frames * 2u);

    for (unsigned i = 0; i < frames; i++) {
        uint64_t time = (uint64_t)i * rate;
        int at = (int)(time / OUTPUT);
        unsigned phase = time % OUTPUT;
        const double *row = audio->kernel[rate == 31250 ? 640 + phase / 250 : phase / 75];
        int k = at < RADIUS - 1 ? RADIUS - 1 - at : 0;
        int end = (int)n - at + RADIUS - 1;
        if (end > TAPS) end = TAPS;
        double v = 0;
        for (; k < end; k++) v += audio->pcm[at + k - (RADIUS - 1)] * row[k];
        double above = fabs(v) - 31744.0;
        if (above > 0.0) v = copysign(31744.0 + 1022.0 * above / (above + 1022.0), v);
        put16(bytes + 44 + 2 * i, (uint16_t)(int)round(v));
    }
    int ok = SDL_SaveFile(path, bytes, size);
    free(bytes);
    return ok;
}

static int record(struct hd_job *job, struct hd_audio *audio, const void *data,
                  unsigned n, unsigned rate, int compressed) {
    if (!n || n > MAX_PCM || (rate != 11025 && rate != 22050 && rate != 31250)) return 0;
    uint8_t key[32];
    kr_sha256(data, compressed ? n / 2 : 2 * n, key);
    for (unsigned i = 0; i < audio->used; i++)
        if (!memcmp(key, audio->keys[i], 32)) return 1;
    if (audio->used >= HD_SOUND_COUNT) return 0;
    memcpy(audio->keys[audio->used++], key, 32);
    char name[69], path[HD_PATH];
    for (unsigned i = 0; i < 32; ++i) SDL_snprintf(name + 2 * i, 3, "%02x", (unsigned)key[i]);
    memcpy(name + 64, ".wav", 5);
    if (compressed) kr_mixer_decode_adpcm(data, n, audio->pcm);
    return hd_output(job, "sounds", name, path) && wave(path, audio, n, rate);
}

int hd_bank(struct hd_job *job, struct hd_audio *audio, const uint8_t *data, unsigned length) {
    if (length < 4) return 0;
    unsigned count = mkg_speech_word(data);
    if (!count || count > 256 || length < 4 + 44 * count) return 0;
    for (unsigned i = 0; i < count; ++i) {
        const uint8_t *entry = data + 4 + 44 * i;
        unsigned start = mkg_speech_word(entry + 4), size = mkg_speech_word(entry + 8);
        if (mkg_speech_word(entry) != 1 || mkg_speech_word(entry + 20) != 4 ||
            !size || size > MAX_PCM / 2 || start < 4 + 44 * count || start > length ||
            size > length - start ||
            !record(job, audio, data + start, 2 * size, mkg_speech_word(entry + 12), 1)) return 0;
    }
    return 1;
}

int hd_finish_cues(struct hd_job *job, struct hd_audio *audio) {
    if (audio->used != HD_SOUND_COUNT - CUES) return 0;
    for (unsigned i = 0; i < CUES; ++i) {
        unsigned n = mkg_robot_pcm(i, audio->pcm);
        if (!record(job, audio, audio->pcm, n, 11025, 0)) return 0;
    }
    return audio->used == HD_SOUND_COUNT;
}
#endif
