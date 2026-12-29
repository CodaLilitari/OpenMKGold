/* US V1.006 1ST_READ.BIN, SHA-256
 * 0518524820d8a24d6978b494cf71a319635bbe6f8ad2c8941cf85bfa41d1e37a.
 * The recompiled player performs its original reads, sound and skip handling.
 * See docs/cinematics.md for the movie loop and audio clock checks.
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_cinema.h"
#include "kr/kr.h"
#include "kr/kr_disc.h"
#include "kr/kr_overlay.h"
#include "kr_gl.h"
#include <string.h>

#ifndef MKG_FILM_ORIGINAL
#include "mkg_enhancements.h"
#endif

extern void f_8c05e7e0(kr_ctx *c);
static struct mkg_cinema *film;
static uint32_t handle;

static uint32_t word(uint32_t address) {
    uint32_t value;
    if ((address & 3) || !kr_is_ram(address)) return 0;
    memcpy(&value, kr_ram + (address & 0xffffff), sizeof value);
    return value;
}

static void finish_movie(void) {
    mkg_cinema_close(film);
    film = NULL;
#ifdef MKG_FILM_ORIGINAL
    kr_overlay_register(NULL, NULL, NULL);
#endif
}

int mkg_cinema_draw(void) {
    if (!film) return 0;
    if (!word(0x8c21f048u) || kr_overlay_is_online()) {
        finish_movie();
        return 0;
    }
    /* The player can submit blank/loading frames before the texture or
     * stereo clock exists. Leave those alone. The picture submitted with
     * a given mixer reading is one frame ahead of the rounded 30 Hz tick. */
    uint32_t stream = word(handle + 48);
    if (!kr_is_ram(stream) || !word(handle + 72)) return 0;
    uint32_t rate = word(stream + 0x1e8), samples = word(stream + 0x1e4);
    if (rate != 44100 || samples > 44100 * 121) return 0;
    unsigned frame = (samples + 735) / 1470 + 1;
    const uint32_t *picture = mkg_cinema_picture(film, frame);
    if (picture && kr_gl_render_argb(picture, MKG_CINEMA_WIDTH, MKG_CINEMA_HEIGHT)) return 1;
    finish_movie();
    return 0;
}

#ifdef MKG_FILM_ORIGINAL
static void draw(void) { (void)mkg_cinema_draw(); }
#endif

void mkg_film_show(kr_ctx *c) {
    /* A wait in the original movie routine yields to another Dreamcast
     * thread. The C call can return long before playback ends. Only
     * retire a stream on exit from movie mode or at the next movie. */
    if (!c->resume) {
        if (film) finish_movie();
        uint32_t address = c->r[5], offset = address & 0xffffff;
        if (!kr_overlay_is_online() && kr_is_ram(address) && kr_is_ram(c->r[4]) &&
            offset <= 0x1000000 - 32 && memchr(kr_ram + offset, 0, 32)) {
            const char *name = (const char *)kr_ram + offset;
            uint32_t lba, bytes;
            if (kr_disc_find(name, &lba, &bytes))
                film = mkg_cinema_open(name, bytes, 0, NULL, NULL);
            if (film) {
                handle = c->r[4];
#ifdef MKG_FILM_ORIGINAL
                kr_overlay_register(draw, NULL, NULL);
#else
                mkg_enhancements_ensure_registered();
#endif
            }
        }
    }
    f_8c05e7e0(c);
}
