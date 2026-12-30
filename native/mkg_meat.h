/* Enhanced costume selection for Gold US V1.006, 1ST_READ.BIN SHA-256
 * 0518524820d8a24d6978b494cf71a319635bbe6f8ad2c8941cf85bfa41d1e37a
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKG_MEAT_H
#define MKG_MEAT_H

/* 8C0896AC..970A grants this flag after the side's 20th Group win.
 * 8C133AC6 selects the shared body without changing the fighter ID.
 * Never put a fifth index into the game's four-column costume table. */
#define RAM_P1_MEAT 0x8c3162d4u
enum { MEAT_LOCK = 0x80, MEAT_OWNED = 0x40, MEAT_SHARED = 0x20, MEAT_SLOT = 0x1f };

/* Local and online play use the same costume inputs on all five slots.
 * A custom fighter module has its own offline costume contract. */
static int meat_enabled(void) {
#ifdef MKG_EXTRA_FIGHTER
    return 0;
#else
    return !kr_overlay_classic_mode();
#endif
}

static int meat_locked(unsigned p) { return p < 2 && (rs.meat[p] & MEAT_LOCK) && meat_enabled(); }

static unsigned meat_cell(kr_ctx *c, unsigned p) {
    unsigned slot = kr_read32(c, RAM_P1_SLOT + 4 * p);
    if (rs.hidden_slot[p]) return rs.hidden_slot[p] <= row5_count() ? 20 + rs.hidden_slot[p] : 0;
    return slot <= 20 ? slot : 0;
}

#include "mkg_prototype.h"

/* If both cursors share a tile but only one wants Meat, the base
 * portrait must stay visible for the other player. Record this during
 * the input tick so the draw callback never has to consult guest RAM. */
static void meat_shared(kr_ctx *c) {
    for (unsigned p = 0; p < 2; ++p) {
        unsigned suit = rs.pick[p].preview & PROTO_INDEX;
        if (!suit) continue;
        unsigned other = 1 - p;
        if (!prototype_choice(c, p)) {
            prototype_hover(c, p, 0);
            continue;
        }
        int shared = kr_read32(c, 0x8c33619cu + 4 * other) &&
                     meat_cell(c, other) == meat_cell(c, p);
        rs.pick[p].preview = (uint8_t)(suit | (shared ? PROTO_SHARED : 0));
    }
    if (!rs.meat[0] && !rs.meat[1]) return;
    for (unsigned p = 0; p < 2; ++p) {
        unsigned cell = rs.meat[p] & MEAT_SLOT;
        if (!cell) continue;
        unsigned other = 1 - p;
        rs.meat[p] &= ~MEAT_SHARED;
        if (!rs.meat[other] && kr_read32(c, 0x8c33619cu + 4 * other) && cell == meat_cell(c, other))
            rs.meat[p] |= MEAT_SHARED;
    }
}

/* Return the next distinct appearance in retail order. 0,1,2,1 and
 * 0,1,0,3 both have three looks. Smoke uses all four colors.
 * Zero means all remaining entries duplicate an earlier outfit. */
static unsigned meat_next_outfit(kr_ctx *c, unsigned cell, unsigned current) {
    if (!cell || cell > 20 + SMOKE_SLOT || current > 3) return 0;
    if (cell == 20 + SMOKE_SLOT) return (current + 1) & 3u;
    if (cell == 20 + EXTRA_SLOT) return (current & 1u) ^ 1u;
    unsigned id = cell > 20 ? hidden_defs[cell - 21].fighter_id : kr_read8(c, 0x8c3371f8u + cell - 1);
    if (id > 22) return 0;
    uint32_t row = 0x8c32ce78u + 4 * id;
    /* The cursor can carry index 2 or 3 over from a different tile.
     * Continue from the first occurrence of the outfit now visible. */
    unsigned first = 0;
    while (first < current && kr_read8(c, row + first) != kr_read8(c, row + current))
        ++first;
    for (unsigned i = first + 1; i < 4; ++i) {
        unsigned j = 0;
        while (j < i && kr_read8(c, row + j) != kr_read8(c, row + i))
            ++j;
        if (j == i) return i;
    }
    return 0;
}

static void meat_flip_done(kr_ctx *c, unsigned p, unsigned before) {
    uint32_t addr = RAM_P1_COSTUME + 4 * p;
    unsigned cell = meat_cell(c, p);
    if (!meat_enabled() || !cell || before > 3 || kr_read32(c, addr) != ((before + 1) & 3) ||
        (rs.meat[p] & MEAT_LOCK) || kr_read32(c, RAM_P1_HIDMODE + 4 * p))
        return;
    unsigned next = meat_next_outfit(c, cell, before);
    if (rs.meat[p]) {
        rs.meat[p] = 0;
        next = 0;
    } else {
        unsigned current = prototype_choice(c, p);
        if (current || !next) {
            /* Show the next distinct prototype after the retail entries,
             * then Meat. The engine keeps a valid ordinary counter. */
            unsigned suit = prototype_next(prototype_cell(c, cell), current);
            prototype_hover(c, p, suit);
            if (!suit) rs.meat[p] = (uint8_t)cell;
            next = 0;
        }
    }
    kr_write32(c, addr, next);
}

/* Keep the original reward independent. Only release a flag we supplied.
 * A player resuming their arcade tower bypasses the next selection screen. */
static void meat_release(kr_ctx *c, unsigned p) {
    if (rs.meat[p] & MEAT_OWNED) kr_write32(c, RAM_P1_MEAT + 4 * p, 0);
    rs.meat[p] = 0;
}

static void meat_confirm(kr_ctx *c, unsigned p) {
    if (!rs.meat[p] || !meat_enabled() || meat_locked(p)) return;
    if ((rs.meat[p] & MEAT_SLOT) != meat_cell(c, p) || kr_read32(c, RAM_P1_HIDMODE + 4 * p)) {
        rs.meat[p] = 0;
        return;
    }
    rs.meat[p] |= MEAT_LOCK;
    if (!kr_read32(c, RAM_P1_MEAT + 4 * p)) {
        rs.meat[p] |= MEAT_OWNED;
        kr_write32(c, RAM_P1_MEAT + 4 * p, 1);
    }
}

/* Generate each pose once per process. In-game sprites are ARGB1555,
 * the select overlay uses RGBA bytes. The wider pose is for versus. */
#include "mkg_meat_art.h"

static const uint8_t *meat_art(int vs) {
    static uint8_t art[2][MEAT_SIDE * MEAT_SIDE * 4];
    static int ready;
    if (!ready) {
        /* US disc file table. Keep only two rendered poses in memory. */
        enum { GEO_SECTORS = (MEAT_GEO_BYTES + 2047) / 2048, TEX_SECTORS = (MEAT_IMG_BYTES + 2047) / 2048 };
        uint8_t *geo = malloc((GEO_SECTORS + TEX_SECTORS) * 2048u);
        if (!geo) return NULL;
        uint8_t *img = geo + GEO_SECTORS * 2048u;
        ready = kr_disc_read(534164, GEO_SECTORS, geo) == GEO_SECTORS &&
                        kr_disc_read(534299, TEX_SECTORS, img) == TEX_SECTORS &&
                        meat_paint(art[0], geo, img, 0) && meat_paint(art[1], geo, img, 1)
                    ? 1
                    : -1;
        free(geo);
    }
    return ready > 0 ? art[vs] : NULL;
}

static int portrait_tile(uint32_t *dst, const uint8_t *art, const uint32_t *scenery) {
    if (!art) return 0;
    for (unsigned y = 0; y < 58; ++y) {
        for (unsigned x = 0; x < 58; ++x) {
            unsigned r = 0, g = 0, b = 0;
            /* Cool stone behind the silhouette, fading into shadow. */
            unsigned light = (58 - y) * (x + 30) / 64;
            uint32_t back = scenery ? scenery[58*y+x] :
                ((26 + light*3/2) << 16) | ((19 + light) << 8) | (16 + light);
            for (unsigned k = 0; k < 16; ++k) {
                unsigned u = 12 + x * 4 + k % 4, v = y * 4 + k / 4;
                const uint8_t *q = art + 4 * (v * 256 + u);
                r += q[3] ? q[0] : back & 255;
                g += q[3] ? q[1] : (back >> 8) & 255;
                b += q[3] ? q[2] : (back >> 16) & 255;
            }
            dst[y * 58 + x] = 0xff000000u | ((b / 16) << 16) | ((g / 16) << 8) | (r / 16);
        }
    }
    return 1;
}

static int meat_tile(uint32_t *dst) { return portrait_tile(dst, meat_art(0), NULL); }

/* Use the matching first quads of VS_SC_GE and VS_SE_GE. Keep their
 * live GEO pointers separate from each other and the opponent. */
enum { MEAT_VS_KEY = 0x4400, MEAT_VS_SC = 69, MEAT_VS_SE = 90 };

static unsigned meat_vs_id(kr_ctx *c, unsigned p) {
    if (meat_locked(1 - p)) return p ? 22 : 0;
    return !rs.pick[1 - p].hidden && !kr_read32(c, RAM_P1_FIGHTER + 8 * (1 - p)) ? 22 : 0;
}

static void meat_vs_load(kr_ctx *c, unsigned p, kr_fn load) {
    unsigned sektor = meat_vs_id(c, p) == 22;
    uint32_t app = sektor ? 0x8c58929cu : 0x8c5891a0u;
    uint32_t key = (sektor ? 0x8c2f2ae8u : 0x8c2f2944u) + 10;
    uint16_t original = kr_read16(c, key);
    kr_write32(c, 0x8c2f3104u, (uint32_t)((int32_t)app >> 2));
    kr_write16(c, key, MEAT_VS_KEY | original);
    load(c);
    kr_write16(c, key, original);
}

static void portrait_vs_upload(kr_ctx *c, uint32_t buf, const uint8_t *art, unsigned height) {
    if (!art) return;
    /* Both source quads face left. Gold flips the left player's sprite. */
    for (unsigned y = 0; y < height; ++y) {
        for (unsigned x = 0; x < 234; ++x) {
            unsigned u = 255 - x * 256 / 234, v = y * 256 / height;
            const uint8_t *q = art + 4 * (v * 256 + u);
            uint16_t pixel =
                q[3] >= 127 ? 0x8000u | ((q[0] >> 3) << 10) | ((q[1] >> 3) << 5) | (q[2] >> 3) : 0;
            kr_write16(c, buf + 2 * (512 * y + x), pixel);
        }
    }
}

#endif
