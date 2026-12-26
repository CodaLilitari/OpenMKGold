/* The scene uses 15 texture pages. Five materials per page let a strip
 * change its blend without reloading the texture. The last two pages also
 * serve as full-size temporary surfaces.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "drawmath.h"
#include "draw_texture.h"

static void drawing_error(kr_ctx *c, int line, uint32_t reason) {
    c->r[4] = 0x8C17A404u;
    c->r[5] = line;
    c->r[6] = reason;
    port_call(c, 0x8C05F940u);
}

static void pages(kr_ctx *c, int temporary) {
    spend(ROUTINE);
    static const uint32_t prototypes[PAGE_MATERIALS] = {
        0x8C21FE40u, 0x8C220140u, 0x8C21FFC0u, 0x8C220080u, 0x8C21FF00u
    };
    int first = temporary ? 13 : 0;
    for (int page = 14; page >= first; --page) {
        if (page != 14) spend(temporary ? 63 : 81);
        uint32_t dimensions = 0x8C22020Cu + 8 * page;
        uint32_t surface = SURFACE_BASE + PAGE_SIZE_BYTES * page;
        c->r[4] = surface;
        c->r[5] = temporary ? 512 : REGISTER(dimensions);
        c->r[6] = temporary ? 512 : REGISTER(dimensions + 4);
        c->r[7] = page > 9 ? 0x100u : 0x900u;
        port_call_at(c, 0x8C02DC2Cu, temporary ? 0x8C05EFC4u : 0x8C05EE7Au);
        if (c->r[0]) drawing_error(c, temporary ? 275 : 244, 0x8C17A420u);
        for (unsigned i = 0; i < PAGE_MATERIALS; ++i) {
            c->r[4] = surface + SURFACE_BYTES + i * MATERIAL_SIZE;
            c->r[5] = prototypes[i];
            c->r[6] = 23;
            port_call_at(c, 0x8C178CB2u, (temporary ? 0x8C05EFDEu : 0x8C05EE94u) + 8 * i);
        }
        for (unsigned i = 0; i < PAGE_MATERIALS; ++i)
            REGISTER(surface + SURFACE_BYTES + 0x6C + i * MATERIAL_SIZE) = surface;
    }
}

PORT(8c05ee00, 4000000) { pages(c, 0); }
PORT(8c05ef80, 4000000) { pages(c, 1); }

PORT(8c05f0a0, 4000000) {
    spend(ROUTINE);
    for (int page = 14; page >= 13; --page) {
        if (page == 13) spend(13);
        c->r[4] = SURFACE_BASE + PAGE_SIZE_BYTES * page;
        port_call_at(c, 0x8C02E2A8u, 0x8C05F0C2u);
        if (c->r[0]) drawing_error(c, 299, 0x8C17A438u);
    }
}

/* Spread a ten-bit coordinate across the even bits. The texture's Morton
 * order has Y in the even positions, X in the odd ones. */
static uint32_t spread(uint32_t axis) {
    uint32_t bits = axis & 1023;
    bits = (bits | (bits << 8)) & 0x00ff00ffu;
    bits = (bits | (bits << 4)) & 0x0f0f0f0fu;
    bits = (bits | (bits << 2)) & 0x33333333u;
    return (bits | (bits << 1)) & 0x55555555u;
}

PORT(8c05f120, 24000000) {
    spend(ROUTINE);
    uint32_t src = c->r[4], dst = c->r[5];
    int32_t width = (int32_t)c->r[6], height = (int32_t)c->r[7];
    int32_t shift = GLOBAL(int32_t, c->r[15]) >> 4;
    for (int32_t y = 0; y < height; ++y) {
        if (y) spend(167);
        uint32_t row = spread(y);
        for (int32_t x = 0; x < width; ++x) {
            if (x) spend(86);
            uint32_t index = row | (spread(x) << 1);
            uint32_t offset = shift >= 0 ? index << (shift & 31) : (index >> 1) >> (~shift & 31);
            GLOBAL(uint8_t, dst + offset) = *(const uint8_t *)port_view(src);
            if (shift > 0) GLOBAL(uint8_t, dst + offset + 1) = *(const uint8_t *)port_view(src + 1);
            src += (uint32_t)shift + 1;
        }
    }
    if (height > 0) c->r[0] = width;
}

PORT(8c05f2c0, 32000000) {
    spend(ROUTINE);
    int32_t page = (int32_t)c->r[4];
    uint32_t surface = SURFACE_BASE + (uint32_t)page * PAGE_SIZE_BYTES;
    uint32_t source = c->r[5];
    if (page > 9) {
        uint32_t work = REGISTER(0x8C2F2194u);
        c->r[15] -= 28;
        REGISTER(c->r[15]) = 16;
        c->r[4] = source;
        c->r[5] = work;
        c->r[6] = c->r[7] = 512;
        port_call_at(c, 0x8C05F120u, 0x8C05F2ECu);
        c->r[15] += 28;
        source = work;
    }
    c->r[4] = surface;
    c->r[5] = source;
    c->r[6] = c->r[7] = 0;
    port_call_at(c, 0x8C02DE7Au, page > 9 ? 0x8C05F308u : 0x8C05F332u);
    if (c->r[0]) drawing_error(c, 404, 0x8C17A448u);
    for (unsigned i = 0; i < PAGE_MATERIALS; ++i) {
        c->r[4] = surface + SURFACE_BYTES + i * MATERIAL_SIZE;
        port_call_at(c, 0x8C02F400u, 0x8C05F350u + i * 8);
    }
}

/* Start an opaque material. The palette bank at +0x48 belongs to the
 * caller and must survive even when a context is reused. */
PORT(8c05f3c0, 2400) {
    spend(ROUTINE);
    uint32_t *m = port_edit(c->r[4], 144);
    uint32_t bank = m[18];
    memset(m, 0, 112);
    m[0] = 0x03f3ffffu;
    m[5] = 4;
    m[8] = 3;
    m[11] = 10;
    m[12] = 11;
    m[15] = 2;
    m[18] = bank;
    m[21] = 2;
    m[23] = 4;
    m[24] = 1;
    m[27] = c->r[5];
    for (int i = 28; i < 36; ++i) m[i] = kr_f_bits(1.0f);
    c->r[7] = 4;
    port_call_at(c, 0x8C02F400u, 0x8C05F43Cu);
}

/* Three vertices specify the background plane. */
enum { PLANE = 0x8C22BF10u, POINTS = 0x8C22BF24u };

PORT(8c05f460, 36) {
    spend(ROUTINE + 12);
    for (int i = 0; i < 3; ++i) {
        uint32_t point = POINTS + i * 32;
        REGISTER(PLANE + i * 4) = point;
        REGISTER(point) = i == 2 ? 0xf0000000u : 0xe0000000u;
        GLOBAL(struct vector, point + 4) = (struct vector){i == 2 ? 640.0f : 0, i == 1 ? 0 : 480.0f, 0.0002f};
        REGISTER(point + 24) = 0xff000000u;
    }
    c->r[0] = 0;
}

PORT(8c05f500, 2400) {
    spend(ROUTINE);
    c->r[4] = SOLID_MATERIAL;
    port_call_at(c, 0x8C02BB86u, 0x8C05F50Eu);
    uint32_t tint = REGISTER(0x8C337B5Cu);
    REGISTER(0x8C22BF84u) = tint;
    /* This fade treats each intermediate byte as signed and applies a
     * second fade to the green and blue components. */
    uint32_t red = (uint32_t)(int8_t)((tint >> 10) << 3);
    red = (uint32_t)(int8_t)((red * draw_fade) >> 8);
    uint32_t blue = (uint32_t)(int8_t)((red * draw_fade) >> 8);
    uint32_t colour = 0xff000000u | (red << 16) | (blue << 8) | blue;
    for (int i = 0; i < 3; ++i) REGISTER(POINTS + 32 * i + 24) = colour;
    c->r[4] = PLANE;
    c->r[5] = 0;
    c->r[6] = 32;
    port_call_at(c, 0x8C02BC40u, 0x8C05F558u);
    REGISTER(0x8C223E0Cu) = 0;
    c->r[15] -= 16;
    REGISTER(c->r[15]) = 0;
    port_call_at(c, 0x8C02BB76u, 0x8C05F566u);
    c->r[15] += 16;
    c->r[0] = 0;
}

/* The fog table steps through sixteen mantissas before the depth doubles. */
PORT(8c05f5a0, 400000) {
    spend(ROUTINE);
    REGISTER(0x8C22BF88u) = 0;
    c->r[15] -= 548;
    REGISTER(c->r[15]) = 0;
    port_call_at(c, 0x8C02B98Eu, 0x8C05F5C2u);
    c->r[4] = 0xff06;
    port_call_at(c, 0x8C02BA58u, 0x8C05F5CAu);
    c->r[15] += 4;
    float *table = port_edit(c->r[15], 129 * sizeof(float));
    for (int i = 0; i < 129; ++i) {
        if (i) spend(40);
        kr_setf(c, 4, 2.0f);
        kr_setf(c, 5, (float)(i / 16));
        port_call_at(c, 0x8C1756D8u, 0x8C05F5E6u);
        float depth = 128.5f / (0.0625f * ((16 + i % 16) * kr_f(c, 0)));
        table[i] = depth < 1.0f ? 0.0f : depth > 60.0f ? 1.0f : (depth - 1.0f) * (1.0f / 59.0f);
    }
    c->r[4] = c->r[15];
    port_call_at(c, 0x8C02B9F0u, 0x8C05F628u);
    c->r[15] += 544;
    c->r[0] = 0;
}

PORT(8c05f680, 4000000) {
    spend(ROUTINE);
    c->r[4] = c->r[4] ? 56 : 58;
    c->r[5] = 0;
    c->r[6] = 1;
    port_call_at(c, 0x8C05D6A0u, 0x8C05F69Au);
    c->r[4] = REGISTER(0x8C223DA8u);
    c->r[5] = REGISTER(0x8C223DACu);
    c->r[6] = c->r[7] = 0;
    port_call_at(c, 0x8C02C336u, 0x8C05F6A8u);
}
