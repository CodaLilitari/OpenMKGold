/* Software counterpart to the player's 640 by 480 overlay. This makes a
 * headless capture include the same roster, lobby and stage picker.
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifdef MKG_HEADLESS
#include "session.h"
#include "kr_gl.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

enum { W = 640, H = 480 };
static struct image {
    int w, h, smooth;
    uint8_t *bytes;
} art[256];
static unsigned count;
static uint32_t *pixels;
static uint32_t original[W * H];

static unsigned texture(unsigned w, unsigned h, const uint32_t *rgba, int smooth) {
    if (!rgba || !w || w > 4096 || !h || h > 4096 || count + 1 >= sizeof art / sizeof *art) return 0;
    unsigned size = w * h * 4;
    uint8_t *copy = malloc(size);
    if (!copy) return 0;
    memcpy(copy, rgba, size);
    art[++count] = (struct image){(int)w, (int)h, smooth, copy};
    return count;
}
unsigned kr_gl_overlay_texture(unsigned w, unsigned h, const uint32_t *rgba) {
    return texture(w, h, rgba, 0);
}
unsigned kr_gl_overlay_texture_linear(unsigned w, unsigned h, const uint32_t *rgba) {
    return texture(w, h, rgba, 1);
}

static int clip(int value, int limit) { return value < 0 ? 0 : value >= limit ? limit - 1 : value; }
static const uint8_t *texel(const struct image *img, int x, int y) {
    return img->bytes + (clip(y, img->h) * img->w + clip(x, img->w)) * 4;
}
static void sample(const struct image *img, float x, float y, uint8_t color[4]) {
    if (!img) { memset(color, 255, 4); return; }
    x *= img->w;
    y *= img->h;
    if (!img->smooth) {
        memcpy(color, texel(img, (int)x, (int)y), 4);
        return;
    }
    x -= 0.5f;
    y -= 0.5f;
    int left = (int)floorf(x), top = (int)floorf(y);
    x -= left;
    y -= top;
    const uint8_t *a = texel(img, left, top), *b = texel(img, left + 1, top);
    const uint8_t *c = texel(img, left, top + 1), *d = texel(img, left + 1, top + 1);
    for (int i = 0; i < 4; i++)
        color[i] = (uint8_t)((a[i] * (1-x) + b[i] * x) * (1-y) + (c[i] * (1-x) + d[i] * x) * y + 0.5f);
}

void kr_gl_overlay_blit_uv(unsigned id, float x, float y, float w, float h, float u0, float v0,
                           float u1, float v1, uint32_t tint) {
    if (!pixels || id > count || !w || !h) return;
    int l = clip((int)ceilf(fminf(x, x+w) - 0.5f), W+1), r = clip((int)ceilf(fmaxf(x, x+w) - 0.5f), W+1);
    int t = clip((int)ceilf(fminf(y, y+h) - 0.5f), H+1), b = clip((int)ceilf(fmaxf(y, y+h) - 0.5f), H+1);
    for (int j = t; j < b; j++) {
        float v = v0 + (v1 - v0) * ((j + 0.5f - y) / h);
        for (int i = l; i < r; i++) {
            float u = u0 + (u1 - u0) * ((i + 0.5f - x) / w);
            uint8_t src[4];
            sample(id ? &art[id] : NULL, u, v, src);
            unsigned alpha = (src[3] * (tint & 255u) + 127u) / 255u;
            if (!alpha) continue;
            uint32_t out = 0xff000000u, dst = pixels[j * W + i];
            for (int k = 0; k < 3; k++) {
                int shift = 16 - 8 * k;
                unsigned fg = (src[k] * (tint >> (shift + 8) & 255u) + 127u) / 255u;
                unsigned bg = dst >> shift & 255u;
                out |= ((fg * alpha + bg * (255 - alpha) + 127u) / 255u) << shift;
            }
            pixels[j * W + i] = out;
        }
    }
}
void kr_gl_overlay_blit(unsigned id, float x, float y, float w, float h, uint32_t tint) {
    kr_gl_overlay_blit_uv(id, x, y, w, h, 0, 0, 1, 1, tint);
}
void kr_gl_overlay_rect(float x, float y, float w, float h, uint32_t rgba) {
    kr_gl_overlay_blit(0, x, y, w, h, rgba);
}

static void band(float s0, float s1, float d0, float d1) {
    if (s1 <= s0 || d1 <= d0) return;
    for (int y = clip((int)roundf(d0), H+1); y < H && y < roundf(d1); y++) {
        float sy = s0 + (y + 0.5f - d0) * (s1 - s0) / (d1 - d0) - 0.5f;
        int j = (int)floorf(sy);
        unsigned q = (unsigned)((sy - j) * 256);
        for (int x = 0; x < W; x++) {
            uint32_t a = original[clip(j, H)*W + x], b = original[clip(j + 1, H)*W + x], out = 0xff000000u;
            for (int k = 0; k < 24; k += 8)
                out |= ((((a >> k & 255u) * (256 - q) + (b >> k & 255u) * q + 128) >> 8) << k);
            pixels[y*W + x] = out;
        }
    }
}

void kr_gl_overlay_repack_bands(float a, float b, float c, float d,
                                float e, float f, float g, float h) {
    if (!pixels) return;
    memcpy(original, pixels, sizeof original);
    memset(pixels, 0, sizeof original);
    band(a, b, c, d);
    band(e, f, g, h);
}
void kr_gl_overlay_repack_vertical(float split, float top, float bottom) {
    kr_gl_overlay_repack_bands(0, split, 0, top, split, H, bottom, H);
}
void mkg_composite(uint32_t *target) {
    pixels = target;
    if (!kr_overlay_classic_mode()) kr_overlay_run_draw();
    pixels = NULL;
}
#endif
