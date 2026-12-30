/* OpenMKGold, US V1.006, 1ST_READ.BIN SHA-256
 * 0518524820d8a24d6978b494cf71a319635bbe6f8ad2c8941cf85bfa41d1e37a
 * Include once after the slot state rs and mkg_cyber_actor().  The saved
 * state stores the effect kind for each active particle slot.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKG_CYBER_EFFECTS_H
#define MKG_CYBER_EFFECTS_H

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

extern void f_8c0686e0(kr_ctx *c);
extern void f_8c167da0(kr_ctx *c);
extern void f_8c134000(kr_ctx *c);
extern void f_8c0939c0(kr_ctx *c);

enum { ROBOT_OIL = 1, ROBOT_SMOKE = 2, ROBOT_CLOAK = 3, ROBOT_HIDDEN_MIST = 4,
       ROBOT_BOMB = 5, ROBOT_FROST = 6, ROBOT_HARPOON = 7, /* 7 and 8 identify each shooter */
       REPTILE_CLOAK = 9 };

static void mkg_freeze_bomb_draw(kr_ctx *c, unsigned type);

/* 8C06B080, 8C066220 and 8C165C40 build the 200 x 33-word object pool.
 * Handles are guest word addresses. Reject out-of-pool and interior values. */
static unsigned robot_particle_slot(uint32_t handle) {
    uint32_t index = (handle & 0x00ffffffu) - (0x002f7208u >> 2);
    return index < 200u * 33u && !(index % 33u) ? index / 33u : 200u;
}

static int robot_effect_source(kr_ctx *c, uint32_t addr, unsigned kind, unsigned type) {
    unsigned slot = robot_particle_slot(kr_read32(c, addr));
    return slot < 200 && rs.particle[slot] == kind &&
           kr_read32(c, 0x8c2f7208u + 132u * slot + 48u) == type;
}

static int robot_bomb_source(kr_ctx *c) {
    return robot_effect_source(c, 0x8c2f3114u, ROBOT_BOMB, 67);
}

static int mkg_oil_trace(void) {
    const char *env = getenv("MKG_CYBER_TRACE");
    return env && *env && *env != '0';
}

/* Keep Scorpion's attachment setup and reuse the joint-based vapor task
 * normally started at 8C1341B2. Fighter handles are published later. */
void mkg_cyber_smoke_attach(kr_ctx *c) {
    uint32_t actor = kr_read32(c, 0x8c2f311cu);
    unsigned slot = robot_particle_slot(actor);
    unsigned p = slot < 200 ? (kr_read32(c, 0x8c2f7208u + 132 * slot + 64) >> 12) & 3 : 2;
    int smoke = c->pr == 0x8c133c4cu && cyber_player(c, p) && mkg_robot_id(p) == 0;
    if (mkg_oil_trace()) fprintf(stderr, "[cyber] attach pr=%08x actor=%08x p=%u smoke=%d\n",
                                (unsigned)c->pr, (unsigned)actor, p, smoke);
    f_8c134000(c);
    if (smoke && !c->resume && !kr_read32(c, 0x8c2f3074u)) f_8c0939c0(c);
}

/* An actor must be a stock robot or a confirmed mechanical variant on
 * this side. Scorpion, Sub-Zero and Human Smoke share the same move IDs. */
static int oil_victim(kr_ctx *c, unsigned p, uint32_t id) {
    if (rs.red_blood || kr_read32(c, RAM_P1_MEAT + 4 * p)) return 0;
    if (id == 20 || id == 22) return 1; /* Cyrax, Sektor */
    if (id != 0 && id != 4) return 0;
    return cyber_player(c, p) && !human_smoke(c, p);
}

void mkg_cyber_particle_spawn(kr_ctx *c) {
    /* 8C06C0E0 copies the victim to 8C2F3114. 8C087E40 and 8C088060
     * carry it across the asynchronous emitters via task +36. */
    const uint32_t caller = c->pr;
    const uint32_t frames = (kr_read32(c, 0x8c2f3130u) & 0xffffffu) << 2;
    uint32_t owner = 0;
    int cloak = 0;
    switch (caller) {
    case 0x8c071e04u: /* The cloak's short flash and longer cloud. */
    case 0x8c071ea2u:
        if (frames == (caller == 0x8c071e04u ? 0x30a1f0u : 0x30a8f4u)) {
            owner = kr_read32(c, 0x8c2f3114u);
            cloak = 1;
        }
        break;
    case 0x8c093ff2u:
        /* 8C122B00 passes the fallen fighter in AR6 to the floor-mark
         * script. Save it before allocation replaces AR6 with the mark.
         * The adjacent 8C09375E impact ring has no blood. */
        if (frames == 0x31b538u) owner = kr_read32(c, 0x8c2f311cu);
        break;
    case 0x8c093ca6u: /* vapor from an attached joint */
        if (frames == 0x31b4d8u) owner = kr_read32(c, 0x8c2f3114u);
        break;
    case 0x8c073422u: /* paired impact bursts from 8C073400 */
        if (frames == 0x309d3cu) owner = kr_read32(c, 0x8c2f3114u);
        break;
    case 0x8c072e7cu: /* hit sprays */
        if (frames >= 0x309bdcu && frames <= 0x309cf4u)
            owner = kr_read32(c, 0x8c2f3114u);
        break;
    case 0x8c073b1eu: /* droplets */
    case 0x8c073fceu:
        if (frames == 0x309e2cu) owner = kr_read32(c, 0x8c2f3114u);
        break;
    case 0x8c0742d6u: /* explicit position at object +84 bytes */
        if (frames == 0x309e2cu) owner = kr_read32(c, 0x8c2f3108u) - 21u;
        break;
    case 0x8c151c7eu: /* generic particle emitter used by 8C0736C0 */
        if (kr_read32(c, 0x8c2f3140u) == 0xc2u &&
            (frames == 0x309e2cu || frames == 0x309e6cu))
            owner = kr_read32(c, 0x8c2f3114u);
        break;
    }
    /* 06D440 trails each fragment through 2F310C. At +3 and +6 ticks
     * the 151E40 burst sequence still follows 2F3114, but its first
     * spark can already occupy the retired bomb's slot. */
    int frost = 0;
    if (caller == 0x8c06e298u && frames == 0x30a160u)
        frost = robot_bomb_source(c);
    if (caller == 0x8c06d4c6u && frames == 0x30a250u)
        frost = robot_effect_source(c, 0x8c2f310cu, ROBOT_FROST, 64);
    if (caller == 0x8c151c7eu && frames == 0x30a2e0u)
        frost = robot_bomb_source(c) || robot_effect_source(c, 0x8c2f3114u, ROBOT_FROST, 193);
    f_8c0686e0(c);
    if (kr_read32(c, 0x8c2f3074u) || (kr_read32(c, 0x8c2f3128u) & 4u)) return;
    uint32_t handle = kr_read32(c, 0x8c2f311cu);
    unsigned slot = robot_particle_slot(handle);
    if (slot >= 200u) return;
    /* Always overwrite previous marks on successful reuse, including
     * non-blood allocations. The caller sets object +48 after this hook. */
    rs.particle[slot] = frost ? ROBOT_FROST : 0;
    if (owner && !kr_overlay_classic_mode()) {
        for (unsigned p = 0; p < 2; ++p) {
            if (kr_read32(c, 0x8c3162f4u + 4 * p) != owner) continue;
            uint32_t id = kr_read32(c, RAM_P1_FIGHTER + 8 * p);
            if (cloak && id == 10) {
                rs.particle[slot] = REPTILE_CLOAK;
            } else if (cloak || caller == 0x8c093ca6u) {
                if (id != 0 || !cyber_player(c, p)) continue;
                /* Match the actor visibility bit read by 8C167E08. Keep
                 * allocating and advancing puffs so the guest tasks and
                 * random sequence retain their normal timing. */
                unsigned actor = robot_particle_slot(owner);
                int hidden = actor < 200 && (kr_read32(c, 0x8c2f7208u + 132u * actor + 52u) & 4u);
                rs.particle[slot] = cloak ? ROBOT_CLOAK : hidden ? ROBOT_HIDDEN_MIST : ROBOT_SMOKE;
            } else if (oil_victim(c, p, id)) {
                rs.particle[slot] = ROBOT_OIL;
            }
        }
    }
    if (owner && !cloak && caller != 0x8c093ca6u && mkg_oil_trace()) {
        fprintf(stderr, "[cyber] blood spawn pr=%08x list=%06x victim=%08x "
                "p1=%08x p2=%08x object=%08x slot=%u oil=%u\n",
                (unsigned)caller, (unsigned)frames, (unsigned)owner,
                (unsigned)kr_read32(c, 0x8c3162f4u), (unsigned)kr_read32(c, 0x8c3162f8u),
                (unsigned)handle, slot, (unsigned)rs.particle[slot]);
    }
}

extern void f_8c169c80(kr_ctx *c);

/* The guest moves, fades and retires these sprites itself. Accelerate
 * only Smoke's vapor upwards, add a little lateral drift and let it
 * spread. Keep its original lifetime, depth and pause behaviour. */
static void robot_vapor(kr_ctx *c, unsigned slot) {
    if (kr_read32(c, 0x8c336970u)) return;
    uint32_t obj = 0x8c2f7208u + 132u * slot;
    if (kr_read32(c, obj + 48) != 0x258u) return;
    union { float f; uint32_t u; } scale, drift, rise;
    scale.u = kr_read32(c, obj + 72);
    rise.u = kr_read32(c, obj + 112);
    drift.u = kr_read32(c, obj + 108);
    if (scale.f < 1.85f) scale.f += 0.041f;
    rise.f -= 0.0034f;
    drift.f += ((int)(slot % 7) - 3) * 0.00065f;
    kr_write32(c, obj + 72, scale.u);
    kr_write32(c, obj + 76, scale.u);
    kr_write32(c, obj + 112, rise.u);
    kr_write32(c, obj + 108, drift.u);
}

/* 169C80 submits a textured polygon header via 02AA40, then PREF.
 * Select bilinear sampling in the queued copy only. The original texture
 * and cached material are shared by other sprites and HUD elements. */
extern void f_8c02aa40(kr_ctx *c);
void mkg_cloak_header(kr_ctx *c) {
    uint32_t pr = c->pr, dst = c->r[4], bytes = c->r[6];
    int sprite = !c->resume && (pr == 0x8c169e1eu || pr == 0x8c16a034u);
    f_8c02aa40(c);
    if (!sprite || c->resume || (bytes != 32 && bytes != 64) ||
        dst < 0xe0000000u || dst >= 0xe4000000u || (dst & 31u)) return;
    unsigned slot = robot_particle_slot(kr_read32(c, 0x8c337c58u));
    if (slot >= 200 || (rs.particle[slot] != ROBOT_CLOAK && rs.particle[slot] != REPTILE_CLOAK) ||
        kr_read32(c, 0x8c2f7208u + 132u * slot + 48) != 70 || kr_overlay_classic_mode()) return;
    uint32_t *header = c->sq + ((dst >> 2) & 8u);
    if ((header[0] >> 29) == 4u && (header[0] & 8u))
        header[2] = (header[2] & ~0x6000u) | 0x2000u;
}

/* SHARED_G packs these 512x512 mist frames against a dark gutter on
 * the right and bottom. Finish on the gutter's texel centers so the
 * last visible texels fade out instead of ending at a hard rectangle.
 * Leave the top and left alone where neighboring frames can touch. */
static void cloak_mist_quad(kr_ctx *c) {
    uint32_t record = c->r[4], frame = c->r[7];
    uint32_t page = kr_read32(c, 0x8c58a1c4u);
    uint32_t offset = frame < 0xa6 ? 0x2e00u + 160 * (frame - 0x64u)
                                    : 0x5740u + 160 * (frame - 0xa6u);
    uint32_t strip = page + offset;
    if (!kr_is_ram(page) || !kr_is_ram(strip + 159) ||
        record != page + 32 * (frame + 1) || record + 12 + kr_read32(c, record + 12) != strip ||
        kr_read32(c, strip + 4) != 0x40000u) {
        f_8c169c80(c);
        return;
    }
    static const uint8_t uv[] = {120, 152, 60, 124};
    uint32_t saved[4];
    for (unsigned i = 0; i < 4; ++i) {
        saved[i] = kr_read32(c, strip + uv[i]);
        kr_write32(c, strip + uv[i], kr_f_bits(kr_bits_f(saved[i]) + .5f / 512));
    }
    f_8c169c80(c);
    for (unsigned i = 0; i < 4; ++i) kr_write32(c, strip + uv[i], saved[i]);
}

/* Both transitions use a centered flash followed by a rising cloud.
 * The neutral mist frames have the same silhouette as the green cloud,
 * but their signed width, height and pivot are all one third of its size.
 * Use their own pivots (the first green frame has invalid offsets).
 * For the flash keep the original centered bounds. The strip pointer at
 * +12 is relative to the mist record and must stay with its texture. */
static void smoke_cloak_draw(kr_ctx *c) {
    uint32_t frame = c->r[7], source = c->r[4];
    int cloud = frame >= 0xa6 && frame <= 0xbb;
    if (cloud) frame -= 0x42;
    else if (frame >= 0x3a && frame <= 0x3d) frame = 0x64 + 2 * (frame - 0x3a);
    else if (frame >= 0x1c && frame <= 0x1e) frame = 0x6a + 2 * (frame - 0x1c);
    else return;

    uint32_t page = kr_read32(c, 0x8c58a1c4u);
    uint32_t record = page + 32u * (frame + 1u);
    if (!kr_is_ram(page) || !kr_is_ram(record + 31) ||
        (!cloud && (!kr_is_ram(source) || !kr_is_ram(source + 11)))) return;
    uint16_t saved[4], bounds[4];
    for (unsigned i = 0; i < 4; ++i) {
        unsigned off = 4 + 2 * i;
        saved[i] = kr_read16(c, record + off);
        int value = cloud ? 3 * (int16_t)saved[i] : (int16_t)kr_read16(c, source + off);
        if (value < INT16_MIN || value > INT16_MAX) return;
        bounds[i] = (uint16_t)value;
    }
    for (unsigned i = 0; i < 4; ++i)
        kr_write16(c, record + 4 + 2 * i, bounds[i]);
    c->r[4] = record;
    c->r[7] = frame;
    /* Counter the blue of the mist at full strength for the move, leaving
     * the ambient wisps dimmer. Retain the guest flash and scene fades. */
    uint32_t color = kr_read32(c, 0x8c337c88u), v = color & 255u;
    if (cloud) v = v > 191 ? 255 : v * 4 / 3;
    kr_write32(c, 0x8c337c88u, (color & 0xff000000u) | (v << 16) | (v * 7/10 << 8) | (v * 8/15));
    cloak_mist_quad(c);
    kr_write32(c, 0x8c337c88u, color);
    for (unsigned i = 0; i < 4; ++i)
        kr_write16(c, record + 4 + 2 * i, saved[i]);
}

/* Neutralize the blue cast of the disc's mist only for Smoke. Preserve
 * the material's alpha, guest lighting, fade and the next sprite's color. */
void mkg_cyber_vapor(kr_ctx *c) {
    if (c->resume) { f_8c169c80(c); return; }
    unsigned slot = robot_particle_slot(kr_read32(c, 0x8c337c58u));
    unsigned kind = slot < 200 ? rs.particle[slot] : 0;
    uint32_t type = kind ? kr_read32(c, 0x8c2f7208u + 132u * slot + 48) : 0;
    if (kind == ROBOT_HIDDEN_MIST && type == 0x258u) return;
    if (kind == ROBOT_FROST && c->pr == 0x8c168af4u) {
        uint32_t saved = kr_read32(c, 0x8c337c88u), v = saved & 255;
        kr_write32(c, 0x8c337c88u, (saved & 0xff000000u) | (v / 12 << 16) | (v / 2 << 8) | v);
        f_8c169c80(c);
        kr_write32(c, 0x8c337c88u, saved);
        return;
    }
    if (kind == ROBOT_CLOAK && type == 70 && c->pr == 0x8c168af4u) {
        smoke_cloak_draw(c);
        return;
    }
    if (kind == REPTILE_CLOAK && type == 70 && c->pr == 0x8c168af4u &&
        c->r[7] >= 0xa6 && c->r[7] <= 0xbb && !kr_overlay_classic_mode()) {
        cloak_mist_quad(c);
        return;
    }
    if (kind != ROBOT_SMOKE || type != 0x258u) {
        f_8c169c80(c);
        return;
    }
    uint32_t saved = kr_read32(c, 0x8c337c88u), v = saved & 255;
    kr_write32(c, 0x8c337c88u, (saved & 0xff000000u) | (v * 6/10 << 16) | (v * 5/10 << 8) | (v * 4/10));
    f_8c169c80(c);
    kr_write32(c, 0x8c337c88u, saved);
    if (mkg_oil_trace()) {
        static unsigned count;
        if (count++ < 4) fprintf(stderr, "[cyber] smoke slot=%u intensity=%u\n", slot, v);
    }
}

#include "mkg_fork.h"
#include "mkg_launcher.h"

void mkg_cyber_particle_draw(kr_ctx *c) {
    skull_animate(c);
    /* 8C167A40 visits each object through 8C167DA0. Limit this custom
     * oil tint to tagged bursts, drops and floor marks. 8C1688A0 builds the grayscale
     * vertex modifier from the 0..256 scene intensity. Preserve fades. */
    uint32_t handle = kr_read32(c, 0x8c2f3104u);
    if (crossing_lower(c, handle)) return;
    unsigned slot = robot_particle_slot(handle);
    uint32_t type = slot < 200u ? kr_read32(c, 0x8c2f7208u + 132u * slot + 48u) : 0;
    if (type == 67 && (rs.particle[slot] == ROBOT_HARPOON || rs.particle[slot] == ROBOT_HARPOON + 1) &&
        kr_read32(c, 0x8c2f7208u + 132u * slot + 56) == 0x15c2ebu) {
        smoke_fork_draw(c, slot);
        return;
    }
    if ((type == 67 && rs.particle[slot] == ROBOT_BOMB) ||
        (type == 64 && rs.particle[slot] == ROBOT_FROST)) {
        mkg_freeze_bomb_draw(c, type);
        return;
    }
    if (type == 0x258u && rs.particle[slot] == ROBOT_SMOKE) {
        robot_vapor(c, slot);
    }
    if (slot >= 200u || rs.particle[slot] != ROBOT_OIL ||
        (type != 0xc2u && type != 0x72u && type != 604)) {
        f_8c167da0(c);
        return;
    }
    uint32_t light = kr_read32(c, 0x8c337930u);
    uint32_t oil = light >> 5;
    kr_write32(c, 0x8c337930u, oil);
    f_8c167da0(c);
    kr_write32(c, 0x8c337930u, light);
    if (mkg_oil_trace()) {
        static unsigned samples;
        if (samples < 12u) {
            ++samples;
            fprintf(stderr, "[cyber] blood draw object=%08x slot=%u light=%u oil=%u argb=%08x\n",
                    (unsigned)handle, slot, (unsigned)light, (unsigned)oil,
                    (unsigned)kr_read32(c, 0x8c337c88u));
        }
    }
}
#endif
