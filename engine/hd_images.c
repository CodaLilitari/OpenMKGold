/* Build local 2x replacements from the game's own IMG pages. Use the same
 * keys as a runtime texture dump. A dynamic recolour with a different key
 * is left to the game, never replaced with the wrong fighter's colours.
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKG_HEADLESS
#include "hd_assets.h"
#include "hd_sample.h"
#include "kr_texpack.h"
#include "mkg_hud_labels.h"

#include <SDL3/SDL.h>
#include <stdlib.h>
#include <string.h>

static unsigned word(const uint8_t *p) { return p[0] | (unsigned)p[1] << 8; }

/* Draw pages above slot nine are twiddled during upload. Reading them
 * back undoes the permutation, but their 5-bit expansion differs from
 * linear pages. See port/draw_textures.c and Katana's kr_texture.c. */
static unsigned expand(unsigned pixel, int linear) {
    unsigned channel = pixel & 31;
    return (channel << 3) | (linear ? 0 : channel >> 2);
}

static uint32_t argb(unsigned p, int linear) {
    return ((p & 0x8000) ? 0xff000000u : 0) | expand(p >> 10, linear) << 16 |
           expand(p >> 5, linear) << 8 | expand(p, linear);
}

static int save_page(struct hd_job *job, const uint32_t *src, int w, int h) {
    char name[KR_TEXPACK_NAME_MAX], path[HD_PATH];
    kr_texpack_name(name, w, h, kr_texpack_digest(w, h, src));
    if (!hd_output(job, "textures", name, path)) return 0;
    SDL_Surface *surface = SDL_CreateSurface(2 * w, 2 * h, SDL_PIXELFORMAT_ARGB8888);
    if (!surface) return 0;
    for (int j = 0; j < 2 * h; j++) {
        uint32_t *row = (uint32_t *)((uint8_t *)surface->pixels + j * surface->pitch);
        for (int i = 0; i < 2 * w; i++)
            row[i] = hd_sample(src, w, h, i / 2, j / 2, (i & 1) ? 1 : -1, (j & 1) ? 1 : -1);
    }
    int ok = SDL_SavePNG(surface, path);
    SDL_DestroySurface(surface);
    return ok;
}

/* The enhanced overlay adds two labels before its first upload. Include
 * both versions. Their keys differ so Classic keeps the unmodified sheet. */
static void enhanced_labels(uint32_t *src) {
    for (unsigned i = 0; i < SDL_arraysize(cyber_hud_labels); i++) {
        const cyber_hud_label *label = &cyber_hud_labels[i];
        for (int y = 0; y < 8; y++) {
            uint32_t *dst = src + (label->y + y) * 128 + label->x;
            for (unsigned j = 0; j < SDL_arraysize(label->spans); j++) {
                const uint8_t *s = label->spans[j];
                memcpy(dst + s[2], src + (s[1] + y) * 128 + s[0], s[3] * sizeof *src);
            }
        }
    }
}

int hd_images(struct hd_job *job, const char *name, const uint8_t *data, unsigned length) {
    if (length < 12 || memcmp(data, "0.1v", 4)) return 0;
    unsigned count = word(data + 8);
    if (!count) return length == 12;
    unsigned at = 32;
    for (unsigned i = 0; i < count; ++i) {
        if (at > length || length - at < 32) return 0;
        unsigned w = word(data + at), h = word(data + at + 2);
        at += 32;
        if (!w || !h || w > 512 || h > 512 || w * h * 2 > length - at) return 0;
        uint32_t *src = malloc(w * h * sizeof *src);
        if (!src) return 0;
        for (unsigned j = 0; j < w * h; ++j)
            src[j] = argb(word(data + at + j * 2), h != 512);
        int ok = save_page(job, src, (int)w, (int)h);
        if (ok && !i && w == 128 && h == 64 && !strcmp(name, "MK4FONTN.IMG")) {
            enhanced_labels(src);
            ok = save_page(job, src, (int)w, (int)h);
        }
        free(src);
        if (!ok) return 0;
        at += w * h * 2;
    }
    return at == length;
}
#endif
