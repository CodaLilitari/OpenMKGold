/* Reconstruct one texel of a 2x or 4x ARGB1555 image in RGBA8 precision.
 * This code needs neither SDL nor an original disc for the synthetic tests.
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKG_HD_SAMPLE_H
#define MKG_HD_SAMPLE_H

#include <stdint.h>
#include <stdlib.h>

static int hd_clamp(int x, int lo, int hi) {
    return x < lo ? lo : x > hi ? hi : x;
}

static int hd_difference(uint32_t a, uint32_t b) {
    int d = 0;
    for (int k = 0; k < 4; k++, a >>= 8, b >>= 8) d += abs((int)(a & 255) - (int)(b & 255));
    return d;
}

/* Use a little of the local detail still present in the original page.
 * Gate it by the opposite neighbours. Leave padding, silhouettes and
 * isolated flecks alone, and cap the change at two 5-bit colour steps. */
static inline uint32_t hd_detail(const uint32_t *p, int stride, int sharp) {
    uint32_t c = *p, l = p[-1], r = p[1], u = p[-stride], d = p[stride];
    if (!((c & l & r & u & d) >> 24)) return c;
    int contrast = hd_difference(l, r) + hd_difference(u, d);
    int amount = hd_clamp(contrast, 0, 170) * sharp / 170;
    uint32_t result = c & 0xff000000u;
    for (int k = 0; k < 3; ++k, c >>= 8, l >>= 8, r >>= 8, u >>= 8, d >>= 8) {
        int v = c & 255;
        int neighbours = (l & 255) + (r & 255) + (u & 255) + (d & 255);
        int gain = hd_clamp((4 * v - neighbours) * amount / 400, -15, 15);
        result |= (uint32_t)hd_clamp(v + gain, 0, 255) << (k * 8);
    }
    return result;
}

/* fx and fy are distances in eighths of a source texel. Reflect the
 * cubic taps into each quadrant. Work in premultiplied colour and
 * unassociate only at the end. Limit each colour to the visible central
 * neighbours to avoid rings around type and eyes. */
static uint32_t hd_cubic(const uint32_t *src, int w, int h, int x, int y,
                         int dx, int dy, int fx, int fy) {
    /* Additive materials use RGB even when alpha is zero. Keep the
     * source padding between images, including its original colour.
     * Pulling nearby colours into it draws strips from adjacent effects. */
    if (!(src[y * w + x] >> 24)) return src[y * w + x];
    static const int taps[3][4] = {
        {-49, 987, 93, -7},   /* Catmull-Rom at 1/8, scaled by 1024 */
        {-9, 111, 29, -3},    /* original 2x taps at 1/4, scaled by 128 */
        {-75, 745, 399, -45}  /* 3/8, scaled by 1024 */
    };
    int coverage = 0, sum[3] = {0}, low[3] = {255, 255, 255}, high[3] = {0};
    uint32_t centre[4];
    for (int j = 0; j < 4; ++j) {
        const uint32_t *row = src + hd_clamp(y + (j - 1) * dy, 0, h - 1) * w;
        for (int i = 0; i < 4; ++i) {
            uint32_t colour = row[hd_clamp(x + (i - 1) * dx, 0, w - 1)];
            int local = i > 0 && i < 3 && j > 0 && j < 3;
            if (local) centre[2 * (j - 1) + (i - 1)] = colour;
            if (!(colour >> 24)) continue;
            int weight = taps[fx - 1][i] * taps[fy - 1][j];
            coverage += weight;
            for (int k = 0; k < 3; ++k, colour >>= 8) {
                int v = (int)(colour & 255);
                sum[k] += v * weight;
                if (local) {
                    if (v < low[k]) low[k] = v;
                    if (v > high[k]) high[k] = v;
                }
            }
        }
    }
    if (low[0] > high[0]) return 0;

    /* Move a little weight along the more continuous diagonal, in
     * proportion to the evidence for it. The flat case is unchanged.
     * Opaque areas stay opaque, including slanted one-pixel strokes. */
    int a = hd_difference(centre[1], centre[2]), b = hd_difference(centre[0], centre[3]);
    int contrast = a - b, adjust;
    if (fx == 2) {
        adjust = hd_clamp(contrast, -240, 240) * (contrast > 0 ? 6 : 2);
    } else {
        /* Transfer equal weight between the diagonals without shifting
         * the sample in X or Y. Follow a line most closely when the
         * two diagonals disagree. Fixed-point even across CPU families. */
        int nearer = fx < fy ? fx : fy, farther = fx > fy ? fx : fy;
        int area = contrast > 0 ? nearer * (8 - farther) : fx * fy;
        adjust = (contrast * area * 64 / (64 + a + b)) * 65 * 256 / 100;
    }
    for (int i = 0; i < 4; i++) {
        uint32_t colour = centre[i];
        if (!(colour >> 24)) continue;
        int delta = (i == 0 || i == 3) ? adjust : -adjust;
        coverage += delta;
        for (int k = 0; k < 3; k++, colour >>= 8) sum[k] += delta * (int)(colour & 255);
    }
    /* The GPU can require all 255 units of alpha to keep a HUD texel.
     * Keep each one-bit silhouette. Smooth its screen coverage only after
     * the shader knows the alpha test, never in the PNG. */
    uint32_t result = centre[0] & 0xff000000u;
    for (int k = 0; k < 3; ++k) {
        int value = coverage > 0 ? (sum[k] + coverage / 2) / coverage : low[k];
        result |= (uint32_t)hd_clamp(value, low[k], high[k]) << (8 * k);
    }
    return result;
}

static inline uint32_t hd_sample(const uint32_t *src, int w, int h, int x, int y, int dx, int dy) {
    return hd_cubic(src, w, h, x, y, dx, dy, 2, 2);
}

/* Absolute coordinates in the 4x destination. */
static inline uint32_t hd_sample4(const uint32_t *src, int w, int h, int i, int j) {
    int dx = (i & 2) ? 1 : -1, dy = (j & 2) ? 1 : -1;
    return hd_cubic(src, w, h, i / 4, j / 4, dx, dy,
                    abs(2 * (i & 3) - 3), abs(2 * (j & 3) - 3));
}

#endif
