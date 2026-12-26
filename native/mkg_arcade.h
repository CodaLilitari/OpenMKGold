/* Arcade effects for Gold US V1.006, 1ST_READ.BIN SHA-256
 * 0518524820d8a24d6978b494cf71a319635bbe6f8ad2c8941cf85bfa41d1e37a.
 * Gold's game code is the arcade's, routine by routine, and nearly all of this
 * is still in it: never called, or skipped by the new renderer. What each
 * effect does on the arcade board and what became of it: docs/arcade-effects.md.
 *
 * An interrupt unwinds the C stack, and the routine it stopped is picked up
 * again without its hook. Whatever a hook does after that routine is then lost.
 * So the hooks here do their work first, or have the routine return to the
 * address of another one with a hook.
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKG_ARCADE_H
#define MKG_ARCADE_H

/* Scratch after the skull's (mkg_skull.h). In guest memory, so that states and
 * rollback keep it. Gold's start-up fills it with the letters SEGA, not zeros.
 * The words at +4 and +8 stand in for a list's own. */
#define ARCADE_DRAWING  0x8c00eeb0u   /* 1 while a sprite at the lens is drawn; the flash's own address */
#define ARCADE_LIST     0x8c00eeb0u

#define ARCADE_BLOOD_ON 0x8c3369a5u   /* the Options menu's switch */
#define ARCADE_POSITION 0x8c338638u   /* of the object being drawn, seen from the camera */
#define ARCADE_ROTATION 0x8c338738u
#define ARCADE_FLASH    0x8c309b4cu   /* the flash's quad, raw data for the arcade chip */
#define ARCADE_STEAM    0x8c09a960u

/* Their own switch is the Jump Pack row of the Options menu. This port never
 * reports a vibration pack (mkg_pad.c), so the row had nothing left to switch.
 * Gold saves its setting on the memory card with the others. */
#define ARCADE_ON       0x8c3369a4u
#define ARCADE_LABEL    0x8c336a9cu   /* table 8C3369B0 + 6 * 36 + 20 */
#define ARCADE_TEXT     0x8c00ee28u   /* 24 bytes between the Blood label and the winner captions */

/* The effects run tasks and draw random numbers, so they are part of the game.
 * Online, both copies must have them: an older one would go its own way. The
 * switch needs no agreement. Both sides run the same Options menu. */
enum { MKG_NET_ARCADE_V1 = 2 };

static uint8_t arcade_net_offer(void) {
    return kr_overlay_classic_mode() ? 0 : MKG_NET_ARCADE_V1;
}

static int arcade_shared(void) {
    return !kr_overlay_is_online() || (kr_overlay_net_features() & MKG_NET_ARCADE_V1);
}

static int arcade_fx(kr_ctx *c) {
    return !kr_overlay_classic_mode() && arcade_shared() && kr_read8(c, ARCADE_ON);
}

/* Before 8C15CCA0 lays out the Options menu. Each row's text comes from a
 * pointer in its table; most share one buffer. Beside a copy without the
 * effects this must not change a byte, and the row stays Jump Pack's. */
static void arcade_options_label(kr_ctx *c) {
    if (kr_overlay_classic_mode() || !arcade_shared()) return;
    static const char label[2][24] = {"Arcade Effects Disabled", "Arcade Effects Enabled"};
    int on = kr_read8(c, ARCADE_ON) != 0;
    for (unsigned i = 0; i < 24; ++i) kr_write8(c, ARCADE_TEXT + i, (uint8_t)label[on][i]);
    kr_write32(c, ARCADE_LABEL, ARCADE_TEXT);
}

/* The arcade counts memory in 32-bit words, and Gold kept its pointers so. */
static uint32_t arcade_at(uint32_t handle) { return 0x8c000000u | (handle & 0xffffffu) << 2; }
static float arcade_float(kr_ctx *c, uint32_t at) { return kr_bits_f(kr_read32(c, at)); }

extern void f_8c073640(kr_ctx *c);
extern void f_8c080120(kr_ctx *c);
extern void f_8c0801e0(kr_ctx *c);
extern void f_8c08a400(kr_ctx *c);
extern void f_8c09a580(kr_ctx *c);
extern void f_8c09a960(kr_ctx *c);
extern void f_8c118ee0(kr_ctx *c);
extern void f_8c150a60(kr_ctx *c);
extern void f_8c167c40(kr_ctx *c);
extern void f_8c168260(kr_ctx *c);
extern void f_8c168d60(kr_ctx *c);

/* The Prison's setup, 8C09A580. Gold starts the fan (task 81) and the two
 * spotlights (83) but not the steam (80), whose task it still has at 8C09A960.
 * Have the setup return there, and start it from there. */
void mkg_arcade_steam(kr_ctx *c) {
    if (c->pr != ARCADE_STEAM) { f_8c09a960(c); return; }   /* the task itself */
    c->pr = kr_read32(c, c->r[15]);
    c->r[15] += 4u;
    c->r[4] = ARCADE_STEAM;
    c->r[5] = 0x80u;
    f_8c150a60(c);
}

void mkg_arcade_prison(kr_ctx *c) {
    if (c->pr != ARCADE_STEAM && arcade_fx(c)) {
        c->r[15] -= 4u;
        kr_write32(c, c->r[15], c->pr);
        c->pr = ARCADE_STEAM;
    }
    f_8c09a580(c);
    if (!c->resume && c->pr == ARCADE_STEAM) mkg_arcade_steam(c);
}

/* An exploding fighter. The arcade throws two bursts of organs right after this
 * burst of blood. Gold's sequence, 8C081AE0, goes on without them. Both are
 * still in the program, at 8C080120 and 8C0801E0, and nothing calls them. */
void mkg_arcade_more_organs(kr_ctx *c) {
    c->pr = 0x8c081b7eu;                   /* back to the sequence */
    f_8c0801e0(c);
}

void mkg_arcade_organs(kr_ctx *c) {
    c->pr = 0x8c0801e0u;
    f_8c080120(c);
    if (!c->resume) mkg_arcade_more_organs(c);
}

void mkg_arcade_blast(kr_ctx *c) {
    if (c->pr == 0x8c081b7eu && arcade_fx(c) && kr_read8(c, ARCADE_BLOOD_ON)) c->pr = 0x8c080120u;
    f_8c073640(c);
    if (!c->resume && c->pr == 0x8c080120u) mkg_arcade_organs(c);
}

/* The same explosion throws the winner off his feet: 8C08A400 sends his task
 * to 8C08A840 unless both fighters are dead. It notes each death in R4 and R5
 * and never clears them first, and neither does the arcade's 10179. There they
 * were zero in every run. Gold leaves 1 and 7 in them from earlier code, so it
 * sees two deaths and the winner stands still. */
void mkg_arcade_winner(kr_ctx *c) {
    if (arcade_fx(c)) {
        kr_write32(c, 0x8c2f3140u, 0);
        kr_write32(c, 0x8c2f3144u, 0);
    }
    f_8c08a400(c);
}

/* Sub-Zero's ice clone has a light of its own that turns 1.5 radians a tick,
 * so its facets glitter. The arcade starts it at 36, which at that distance is
 * about full strength, and takes 0.05 off on each of its 75 ticks. Gold starts
 * it at 1.0 and still takes 0.05: it is out after 20. Take a 36th of that. */
void mkg_arcade_clone(kr_ctx *c) {
    if (arcade_fx(c)) {
        uint32_t light = kr_read32(c, 0x8c2f3114u), at = arcade_at(light) + 60u;
        if (light) kr_write32(c, at, kr_f_bits(arcade_float(c, at) + 0.05f * 35.f / 36.f));
    }
    f_8c118ee0(c);
}

/* A flash over the scene, for the tasks at 8C072540 (an explosion) and 8C072740
 * (Raiden's lightning). Both still run. Their quad is raw data for the arcade
 * chip, which Gold's renderer skips at 8C168A60. The chip multiplies the screen
 * by the quad's colour and by a brightness that leaves it as it is at 80. An
 * explosion sets FF, twice as bright, and the lightning FF and 70 in turns.
 *
 * What the arcade draws after the flash keeps its colours: fire, organs, and
 * Raiden himself. Gold sorts its translucent polygons by depth, and a quad
 * among them would cover the fire. So it goes into the opaque list, which is
 * drawn first and in order. This feeds that list as 8C168F20 does, 32 bytes at
 * a time through a store queue. */
static void arcade_send(kr_ctx *c, const uint32_t word[8]) {
#ifdef MKG_STANDALONE
    extern void mkg_submit(kr_ctx *, const uint32_t *, unsigned);
    mkg_submit(c, word, 8);
#else
    for (unsigned i = 0; i < 8; ++i) kr_write32(c, 0xe0000000u + 4 * i, word[i]);
    kr_pref(c, 0xe0000000u);
#endif
}

static void arcade_flash(kr_ctx *c) {
#ifndef MKG_STANDALONE
    uint32_t chip = kr_read32(c, kr_read32(c, 0x8c223d88u));
    if ((chip & 0x1f800000u) != 0x10000000u) return;   /* not the polygon input of the chip */
#endif
    uint32_t rgb = kr_read32(c, ARCADE_FLASH + 28) >> 16, bright = kr_read32(c, ARCADE_FLASH - 40) & 255u;
    uint32_t color = 0xffu;
    for (int shift = 10; shift >= 0; shift -= 5) {
        uint32_t five = (rgb >> shift) & 31u;
        color = color << 8 | (five << 3 | five >> 2) * bright / 255u;
    }
    const uint32_t header[8] = {
        0x80000000u,                                 /* polygon, opaque list, packed colour */
        6u << 29 | 1u << 26,                         /* nearer or equal, no culling, no depth write */
        2u << 29 | 2u << 26 | 2u << 22 | 1u << 20,   /* 2 x screen x colour */
        0, 0, 0, 0, 0
    };
    /* Gold draws nothing of the scene nearer than 1.0, and its health bars at
     * 2.4: at depth 1 the quad covers the one and not the other. It reaches past
     * both edges of a 16:9 picture. */
    static const float corner[4][2] = {{-300, 480}, {-300, 0}, {940, 480}, {940, 0}};
#ifndef MKG_STANDALONE
    kr_write32(c, 0xff000038u, chip >> 24);
    kr_write32(c, 0xff00003cu, chip >> 24);
#endif
    arcade_send(c, header);
    for (unsigned v = 0; v < 4; ++v) {
        const uint32_t vertex[8] = {v == 3 ? 0xf0000000u : 0xe0000000u, kr_f_bits(corner[v][0]),
                                    kr_f_bits(corner[v][1]), kr_f_bits(1.0f), 0, 0, color, 0};
        arcade_send(c, vertex);
    }
}

static int arcade_is_flash(kr_ctx *c, uint32_t object) {
    return kr_read32(c, object + 56) == (ARCADE_FLASH & 0xffffffu) >> 2;
}

/* 8C167C40 draws one of the frame's object lists. New objects join at the tail.
 * The arcade draws from the head, so a flash falls on what is older than it:
 * Raiden is put back in the list after his. Gold draws from the tail, which
 * makes no difference to solid things. Hand a list with a flash in it over by
 * its other end: +0 is the head and +4 the tail, and an object's link to the
 * next one is two words before its link to the last. */
void mkg_arcade_list(kr_ctx *c) {
    if (arcade_fx(c) && kr_read32(c, 0x8c2f3130u) == 0x8c167da0u) {
        uint32_t list = arcade_at(kr_read32(c, 0x8c2f3104u));
        uint32_t head = kr_read32(c, list), links = kr_read32(c, list + 8), object = head;
        for (unsigned n = 0; list != ARCADE_LIST && object && n < 200u; ++n) {
            if (arcade_is_flash(c, arcade_at(object))) {
                kr_write32(c, ARCADE_LIST + 4, head);
                kr_write32(c, ARCADE_LIST + 8, links - 2u);
                kr_write32(c, 0x8c2f3104u, (ARCADE_LIST & 0xffffffu) >> 2);
                break;
            }
            object = kr_read32(c, arcade_at(object + links));
        }
    }
    f_8c167c40(c);
}

/* Blood on the lens. Both games drop a part closer than 1.0 unless its flag 80
 * is set, as it is on blood, organs and sprites. The arcade then draws it
 * however close it is (arcade 142B8). Gold's renderer drops its polygons instead.
 *
 * 8C167DA0 calls this for an object's first part, with its position and
 * rotation ready. Blood drops are models: move one out along the view and
 * enlarge it to match, and its picture is the same. Sprites end up in
 * mkg_arcade_corner. */
static void arcade_object(kr_ctx *c) {
    uint32_t object = arcade_at(kr_read32(c, 0x8c2f3118u)), part = arcade_at(kr_read32(c, 0x8c2f3104u));
    uint32_t id = kr_read32(c, object + 48), flags = kr_read32(c, part + 32);
    float z = arcade_float(c, ARCADE_POSITION + 8);
    if (arcade_is_flash(c, object)) {
        if (kr_read32(c, ARCADE_DRAWING) != object) arcade_flash(c);
        kr_write32(c, ARCADE_DRAWING, object);
        return;
    }
    kr_write32(c, ARCADE_DRAWING, 0);
    if ((kr_read32(c, object + 52) & 2u) || !(flags & 0x80u) || !(z > 0.1f) || !kr_read8(c, ARCADE_BLOOD_ON))
        return;   /* object flag 2: part of the HUD */
    if (flags & 0x600u) {
        kr_write32(c, ARCADE_DRAWING, z <= 1.0f);
    } else if (id >= 0xc0u && id <= 0xc2u && z < 1.25f) {
        for (unsigned i = 0; i < 12; ++i) {
            uint32_t at = i < 3 ? ARCADE_POSITION + 4 * i : ARCADE_ROTATION + 4 * (i - 3);
            kr_write32(c, at, kr_f_bits(arcade_float(c, at) * (1.25f / z)));
        }
    }
}

void mkg_arcade_part(kr_ctx *c) {
    if (c->pr == 0x8c1681dau && arcade_fx(c)) arcade_object(c);
    f_8c168260(c);
}

/* 8C168D60 puts a corner, FR4 to FR6, on the screen at R4: x, y and one over
 * its distance. It returns 1, and its caller drops the sprite, for a corner
 * closer than 1.0. Do the same sum without that limit. The arcade's HUD sits at
 * 1.0 and blood on the lens covers it. Gold's reaches 3.0. */
void mkg_arcade_corner(kr_ctx *c) {
    if (!arcade_fx(c) || kr_read32(c, ARCADE_DRAWING) != 1u) { f_8c168d60(c); return; }
    memcpy(c->fr, c->fr + 4, 3 * sizeof c->fr[0]);
    c->fr[3] = kr_f_bits(1.0f);
    kr_ftrv(c, 0);
    float z = kr_bits_f(c->fr[2]);
    c->r[0] = !(z > 0.1f);
    if (c->r[0]) return;
    kr_write32(c, c->r[4], kr_f_bits(320.f + kr_bits_f(c->fr[0]) * (512.f / z)));
    kr_write32(c, c->r[4] + 4, kr_f_bits(240.f + kr_bits_f(c->fr[1]) * (512.f / z)));
    kr_write32(c, c->r[4] + 8, kr_f_bits(3.1f / z));
}
#endif
