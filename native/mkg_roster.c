/* OpenMKGold: Expanded Character Select roster with Goro, Noob Saibot and Sektor.
 * The outer cells on Row 5 are Smoke and Cyber Sub-Zero in enhanced play.
 *
 * Clean-room design:
 *   - ZERO retail artwork is shipped in the repository.
 *   - At runtime, Goro, Noob Saibot, and Sektor's authentic Eurocom ARGB1555 mugshots are
 *     decoded directly from the player's own disc (/LADDER_G.IMG, LBA 234598), while the
 *     stepped Row 5 purple-stone bevel frames, outer marble wings, and P1 ("1") / P2 ("2")
 *     cursor number sprites are composited directly from /SELECT_G.IMG (LBA 532222).
 *   - Unused top/bottom overscan margins are reclaimed via kr_overlay_repack_bands so Rows 1-5
 *     share matching cell proportions and pixel-aligned vertical stone ridges above the
 *     unstretched RANDOM / GROUP / HIDDEN / WEAPON bar in both 4:3 and 16:9 widescreen.
 *   - While a player hovers or locks onto Row 5, mkg_roster_update_cursors suppresses the
 *     parked base-slot cursor on Rows 1-4 so only a single authentic cursor is ever drawn.
 *   - State (hidden slot indices for P1 & P2) is registered in kr_state_block(KR_STATE_GAME) for
 *     save states, rewind and online rollback. Drawing only reads this state.
 *
 * Character Select & Unlock addresses verified against Mortal Kombat Gold US V1.006 (T-9701N):
 *   1ST_READ.BIN SHA-256 0518524820d8a24d6978b494cf71a319635bbe6f8ad2c8941cf85bfa41d1e37a
 *   0x8C090C40              : VMU Load Configuration Data (restores unlock bytes from A1.bin)
 *   0x8C3361C0 / 0x8C3361C4 : P1 / P2 cursor slot (1..20 = grid, 21..24 = RANDOM/GROUP/HIDDEN/WEAPON)
 *   0x8C3361C8 / 0x8C3361CC : P1 / P2 select state (0 = choosing on grid, 1 = locked, 2 = submode)
 *   0x8C3361D8 / 0x8C3361DC : P1 / P2 hidden-mode flag (suppresses standard grid border & flash)
 *   0x8C3361E0 / 0x8C3361E4 : P1 / P2 number-hide flag (suppresses standard "1" / "2" sprite)
 *   0x8C33620F / 6211..6213 : Goro, Noob Saibot (x2), and Sektor unlock flags (0x8C336210 = Goro used)
 *   0x8C3162B4 / 0x8C3162BC : P1 / P2 confirmed fighter ID (15 = Goro, 17 = Noob Saibot, 22 = Sektor)
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifdef MKG_NO_PORT
#define MKG_PORT_REVISION 0u
#else
#include "../port/mkg_port_revision.h"
#endif
#include "mkg_enhancements.h"
#include "kr/kr_disc.h"
#include "kr/kr_lib.h"
#include "kr/kr_state.h"

#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* Original recompiled VMU & Character Select functions (retained by recompile.py). */
extern void f_8c090c40(kr_ctx *c); /* VMU Load Configuration Data */
extern void f_8c152200(kr_ctx *c); /* Character Select enter/init */
extern void f_8c1528e0(kr_ctx *c); /* Character Select per-frame update loop */
extern void f_8c152d40(kr_ctx *c); /* Character Select cursor border & 1/2 sprite builder */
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
#define RAM_P1_HIDMODE   0x8C3361D8u
#define RAM_P2_HIDMODE   0x8C3361DCu
#define RAM_P1_NUMHIDE   0x8C3361E0u
#define RAM_P2_NUMHIDE   0x8C3361E4u
#define RAM_P1_COSTUME   0x8C315474u
#define RAM_P1_FIGHTER   0x8C3162B4u
#define RAM_P2_FIGHTER   0x8C3162BCu
#define RAM_UNLOCK_GORO  0x8C33620Fu
#define RAM_UNLOCK_GUSE  0x8C336210u
#define RAM_UNLOCK_NOOB1 0x8C336211u
#define RAM_UNLOCK_NOOB2 0x8C336212u
#define RAM_UNLOCK_SEKT  0x8C336213u
#define RAM_SFX_ID       0x8C2F3138u
#define FN_PLAY_SFX      0x8C12FD80u

/* Disc LBAs for US V1.006 (T-9701N) portrait & select stone sheets. */
#define LBA_LADDER_IMG   234598u
#define LBA_SELECT_IMG   532222u
#define IMG_SECTORS      257u     /* 524,352 bytes = 64B header + 512x512x2 */

/* Row 5 texel geometry inside our 288x56 SELECT_G-matched composite strip:
 *   SELECT_G's 4x5 stone panel is 288 texels wide mapped across virtual x=[1..639] (w=638).
 *   Columns 2, 3, and 4 inner portrait recesses sit at exact SELECT_G texel X:
 *     Col 2 (Goro):        sx =  69 .. 115 (47 texels)
 *     Col 3 (Noob Saibot): sx = 121 .. 167 (47 texels)
 *     Col 4 (Sektor):      sx = 172 .. 218 (47 texels)
 *   Inner portrait Y sits at ty = 4 .. 46 (43 texels, matching Row 4 sy = 157 .. 199). */
#define ROW5_TEX_W       288u
#define ROW5_TEX_H       56u
#define ROW5_DST_X       1.0f
#define ROW5_DST_W       638.0f
#define ROW5_DST_Y       350.0f
#define ROW5_DST_H       94.0f

typedef struct {
    uint32_t fighter_id;
    uint32_t base_slot;    /* safe valid slot 1..20 parked underneath while hovering */
    uint32_t up_slot;      /* aligned Row 4 slot directly above (17=Shinnok, 18=Reiko, 19=Fujin) */
    uint32_t down_slot;    /* aligned bottom bar slot directly below (21..24) */
    unsigned img_x, img_y; /* 60x60 ARGB1555 origin inside LADDER_G.IMG */
    unsigned cell_sx;      /* exact SELECT_G column texel X (69, 121, 172) */
} hidden_fighter_def;

enum { HIDDEN_COUNT = 3, EXTRA_SLOT = 4, SMOKE_SLOT = 5 };
/* Portrait indices after the five selectable cells. */
enum { SMOKE_PORTRAIT = SMOKE_SLOT - 1, HUMAN_PORTRAIT = SMOKE_PORTRAIT + 4,
       ICE_PORTRAIT = HUMAN_PORTRAIT + 1, HUMAN_ALT_PORTRAIT };
static const hidden_fighter_def hidden_defs[] = {
    { 15u, 17u, 17u, 22u, 300u, 378u,  69u }, /* slot 1 (Col 2): Goro        */
    { 17u, 18u, 18u, 22u, 420u, 378u, 121u }, /* slot 2 (Col 3): Noob Saibot */
    { 22u, 19u, 19u, 23u, 240u, 438u, 172u }, /* slot 3 (Col 4): Sektor      */
    {  4u, 20u, 20u, 24u, 240u, 438u, 223u }, /* Cyber Sub-Zero */
    {  0u, 16u, 16u, 21u, 120u, 438u,  18u }, /* Smoke */
};

static unsigned row5_count(void) {
    if (kr_overlay_classic_mode()) return HIDDEN_COUNT;
#ifdef MKG_EXTRA_FIGHTER
    return kr_overlay_is_online() ? HIDDEN_COUNT : EXTRA_SLOT;
#else
    return SMOKE_SLOT;
#endif
}

/* Deterministic roster state (saved in kr_state_block for save states & online rollback). */
static struct {
    uint32_t hidden_slot[2];   /* 0 = normal 4x5/bar, 1 = Goro, 2 = Noob Saibot, 3 = Sektor, 4 = Cyber, 5 = Smoke */
    /* The old hidden slot occupied a 32-bit word. Its value fits in
     * the low byte, leaving three zero bytes per side in older saves. */
    struct { uint8_t hidden, preview, locked, partner; } pick[2];
    uint32_t visible_until;    /* virtual frame, never decremented from a draw callback */
    /* Preserve the v1.1.0 four-byte cursor records. On little-endian
     * hosts their low byte held the select state (0, 1 or 2). */
    struct {
        uint8_t state, flip_slot;
        uint16_t flip_start;   /* only used during an 84-tick turn */
    } cursor[2];
    uint8_t particle[200];
    uint8_t red_blood, meat[2], robot_color[2], human[2], zone;
} rs;
_Static_assert(sizeof rs == 236, "preserve the v1.1.0 roster state size");

static int roster_initialized;
#include "mkg_arena.h"
#include "mkg_meat.h"
#include "mkg_cyber.h"
#include "mkg_special.h"
#include "mkg_harpoon.h"
#include "mkg_arcade.h"

static unsigned portrait_tex[HUMAN_ALT_PORTRAIT + 1];
static unsigned flip_tex, meat_tex;
static unsigned row5_stone_tex[2]; /* compact and full layouts */
static uint8_t wardrobe_preview[2];
static unsigned cursor_num_tex[2]; /* authentic "1" (red) and "2" (green) sprites from SELECT_G.IMG */
static uint32_t roster_frame(void) {
    return (uint32_t)(kr_cycles / KR_FRAME_CYCLES);
}

static int art_loaded;

/* Only called by the player's offline stdio driver. Report the original
 * gameplay IDs and the mod selections separately, including fighter 0. */
void mkg_roster_agent_state(kr_ctx *c, char *out, unsigned capacity) {
    uint32_t left = rs.visible_until - roster_frame();
    static const char *const smoke[] = {
        "\"smoke\"", "\"smoke_purple\"", "\"smoke_silver\"", "\"smoke_violet\""
    };
    const char *robot[2] = {"null", "null"};
    for (unsigned p = 0; p < 2; ++p) {
        if (cyber_player(c, p))
            robot[p] = mkg_robot_id(p) == 4 ? "\"cyber_sub_zero\"" :
                       rs.human[p] ? "\"smoke_human\"" : smoke[robot_color(p)];
    }
    snprintf(out, capacity,
        "{\"arena\":{\"choice\":\"%s\",\"stage_id\":%u,\"weather\":\"%s\"},"
        "\"select_visible\":%s,\"cyborg_blood\":\"%s\","
        "\"p1\":{\"cursor\":%u,\"row5\":%u,\"fighter_id\":%u,\"robot\":%s,\"meat\":%s,\"costume\":%u,\"prototype\":\"%s\",\"prototype_loaded\":%s},"
        "\"p2\":{\"cursor\":%u,\"row5\":%u,\"fighter_id\":%u,\"robot\":%s,\"meat\":%s,\"costume\":%u,\"prototype\":\"%s\",\"prototype_loaded\":%s}}",
        rs.zone ? (arena_vs_choice() < ZONE_COUNT ? zone_names[arena_vs_choice()] : "Auto") : "",
        kr_read32(c, ZONE_CURRENT), kr_read32(c, ZONE_CURRENT) != WIND ? "" :
        (kr_read32(c, ZONE_FLAGS) & WIND_DRY) ? "dry" :
        (kr_read32(c, ZONE_FLAGS) & WIND_RED) ? "red" : "rain",
        left && left <= 6u ? "true" : "false", rs.red_blood ? "red" : "oil",
        kr_read32(c, RAM_P1_SLOT), rs.hidden_slot[0], kr_read32(c, RAM_P1_FIGHTER), robot[0],
        (rs.meat[0] || kr_read32(c, RAM_P1_MEAT)) ? "true" : "false",
        kr_read32(c, RAM_P1_COSTUME), prototype_label(c, 0), prototype_loaded(c, prototype_active_seat(c, 0)) ? "true" : "false",
        kr_read32(c, RAM_P2_SLOT), rs.hidden_slot[1], kr_read32(c, RAM_P2_FIGHTER), robot[1],
        (rs.meat[1] || kr_read32(c, RAM_P1_MEAT + 4)) ? "true" : "false",
        kr_read32(c, RAM_P1_COSTUME + 4), prototype_label(c, 1), prototype_loaded(c, prototype_active_seat(c, 1)) ? "true" : "false");
}

void mkg_ensure_hidden_unlocked(kr_ctx *c) {
    if (!c || kr_overlay_classic_mode()) return;
    kr_write8(c, RAM_UNLOCK_GORO, 1u);
    kr_write8(c, RAM_UNLOCK_GUSE, 0u);
    kr_write8(c, RAM_UNLOCK_NOOB1, 1u);
    kr_write8(c, RAM_UNLOCK_NOOB2, 1u);
    kr_write8(c, RAM_UNLOCK_SEKT, 1u);
}

static void register_roster_state(void) {
    kr_state_block("mkg-roster", &rs, sizeof rs, KR_STATE_GAME);
    kr_state_block("mkg-robot-audio", &robot_audio, sizeof robot_audio, KR_STATE_HOST);
}

static uint8_t roster_net_offer(void) {
    return arena_net_offer() | arcade_net_offer();
}

/* Both blocks must precede kr_play's rollback ring. The mixer resets its
 * callback during startup, so attach that only when the roster goes live. */
__attribute__((constructor)) static void register_player_roster(void) {
    if (kr_overlay_is_player()) {
        register_roster_state();
        /* Version the rules independently of the optional room.
         * Stage sound commands also advance Gold's shared voice cursor.
         * Costume turns, mirror rules and versus texture keys must agree.
         * Module builds omit both extra robots and the Meat shortcut. */
#ifdef MKG_EXTRA_FIGHTER
        const uint64_t rules = UINT64_C(0x4d4b474d4f440006);
#else
        const uint64_t rules = UINT64_C(0x4d4b475a4f4e450b);
#endif
        /* A port that is not the same leaves other values in dead registers,
         * which the comparison of the two machines would take for a fault. */
        kr_overlay_register_net_features(rules ^ (uint64_t)MKG_PORT_REVISION << 8, roster_net_offer);
    }
}

static void roster_mix(int32_t *sum, unsigned count, void *user) {
    mkg_robot_mix(sum, count, user);
    crossing_peaks(sum, count);
}

static void ensure_roster_init(kr_ctx *c) {
    mkg_enhancements_ensure_registered();
    if (!roster_initialized) {
        if (!kr_overlay_is_player()) register_roster_state();
        kr_mixer_set_preclip(roster_mix, NULL);
        roster_initialized = 1;
    }
    mkg_ensure_hidden_unlocked(c);
}

/* Options row 7 has separate left/right dispatch sites but both call
 * 8C15CA00. Only the retail on/off bit belongs in the saved VMU byte.
 * Keep the cyborg choice in the same session state as the particle tint. */
#define RAM_BLOOD_ON      0x8C3369A5u
#define RAM_BLOOD_LABEL   0x8C336AC0u /* table 8C3369B0 + 7 * 36 + 20 */
#define RAM_BLOOD_TEXT    0x8C00EE10u /* between Online and the two winner captions */
#define OPTIONS_LEFT_PR   0x8C15A52Eu
#define OPTIONS_RIGHT_PR  0x8C15A58Eu

extern void f_8c15ca00(kr_ctx *);
extern void f_8c15cca0(kr_ctx *);

void mkg_options_blood(kr_ctx *c) {
    if (kr_overlay_classic_mode() ||
        (c->pr != OPTIONS_LEFT_PR && c->pr != OPTIONS_RIGHT_PR)) {
        f_8c15ca00(c);
        return;
    }
    ensure_roster_init(c);
    enum { BLOOD_OFF, CYBORG_OIL, CYBORG_RED };
    unsigned current = kr_read8(c, RAM_BLOOD_ON) ? (rs.red_blood ? CYBORG_RED : CYBORG_OIL) : BLOOD_OFF;
    unsigned next = (current + (c->pr == OPTIONS_LEFT_PR ? 2 : 1)) % 3;
    if (next != BLOOD_OFF) rs.red_blood = next == CYBORG_RED;
    kr_write8(c, RAM_BLOOD_ON, next != BLOOD_OFF);
}

/* Let the game lay out, highlight and draw the row with its own font. All
 * other rows keep using the shared format buffer. Preserve Blood Disabled. */
void mkg_options_refresh(kr_ctx *c) {
    arcade_options_label(c);
    if (kr_overlay_classic_mode() || !kr_read8(c, RAM_BLOOD_ON)) {
        f_8c15cca0(c);
        return;
    }
    ensure_roster_init(c);
    const char *label = rs.red_blood ? "Blood On  Cyborg Red" : "Blood On  Cyborg Oil";
    for (unsigned i = 0; ; i++) {
        kr_write8(c, RAM_BLOOD_TEXT + i, (uint8_t)label[i]);
        if (!label[i]) break;
    }
    uint32_t previous = kr_read32(c, RAM_BLOOD_LABEL);
    kr_write32(c, RAM_BLOOD_LABEL, RAM_BLOOD_TEXT);
    f_8c15cca0(c);
    kr_write32(c, RAM_BLOOD_LABEL, previous);
}

/* 0x8C090C40: VMU Load Configuration Data -> RAM. Re-asserts hidden fighter unlocks in enhanced
 * player mode even if the user's saved A1.bin had Goro, Noob Saibot, or Sektor locked. */
void mkg_roster_vmu_load(kr_ctx *c) {
    f_8c090c40(c);
    if (!kr_overlay_classic_mode()) kr_write8(c, ZONE_EXTRA, 0);
    mkg_ensure_hidden_unlocked(c);
}

static uint32_t argb1555_to_rgba8888(uint16_t v) {
    uint32_t r = ((uint32_t)(v >> 10) & 31u) * 255u / 31u;
    uint32_t g = ((uint32_t)(v >> 5) & 31u) * 255u / 31u;
    uint32_t b = ((uint32_t)v & 31u) * 255u / 31u;
    /* OpenGL GL_UNSIGNED_BYTE GL_RGBA in little-endian u32: 0xAABBGGRR. */
    return 0xFF000000u | (b << 16) | (g << 8) | r;
}

static uint32_t sample_select_px(const uint8_t *pix, unsigned x, unsigned y) {
    if (x >= 512u) x = 511u;
    if (y >= 512u) y = 511u;
    size_t off = ((size_t)y * 512u + (size_t)x) * 2u;
    uint16_t v = (uint16_t)((unsigned)pix[off] | ((unsigned)pix[off + 1u] << 8));
    return argb1555_to_rgba8888(v);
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

/* Sample seamless outer purple marble from SELECT_G.IMG's clean bottom marble apron (y=205..214,
 * x=18..269) using mirrored coordinates so there are zero tiling seams on the Row 5 side wings. */
static uint32_t sample_outer_marble(const uint8_t *pix, unsigned x, unsigned y) {
    if (x <= 13u || x >= 275u) {
        /* Preserve exact left/right outer panel bevel edge of SELECT_G (sy = 154..209). */
        unsigned sy = 154u + (y < 55u ? y : 55u);
        return sample_select_px(pix, x, sy);
    }
    unsigned span_x = 240u;
    unsigned mx = (x * 2u) % (span_x * 2u);
    if (mx >= span_x) mx = span_x * 2u - 1u - mx;
    unsigned span_y = 9u;
    unsigned my = (y + (x / 29u)) % (span_y * 2u);
    if (my >= span_y) my = span_y * 2u - 1u - my;
    return sample_select_px(pix, 20u + mx, 205u + my);
}

#ifndef MKG_EXTRA_FIGHTER
/* Frame the tilted helmet from VS_SE_GE against the storm sky on
 * LADDER_G. Box-filter it to the same resolution as the ladder portraits
 * before the shared resize. Keep the original dark visor and silver dome. */
static int cyber_portrait(const uint8_t *ladder, uint32_t *dst, int ice) {
    uint32_t lba, size;
    if (!kr_disc_find("VS_SE_GE.IMG", &lba, &size) || size != 262208u) return 0;
    uint8_t *img = malloc(129u * 2048u);
    if (!img) return 0;
    int ok = kr_disc_read(lba, 129, img) == 129 && !memcmp(img, "0.1v", 4);
    if (ok) {
        for (unsigned y = 0; y < 58; ++y) {
            for (unsigned x = 0; x < 58; ++x) {
                uint32_t taps[4];
                for (unsigned k = 0; k < 4; ++k) {
                    unsigned sx = 2 * x + (k & 1), sy = 2 * y + (k >> 1);
                    unsigned u = 145 - sx * 104 / 116, v = 6 + sy * 90 / 116;
                    unsigned offset = 64 + 2 * (v * 512 + u);
                    uint16_t pixel = img[offset] | ((unsigned)img[offset + 1] << 8);
                    if (pixel & 0x8000u)
                        taps[k] = argb1555_to_rgba8888(ice ? ice_highlight(cyber_vs_blue(pixel)) : cyber_vs_blue(pixel));
                    else
                        taps[k] = sample_select_px(ladder, 268 + sx * 2, 123 + sy);
                }
                dst[y * 58 + x] = lerp_rgba(taps[0], taps[1], taps[2], taps[3], 128, 128);
            }
        }
    }
    free(img);
    return ok;
}
#endif

/* Both the overlay and the arcade ladder use the same 58x58 crop. */
static void read_portrait(const uint8_t *pix, unsigned i, uint32_t *src) {
    int ice = i == ICE_PORTRAIT;
    if (ice) i = HIDDEN_COUNT;
    int silver = i == HUMAN_ALT_PORTRAIT;
    if (silver) i = HUMAN_PORTRAIT;
#ifndef MKG_EXTRA_FIGHTER
    if (i == HIDDEN_COUNT && cyber_portrait(pix, src, ice)) return;
#endif
    unsigned idx = i >= SMOKE_SLOT ? SMOKE_SLOT - 1 : i;
    unsigned ox = hidden_defs[idx].img_x + 1u, oy = hidden_defs[idx].img_y + 1u;
    /* Masked Sub-Zero, LADDER_G.GEO UVs at +0x8fd8. */
    if (i == HUMAN_PORTRAIT) { ox = 125; oy = 317; }
    for (unsigned y = 0; y < 58u; y++) {
        for (unsigned x = 0; x < 58u; x++) {
            size_t off = ((size_t)(oy + y) * 512u + (size_t)(ox + x)) * 2u;
            uint16_t v = (uint16_t)((unsigned)pix[off] | ((unsigned)pix[off + 1u] << 8));
            if (i == HIDDEN_COUNT) v = ice ? ice_highlight(cyber_blue(v)) : cyber_blue(v);
            if (i == HUMAN_PORTRAIT)
                v = human_portrait_pixel(pix, ox + x, oy + y, v, silver);
            else if (i >= SMOKE_PORTRAIT) v = smoke_palette(v, i - SMOKE_PORTRAIT, 1);
            /* Mirror only the cyborg Smoke portraits. This shared
             * crop also supplies the arcade player tile. */
            unsigned dx = i >= SMOKE_PORTRAIT && i < HUMAN_PORTRAIT ? 57u - x : x;
            src[y * 58u + dx] = argb1555_to_rgba8888(v);
        }
    }
}

#include "mkg_cyber_ladder.h"

static void load_disc_portraits_once(void) {
    if (art_loaded || !kr_overlay_is_player()) return;
    art_loaded = 1;
    if (meat_enabled()) {
        uint32_t tile[58 * 58] = {0};
        if (meat_tile(tile)) meat_tex = kr_overlay_create_texture(58, 58, tile);
    }

    uint8_t *buf = malloc((size_t)IMG_SECTORS * 2048u);
    if (!buf) return;

    /* 1. Decode Goro, Noob Saibot, and Sektor 60x60 mugshots from /LADDER_G.IMG (inset by 1px to
     *    58x58 and bilinearly upscaled to 116x116 so edges never bleed neighboring sheet texels). */
    if (kr_disc_read(LBA_LADDER_IMG, IMG_SECTORS, buf) == IMG_SECTORS &&
        memcmp(buf, "0.1v", 4) == 0) {
        const uint8_t *pix = buf + 64u;
        uint32_t src[58u * 58u];
        uint32_t up[116u * 116u];
        for (int i = 0; i <= HUMAN_ALT_PORTRAIT; i++) {
#ifdef MKG_EXTRA_FIGHTER
            if (i >= HIDDEN_COUNT) continue;
#endif
            read_portrait(pix, i, src);
            for (unsigned y = 0; y < 116u; y++) {
                unsigned sy = (y * 57u) / 115u;
                unsigned sy1 = sy + 1u < 58u ? sy + 1u : 57u;
                unsigned fy = ((y * 57u * 256u) / 115u) & 255u;
                for (unsigned x = 0; x < 116u; x++) {
                    unsigned sx = (x * 57u) / 115u;
                    unsigned sx1 = sx + 1u < 58u ? sx + 1u : 57u;
                    unsigned fx = ((x * 57u * 256u) / 115u) & 255u;
                    up[y * 116u + x] = lerp_rgba(src[sy * 58u + sx], src[sy * 58u + sx1],
                                                 src[sy1 * 58u + sx], src[sy1 * 58u + sx1], fx, fy);
                }
            }
            portrait_tex[i] = kr_overlay_create_texture(116u, 116u, up);
        }
    }

    /* 2. Synthesize the authentic 288x56 stepped Row 5 carved purple-stone frame + decode the
     *    authentic P1 ("1") and P2 ("2") cursor sprites directly from /SELECT_G.IMG. */
    if (kr_disc_read(LBA_SELECT_IMG, IMG_SECTORS, buf) == IMG_SECTORS &&
        memcmp(buf, "0.1v", 4) == 0) {
        const uint8_t *pix = buf + 64u;
        uint32_t *stone = malloc((size_t)ROW5_TEX_W * ROW5_TEX_H * sizeof(uint32_t));
        if (stone) {
            for (unsigned wide = 0; wide < 2; ++wide) {
                unsigned right = wide ? 269u : 218u;
                unsigned left = wide ? 14u : 65u;
#ifdef MKG_EXTRA_FIGHTER
                left = 65u;
#endif
                for (unsigned ty = 0; ty < ROW5_TEX_H; ty++) {
                    for (unsigned sx = 0; sx < ROW5_TEX_W; sx++) {
                        uint32_t out = 0u;
                        if (sx < left || sx > right + 4u) {
                            /* Side wings under Col 1 (Kai) & Col 5 (Quan Chi): leave ty=0..3 transparent
                             * so Row 4's original bottom stone border stays completely intact, then fill
                             * ty=4..55 with seamless SELECT_G outer purple marble. */
                            if (ty >= 4u)
                                out = sample_outer_marble(pix, sx, ty);
                        } else if (ty < 4u) {
                            /* Horizontal carved stone divider between Row 4 (Cols 2..4) and Row 5. */
                            unsigned src_x = sx;
                            if (sx < left + 4u) src_x = 14u + (sx - left);
                            else if (sx > right) src_x = 270u + (sx - right - 1u);
                            out = sample_select_px(pix, src_x, 153u + ty);
                        } else if (ty < 47u) {
                            /* Row 5 cells (Cols 2, 3, 4) + authentic carved vertical stone walls. */
                            unsigned src_y = 157u + (ty - 4u);
                            unsigned src_x = sx;
                            if (sx < left + 4u) src_x = 14u + (sx - left);          /* outer left sunken wall */
                            else if (sx > right) src_x = 270u + (sx - right - 1u); /* outer right wall */
                            out = sample_select_px(pix, src_x, src_y);
                        } else {
                            /* Bottom outer carved stone wall + marble apron (SELECT_G sy = 200..208). */
                            unsigned src_y = 200u + (ty - 47u);
                            unsigned src_x = sx;
                            if (sx < left + 4u) src_x = 14u + (sx - left);
                            else if (sx > right) src_x = 270u + (sx - right - 1u);
                            out = sample_select_px(pix, src_x, src_y);
                        }
                        stone[ty * ROW5_TEX_W + sx] = out;
                    }
                }
                row5_stone_tex[wide] = kr_overlay_create_texture(ROW5_TEX_W, ROW5_TEX_H, stone);
            }
            free(stone);
        }

        /* SELECT_G.GEO +0x1b60, back of the rotating selection tile. */
        uint32_t back[60 * 60];
        for (unsigned y = 0; y < 60; ++y)
            for (unsigned x = 0; x < 60; ++x)
                back[y * 60 + x] = sample_select_px(pix, 120 + x, 396 + y);
        flip_tex = kr_overlay_create_texture(60, 60, back);

        /* Authentic Red "1" sprite (SELECT_G x=475..500, y=223..269 -> 26x47). */
        uint32_t num1[26u * 47u];
        for (unsigned y = 0; y < 47u; y++) {
            for (unsigned x = 0; x < 26u; x++) {
                uint32_t c = sample_select_px(pix, 475u + x, 223u + y);
                unsigned r = c & 255u, g = (c >> 8) & 255u, b = (c >> 16) & 255u;
                unsigned a = 0u;
                if (r > 32u && r > g * 2u && r > b * 2u) {
                    a = (r - 24u) * 255u / 110u;
                    if (a > 255u) a = 255u;
                }
                num1[y * 26u + x] = (c & 0x00FFFFFFu) | (a << 24);
            }
        }
        cursor_num_tex[0] = kr_overlay_create_texture(26u, 47u, num1);

        /* Authentic Green "2" sprite (SELECT_G x=359..392, y=359..399 -> 34x41). */
        uint32_t num2[34u * 41u];
        for (unsigned y = 0; y < 41u; y++) {
            for (unsigned x = 0; x < 34u; x++) {
                uint32_t c = sample_select_px(pix, 359u + x, 359u + y);
                unsigned r = c & 255u, g = (c >> 8) & 255u, b = (c >> 16) & 255u;
                unsigned a = 0u;
                if (g > 32u && g > r * 2u && g > b * 2u) {
                    a = (g - 24u) * 255u / 110u;
                    if (a > 255u) a = 255u;
                }
                num2[y * 34u + x] = (c & 0x00FFFFFFu) | (a << 24);
            }
        }
        cursor_num_tex[1] = kr_overlay_create_texture(34u, 41u, num2);
    }
    free(buf);
}

static void finish_cursor_move(kr_ctx *c) {
    /* The intercepted direction bypassed the original movement epilogue.
     * Rebuild both cursors, play a single sound and retire the input task.
     * Otherwise that same task runs again on every subsequent update. */
    kr_lib_call(c, 0x8C152D40u, 0, 0, 0, 0);
    kr_write32(c, RAM_SFX_ID, 0x0320u);
    kr_lib_call(c, FN_PLAY_SFX, 0, 0, 0, 0);
    kr_lib_call(c, 0x8C088440u, 0, 0, 0, 0);
}

static void set_hidden_slot(kr_ctx *c, int player, uint32_t hslot) {
    rs.hidden_slot[player] = hslot;
    uint32_t slot_addr = player ? RAM_P2_SLOT : RAM_P1_SLOT;
    if (hslot >= 1u && hslot <= row5_count())
        kr_write32(c, slot_addr, hidden_defs[hslot - 1u].base_slot);
    finish_cursor_move(c);
}

static void leave_hidden_to(kr_ctx *c, int player, uint32_t grid_slot) {
    rs.hidden_slot[player] = 0u;
    uint32_t slot_addr = player ? RAM_P2_SLOT : RAM_P1_SLOT;
    kr_write32(c, slot_addr, grid_slot);
    finish_cursor_move(c);
}

/* A portrait may turn for both players, but has only one guest task.
 * Keep the second request with its cursor, including across rollback. */
enum { SHARED_TURN = 0x80 };

/* ---- Direction navigation hooks (P1 & P2) --------------------------------------------------------- */

static int handle_dir(kr_ctx *c, int player, int dir) {
    /* dir: 0=Up, 1=Down, 2=Left, 3=Right. Returns 1 if handled natively. */
    ensure_roster_init(c);
    if (kr_overlay_classic_mode()) return 0;
    uint32_t st = kr_read32(c, player ? RAM_P2_STATE : RAM_P1_STATE);
    if (st != 0u) return 0; /* Only intercept while actively browsing the fighter grid. */
    if (arena_step(c, player, dir)) {
        finish_cursor_move(c);
        return 1;
    }
    if (rs.cursor[player].flip_slot & SHARED_TURN) rs.cursor[player].flip_slot = 0;
    if (!meat_locked(player)) rs.meat[player & 1] = 0;
    prototype_hover(c, (unsigned)player, 0);

    uint32_t cur = kr_read32(c, player ? RAM_P2_SLOT : RAM_P1_SLOT);
    uint32_t hs = rs.hidden_slot[player];

    unsigned count = row5_count();
    if (hs >= 1u && hs <= count) {
        if (dir == 2) { /* Left */
            set_hidden_slot(c, player, hs > 1u ? hs - 1u : count);
        } else if (dir == 3) { /* Right */
            set_hidden_slot(c, player, hs < count ? hs + 1u : 1u);
        } else if (dir == 0) { /* Up -> directly into aligned Row 4 column (17, 18, 19) */
            leave_hidden_to(c, player, hidden_defs[hs - 1u].up_slot);
        } else if (dir == 1) { /* Down -> RANDOM / GROUP / HIDDEN / WEAPON bar */
            leave_hidden_to(c, player, hidden_defs[hs - 1u].down_slot);
        }
        return 1;
    }

    /* Entering Row 5 from Row 4 (slots 16..20) by pressing Down:
     *   Col 1 (16 Kai) & Col 2 (17 Shinnok) -> Goro (Col 2)
     *   Col 3 (18 Reiko)                    -> Noob Saibot (Col 3)
     *   Col 4 (19 Fujin) -> Sektor. Col 5 (20 Quan Chi) -> outer slot if present */
    if (dir == 1 && cur >= 16u && cur <= 20u) {
        uint32_t target = cur <= 17u ? 1u : cur - 16u;
        if (cur == 16u && count == SMOKE_SLOT) target = SMOKE_SLOT;
        if (target > count) target = count;
        set_hidden_slot(c, player, target);
        return 1;
    }

    /* Entering Row 5 from bottom action bar (slots 21..24) by pressing Up: */
    if (dir == 0 && cur >= 21u && cur <= 24u) {
        uint32_t target = cur - 20u;
        if (cur == 21u && count == SMOKE_SLOT) target = SMOKE_SLOT;
        if (target > count) target = count;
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

/* ---- Character Select enter, cursor suppression & per-frame tick hooks ---------------------------- */

void mkg_roster_enter(kr_ctx *c) {
    ensure_roster_init(c);
    if (kr_overlay_classic_mode()) { f_8c152200(c); return; }
    /* 0x8C152200 dispatches four task phases. The game consumes the phase
     * at object + 0x84, so sample it before delegating. Only phase 0 is init. */
    uint32_t obj = 0x8C000000u | ((kr_read32(c, 0x8C2F3120u) & 0x00FFFFFFu) << 2);
    int entering = kr_read32(c, obj + 0x84u) == 0;
    f_8c152200(c);
    rs.visible_until = roster_frame() + 6u;
    if (entering) {
        /* 8C15228C skips the grid when the surviving player resumes the
         * ladder after a challenge. Carry that player's skin only. */
        unsigned a = kr_read32(c, 0x8c33619cu), b = kr_read32(c, 0x8c3361a0u);
        unsigned ladder = kr_read32(c, 0x8c3249d4u);
        int bypass = ladder && a != 2 && b != 2;
        if (getenv("MKG_CYBER_TRACE"))
            fprintf(stderr, "[cyber] selection %u ladder=%u players=%u,%u\n", roster_frame(), ladder, a, b);
        mkg_ensure_hidden_unlocked(c);
        rs.zone = 0;
        arena_select(c, ZONE_COUNT);
        rs.hidden_slot[0] = 0u;
        rs.hidden_slot[1] = 0u;
        for (unsigned p = 0; p < 2; ++p) {
            if (bypass && (p ? b : a) == 1 &&
                (cyber_player(c, p) || meat_locked(p) || prototype_requested(c, p))) continue;
            meat_release(c, p);
            memset(&rs.pick[p], 0, sizeof rs.pick[p]);
            rs.robot_color[p] = 0;
            rs.human[p] = 0;
        }
        rs.cursor[0].flip_slot = rs.cursor[1].flip_slot = 0;
        wardrobe_preview[0] = wardrobe_preview[1] = 0;
        memset(rs.particle, 0, sizeof rs.particle);
        if (bypass || kr_overlay_is_online()) return;
        const char *test_slot = getenv("KR_TEST_HIDDEN_SLOT");
        if (test_slot && test_slot[0] >= '1' && test_slot[0] <= '0' + (int)row5_count()) {
            uint32_t hs = (uint32_t)(test_slot[0] - '0');
            rs.hidden_slot[0] = hs;
            kr_write32(c, RAM_P1_SLOT, hidden_defs[hs - 1u].base_slot);
        }
        const char *test_p2 = getenv("KR_TEST_HIDDEN_SLOT_P2");
        if (test_p2 && test_p2[0] >= '1' && test_p2[0] <= '0' + (int)row5_count()) {
            uint32_t hs2 = (uint32_t)(test_p2[0] - '0');
            rs.hidden_slot[1] = hs2;
            kr_write32(c, RAM_P2_SLOT, hidden_defs[hs2 - 1u].base_slot);
        }
    }
}

/* Only the display needs these two indices. Like the overlay textures
 * they are rebuilt from the cursor tick, outside the saved input state.
 * Keep retail looks out of prototype_choice and the combat loader. */
_Static_assert(CARD_COUNT <= PROTO_INDEX + 1u, "preview fits below shared bit");

static void wardrobe_hover(kr_ctx *c) {
    for (unsigned p = 0; p < 2; ++p) {
        wardrobe_preview[p] = 0;
        if (!meat_enabled() || rs.meat[p] || rs.pick[p].preview ||
            !kr_read32(c, 0x8c33619cu + 4*p) || kr_read32(c, RAM_P1_HIDMODE + 4*p)) continue;
        unsigned cell = meat_cell(c, p);
        if (!cell || cell > 20 + HIDDEN_COUNT) continue;
        unsigned id = cell > 20 ? hidden_defs[cell - 21].fighter_id : prototype_cell(c, cell);
        unsigned raw = kr_read32(c, RAM_P1_COSTUME + 4*p);
        if (id > 22 || raw > 3) continue;
        unsigned other = 1 - p;
        int shared = kr_read32(c, 0x8c33619cu + 4*other) && meat_cell(c, other) == cell;
        uint32_t row = 0x8c32ce78u + 4*id;
        unsigned slot = kr_read8(c, row + raw);
        /* Mirror the stock tie-break for a direct matchup, including
         * slot aliases. Never change either player's actual selection. */
        if (p && shared && !rs.meat[0] && !rs.pick[0].preview &&
            !kr_read32(c, RAM_P1_HIDMODE) && kr_read32(c, 0x8c21f044u) != 1) {
            unsigned first = kr_read32(c, RAM_P1_COSTUME);
            if (first <= 3 && kr_read8(c, row + first) == slot)
                slot = kr_read8(c, row + (raw ^ 1u));
        }
        if (!slot) continue; /* retain the existing default portrait */
        unsigned look = wardrobe_find(id, slot);
        if (!look) continue;
        if (shared) look |= PROTO_SHARED;
        wardrobe_preview[p] = (uint8_t)look;
    }
}

/* 0x8C152D40: Character Select cursor border (objects 7/8) & "1"/"2" sprite (0x266/0x267) builder.
 * Temporarily asserting RAM_P*_HIDMODE and RAM_P*_NUMHIDE while a player is on Row 5 tells the
 * engine's own cursor routine to hide the parked base-slot cursor on Rows 1-4 cleanly. */
void mkg_roster_update_cursors(kr_ctx *c) {
    ensure_roster_init(c);
    /* The team picker moves to slot 2 or 4 after the first lock.
     * Drop the old hover without changing that fighter's outfit. */
    if (meat_enabled() && kr_read32(c, 0x8c21f044u) == 1) {
        for (unsigned p = 0; p < 2; ++p) {
            if (rs.hidden_slot[p] && kr_read32(c, RAM_P1_NUMHIDE + 4 * p) &&
                kr_read32(c, RAM_P1_SLOT + 4 * p) == (p ? 4u : 2u))
                rs.hidden_slot[p] = 0;
        }
    }
    meat_shared(c);
    wardrobe_hover(c);
    if (kr_overlay_classic_mode() || (rs.hidden_slot[0] == 0u && rs.hidden_slot[1] == 0u)) {
        f_8c152d40(c);
        return;
    }
    uint32_t p1_hid = kr_read32(c, RAM_P1_HIDMODE);
    uint32_t p1_num = kr_read32(c, RAM_P1_NUMHIDE);
    uint32_t p2_hid = kr_read32(c, RAM_P2_HIDMODE);
    uint32_t p2_num = kr_read32(c, RAM_P2_NUMHIDE);
    if (rs.hidden_slot[0] >= 1u && rs.hidden_slot[0] <= row5_count()) {
        kr_write32(c, RAM_P1_HIDMODE, 1u);
        kr_write32(c, RAM_P1_NUMHIDE, 1u);
    }
    if (rs.hidden_slot[1] >= 1u && rs.hidden_slot[1] <= row5_count()) {
        kr_write32(c, RAM_P2_HIDMODE, 1u);
        kr_write32(c, RAM_P2_NUMHIDE, 1u);
    }
    f_8c152d40(c);
    kr_write32(c, RAM_P1_HIDMODE, p1_hid);
    kr_write32(c, RAM_P1_NUMHIDE, p1_num);
    kr_write32(c, RAM_P2_HIDMODE, p2_hid);
    kr_write32(c, RAM_P2_NUMHIDE, p2_num);
}

/* US 8C15512A and 8C15556A check Hidden, Block and Run in the guest's
 * active-low input words. Sample before we fake Hidden for row 5. */
static int hidden_smoke(kr_ctx *c, unsigned p) {
    return rs.hidden_slot[p] == SMOKE_SLOT && row5_count() == SMOKE_SLOT &&
           kr_read32(c, RAM_P1_HIDMODE + 4 * p);
}

static int select_block(kr_ctx *c, unsigned p) {
    return !(kr_read32(c, 0x8c2f3078u) & (p ? 0x2000u : 0x20u));
}

static int select_run(kr_ctx *c, unsigned p) {
    return !(kr_read32(c, 0x8c2f307cu) & (p ? 0x40u : 0x04u));
}

static unsigned robot_outfit(kr_ctx *c, unsigned p) {
    if (row5_count() != SMOKE_SLOT || rs.hidden_slot[p] < EXTRA_SLOT) return 0;
    return kr_read32(c, RAM_P1_COSTUME + 4 * p) & (rs.hidden_slot[p] == SMOKE_SLOT ? 3u : 1u);
}

/* The select handlers at 8C154A42 and 8C154CE2 reject a second
 * Start+attack while the same portrait is turning. A-1 contains the
 * Start mask. The successful process lookup leaves carry set, R2 equal
 * to the other side's turn ID and A0 pointing at that task. Never start
 * a competing task on the same portrait object. */
static void share_turn(kr_ctx *c, unsigned p) {
    if (!meat_enabled() || rs.cursor[p].state || rs.pick[p].hidden || meat_locked(p) ||
        (kr_read32(c, RAM_P1_HIDMODE + 4 * p) && !hidden_smoke(c, p)) ||
        kr_read32(c, RAM_P1_SLOT) != kr_read32(c, RAM_P2_SLOT) ||
        kr_read32(c, 0x8c2f3100u) != (p ? 0x20u : 4u) || !(kr_read32(c, 0x8c2f3128u) & 1u) ||
        kr_read32(c, 0x8c2f3138u) != 0x239u - p)
        return;
    uint32_t h = kr_read32(c, 0x8c2f3104u);
    uint32_t task = 0x8c000000u | (h << 2);
    unsigned cell = meat_cell(c, p);
    if (!cell || !h || h >= 0x400000u - 3 || kr_read32(c, task + 8) != 0x8c155b40u ||
        kr_read32(c, task + 12) != 0x239u - p)
        return;
    rs.cursor[p].flip_slot = (uint8_t)(SHARED_TURN | cell);
    rs.cursor[p].flip_start = (uint16_t)roster_frame();
}

static void finish_shared_turn(kr_ctx *c, unsigned p, int completed) {
    unsigned slot = rs.cursor[p].flip_slot;
    if (!(slot & SHARED_TURN)) return;
    rs.cursor[p].flip_slot = 0;
    if (!completed || (uint16_t)(roster_frame() - rs.cursor[p].flip_start) > 100 ||
        slot != (SHARED_TURN | meat_cell(c, p)) || rs.pick[p].hidden || meat_locked(p) ||
        kr_read32(c, RAM_P1_STATE + 4 * p) ||
        (kr_read32(c, RAM_P1_HIDMODE + 4 * p) && !hidden_smoke(c, p)))
        return;
    uint32_t addr = RAM_P1_COSTUME + 4 * p;
    unsigned before = kr_read32(c, addr);
    if (before > 3) return;
    if (prototype_partner(c, p)) {
        prototype_partner_flip(c, p);
        return;
    }
    kr_write32(c, addr, (before + 1) & 3u);
    meat_flip_done(c, p, before);
    rs.robot_color[p] = robot_outfit(c, p);
}

/* The original costume task rotates a portrait for 32 ticks, pauses on its
 * back for 20, then completes the turn in 32. The fifth row is an overlay.
 * Keep its parked fourth-row portrait still and follow the same task clock
 * for the visible cell. Let the game finish the turn before advancing
 * past duplicate looks. Both peers run this from the same controller input. */
extern void f_8c155b40(kr_ctx *);
void mkg_roster_flip(kr_ctx *c) {
    const uint32_t task = 0x8c000000u | ((kr_read32(c, 0x8c2f3120u) & 0xffffffu) << 2);
    unsigned p = kr_read32(c, task + 12) - 0x238u;
    if (p > 1 || !meat_enabled()) {
        f_8c155b40(c);
        return;
    }
    unsigned phase = kr_read32(c, task + 132);
    if (!phase) {
        /* The select timer (8C152940) keeps ticking during the 84-frame
         * flip. Give a player who is changing outfits time to confirm. */
        uint32_t timer = kr_read32(c, 0x8c3361ecu);
        if (timer && timer < 5 && meat_cell(c, p)) kr_write32(c, 0x8c3361ecu, 5);
        rs.cursor[p].flip_slot = rs.hidden_slot[p];
        /* Hide our overlay for the spinning tile. Row five instead
         * keeps the parked row-four tile still and spins its own. */
        if (!rs.hidden_slot[p]) rs.cursor[p].flip_slot = SMOKE_SLOT + 1;
        rs.cursor[p].flip_start = (uint16_t)roster_frame();
    }
    unsigned before = kr_read32(c, RAM_P1_COSTUME + 4 * p);
    f_8c155b40(c);
    if (phase == 3) {
        int partner = prototype_partner(c, p);
        unsigned after = kr_read32(c, RAM_P1_COSTUME + 4 * p);
        int completed = before <= 3 && after == (partner ? before : (before + 1) & 3u);
        finish_shared_turn(c, 1 - p, completed);
        if (completed && partner) prototype_partner_flip(c, p);
        else meat_flip_done(c, p, before);
        meat_shared(c);
        wardrobe_hover(c);
    } else if (!kr_read32(c, task + 132)) {
        finish_shared_turn(c, 1 - p, 0);
    }
    if (rs.cursor[p].flip_slot > SMOKE_SLOT) {
        if (phase == 3 || !kr_read32(c, task + 132)) rs.cursor[p].flip_slot = 0;
        return;
    }
    if (!rs.cursor[p].flip_slot) return;
    if ((phase == 0 || phase == 2) && kr_read32(c, task + 132) == phase + 1) {
        /* 8C155C1E and 8C155C9A store the Y angular velocity in the
         * portrait object, whose word handle is in the task's object slot. */
        uint32_t h = kr_read32(c, 0x8c2f311cu);
        uint32_t obj = 0x8c000000u | ((h & 0xffffffu) << 2);
        if (h && kr_is_ram(obj + 40) && kr_read32(c, obj + 40) == kr_f_bits(0.098174f))
            kr_write32(c, obj + 40, 0);
    }
    if (phase >= 3 || !kr_read32(c, task + 132)) {
        /* 8C155D30 commits the counter at the end of the turn. The
         * general cursor tick can pause while the other player locks in. */
        if (!rs.pick[p].hidden) rs.robot_color[p] = robot_outfit(c, p);
        rs.cursor[p].flip_slot = 0;
    }
}

static void lock_outfit(kr_ctx *c, unsigned p) {
    rs.human[p] = hidden_smoke(c, p) && select_block(c, p) && select_run(c, p);
    rs.robot_color[p] = robot_outfit(c, p);
    if (rs.human[p]) rs.robot_color[p] &= 1u;
    rs.pick[p].hidden = rs.hidden_slot[p];
    if (getenv("MKG_CYBER_TRACE"))
        fprintf(stderr, "[cyber] lock P%u %u slot=%u color=%u human=%u\n",
                p + 1, roster_frame(), rs.hidden_slot[p], rs.robot_color[p], rs.human[p]);
}

void mkg_roster_frame_tick(kr_ctx *c) {
    ensure_roster_init(c);
    if (!kr_overlay_classic_mode()) {
        rs.visible_until = roster_frame() + 4u;
        arena_roster(c);
        rs.cursor[0].state = kr_read32(c, RAM_P1_STATE);
        rs.cursor[1].state = kr_read32(c, RAM_P2_STATE);
        /* If player entered a submode (GROUP / HIDDEN / WEAPON), clear Row 5 hover cleanly. */
        for (unsigned p = 0; p < 2; ++p) {
            if (rs.pick[p].preview && prototype_partner(c, p) && kr_read32(c, 0x8c33619cu + 4*p) == 1)
                rs.pick[p].preview = 0;
            if (rs.cursor[p].state == 2u) {
                rs.hidden_slot[p] = 0;
                if (!meat_locked(p)) rs.meat[p] = 0;
                prototype_hover(c, p, 0);
            }
        }
    }
    f_8c1528e0(c);
    if (row5_count() == SMOKE_SLOT) {
        for (unsigned p = 0; p < 2; ++p)
            if (!rs.pick[p].hidden) rs.robot_color[p] = robot_outfit(c, p);
    }
}

void mkg_roster_p1_tick(kr_ctx *c) {
    ensure_roster_init(c);
    if (!kr_overlay_classic_mode()) {
        rs.visible_until = roster_frame() + 4u;
        rs.cursor[0].state = kr_read32(c, RAM_P1_STATE);
        /* Allow Run first for the Hidden chord without swallowing Run elsewhere. */
        if (c->pr == 0x8C0E1E2Au && !rs.cursor[0].state && hidden_smoke(c, 0)) return;
    }
    f_8c1548c0(c);
    share_turn(c, 0);
}

void mkg_roster_p2_tick(kr_ctx *c) {
    ensure_roster_init(c);
    if (!kr_overlay_classic_mode()) {
        rs.visible_until = roster_frame() + 4u;
        rs.cursor[1].state = kr_read32(c, RAM_P2_STATE);
        if (c->pr == 0x8C0E298Au && !rs.cursor[1].state && hidden_smoke(c, 1)) return;
    }
    f_8c154b60(c);
    share_turn(c, 1);
}

/* ---- Confirm fighter hooks (0x8C155120 for P1, 0x8C155560 for P2) --------------------------------- */

void mkg_roster_p1_confirm(kr_ctx *c) {
    ensure_roster_init(c);
    if (rs.cursor[0].flip_slot & SHARED_TURN) rs.cursor[0].flip_slot = 0;
    prototype_confirm(c, 0);
    meat_confirm(c, 0);
#ifdef MKG_EXTRA_FIGHTER
    if (rs.hidden_slot[0] == EXTRA_SLOT && row5_count() == EXTRA_SLOT) {
        mkg_extra_confirm(c, 0);
        return;
    }
#endif
    if (!kr_overlay_classic_mode() && rs.hidden_slot[0] >= 1u && rs.hidden_slot[0] <= row5_count()) {
        uint32_t fid = hidden_defs[rs.hidden_slot[0] - 1u].fighter_id;
        uint32_t saved_hid = kr_read32(c, RAM_P1_HIDMODE);
        lock_outfit(c, 0);
        kr_write32(c, RAM_P1_FIGHTER, fid);
        kr_write8(c, RAM_UNLOCK_GUSE, 0u);
        kr_write32(c, RAM_P1_HIDMODE, 1u);
        f_8c1551e0(c);
        robot_announce(c, 0, 0);
        kr_write32(c, RAM_P1_HIDMODE, saved_hid);
        return;
    }
    rs.pick[0].hidden = rs.robot_color[0] = rs.human[0] = 0;
    if (getenv("MKG_CYBER_TRACE")) fprintf(stderr, "[cyber] normal P1 %u\n", roster_frame());
    f_8c155120(c);
}

void mkg_roster_p2_confirm(kr_ctx *c) {
    ensure_roster_init(c);
    if (rs.cursor[1].flip_slot & SHARED_TURN) rs.cursor[1].flip_slot = 0;
    prototype_confirm(c, 1);
    meat_confirm(c, 1);
#ifdef MKG_EXTRA_FIGHTER
    if (rs.hidden_slot[1] == EXTRA_SLOT && row5_count() == EXTRA_SLOT) {
        mkg_extra_confirm(c, 1);
        return;
    }
#endif
    if (!kr_overlay_classic_mode() && rs.hidden_slot[1] >= 1u && rs.hidden_slot[1] <= row5_count()) {
        uint32_t fid = hidden_defs[rs.hidden_slot[1] - 1u].fighter_id;
        uint32_t saved_hid = kr_read32(c, RAM_P2_HIDMODE);
        lock_outfit(c, 1);
        kr_write32(c, RAM_P2_FIGHTER, fid);
        kr_write8(c, RAM_UNLOCK_GUSE, 0u);
        kr_write32(c, RAM_P2_HIDMODE, 1u);
        f_8c155620(c);
        robot_announce(c, 1, 0);
        kr_write32(c, RAM_P2_HIDMODE, saved_hid);
        return;
    }
    rs.pick[1].hidden = rs.robot_color[1] = rs.human[1] = 0;
    if (getenv("MKG_CYBER_TRACE")) fprintf(stderr, "[cyber] normal P2 %u\n", roster_frame());
    f_8c155560(c);
}

/* ---- Row 5 Stepped Stone-Beveled Hidden Fighters Overlay Drawing ---------------------------------- */

int mkg_roster_event(const kr_overlay_event *ev) {
    (void)ev;
    return 0;
}

static uint32_t pulse_cursor_color(int player, int locked, unsigned tick) {
    /* Approximate the pulsing red and green frames on the four main rows. */
    unsigned phase = (tick * 4u) & 127u;
    unsigned wave = phase < 64u ? phase : (127u - phase); /* 0..63 */
    unsigned level = locked ? 228u : (76u + (wave * 179u) / 63u);
    if (player == 0)
        return (level << 24) | 0x000000FFu;                 /* P1: pulsing crimson red */
    return (level << 16) | 0xFFu; /* P2: pulsing emerald green */
}

static unsigned robot_texture(unsigned slot, unsigned color) {
    unsigned i = slot == SMOKE_SLOT ? SMOKE_PORTRAIT + (color & 3u) :
                 color & 1u ? ICE_PORTRAIT : HIDDEN_COUNT;
    return portrait_tex[i] ? portrait_tex[i] : portrait_tex[slot - 1];
}

/* Show both shades on the shared tile, with one cursor number on each
 * side. Only the preview anticipates a tie until both players confirm. */
static int robot_shared(unsigned slot) {
    return slot >= EXTRA_SLOT && rs.hidden_slot[0] == slot && rs.hidden_slot[1] == slot &&
           !rs.human[0] && !rs.human[1] && !rs.meat[0] && !rs.meat[1];
}

static unsigned robot_preview(unsigned slot, unsigned p) {
    return robot_texture(slot, matched_color(slot, p, robot_shared(slot)));
}

static unsigned robot_tile(unsigned slot) {
    for (unsigned p = 0; p < 2; ++p)
        if (rs.hidden_slot[p] == slot && !rs.pick[p].hidden && !rs.meat[p])
            return robot_preview(slot, p);
    for (unsigned p = 0; p < 2; ++p) {
        if (rs.pick[p].hidden != slot || rs.meat[p]) continue;
        if (rs.human[p]) {
            unsigned i = robot_color(p) ? HUMAN_ALT_PORTRAIT : HUMAN_PORTRAIT;
            if (portrait_tex[i]) return portrait_tex[i];
        }
        return robot_preview(slot, p);
    }
    return portrait_tex[slot - 1];
}

/* The original rows are already in the repacked framebuffer. Replace
 * only the inset face, leaving the beveled frame and flip animation. */
static int meat_preview(unsigned cell) {
    for (unsigned p = 0; p < 2; ++p)
        if ((rs.meat[p] & (MEAT_SLOT | MEAT_SHARED)) == cell) return 1;
    return 0;
}

static void meat_draw_shared(unsigned cell, float x, float y) {
    if (!meat_tex) return;
    for (unsigned p = 0; p < 2; ++p) {
        if ((rs.meat[p] & (MEAT_SLOT | MEAT_SHARED)) != (cell | MEAT_SHARED)) continue;
        float left = x + (p ? 65 : 2), top = y + (p ? 37 : 2);
        kr_overlay_blit(meat_tex, left, top, 37, 32, 0xffffffffu);
        kr_overlay_frame(left, top, 37, 32, 2, p ? 0x00db00ffu : 0xe00000ffu);
    }
}

static void meat_draw_grid(float offset) {
    if (!meat_tex || !meat_enabled()) return;
    for (unsigned p = 0; p < 2; ++p) {
        unsigned cell = rs.meat[p] & MEAT_SLOT;
        if (!cell || cell > 20 || rs.cursor[p].flip_slot > SMOKE_SLOT ||
            (p && cell == (rs.meat[0] & MEAT_SLOT))) continue;
        float x = 39.0f + ((cell - 1) % 5) * 114.0f;
        float y = 38.0f + ((cell - 1) / 5) * 80.0f - offset;
        if (rs.meat[p] & MEAT_SHARED) {
            meat_draw_shared(cell, x, y);
            continue;
        }
        kr_overlay_blit(meat_tex, x, y, 105, 74, 0xffffffffu);
        for (unsigned i = 0; i < 2; ++i) {
            if ((rs.meat[i] & MEAT_SLOT) != cell || !cursor_num_tex[i]) continue;
            if (i) kr_overlay_blit(cursor_num_tex[1], x + 41, y + 48, 23, 19, 0xffffffffu);
            else kr_overlay_blit(cursor_num_tex[0], x + 46, y + 7, 12, 21, 0xffffffffu);
        }
    }
}

/* Only after the disc portrait succeeds, allow a fourfold RGBA
 * replacement for the overlay. Key by look and retail IMG descriptor.
 * Independent renders of the same head can differ by a channel step.
 * Never feed pack pixels to the game, its saves or rollback state. */
static unsigned wardrobe_replacement(unsigned look) {
    const char *dir = getenv("MKG_PORTRAITS");
    const struct outfit_source *src = portrait_source(look);
    if (!dir || !*dir || !src) return 0;
    char path[1024];
    int n = snprintf(path, sizeof path, "%s/%02u-%02u.rgba", dir, look, (unsigned)src->key);
    if (n < 0 || (size_t)n >= sizeof path) return 0;
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    enum { SIDE = 58 * 4, BYTES = SIDE * SIDE * 4 };
    uint32_t *rgba = malloc(BYTES);
    unsigned tex = 0;
    if (rgba && fread(rgba, 1, BYTES, f) == BYTES && fgetc(f) == EOF && !ferror(f)) {
        tex = kr_overlay_create_texture(SIDE, SIDE, rgba);
        if (tex && getenv("MKG_CYBER_TRACE"))
            fprintf(stderr, "[portrait] select HD look %u\n", look);
    }
    fclose(f);
    free(rgba);
    return tex;
}

/* Use the ladder crop for all looks, including the ordinary face if
 * it has to share a cell. Cache those faces separately from costumes.
 * The render callback never has to read the guest's selection state. */
static unsigned wardrobe_face(unsigned id, unsigned look) {
    static unsigned tex[CARD_COUNT + 23];
    if (id >= 23 || look >= CARD_COUNT || (look && portrait_fighter(look) != id)) return 0;
    unsigned key = look ? look : CARD_COUNT + id;
    if (!tex[key]) {
        uint32_t base[58 * 58];
        const uint32_t *rgba = look ? prototype_tile(look) :
                               prototype_backdrop(base, id, 0) ? base : NULL;
        if (rgba) {
            tex[key] = wardrobe_replacement(look);
            if (!tex[key]) tex[key] = kr_overlay_create_texture(58, 58, rgba);
        }
    }
    return tex[key];
}

static unsigned wardrobe_pick(unsigned p) {
    unsigned preview = rs.pick[p].preview;
    if (!preview) return wardrobe_preview[p];
    unsigned suit = preview & PROTO_INDEX;
    if (p && (preview & PROTO_SHARED) && suit && suit < PROTO_COUNT &&
        (rs.pick[0].preview & PROTO_INDEX) == suit) {
        unsigned alt = prototype_mirror(suit);
        return alt ? (alt | PROTO_SHARED) : 0;
    }
    return preview;
}

/* Split a shared tile into two full-height headshots. The red and
 * green number sprites belong to the same halves as the faces. */
static unsigned wardrobe_draw_grid(float offset) {
    static const uint8_t cells[] = {15, 13, 6, 8, 10, 19, 18, 11, 20, 14, 17, 16, 12, 7, 9, 22, 3, 23,
                                    5, 2, 1, 4, 24};
    if (!meat_enabled()) return 0;
    for (unsigned p = 0; p < 2; ++p) {
        unsigned preview = wardrobe_pick(p);
        unsigned look = preview & PROTO_INDEX;
        if (!look || look >= CARD_COUNT || rs.cursor[p].flip_slot) continue;
        unsigned id = portrait_fighter(look);
        unsigned tex = wardrobe_face(id, look);
        if (!tex) continue;
        unsigned cell = cells[id]; /* physical column, including the extra fighter in row five */
        float x = 39.0f + ((cell - 1) % 5) * 114.0f;
        float y = 38.0f + ((cell - 1) / 5) * 80.0f - offset;
        float h = 74.0f;
        if (cell >= 22) {
            x = ROW5_DST_X + hidden_defs[cell - 22].cell_sx * ROW5_DST_W / (float)ROW5_TEX_W;
            y = ROW5_DST_Y - offset + 4.0f * ROW5_DST_H / (float)ROW5_TEX_H;
            h = 72.0f;
        }
        int split = (preview & PROTO_SHARED) != 0;
        if (split) {
            unsigned other = 1 - p;
            if (rs.cursor[other].flip_slot) continue;
            unsigned index = cell >= 22 ? cell - 1 : cell;
            unsigned peer = (rs.meat[other] & MEAT_SLOT) == index ? meat_tex :
                            wardrobe_face(id, wardrobe_pick(other) & PROTO_INDEX);
            if (!peer) continue;
            for (unsigned i = 0; i < 2; ++i) {
                float left = x + (i ? 52 : 0), width = i ? 53 : 52;
                kr_overlay_blit_uv(i == p ? tex : peer, left, y, width, h,
                                   .15f, 0, .85f, 1, 0xffffffffu);
                kr_overlay_frame(left, y, width, h, 1.5f, i ? 0x00c600ffu : 0xd40000ffu);
            }
        } else {
            kr_overlay_blit(tex, x, y, 105, h, 0xffffffffu);
        }
        if (cell <= 20) { /* row five draws its numbers in the next pass */
            if ((split || !p) && cursor_num_tex[0])
                kr_overlay_blit(cursor_num_tex[0], x + (split ? 4 : 46), y + 7, 12, 21, 0xffffffffu);
            if ((split || p) && cursor_num_tex[1])
                kr_overlay_blit(cursor_num_tex[1], x + (split ? 78 : 41), y + 48, 23, 19, 0xffffffffu);
        }
        if (split) return cell;
    }
    return 0;
}

void mkg_roster_draw(void) {
    uint32_t anim_tick = roster_frame();
    uint32_t remaining = rs.visible_until - anim_tick;
    if (kr_overlay_classic_mode() || !remaining || remaining > 6u) return;
    load_disc_portraits_once();

    /* Reclaim top [0..27] and bottom [445..480] overscan margins so all 5 rows share uniform
     * aspect ratio & stone-wall alignment above the unstretched RANDOM/GROUP/HIDDEN/WEAPON bar:
     *   - Top band    src [27..421] (SELECT YOUR FIGHTER + 4x5 grid) -> dst [8..357]
     *   - Row 5 band  (Goro, Noob Saibot, Sektor under Cols 2..4)    -> dst [350..444]
     *   - Bottom band src [421..445] (RANDOM/GROUP/HIDDEN/WEAPON)    -> dst [443..467] */
    float offset = rs.zone ? 8.0f : 0.0f;
    kr_overlay_repack_bands(27.0f, 421.0f, 8.0f - offset, 357.0f - offset,
                            421.0f, 445.0f, 443.0f - offset, rs.zone ? 455.0f : 467.0f);
    if (rs.zone) {
        unsigned zone = arena_vs_choice();
        const char *name = zone < ZONE_COUNT ? zone_names[zone] : "Auto";
        if (zone == ZONE_COUNT && kr_overlay_is_online())
            name = skull_available() ? "Auto - Skull Ready" : "Auto - Skull Off";
        mkg_zone_bar(name);
    }

    meat_draw_grid(offset);
    const float scale_x = ROW5_DST_W / (float)ROW5_TEX_W; /* 2.215278 px/texel (exact SELECT_G match) */
    const float scale_y = ROW5_DST_H / (float)ROW5_TEX_H; /* 1.678571 px/texel (matches Rows 1-4) */

    /* 1. Composite SELECT_G purple-stone Row 5 frame & seamless outer marble wings. */
    unsigned stone = row5_stone_tex[row5_count() > HIDDEN_COUNT];
    if (stone) {
        kr_overlay_blit(stone, ROW5_DST_X, ROW5_DST_Y - offset, ROW5_DST_W, ROW5_DST_H, 0xFFFFFFFFu);
    } else {
        kr_overlay_rect(ROW5_DST_X, ROW5_DST_Y - offset + 6.0f, ROW5_DST_W, ROW5_DST_H - 6.0f, 0x6E668CFFu);
    }

    /* 2. Draw Goro (Col 2), Noob Saibot (Col 3), and Sektor (Col 4) mugshots inside their carved
     *    47x43-texel stone recesses — zero overlaid text, matching all 20 original portraits. */
    for (unsigned i = 0; i < row5_count(); i++) {
        float sx = ROW5_DST_X + (float)hidden_defs[i].cell_sx * scale_x;
        float sy = ROW5_DST_Y - offset + 4.0f * scale_y;
        float sw = 47.0f * scale_x;
        float sh = 43.0f * scale_y;

#ifdef MKG_EXTRA_FIGHTER
        if (i == HIDDEN_COUNT) {
            mkg_extra_draw(sx, sy, sw, sh);
        } else
#endif
        if (portrait_tex[i]) {
            unsigned tex = portrait_tex[i];
            unsigned slot = i + 1;
            int split = robot_shared(slot);
            if (slot >= EXTRA_SLOT) tex = split ? robot_preview(slot, 0) : robot_tile(slot);
            if (meat_enabled() && meat_tex && meat_preview(21 + i)) tex = meat_tex;
            float w = sw;
            for (unsigned p = 0; p < 2; ++p) {
                if (rs.cursor[p].flip_slot != i + 1 || !flip_tex) continue;
                unsigned t = (uint16_t)(anim_tick - rs.cursor[p].flip_start);
                if (t >= 84) continue;
                float turn = t < 32 ? (float)t : t < 52 ? 32.0f : (float)(t - 20);
                float face = cosf(turn * 0.09817477f);
                split = 0;
                if (face < 0) tex = flip_tex;
                else if (t >= 52 && slot >= EXTRA_SLOT && !rs.pick[p].hidden) {
                    unsigned next = rs.meat[p] ? 0 : rs.robot_color[p] + 1u;
                    unsigned limit = slot == SMOKE_SLOT ? 4u : 2u;
                    tex = next == limit && meat_tex ? meat_tex : robot_texture(slot, next);
                }
                w = sw * fabsf(face);
                kr_overlay_rect(sx, sy, sw, sh, 0x060509FFu);
                float edge = (sw - w) * 0.14f;
                kr_overlay_rect(sx + (sw - w) * 0.5f + (turn > 32 ? -edge : w),
                                sy, edge, sh, 0x665679FFu);
                break;
            }
            if (w >= 1) kr_overlay_blit(tex, sx + (sw - w) * 0.5f, sy, w, sh, 0xFFFFFFFFu);
            if (split)
                kr_overlay_blit_uv(robot_preview(slot, 1), sx + sw / 2, sy, sw / 2, sh,
                                   0.5f, 0, 1, 1, 0xffffffffu);
        } else {
            kr_overlay_rect(sx, sy, sw, sh, 0x241828FFu);
        }
        meat_draw_shared(21 + i, sx, sy);
        /* Subtle 1px inner stone recession shadow along top & left edges matching SELECT_G cells. */
        kr_overlay_rect(sx, sy, sw, 1.2f, 0x100C1A98u);
        kr_overlay_rect(sx, sy, 1.2f, sh, 0x100C1A98u);
    }

    unsigned shared = wardrobe_draw_grid(offset);

    /* 3. Draw authentic MK Gold P1 (red "1") & P2 (green "2") selection borders & number sprites
     *    over Row 5 in a second pass so borders cleanly overlap adjacent stone dividers. */
    for (unsigned i = 0; i < row5_count(); i++) {
        uint32_t slot_num = (uint32_t)(i + 1);
        int p1_here = (rs.hidden_slot[0] == slot_num);
        int p2_here = (rs.hidden_slot[1] == slot_num);
        if (!p1_here && !p2_here) continue;

        float sx = ROW5_DST_X + (float)hidden_defs[i].cell_sx * scale_x;
        float sy = ROW5_DST_Y - offset + 4.0f * scale_y;
        float sw = 47.0f * scale_x;
        float sh = 43.0f * scale_y;
        float cx = sx + sw * 0.5f;
        float side = robot_shared(slot_num) ? sw * 0.25f : 0;
        int shared_face = shared == 21 + slot_num;

        if (p1_here) {
            uint32_t col = pulse_cursor_color(0, rs.cursor[0].state == 1u, anim_tick);
            kr_overlay_frame(sx - 6.5f, sy - 5.5f, sw + 13.0f, sh + 11.0f, 6.5f, col);
            float nx = shared_face ? sx + 4 : cx - side - 6.0f;
            if (cursor_num_tex[0])
                kr_overlay_blit(cursor_num_tex[0], nx, sy + 7.0f, 12.0f, 21.0f, 0xFFFFFFFFu);
        }
        if (p2_here) {
            uint32_t col = pulse_cursor_color(1, rs.cursor[1].state == 1u, anim_tick);
            float pad = p1_here ? 3.5f : 6.5f;
            kr_overlay_frame(sx - pad, sy - (pad - 1.0f), sw + pad * 2.0f, sh + (pad - 1.0f) * 2.0f,
                             p1_here ? 3.5f : 6.5f, col);
            float nx = shared_face ? sx + sw - 27 : cx + side - 11.5f;
            if (cursor_num_tex[1])
                kr_overlay_blit(cursor_num_tex[1], nx, sy + sh - 25.0f, 23.0f, 19.0f, 0xFFFFFFFFu);
        }
    }
}
