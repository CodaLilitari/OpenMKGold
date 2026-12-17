/* OpenMKGold: Expanded Character Select Roster with Hidden Fighters (Goro, Noob Saibot, Sektor)
 * in their own dedicated Row 5 stone-beveled slots built directly upon the original 4x5 roster.
 *
 * Clean-room design:
 *   - ZERO retail artwork is shipped in the repository.
 *   - At runtime, Goro, Noob Saibot, and Sektor's authentic 64x64 Eurocom ARGB1555 mugshots are
 *     decoded directly from the player's own disc (/LADDER_G.IMG, LBA 234598) and framed in
 *     matching purple stone marble sampled from /SELECT_G.IMG (LBA 532222).
 *   - Row 5 sits cleanly between Row 4 (Kai..Quan Chi) and the bottom RANDOM/GROUP/HIDDEN/WEAPON
 *     action bar via kr_overlay_repack_vertical(416, 344, 424), working identically in 4:3 & 16:9.
 *   - State (hidden slot indices for P1 & P2) is registered in kr_state_block(KR_STATE_GAME) so
 *     save states, rewind, and online rollback remain 100% deterministic and bit-identical.
 *
 * Character Select addresses verified against Mortal Kombat Gold US V1.006 (T-9701N):
 *   0x8C3361C0 / 0x8C3361C4 : P1 / P2 cursor slot (1..20 = grid, 21..24 = RANDOM/GROUP/HIDDEN/WEAPON)
 *   0x8C3361C8 / 0x8C3361CC : P1 / P2 select state (0 = choosing on grid, 1 = locked, 2 = submode)
 *   0x8C33620F / 6211 / 6212 / 6213 : Goro, Noob Saibot, Sektor unlock flags
 *   0x8C3162B4 / 0x8C3162BC : P1 / P2 confirmed fighter ID (15 = Goro, 17 = Noob Saibot, 22 = Sektor)
 *   0x8C1537E0/B20/E00/0C0  : P1 Up / Down / Left / Right handlers
 *   0x8C1538A0/BE0/EC0/180  : P2 Up / Down / Left / Right handlers
 *   0x8C1548C0 / 0x8C154B60 : P1 / P2 per-frame Character Select tick
 *   0x8C155120 / 0x8C155560 : P1 / P2 fighter confirm handler
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_enhancements.h"
#include "kr/kr_disc.h"
#include "kr/kr_lib.h"
#include "kr/kr_state.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Original recompiled Character Select functions (retained by recompile.py). */
extern void f_8c152200(kr_ctx *c); /* Character Select enter/init */
extern void f_8c1528e0(kr_ctx *c); /* Character Select per-frame update loop */
extern void f_8c1537e0(kr_ctx *c); /* P1 Up */
extern void f_8c153b20(kr_ctx *c); /* P1 Down */
extern void f_8c153e00(kr_ctx *c); /* P1 Left */
extern void f_8c1540c0(kr_ctx *c); /* P1 Right */
extern void f_8c1538a0(kr_ctx *c); /* P2 Up */
extern void f_8c153be0(kr_ctx *c); /* P2 Down */
extern void f_8c153ec0(kr_ctx *c); /* P2 Left */
extern void f_8c154180(kr_ctx *c); /* P2 Right */
extern void f_8c1548c0(kr_ctx *c); /* P1 Select tick */
extern void f_8c154b60(kr_ctx *c); /* P2 Select tick */
extern void f_8c155120(kr_ctx *c); /* P1 Confirm fighter */
extern void f_8c155560(kr_ctx *c); /* P2 Confirm fighter */
extern void f_8c1551e0(kr_ctx *c); /* P1 Confirm finish */
extern void f_8c155620(kr_ctx *c); /* P2 Confirm finish */

#define RAM_P1_SLOT      0x8C3361C0u
#define RAM_P2_SLOT      0x8C3361C4u
#define RAM_P1_STATE     0x8C3361C8u
#define RAM_P2_STATE     0x8C3361CCu
#define RAM_P1_FIGHTER   0x8C3162B4u
#define RAM_P2_FIGHTER   0x8C3162BCu
#define RAM_UNLOCK_GORO  0x8C33620Fu
#define RAM_UNLOCK_GUSE  0x8C336210u
#define RAM_UNLOCK_NOOB1 0x8C336211u
#define RAM_UNLOCK_NOOB2 0x8C336212u
#define RAM_UNLOCK_SEKT  0x8C336213u
#define RAM_SFX_ID       0x8C2F3138u
#define FN_PLAY_SFX      0x8C12FD80u

/* Disc LBAs for US V1.006 (T-9701N) portrait sheets. */
#define LBA_LADDER_IMG   234598u
#define LBA_SELECT_IMG   532222u
#define IMG_SECTORS      257u     /* 524,352 bytes = 64B header + 512x512x2 */

typedef struct {
    uint32_t fighter_id;
    uint32_t base_slot;    /* safe valid slot 1..20 parked underneath while hovering */
    uint32_t up_slot;      /* Row 4 slot when pressing Up */
    uint32_t down_slot;    /* Bottom bar slot (21..24) when pressing Down */
    unsigned img_x, img_y; /* 64x64 ARGB1555 origin inside LADDER_G.IMG */
    const char *name;
} hidden_fighter_def;

static const hidden_fighter_def hidden_defs[3] = {
    { 15u, 18u, 17u, 21u, 300u, 378u, "GORO"        }, /* slot 1: Goro        (60x60 in LADDER_G.IMG) */
    { 17u, 11u, 18u, 22u, 420u, 378u, "NOOB SAIBOT" }, /* slot 2: Noob Saibot (60x60 in LADDER_G.IMG) */
    { 22u,  1u, 19u, 23u, 240u, 438u, "SEKTOR"      }, /* slot 3: Sektor      (60x60 in LADDER_G.IMG) */
};

/* Deterministic roster state (saved in kr_state_block for save states & online rollback). */
static struct {
    uint32_t hidden_slot[2];   /* 0 = normal 4x5/bar, 1 = GORO, 2 = NOOB SAIBOT, 3 = SEKTOR */
    uint32_t locked_hidden[2]; /* remembered when player locks in a hidden fighter */
    uint32_t active_countdown; /* >0 while Character Select screen is ticking */
    uint32_t p_state[2];       /* mirrored P1/P2 select state for HUD drawing */
} rs;

static int roster_state_registered;
static unsigned portrait_tex[3];
static unsigned marble_tex;
static int art_loaded;

static void ensure_roster_init(kr_ctx *c) {
    mkg_enhancements_ensure_registered();
    if (!roster_state_registered) {
        kr_state_block("mkg-roster", &rs, sizeof rs, KR_STATE_GAME);
        roster_state_registered = 1;
    }
    if (!kr_overlay_classic_mode()) {
        /* Always keep Goro, Noob Saibot, and Sektor unlocked in enhanced mode. */
        kr_write8(c, RAM_UNLOCK_GORO, 1u);
        kr_write8(c, RAM_UNLOCK_GUSE, 0u);
        kr_write8(c, RAM_UNLOCK_NOOB1, 1u);
        kr_write8(c, RAM_UNLOCK_NOOB2, 1u);
        kr_write8(c, RAM_UNLOCK_SEKT, 1u);
    }
}

static uint32_t argb1555_to_rgba8888(uint16_t v) {
    uint32_t r = ((uint32_t)(v >> 10) & 31u) * 255u / 31u;
    uint32_t g = ((uint32_t)(v >> 5) & 31u) * 255u / 31u;
    uint32_t b = ((uint32_t)v & 31u) * 255u / 31u;
    /* OpenGL GL_UNSIGNED_BYTE GL_RGBA in little-endian u32: 0xAABBGGRR. */
    return 0xFF000000u | (b << 16) | (g << 8) | r;
}

static uint32_t lerp_rgba(uint32_t c00, uint32_t c10, uint32_t c01, uint32_t c11, unsigned fx, unsigned fy) {
    uint32_t out = 0xFF000000u;
    for (unsigned sh = 0; sh < 24u; sh += 8u) {
        unsigned v00 = (c00 >> sh) & 255u, v10 = (c10 >> sh) & 255u;
        unsigned v01 = (c01 >> sh) & 255u, v11 = (c11 >> sh) & 255u;
        unsigned top = (v00 * (256u - fx) + v10 * fx) >> 8;
        unsigned bot = (v01 * (256u - fx) + v11 * fx) >> 8;
        unsigned v = (top * (256u - fy) + bot * fy) >> 8;
        out |= (v & 255u) << sh;
    }
    return out;
}

static void load_disc_portraits_once(void) {
    if (art_loaded || !kr_overlay_is_player()) return;
    art_loaded = 1;

    uint8_t *buf = malloc((size_t)IMG_SECTORS * 2048u);
    if (!buf) return;

    /* 1. Extract Goro, Noob Saibot, and Sektor 60x60 mugshots from /LADDER_G.IMG on user's disc,
     *    bilinearly upscaled to 120x120 so they match the filtered Dreamcast portraits seamlessly. */
    if (kr_disc_read(LBA_LADDER_IMG, IMG_SECTORS, buf) == IMG_SECTORS &&
        memcmp(buf, "0.1v", 4) == 0) {
        const uint8_t *pix = buf + 64u;
        uint32_t src[60u * 60u];
        uint32_t up[120u * 120u];
        for (int i = 0; i < 3; i++) {
            unsigned ox = hidden_defs[i].img_x, oy = hidden_defs[i].img_y;
            for (unsigned y = 0; y < 60u; y++) {
                for (unsigned x = 0; x < 60u; x++) {
                    size_t off = ((size_t)(oy + y) * 512u + (size_t)(ox + x)) * 2u;
                    uint16_t v = (uint16_t)((unsigned)pix[off] | ((unsigned)pix[off + 1] << 8));
                    src[y * 60u + x] = argb1555_to_rgba8888(v);
                }
            }
            for (unsigned y = 0; y < 120u; y++) {
                unsigned sy = (y * 59u) / 119u;
                unsigned sy1 = sy + 1u < 60u ? sy + 1u : 59u;
                unsigned fy = ((y * 59u * 256u) / 119u) & 255u;
                for (unsigned x = 0; x < 120u; x++) {
                    unsigned sx = (x * 59u) / 119u;
                    unsigned sx1 = sx + 1u < 60u ? sx + 1u : 59u;
                    unsigned fx = ((x * 59u * 256u) / 119u) & 255u;
                    up[y * 120u + x] = lerp_rgba(src[sy * 60u + sx], src[sy * 60u + sx1],
                                                 src[sy1 * 60u + sx], src[sy1 * 60u + sx1], fx, fy);
                }
            }
            portrait_tex[i] = kr_overlay_create_texture(120u, 120u, up);
        }
    }

    /* 2. Sample a pure 30x30 purple stone marble patch from /SELECT_G.IMG (289,422) for Row 5. */
    if (kr_disc_read(LBA_SELECT_IMG, IMG_SECTORS, buf) == IMG_SECTORS &&
        memcmp(buf, "0.1v", 4) == 0) {
        const uint8_t *pix = buf + 64u;
        uint32_t tile[30u * 30u];
        for (unsigned y = 0; y < 30u; y++) {
            for (unsigned x = 0; x < 30u; x++) {
                size_t off = ((size_t)(422u + y) * 512u + (size_t)(289u + x)) * 2u;
                uint16_t v = (uint16_t)((unsigned)pix[off] | ((unsigned)pix[off + 1] << 8));
                tile[y * 30u + x] = argb1555_to_rgba8888(v);
            }
        }
        marble_tex = kr_overlay_create_texture(30u, 30u, tile);
    }
    free(buf);
}

static void play_cursor_sfx(kr_ctx *c) {
    kr_write32(c, RAM_SFX_ID, 0x0320u);
    kr_lib_call(c, FN_PLAY_SFX, 0, 0, 0, 0);
}

static void set_hidden_slot(kr_ctx *c, int player, uint32_t hslot) {
    rs.hidden_slot[player] = hslot;
    uint32_t slot_addr = player ? RAM_P2_SLOT : RAM_P1_SLOT;
    if (hslot >= 1u && hslot <= 3u)
        kr_write32(c, slot_addr, hidden_defs[hslot - 1u].base_slot);
    play_cursor_sfx(c);
}

static void leave_hidden_to(kr_ctx *c, int player, uint32_t grid_slot) {
    rs.hidden_slot[player] = 0u;
    uint32_t slot_addr = player ? RAM_P2_SLOT : RAM_P1_SLOT;
    kr_write32(c, slot_addr, grid_slot);
    play_cursor_sfx(c);
}

/* ---- Direction navigation hooks (P1 & P2) --------------------------------------------------------- */

static int handle_dir(kr_ctx *c, int player, int dir) {
    /* dir: 0=Up, 1=Down, 2=Left, 3=Right. Returns 1 if handled natively. */
    ensure_roster_init(c);
    if (kr_overlay_classic_mode()) return 0;
    uint32_t st = kr_read32(c, player ? RAM_P2_STATE : RAM_P1_STATE);
    if (st != 0u) return 0; /* Only intercept while actively browsing the fighter grid. */

    uint32_t cur = kr_read32(c, player ? RAM_P2_SLOT : RAM_P1_SLOT);
    uint32_t hs = rs.hidden_slot[player];

    if (hs >= 1u && hs <= 3u) {
        if (dir == 2) { /* Left */
            set_hidden_slot(c, player, hs > 1u ? hs - 1u : 3u);
        } else if (dir == 3) { /* Right */
            set_hidden_slot(c, player, hs < 3u ? hs + 1u : 1u);
        } else if (dir == 0) { /* Up -> back to Row 4 */
            leave_hidden_to(c, player, hidden_defs[hs - 1u].up_slot);
        } else if (dir == 1) { /* Down -> RANDOM / GROUP / HIDDEN bar */
            leave_hidden_to(c, player, hidden_defs[hs - 1u].down_slot);
        }
        return 1;
    }

    /* Entering Row 5 from Row 4 (slots 16..20) by pressing Down: */
    if (dir == 1 && cur >= 16u && cur <= 20u) {
        uint32_t target = (cur <= 17u) ? 1u : (cur == 18u ? 2u : 3u);
        set_hidden_slot(c, player, target);
        return 1;
    }

    /* Entering Row 5 from bottom action bar (slots 21..24) by pressing Up: */
    if (dir == 0 && cur >= 21u && cur <= 24u) {
        uint32_t target = (cur == 21u) ? 1u : (cur == 22u ? 2u : 3u);
        set_hidden_slot(c, player, target);
        return 1;
    }

    return 0;
}

void mkg_roster_p1_up(kr_ctx *c)    { if (!handle_dir(c, 0, 0)) f_8c1537e0(c); }
void mkg_roster_p1_down(kr_ctx *c)  { if (!handle_dir(c, 0, 1)) f_8c153b20(c); }
void mkg_roster_p1_left(kr_ctx *c)  { if (!handle_dir(c, 0, 2)) f_8c153e00(c); }
void mkg_roster_p1_right(kr_ctx *c) { if (!handle_dir(c, 0, 3)) f_8c1540c0(c); }

void mkg_roster_p2_up(kr_ctx *c)    { if (!handle_dir(c, 1, 0)) f_8c1538a0(c); }
void mkg_roster_p2_down(kr_ctx *c)  { if (!handle_dir(c, 1, 1)) f_8c153be0(c); }
void mkg_roster_p2_left(kr_ctx *c)  { if (!handle_dir(c, 1, 2)) f_8c153ec0(c); }
void mkg_roster_p2_right(kr_ctx *c) { if (!handle_dir(c, 1, 3)) f_8c154180(c); }

/* ---- Character Select enter & per-frame tick hooks (0x8C152200, 0x8C1528E0, 0x8C1548C0/B60) ------- */

void mkg_roster_enter(kr_ctx *c) {
    ensure_roster_init(c);
    if (!kr_overlay_classic_mode()) {
        rs.hidden_slot[0] = 0u;
        rs.hidden_slot[1] = 0u;
        rs.locked_hidden[0] = 0u;
        rs.locked_hidden[1] = 0u;
        const char *test_slot = getenv("KR_TEST_HIDDEN_SLOT");
        if (test_slot && test_slot[0] >= '1' && test_slot[0] <= '3')
            rs.hidden_slot[0] = (uint32_t)(test_slot[0] - '0');
        rs.active_countdown = 6u;
    }
    f_8c152200(c);
}

void mkg_roster_frame_tick(kr_ctx *c) {
    ensure_roster_init(c);
    if (!kr_overlay_classic_mode()) {
        rs.active_countdown = 4u;
        rs.p_state[0] = kr_read32(c, RAM_P1_STATE);
        rs.p_state[1] = kr_read32(c, RAM_P2_STATE);
    }
    f_8c1528e0(c);
}

void mkg_roster_p1_tick(kr_ctx *c) {
    ensure_roster_init(c);
    if (!kr_overlay_classic_mode()) {
        rs.active_countdown = 4u;
        rs.p_state[0] = kr_read32(c, RAM_P1_STATE);
    }
    f_8c1548c0(c);
}

void mkg_roster_p2_tick(kr_ctx *c) {
    ensure_roster_init(c);
    if (!kr_overlay_classic_mode()) {
        rs.active_countdown = 4u;
        rs.p_state[1] = kr_read32(c, RAM_P2_STATE);
    }
    f_8c154b60(c);
}

/* ---- Confirm fighter hooks (0x8C155120 for P1, 0x8C155560 for P2) --------------------------------- */

void mkg_roster_p1_confirm(kr_ctx *c) {
    ensure_roster_init(c);
    if (!kr_overlay_classic_mode() && rs.hidden_slot[0] >= 1u && rs.hidden_slot[0] <= 3u) {
        uint32_t fid = hidden_defs[rs.hidden_slot[0] - 1u].fighter_id;
        rs.locked_hidden[0] = rs.hidden_slot[0];
        kr_write32(c, RAM_P1_FIGHTER, fid);
        kr_write8(c, RAM_UNLOCK_GUSE, 0u);
        f_8c1551e0(c);
        return;
    }
    f_8c155120(c);
}

void mkg_roster_p2_confirm(kr_ctx *c) {
    ensure_roster_init(c);
    if (!kr_overlay_classic_mode() && rs.hidden_slot[1] >= 1u && rs.hidden_slot[1] <= 3u) {
        uint32_t fid = hidden_defs[rs.hidden_slot[1] - 1u].fighter_id;
        rs.locked_hidden[1] = rs.hidden_slot[1];
        kr_write32(c, RAM_P2_FIGHTER, fid);
        kr_write8(c, RAM_UNLOCK_GUSE, 0u);
        f_8c155620(c);
        return;
    }
    f_8c155560(c);
}

/* ---- Row 5 Stone-Beveled Hidden Fighters Overlay Drawing ------------------------------------------ */

int mkg_roster_event(const kr_overlay_event *ev) {
    (void)ev;
    return 0;
}

void mkg_roster_draw(void) {
    if (kr_overlay_classic_mode() || rs.active_countdown == 0u) return;
    rs.active_countdown--;
    load_disc_portraits_once();

    /* Repack the original 640x480 Character Select frame cleanly:
     *   - Top band    [0..414] (SELECT YOUR FIGHTER + 4x5 grid) -> [0..342]
     *   - Row 5 band  (NEW! GORO, NOOB SAIBOT, SEKTOR)          -> [340..426]
     *   - Bottom band [414..480] (RANDOM/GROUP/HIDDEN/WEAPON)   -> [424..480]
     * Matches MK Gold's exact purple stone palette & works in both 4:3 and 16:9! */
    kr_overlay_repack_vertical(414.0f, 342.0f, 424.0f);

    /* Purple stone marble backing strip matching SELECT_G.IMG borders (x=0..640, y=340..426). */
    if (marble_tex) {
        for (float tx = 0.0f; tx < 640.0f; tx += 64.0f) {
            kr_overlay_blit(marble_tex, tx, 340.0f, 64.0f, 86.0f, 0xE2DCF0FFu);
        }
    } else {
        kr_overlay_rect(0.0f, 340.0f, 640.0f, 86.0f, 0x625C7CFFu);
    }
    /* Subtle recessed stone tray frame matching the 4x5 grid walls (x=36..604). */
    kr_overlay_rect(36.0f, 345.0f, 568.0f, 76.0f, 0x241E34C8u);
    kr_overlay_frame(36.0f, 345.0f, 568.0f, 76.0f, 2.0f, 0x9C96B8FFu);

    /* Subtle side labels flanking the 3 hidden fighter portrait slots */
    kr_overlay_text_centered(92.0f, 369.0f, 1.35f, 0xE8C870FFu, "HIDDEN");
    kr_overlay_text_centered(92.0f, 387.0f, 1.35f, 0xD0C8E0FFu, "ROSTER");
    kr_overlay_text_centered(548.0f, 369.0f, 1.35f, 0xE8C870FFu, "MK GOLD");
    kr_overlay_text_centered(548.0f, 387.0f, 1.35f, 0xD0C8E0FFu, "UNLOCKED");

    /* 3 centered portrait cells (106x68 each, spaced 118px apart: x=150, 268, 386). */
    for (int i = 0; i < 3; i++) {
        float sx = 150.0f + (float)i * 118.0f;
        float sy = 349.0f;
        float sw = 104.0f;
        float sh = 68.0f;

        /* Stone bevel surround */
        kr_overlay_rect(sx - 2.0f, sy - 2.0f, sw + 4.0f, sh + 4.0f, 0x161224FFu);
        if (portrait_tex[i]) {
            kr_overlay_blit(portrait_tex[i], sx, sy, sw, sh, 0xFFFFFFFFu);
        } else {
            kr_overlay_rect(sx, sy, sw, sh, 0x2E1C28FFu);
        }
        /* Subtle bottom name gradient bar */
        kr_overlay_rect(sx, sy + sh - 15.0f, sw, 15.0f, 0x0A0610C0u);
        kr_overlay_text_centered(sx + sw * 0.5f, sy + sh - 12.0f, 1.15f, 0xF8E090FFu, hidden_defs[i].name);
        kr_overlay_frame(sx - 1.0f, sy - 1.0f, sw + 2.0f, sh + 2.0f, 1.5f, 0x8E88AAFFu);

        uint32_t slot_num = (uint32_t)(i + 1);
        int p1_here = (rs.hidden_slot[0] == slot_num);
        int p2_here = (rs.hidden_slot[1] == slot_num);
        if (p1_here) {
            kr_overlay_frame(sx - 4.0f, sy - 4.0f, sw + 8.0f, sh + 8.0f, 4.0f, 0xC81010FFu);
            kr_overlay_text(sx + sw * 0.5f - 6.0f, sy + 4.0f, 2.2f, 0xFF2820FFu, "1");
        }
        if (p2_here) {
            float inset = p1_here ? 2.0f : 4.0f;
            kr_overlay_frame(sx - inset, sy - inset, sw + inset * 2.0f, sh + inset * 2.0f, 3.0f, 0x18D828FFu);
            kr_overlay_text(sx + sw - 18.0f, sy + 4.0f, 2.2f, 0x38FF48FFu, "2");
        }
    }
}
