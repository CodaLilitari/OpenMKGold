/* Cyber Sub-Zero and Smoke, enhanced offline player only. US V1.006, 1ST_READ.BIN SHA-256
 * 0518524820d8a24d6978b494cf71a319635bbe6f8ad2c8941cf85bfa41d1e37a.
 * Included by mkg_roster.c so both players share the deterministic roster state.
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKG_CYBER_H
#define MKG_CYBER_H
#include <stdio.h>

extern void f_8c1328e0(kr_ctx *);
extern void f_8c132b20(kr_ctx *);
extern void f_8c133a80(kr_ctx *);
extern void f_8c133c80(kr_ctx *);
extern void f_8c133da0(kr_ctx *);
extern void f_8c05f2c0(kr_ctx *);
extern void f_8c05e320(kr_ctx *);
extern void f_8c0ec620(kr_ctx *);
extern void f_8c13adc0(kr_ctx *);

/* Scorpion's zero is a valid fighter ID. A module owns the optional cell
 * instead when the player builds with --fighter-module. */
static uint32_t mkg_robot_id(unsigned p) {
    if (p >= 2 || rs.locked_hidden[p] < EXTRA_SLOT || row5_count() != SMOKE_SLOT)
        return UINT32_MAX;
    if (rs.locked_hidden[p] == EXTRA_SLOT) return 4;
    if (rs.locked_hidden[p] == SMOKE_SLOT) return 0;
    return UINT32_MAX;
}

static int mkg_cyber_selected(unsigned p) {
    return mkg_robot_id(p) != UINT32_MAX;
}

static int cyber_player(kr_ctx *c, unsigned p) {
    uint32_t id = mkg_robot_id(p);
    return id != UINT32_MAX && kr_read32(c, RAM_P1_FIGHTER + 8 * p) == id;
}

static int mkg_cyber_actor(kr_ctx *c, uint32_t handle) {
    if (!handle) return 0;
    for (unsigned p = 0; p < 2; ++p)
        if (kr_read32(c, 0x8c3162f4u + p * 4) == handle && cyber_player(c, p)) return 1;
    return 0;
}

static void robot_ladder_upload(kr_ctx *c, uint32_t pixels);
static void robot_ladder_player(kr_ctx *c);

#include "mkg_cyber_hud.h"
#include "mkg_cyber_voice.h"
#include "mkg_cyber_effects.h"


/* ARGB1555. Preserve the visor, neutral metal, shadows and alpha bit. */
static uint16_t cyber_blue(uint16_t v) {
    unsigned r = (v >> 10) & 31, g = (v >> 5) & 31, b = v & 31;
    if (r <= g + 1 || r <= b + 1) return v;
    unsigned blue = r + (31 - r) * (r - g) / 48;
    return (uint16_t)((v & 0x8000u) | (b << 10) | ((g + (r - g) / 3) << 5) | blue);
}

/* Sektor and Cyrax share the same pose, with red and gold highlights. */
static uint16_t cyber_vs_blue(uint16_t v) {
    unsigned r = (v >> 10) & 31, g = (v >> 5) & 31, b = v & 31;
    if (r <= b + 1 || g > r + 1) return v;
    unsigned base = b * (48 - (r - b)) / 48;
    return (uint16_t)((v & 0x8000u) | (base << 10) | ((base + (r - base) * 2 / 5) << 5) | r);
}

/* Map either cyborg's warm armor panels, keeping the original metal,
 * shadows and visor. The palette is fixed at confirmation per player. */
static uint16_t smoke_palette(uint16_t v, int purple, int portrait) {
    unsigned r = (v >> 10) & 31, g = (v >> 5) & 31, b = v & 31;
    if (r <= b + 1 || g > r + 2) return v;
    /* Charcoal with a cold steel edge, across all three resolutions. */
    unsigned hi = (r * 3 + b) / 7;
    if (purple) {
        /* MK3-style indigo rather than saturated magenta. The cold blue
         * channel carries the highlights on the ridges of the armor. */
        unsigned red = portrait ? (6 * r + 3 * b) / 16 : (7 * r + 4 * b) / 16;
        unsigned green = portrait ? (5 * r + 3 * b) / 16 : (6 * r + 4 * b) / 16;
        unsigned blue = ((portrait ? 10 : 11) * r + 2 * b) / 16;
        return (uint16_t)((v & 0x8000u) | (red << 10) | (green << 5) | blue);
    }
    return (uint16_t)((v & 0x8000u) | (hi << 10) | (hi << 5) | (hi + (r - hi) / 9));
}

/* The loader at 8C0617E0 deduplicates by the descriptor's short at +10.
 * Give tinted pages distinct cache keys, including across rematches. It
 * copies this key into the page table before calling the texture upload.
 * The descriptor itself must be back to normal before the opponent loads. */
enum { CYBER_KEY = 0x4000, SMOKE_KEY = 0x4100, PURPLE_KEY = 0x4200, SE_MAIN = 61, SE_ALT = 62, VS_CY = 89, VS_SE = 90 };

static unsigned robot_key(unsigned p) {
    return mkg_robot_id(p) == 4 ? CYBER_KEY : rs.purple[p] ? PURPLE_KEY : SMOKE_KEY;
}

static void cyber_load_tagged(kr_ctx *c, kr_fn fn, uint32_t descriptor, unsigned key, unsigned p) {
    uint16_t old = kr_read16(c, descriptor + 10);
    if (old == key) kr_write16(c, descriptor + 10, (uint16_t)(robot_key(p) | key));
    fn(c);
    if (old == key) kr_write16(c, descriptor + 10, old);
}

void mkg_cyber_upload(kr_ctx *c) {
    uint32_t page = c->r[4], buf = c->r[5];
    if (!page) mkg_cyber_hud_texture(c, page, buf);
    if (page == 12 && c->pr == 0x8c0618e0u) robot_ladder_upload(c, buf);
    if (page >= 6 && page <= 9 && c->pr == 0x8c0618e0u &&
        cyber_player(c, page & 1u) && (buf & 0xffffffu) >= 64u &&
        (buf & 0xffffffu) <= 0xfc0000u && kr_is_ram(buf) &&
        kr_read32(c, buf - 64) == 0x76312e30u && kr_read32(c, buf - 60) == 0x40040u &&
        kr_read32(c, buf - 32) == 0x01000200u) {
        unsigned p = page & 1u, tag = robot_key(p);
        unsigned key = kr_read32(c, 0x8c2f2154u + 4 * page);
        int body = page < 8 && (key == (tag | SE_MAIN) || key == (tag | SE_ALT));
        int vs = page >= 8 && (key == (tag | VS_SE) || key == (tag | VS_CY));
        if (getenv("MKG_CYBER_TRACE"))
            fprintf(stderr, "[cyber] texture page %u key %x body %d vs %d\n", page, key, body, vs);
        if (body || vs) {
            for (unsigned i = 0; i < 512u * 256u; ++i) {
                uint32_t ptr = buf + 2 * i;
                uint16_t v = kr_read16(c, ptr);
                uint16_t out = tag == CYBER_KEY ? (vs ? cyber_vs_blue(v) : cyber_blue(v))
                                               : smoke_palette(v, tag == PURPLE_KEY, vs);
                kr_write16(c, ptr, out);
            }
        }
    }
    f_8c05f2c0(c);
}

/* Swap the appearance and both part trees for the duration of each graphics
 * call. The base ID retains its move, weapon, finisher and effect dispatches.
 * Use the other costume against Sektor so their live GEO pointers differ. */
enum cyber_call { CYBER_LOAD, CYBER_BODY, CYBER_PARTS };
static void cyber_model(kr_ctx *c, kr_fn fn, enum cyber_call mode) {
    unsigned p = kr_read32(c, 0x8c2f3134u);
    if (mode == CYBER_PARTS) {
        uint32_t actor = kr_read32(c, 0x8c2f311cu);
        if (!mkg_cyber_actor(c, actor)) { fn(c); return; }
        p = actor != kr_read32(c, 0x8c3162f4u);
    } else if (!cyber_player(c, p) || kr_read32(c, 0x8c2f3130u) != mkg_robot_id(p)) {
        fn(c);
        return;
    }
    unsigned other = 1 - p;
    int separate = kr_read32(c, RAM_P1_FIGHTER + 8 * other) == 22;
    unsigned variant = 1u - (kr_read32(c, 0x8c315474u + 4 * other) & 1u);
    if (cyber_player(c, other)) { separate = 1; variant = p; }
    uint32_t row = 0x8c32c6f8u + mkg_robot_id(p) * 48;
    uint32_t saved[12];
    for (unsigned i = 0; i < 12; ++i) {
        unsigned src = separate ? variant * 3 + i % 3 : i;
        saved[i] = kr_read32(c, row + 4 * i);
        kr_write32(c, row + 4 * i, kr_read32(c, 0x8c32cb18u + 4 * src));
    }
    if (mode == CYBER_LOAD) {
        /* The engine may choose the alternate costume inside the load call. */
        uint16_t alt = kr_read16(c, 0x8c2f28c2u);
        if (alt == SE_ALT) kr_write16(c, 0x8c2f28c2u, robot_key(p) | SE_ALT);
        cyber_load_tagged(c, fn, 0x8c2f28a4u, SE_MAIN, p);
        if (alt == SE_ALT) kr_write16(c, 0x8c2f28c2u, alt);
    } else {
        fn(c);
    }
    for (unsigned i = 0; i < 12; ++i) kr_write32(c, row + 4 * i, saved[i]);
}

void mkg_cyber_load(kr_ctx *c)    { cyber_model(c, f_8c1328e0, CYBER_LOAD); }
void mkg_cyber_reload(kr_ctx *c)  { cyber_model(c, f_8c132b20, CYBER_LOAD); }
void mkg_cyber_body(kr_ctx *c)    { cyber_model(c, f_8c133a80, CYBER_BODY); }
void mkg_cyber_parts(kr_ctx *c)   { cyber_model(c, f_8c133c80, CYBER_PARTS); }
void mkg_cyber_restore(kr_ctx *c) { cyber_model(c, f_8c133da0, CYBER_PARTS); }

/* Both VS sprites use the game's own placement, flip and framing. Keep a
 * separate appearance from stock Sektor when he occupies the other side. */
static int cyber_vs_cyrax(kr_ctx *c, unsigned p) {
    return (p && cyber_player(c, 0)) || kr_read32(c, RAM_P1_FIGHTER + 8 * (1 - p)) == 22;
}

void mkg_cyber_vs_load(kr_ctx *c) {
    unsigned p = c->pr == 0x8c13c094u;
    if ((p || c->pr == 0x8c13c058u) && cyber_player(c, p) &&
        (kr_read32(c, 0x8c2f3104u) << 2) == 0x8c5891a0u + 15u * mkg_robot_id(p)) {
        int cy = cyber_vs_cyrax(c, p);
        uint32_t app = cy ? 0x8c589290u : 0x8c58929cu;
        kr_write32(c, 0x8c2f3104u, (uint32_t)((int32_t)app >> 2));
        cyber_load_tagged(c, f_8c0ec620, cy ? 0x8c2f2ad4u : 0x8c2f2ae8u, cy ? VS_CY : VS_SE, p);
        return;
    }
    f_8c0ec620(c);
}

void mkg_cyber_vs_draw(kr_ctx *c) {
    unsigned p = c->pr == 0x8c13ad9eu;
    if ((p || c->pr == 0x8c13ad60u) && cyber_player(c, p) && kr_read32(c, 0x8c2f3130u) == mkg_robot_id(p))
        kr_write32(c, 0x8c2f3130u, cyber_vs_cyrax(c, p) ? 20 : 22);
    f_8c13adc0(c);
}

/* At the arcade ending call only, skip movie 26 + base ID. Theatre is unchanged. */
void mkg_cyber_movie(kr_ctx *c) {
    if (c->pr == 0x8c08dc84u &&
        ((cyber_player(c, 0) && c->r[4] == 26 + mkg_robot_id(0)) ||
         (cyber_player(c, 1) && c->r[4] == 26 + mkg_robot_id(1)))) {
        c->r[0] = 0;
        return;
    }
    f_8c05e320(c);
}
#endif
