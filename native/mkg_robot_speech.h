/* Mortal Kombat Gold US V1.006. Build local announcer clips from the
 * player's MENU.KAT, FX.KAT and CH_SUBZ.KAT, plus fighting samples
 * from CH_SEKT.KAT. All cuts are in decoded
 * samples at 11025 Hz. No disc data or learned voice model is embedded.
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKG_ROBOT_SPEECH_H
#define MKG_ROBOT_SPEECH_H

#include "kr/kr_disc.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    int x, step;
} mkg_speech_adpcm;

/* Same Yamaha ADPCM recurrence and low-nibble-first order as kr_mixer.c. */
static int mkg_speech_step(mkg_speech_adpcm *d, unsigned code) {
    static const int scale[8] = {230, 230, 230, 230, 307, 409, 512, 614};
    int mag = code & 7u;
    int change = (2 * mag + 1) * d->step / 8;
    d->x += (code & 8u) ? -change : change;
    if (d->x > 32767) d->x = 32767;
    if (d->x < -32768) d->x = -32768;
    d->step = d->step * scale[mag] / 256;
    if (d->step < 127) d->step = 127;
    if (d->step > 24576) d->step = 24576;
    return d->x;
}

typedef struct {
    int16_t line[34000], clip[24514];
    uint8_t sectors[8 * 2048];
    unsigned used;
} mkg_speech_work;

static uint32_t mkg_speech_word(const uint8_t *p) {
    return p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

/* Read only the required directory entry and compressed sample sectors.
 * Each tuple is a zero-based bank index and the expected ADPCM byte count. */
enum { SAY_SUB, SAY_JAREK, SAY_BARAKA, SAY_CYRAX, SAY_MILEENA, SAY_SEKTOR,
       SAY_SUPERB, SAY_SUB_WINS, SAY_SEKTOR_FIGHT };

static int mkg_speech_load(mkg_speech_work *w, unsigned which) {
    static const struct { unsigned index, length; } clips[] = {
        {16,6119}, {28,6067}, {75,7326}, {76,6672}, {79,5920}, {80,5712},
        {133,6272}, {22,12257},
        {9,6350}, {10,3641}, {11,4361}, {12,5461}, {13,6181},
        {14,4699}, {15,4276}, {16,2498}, {17,4784}, {18,2286}
    };
    static const struct { const char *name; unsigned bytes, count; } banks[] = {
        {"MENU.KAT",518184,82}, {"FX.KAT",1016312,182}, {"CH_SUBZ.KAT",281292,52},
        {"CH_SEKT.KAT",199060,37}
    };
    if (which >= sizeof clips / sizeof clips[0]) return 0;
    unsigned bank = which >= SAY_SEKTOR_FIGHT ? 3u :
                    which == SAY_SUPERB ? 1u : which == SAY_SUB_WINS ? 2u : 0u;
    unsigned header = 4 + 44 * clips[which].index;
    uint32_t lba, bytes;
    if (!kr_disc_find(banks[bank].name, &lba, &bytes) || bytes != banks[bank].bytes ||
        kr_disc_read(lba, 1, w->sectors) != 1 ||
        mkg_speech_word(w->sectors) != banks[bank].count ||
        header % 2048 + 44 > 2048) return 0;
    if (header >= 2048 && kr_disc_read(lba + header / 2048, 1, w->sectors) != 1) return 0;
    const uint8_t *entry = w->sectors + header % 2048;
    unsigned start = mkg_speech_word(entry + 4), length = mkg_speech_word(entry + 8);
    if (mkg_speech_word(entry) != 1 || length != clips[which].length ||
        mkg_speech_word(entry + 12) != 11025 || mkg_speech_word(entry + 20) != 4 ||
        start < 4 + 44 * banks[bank].count || start > bytes - length ||
        length > sizeof w->clip / 4) return 0;
    unsigned pos = start % 2048, count = (pos + length + 2047) / 2048;
    if (count > 8 || kr_disc_read(lba + start / 2048, count, w->sectors) != count) return 0;
    mkg_speech_adpcm d = {0,127};
    for (unsigned i = 0; i < length; ++i) {
        unsigned b = w->sectors[pos + i];
        w->clip[2*i]     = (int16_t)mkg_speech_step(&d, b & 15u);
        w->clip[2*i + 1] = (int16_t)mkg_speech_step(&d, b >> 4);
    }
    return (int)(2 * length);
}

/* Percent speed and gain. Positive overlap crossfades, negative adds a
 * gap in the zeroed buffer. */
static int mkg_speech_add(mkg_speech_work *w, unsigned which, unsigned first,
                          unsigned end, unsigned speed, int gain, int overlap) {
    unsigned length = (unsigned)mkg_speech_load(w, which);
    if (!length || first >= end || end > length || !speed || overlap > (int)w->used) return 0;
    unsigned n = ((end - first) * 100 + speed - 1) / speed;
    unsigned at = (unsigned)((int)w->used - overlap);
    if (at + n > sizeof w->line / sizeof w->line[0] || (int)n < overlap) return 0;
    for (unsigned j = 0; j < n; ++j) {
        unsigned p = j * speed, i = first + p / 100;
        int x = w->clip[i];
        if (i + 1 < end) x += (w->clip[i + 1] - x) * (int)(p % 100) / 100;
        x = x * gain / 100;
        if ((int)j < overlap)
            x = (w->line[at + j] * (overlap - (int)j) + x * (int)j) / overlap;
        if (x > 32767) x = 32767;
        if (x < -32768) x = -32768;
        w->line[at + j] = (int16_t)x;
    }
    w->used = at + n;
    return 1;
}

static void mkg_speech_release(mkg_speech_work *w, unsigned n) {
    for (unsigned j = 0; j < n && j < w->used; ++j) {
        int16_t *x = &w->line[w->used - j - 1];
        *x = (int16_t)(*x * (int)j / (int)n);
    }
}

static int mkg_speech_arrange(mkg_speech_work *w, int smoke, int wins) {
    if (smoke) {
        /* S, M, long O, final K. Use the release of Jarek's K. */
        if (!mkg_speech_add(w, SAY_SEKTOR, 0,1800,100,100,0) ||
            !mkg_speech_add(w, SAY_MILEENA,0,810,81,81,220) ||
            !mkg_speech_add(w, SAY_SUB,8050,10250,79,140,230) ||
            !mkg_speech_add(w, SAY_JAREK,5750,9500,100,93,175)) return 0;
        mkg_speech_release(w, 200);
        return !wins || mkg_speech_add(w, SAY_SUB_WINS,11870,24200,100,100,-420);
    }
    /* CY from Cyrax, B from Baraka, stressed ER from Superb. Preserve
     * the complete original name or victory phrase for Sub-Zero. */
    if (!mkg_speech_add(w, SAY_CYRAX,0,3920,100,100,0)) return 0;
    mkg_speech_release(w, 145);
    if (!mkg_speech_add(w, SAY_BARAKA,180,970,100,90,-40) ||
        !mkg_speech_add(w, SAY_SUPERB,3650,7760,100,64,230)) return 0;
    mkg_speech_release(w, 650);
    return wins ? mkg_speech_add(w, SAY_SUB_WINS,0,24514,100,100,-220)
                : mkg_speech_add(w, SAY_SUB,0,12238,100,100,-220);
}

/* The host mixer accepts PCM directly. Decode each line once, avoiding
 * a second lossy ADPCM pass and any allocation in guest sound memory. */
static unsigned mkg_robot_pcm(unsigned clip, int16_t *dst) {
    mkg_speech_work *w = calloc(1, sizeof *w);
    if (!w) return 0;
    unsigned n = 0;
    if (clip < 4) {
        if (mkg_speech_arrange(w, clip & 1u, clip >= 2))
            n = w->used;
    } else if (clip < 14) {
        n = (unsigned)mkg_speech_load(w, SAY_SEKTOR_FIGHT + clip - 4u);
    }
    if (n) memcpy(dst, clip < 4 ? w->line : w->clip, n * sizeof *dst);
    free(w);
    return n;
}
#endif
