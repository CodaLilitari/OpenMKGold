/* Cyber Sub-Zero and Smoke, enhanced player. US V1.006, 1ST_READ.BIN SHA-256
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
    if (p >= 2 || rs.pick[p].hidden < EXTRA_SLOT || row5_count() != SMOKE_SLOT)
        return UINT32_MAX;
    if (rs.pick[p].hidden == EXTRA_SLOT) return 4;
    if (rs.pick[p].hidden == SMOKE_SLOT) return 0;
    return UINT32_MAX;
}

/* Save the requested colors, never a result that depends on lock order.
 * Smoke's low bit picks the family, his second bit picks the shade.
 * Cyber Sub-Zero has one pair of blues. */
static int robot_pair(unsigned slot) {
    return slot >= EXTRA_SLOT && slot <= SMOKE_SLOT && row5_count() == SMOKE_SLOT &&
           rs.pick[0].hidden == slot && rs.pick[1].hidden == slot &&
           !rs.human[0] && !rs.human[1] && !meat_locked(0) && !meat_locked(1);
}

static unsigned matched_color(unsigned slot, unsigned p, int shared) {
    unsigned shade = slot == SMOKE_SLOT && !rs.human[p] ? 2u : 1u;
    unsigned color = rs.robot_color[p] & (2 * shade - 1u);
    if (p && shared && color == rs.robot_color[0]) color ^= shade;
    return color;
}

static unsigned robot_color(unsigned p) {
    unsigned slot = rs.pick[p].hidden;
    int shared = rs.human[p] ? rs.human[1 - p] : robot_pair(slot);
    return matched_color(slot, p, shared);
}

static int mkg_cyber_selected(unsigned p) {
    return mkg_robot_id(p) != UINT32_MAX;
}

static int cyber_player(kr_ctx *c, unsigned p) {
    uint32_t id = mkg_robot_id(p);
    return id != UINT32_MAX && kr_read32(c, RAM_P1_FIGHTER + 8 * p) == id;
}

/* Both forms of Smoke still use fighter 0 for moves, HUD, mist and names.
 * Only the mechanical outfits get Sektor's combat samples and oil. */
static int human_smoke(kr_ctx *c, unsigned p) {
    return cyber_player(c, p) && rs.human[p] && mkg_robot_id(p) == 0;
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

/* In battle the two Sektor suits already supply different reds.
 * The single portrait needs a cooler highlight for the alternate blue. */
static uint16_t ice_highlight(uint16_t v) {
    unsigned r = (v >> 10) & 31, g = (v >> 5) & 31, b = v & 31;
    if (b <= r + 1 || b <= g + 1) return v;
    return (uint16_t)(v + ((b - g) / 2 << 5));
}

/* Map either cyborg's warm armor panels, keeping the original metal,
 * shadows and visor. The palette is fixed at confirmation per player. */
static uint16_t smoke_palette(uint16_t v, unsigned color, int portrait) {
    unsigned r = (v >> 10) & 31, g = (v >> 5) & 31, b = v & 31;
    if (r <= b + 1 || g > r + 2) return v;
    /* Charcoal with a cold steel edge, across all three resolutions. */
    unsigned hi = (r * 3 + b) / 7;
    if (color == 2) {
        /* Silver keeps the steel hue with a brighter midtone. */
        unsigned steel = (3 * r + b) / 4;
        return (uint16_t)((v & 0x8000u) | (steel << 10) | (steel << 5) | (steel + (r - steel) / 3));
    }
    if (color == 3) {
        /* Brighter violet, distinct from the dark indigo even in shadow. */
        unsigned red = (11 * r + 3 * b) / 16;
        unsigned green = (7 * r + 4 * b) / 16;
        unsigned blue = (15 * r + b) / 16;
        return (uint16_t)((v & 0x8000u) | (red << 10) | (green << 5) | blue);
    }
    if (color == 1) {
        /* MK3-style indigo rather than saturated magenta. The cold blue
         * channel carries the highlights on the ridges of the armor. */
        unsigned red = portrait ? (6 * r + 3 * b) / 16 : (7 * r + 4 * b) / 16;
        unsigned green = portrait ? (5 * r + 3 * b) / 16 : (6 * r + 4 * b) / 16;
        unsigned blue = ((portrait ? 10 : 11) * r + 2 * b) / 16;
        return (uint16_t)((v & 0x8000u) | (red << 10) | (green << 5) | blue);
    }
    return (uint16_t)((v & 0x8000u) | (hi << 10) | (hi << 5) | (hi + (r - hi) / 9));
}

/* Map blue fabric to charcoal with silver highlights. Leave skin, eyes,
 * black trim, gore and the transparency bit alone. */
static uint16_t human_gray(uint16_t v) {
    unsigned r = (v >> 10) & 31, g = (v >> 5) & 31, b = v & 31;
    if (b <= r + 1 || b + 1 < g) return v;
    unsigned y = (r + 2 * g + 5 * b) / 8;
    return (uint16_t)((v & 0x8000u) | y * 0x421u);
}

/* The alternate masked suit also has silver gloves and legs. The
 * shared face art has only the tunic to show which suit was picked. */
static uint16_t human_portrait_gray(uint16_t v, int silver) {
    uint16_t gray = human_gray(v);
    if (!silver || gray == v) return gray;
    unsigned y = gray & 31;
    y += y * (31 - y) / 36;
    return (uint16_t)((v & 0x8000u) | y * 0x421u);
}

/* Blend clean skin on either side of the painted stripe, above and
 * below the eye. All coordinates refer to the original disc pages. */
static uint16_t human_skin(uint16_t v, uint16_t a, uint16_t b, unsigned x, unsigned width) {
    unsigned out = v & 0x8000u;
    for (unsigned shift = 0; shift <= 10; shift += 5) {
        unsigned l = (a >> shift) & 31, r = (b >> shift) & 31;
        out |= ((l * (width - x) + r * x + width / 2) / width) << shift;
    }
    return (uint16_t)out;
}

static uint16_t human_portrait_pixel(const uint8_t *pix, unsigned x, unsigned y, uint16_t v, int silver) {
    if (x > 152 && x < 159 && ((y >= 334 && y <= 337) || (y >= 345 && y <= 350))) {
        const uint8_t *row = pix + 2 * (512 * y + 152);
        v = human_skin(v, row[0] | (row[1] << 8), row[14] | (row[15] << 8), x - 152, 7);
    }
    return human_portrait_gray(v, silver);
}

static void human_face(kr_ctx *c, uint32_t buf, int vs, int alternate) {
    if (vs) {
        for (unsigned y = 22; y <= 41; ++y) {
            if (y > 28 && y < 35) continue;
            unsigned left = y < 29 ? 68 : 70;
            uint32_t row = buf + 2 * (512 * y + left);
            uint16_t a = kr_read16(c, row), b = kr_read16(c, row + 16);
            for (unsigned x = 1; x < 8; ++x) {
                uint32_t dst = row + 2 * x;
                kr_write16(c, dst, human_skin(kr_read16(c, dst), a, b, x, 8));
            }
        }
        return;
    }
    /* Both masked bodies have a 96x48 eye strip. Mirror just the marked
     * forehead and cheek from the clean side, skipping the eyes and brows. */
    unsigned origin = alternate ? 142 * 512 + 416 : 132 * 512 + 160;
    for (unsigned y = 0; y < 48; ++y) {
        if (y >= 14 && y <= 30) continue;
        uint32_t row = buf + 2 * (origin + 512 * y);
        for (unsigned x = 18; x <= (y < 14 ? 34u : 30u); ++x) {
            uint32_t dst = row + 2 * x;
            uint16_t v = kr_read16(c, row + 2 * (95 - x));
            kr_write16(c, dst, (kr_read16(c, dst) & 0x8000u) | (v & 0x7fffu));
        }
    }
}

/* The loader at 8C0617E0 deduplicates by the descriptor's short at +10.
 * Give tinted pages distinct cache keys, including across rematches. It
 * copies this key into the page table before calling the texture upload.
 * The descriptor itself must be back to normal before the opponent loads. */
enum { CYBER_KEY = 0x4000, SMOKE_KEY = 0x4100, PURPLE_KEY = 0x4200, HUMAN_KEY = 0x4300,
       SILVER_KEY = 0x4500, VIOLET_KEY = 0x4600, ICE_KEY = 0x4700, /* 4400 belongs to Meat */
       HUMAN_ALT_KEY = 0x4800,
       SZ_MAIN = 20, SZ_MASKED_ALT = 22, SE_MAIN = 61, SE_ALT = 62, VS_SZ = 74, VS_CY = 89, VS_SE = 90 };

static unsigned robot_key(unsigned p) {
    static const unsigned colors[] = {SMOKE_KEY, PURPLE_KEY, SILVER_KEY, VIOLET_KEY};
    if (mkg_robot_id(p) == 4) return robot_color(p) ? ICE_KEY : CYBER_KEY;
    if (rs.human[p]) return robot_color(p) ? HUMAN_ALT_KEY : HUMAN_KEY;
    return colors[robot_color(p)];
}

static void cyber_load_tagged(kr_ctx *c, kr_fn fn, uint32_t descriptor, unsigned key, unsigned p) {
    uint16_t old = kr_read16(c, descriptor + 10);
    if (old == key) kr_write16(c, descriptor + 10, (uint16_t)(robot_key(p) | key));
    fn(c);
    if (old == key) kr_write16(c, descriptor + 10, old);
}

enum cyber_call { CYBER_LOAD, CYBER_BODY, CYBER_PARTS };
#include "mkg_prototype_paint.h"
#include "mkg_prototype_art.h"
#include "mkg_prototype_model.h"

void mkg_cyber_upload(kr_ctx *c) {
    uint32_t page = c->r[4], buf = c->r[5];
    prototype_upload(c, page, buf);
    if (page == 13 && c->pr == 0x8c0618e0u) {
        skull_upload(c, buf);
        crossing_upload(c, buf);
    }
    if (!page) mkg_cyber_hud_texture(c, page, buf);
    if (page == 12 && c->pr == 0x8c0618e0u) robot_ladder_upload(c, buf);
    if (page >= 6 && page <= 9 && c->pr == 0x8c0618e0u &&
        (cyber_player(c, page & 1u) || meat_locked(page & 1u)) && (buf & 0xffffffu) >= 64u &&
        (buf & 0xffffffu) <= 0xfc0000u && kr_is_ram(buf) &&
        kr_read32(c, buf - 64) == 0x76312e30u && kr_read32(c, buf - 60) == 0x40040u &&
        kr_read32(c, buf - 32) == 0x01000200u) {
        unsigned p = page & 1u, tag = robot_key(p);
        unsigned key = kr_read32(c, 0x8c2f2154u + 4 * page);
        if (page >= 8 && meat_locked(p) &&
            (key == (MEAT_VS_KEY | MEAT_VS_SC) || key == (MEAT_VS_KEY | MEAT_VS_SE))) {
            portrait_vs_upload(c, buf, meat_art(1), 184);
        }
        int human = tag == HUMAN_KEY || tag == HUMAN_ALT_KEY;
        int body = page < 8 && (human ? (key == (tag | SZ_MAIN) || key == (tag | SZ_MASKED_ALT))
                                     : (key == (tag | SE_MAIN) || key == (tag | SE_ALT)));
        int vs = page >= 8 && (human ? key == (tag | VS_SZ)
                                    : (key == (tag | VS_SE) || key == (tag | VS_CY)));
        if (getenv("MKG_CYBER_TRACE"))
            fprintf(stderr, "[cyber] texture page %u key %x body %d vs %d\n", page, key, body, vs);
        if (body || vs) {
            unsigned color = robot_color(p);
            if (human) human_face(c, buf, vs, key == (tag | SZ_MASKED_ALT));
            for (unsigned i = 0; i < 512u * 256u; ++i) {
                uint32_t ptr = buf + 2 * i;
                uint16_t v = kr_read16(c, ptr);
                uint16_t out = human ? human_portrait_gray(v, vs && tag == HUMAN_ALT_KEY) :
                               tag == ICE_KEY ? (vs ? ice_highlight(cyber_vs_blue(v)) : cyber_blue(v)) :
                               tag == CYBER_KEY ? (vs ? cyber_vs_blue(v) : cyber_blue(v)) :
                               smoke_palette(v, color, vs);
                kr_write16(c, ptr, out);
            }
        }
    }
    f_8c05f2c0(c);
}

/* Swap the appearance and both part trees for the duration of each graphics
 * call. The base ID retains its move, weapon, finisher and effect dispatches.
 * Use the other costume against Sektor so their live GEO pointers differ. */
static void cyber_model(kr_ctx *c, kr_fn fn, enum cyber_call mode) {
    unsigned p = kr_read32(c, 0x8c2f3134u);
    if (prototype_model(c, fn, mode, p)) return;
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
    int human = human_smoke(c, p);
    uint32_t appearance = 0x8c32cb18u;
    if (human) {
        /* Row 4 (Sub-Zero) has masked costumes at indices 0 and 2.
         * Avoid sharing live part trees with a stock Sub-Zero or mirror. */
        appearance = 0x8c32c7b8u;
        separate = 1;
        variant = 2 * robot_color(p);
        if (!cyber_player(c, other) && kr_read32(c, RAM_P1_FIGHTER + 8 * other) == 4 &&
            kr_read32(c, RAM_P1_COSTUME + 4 * other) == variant)
            variant ^= 2u;
    } else if (cyber_player(c, other) && !human_smoke(c, other)) { separate = 1; variant = p; }
    uint32_t row = 0x8c32c6f8u + mkg_robot_id(p) * 48;
    uint32_t saved[12];
    for (unsigned i = 0; i < 12; ++i) {
        unsigned src = separate ? variant * 3 + i % 3 : i;
        saved[i] = kr_read32(c, row + 4 * i);
        kr_write32(c, row + 4 * i, kr_read32(c, appearance + 4 * src));
    }
    if (mode == CYBER_LOAD) {
        /* Keep separate live models when sharing Sektor or Sub-Zero.
         * Only the first word of the record selects the file. Direct it
         * to the chosen suit for the duration of this load. The other
         * words, including the live model, belong to this side. */
        unsigned suit = human ? 2 * robot_color(p) : robot_color(p);
        uint32_t record = (human ? 0x8c55b6c0u : 0x8c55d2e0u) + 12 * variant;
        uint32_t base = human ? 0x8c2f2570u : 0x8c2f28a4u;
        uint32_t descriptor = base + 20 * variant;
        int swap = separate && (human || mkg_robot_id(p) == 4) && variant != suit &&
                   kr_read32(c, record) == descriptor;
        if (swap) kr_write32(c, record, base + 20 * suit);
        if (human) {
            cyber_load_tagged(c, fn, base + 20 * suit, suit ? SZ_MASKED_ALT : SZ_MAIN, p);
        } else {
            uint16_t alt = kr_read16(c, 0x8c2f28c2u);
            if (alt == SE_ALT) kr_write16(c, 0x8c2f28c2u, robot_key(p) | SE_ALT);
            cyber_load_tagged(c, fn, base, SE_MAIN, p);
            if (alt == SE_ALT) kr_write16(c, 0x8c2f28c2u, alt);
        }
        if (swap) kr_write32(c, record, descriptor);
    } else {
        fn(c);
    }
    for (unsigned i = 0; i < 12; ++i) kr_write32(c, row + 4 * i, saved[i]);
}

/* Teams share a costume counter per side. Keep the stock tie-breaker
 * if even one opposing pair would have identical suits. Otherwise it
 * can replace e.g. Raiden's third outfit when the other team wears 0. */
static int teams_distinct(kr_ctx *c, unsigned p, unsigned a, unsigned b) {
    if (p > 3 || ((a ^ b) & 1u)) return 0;
    unsigned active = RAM_P1_FIGHTER + 8 * (p & 1u) + 4 * (p >> 1);
    if (kr_read32(c, active) != kr_read32(c, 0x8c2f3130u)) return 0;
    return wardrobe_pairs(c, a, b) == PAIR_SEPARATE;
}

/* 8C132956..29EA flips P2's low bit on equal parity. When the looks
 * are already separate, present opposite parity on the inactive side
 * during this synchronous call. At 8C1329EA the loader reads only the
 * active side to determine its appearance. */
static int distinct_outfits(kr_ctx *c, unsigned p) {
    if (!meat_enabled() || !kr_read8(c, 0x8c33620cu)) return 0;
    unsigned a = kr_read32(c, RAM_P1_COSTUME), b = kr_read32(c, RAM_P1_COSTUME + 4);
    if (a > 3 || b > 3) return 0;
    if (kr_read32(c, 0x8c21f044u) == 1) return teams_distinct(c, p, a, b);
    if (p > 1) return 0;
    unsigned id = kr_read32(c, RAM_P1_FIGHTER);
    if (id > 22 || id != kr_read32(c, RAM_P2_FIGHTER) || id != kr_read32(c, 0x8c2f3130u))
        return 0;
    if (robot_pair(SMOKE_SLOT)) {
        unsigned selected = robot_color(1);
        if (b != selected) kr_write32(c, RAM_P1_COSTUME + 4, selected);
        b = selected;
        return !((a ^ b) & 1u);
    }
    if ((a ^ b) & 1u) return 0;
    return wardrobe_distinct(c, id, a, b);
}

void mkg_cyber_load(kr_ctx *c) {
    unsigned p = kr_read32(c, 0x8c2f3134u);
    if (!distinct_outfits(c, p)) {
        cyber_model(c, f_8c1328e0, CYBER_LOAD);
        return;
    }
    uint32_t addr = RAM_P1_COSTUME + 4 * (1 - (p & 1u)), saved = kr_read32(c, addr);
    kr_write32(c, addr, saved ^ 1u);
    cyber_model(c, f_8c1328e0, CYBER_LOAD);
    kr_write32(c, addr, saved);
}
void mkg_cyber_reload(kr_ctx *c)  { cyber_model(c, f_8c132b20, CYBER_LOAD); }
void mkg_cyber_body(kr_ctx *c)    { cyber_model(c, f_8c133a80, CYBER_BODY); }
void mkg_cyber_parts(kr_ctx *c)   { cyber_model(c, f_8c133c80, CYBER_PARTS); }
void mkg_cyber_restore(kr_ctx *c) { cyber_model(c, f_8c133da0, CYBER_PARTS); }

/* Both VS sprites use the game's own placement, flip and framing. Keep a
 * separate appearance from stock Sektor when he occupies the other side. */
static int cyber_vs_cyrax(kr_ctx *c, unsigned p) {
    return (p && cyber_player(c, 0) && !human_smoke(c, 0)) ||
           kr_read32(c, RAM_P1_FIGHTER + 8 * (1 - p)) == 22;
}

/* A VS appearance has one live GEO pointer at +4. Borrow the unused
 * Sektor frame if Sub-Zero or the other Human Smoke needs the first
 * copy. Otherwise both portraits show the last texture loaded. */
static int human_vs_separate(kr_ctx *c, unsigned p) {
    if (p && human_smoke(c, 0)) return 1;
    return kr_read32(c, RAM_P1_FIGHTER + 8 * (1 - p)) == 4 && !cyber_player(c, 1 - p);
}

/* Row 5 has no parked border to flash, so versus can start while
 * both players still hold confirm. Scene clear at 8C13BFE0 resets the
 * edge history (8C0E13C0). Seed just the held Kode buttons in the
 * previous sample used by 8C0E1020. A new press still turns a digit. */
static void roster_vs_buttons(kr_ctx *c) {
    if (kr_overlay_classic_mode()) return;
    for (unsigned p = 0; p < 2; ++p) {
        if (!rs.pick[p].hidden) continue;
        unsigned block = 0x20u << (8*p), low = 3u << (4*p);
        unsigned b = ~kr_read32(c, 0x8c2f3078u) & block;
        unsigned l = ~kr_read32(c, 0x8c2f307cu) & low;
        if (b) kr_write32(c, 0x8c323fe0u, kr_read32(c, 0x8c323fe0u) & ~b);
        if (l) kr_write32(c, 0x8c323fe8u, kr_read32(c, 0x8c323fe8u) & ~l);
    }
}

void mkg_cyber_vs_load(kr_ctx *c) {
    if (c->pr == 0x8c13c058u) roster_vs_buttons(c);
    unsigned p = c->pr == 0x8c13c094u;
    if ((p || c->pr == 0x8c13c058u) && prototype_vs_load(c, p)) return;
    if ((p || c->pr == 0x8c13c058u) && meat_locked(p) && meat_art(1)) {
        meat_vs_load(c, p, f_8c0ec620);
        return;
    }
    if ((p || c->pr == 0x8c13c058u) && cyber_player(c, p) &&
        (kr_read32(c, 0x8c2f3104u) << 2) == 0x8c5891a0u + 15u * mkg_robot_id(p)) {
        if (human_smoke(c, p)) {
            uint32_t app = human_vs_separate(c, p) ? 0x8c58929cu : 0x8c5891dcu;
            uint32_t original = kr_read32(c, app);
            kr_write32(c, app, 0x8c2f29a8u);
            kr_write32(c, 0x8c2f3104u, (uint32_t)((int32_t)app >> 2));
            cyber_load_tagged(c, f_8c0ec620, 0x8c2f29a8u, VS_SZ, p);
            kr_write32(c, app, original);
            return;
        }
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
    if ((p || c->pr == 0x8c13ad60u) && prototype_vs_draw(c, p)) return;
    if ((p || c->pr == 0x8c13ad60u) && meat_locked(p) && meat_art(1)) {
        kr_write32(c, 0x8c2f3130u, meat_vs_id(c, p));
    } else if ((p || c->pr == 0x8c13ad60u) && cyber_player(c, p) &&
        kr_read32(c, 0x8c2f3130u) == mkg_robot_id(p)) {
        unsigned id = human_smoke(c, p) ? (human_vs_separate(c, p) ? 22 : 4)
                                       : (cyber_vs_cyrax(c, p) ? 20 : 22);
        kr_write32(c, 0x8c2f3130u, id);
    }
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
