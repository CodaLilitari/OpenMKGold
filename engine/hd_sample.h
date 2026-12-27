/* Reconstruct one texel of a double-size ARGB1555 image in RGBA8 precision.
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

/* At 2x the four output centres are a quarter texel from the input.
 * Reflect the same cubic taps into each quadrant. Work in premultiplied
 * colour and unassociate only at the end. Limit each colour to the
 * visible central neighbours to avoid rings around type and eyes. */
static uint32_t hd_sample(const uint32_t *src, int w, int h, int x, int y, int dx, int dy) {
    /* Additive materials use RGB even when alpha is zero. Keep the
     * source padding between images, including its original colour.
     * Pulling nearby colours into it draws strips from adjacent effects. */
    if (!(src[y * w + x] >> 24)) return src[y * w + x];
    static const int tap[] = {-9, 111, 29, -3};  /* Catmull-Rom at +1/4, scaled by 128 */
    int coverage = 0, sum[3] = {0}, low[3] = {255, 255, 255}, high[3] = {0};
    uint32_t centre[4];
    for (int j = 0; j < 4; ++j) {
        const uint32_t *row = src + hd_clamp(y + (j - 1) * dy, 0, h - 1) * w;
        for (int i = 0; i < 4; ++i) {
            uint32_t colour = row[hd_clamp(x + (i - 1) * dx, 0, w - 1)];
            int local = i > 0 && i < 3 && j > 0 && j < 3;
            if (local) centre[2 * (j - 1) + (i - 1)] = colour;
            if (!(colour >> 24)) continue;
            int weight = tap[i] * tap[j];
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
    int contrast = hd_difference(centre[1], centre[2]) - hd_difference(centre[0], centre[3]);
    int adjust = hd_clamp(contrast, -240, 240) * (contrast > 0 ? 6 : 2);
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

#endif
