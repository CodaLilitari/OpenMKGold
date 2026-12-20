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

enum { ROBOT_OIL = 1, ROBOT_SMOKE = 2 };

/* 8C06B080, 8C066220 and 8C165C40 build the 200 x 33-word object pool.
 * Handles are guest word addresses. Reject out-of-pool and interior values. */
static unsigned robot_particle_slot(uint32_t handle) {
    uint32_t index = (handle & 0x00ffffffu) - (0x002f7208u >> 2);
    return index < 200u * 33u && !(index % 33u) ? index / 33u : 200u;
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
    switch (caller) {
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
    f_8c0686e0(c);
    if (kr_read32(c, 0x8c2f3074u) || (kr_read32(c, 0x8c2f3128u) & 4u)) return;
    uint32_t handle = kr_read32(c, 0x8c2f311cu);
    unsigned slot = robot_particle_slot(handle);
    if (slot >= 200u) return;
    /* Always overwrite previous marks on successful reuse, including
     * non-blood allocations. The caller sets object +48 after this hook. */
    rs.particle[slot] = 0;
    if (owner && !kr_overlay_classic_mode()) {
        for (unsigned p = 0; p < 2; ++p) {
            if (kr_read32(c, 0x8c3162f4u + 4 * p) != owner) continue;
            uint32_t id = kr_read32(c, RAM_P1_FIGHTER + 8 * p);
            if (caller == 0x8c093ca6u) {
                if (id == 0 && cyber_player(c, p)) rs.particle[slot] = ROBOT_SMOKE;
            } else if (oil_victim(c, p, id)) {
                rs.particle[slot] = ROBOT_OIL;
            }
        }
    }
    if (owner && caller != 0x8c093ca6u && mkg_oil_trace()) {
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

/* Neutralize the blue cast of the disc's mist only for Smoke. Preserve
 * the material's alpha, guest lighting, fade and the next sprite's color. */
void mkg_cyber_vapor(kr_ctx *c) {
    unsigned slot = robot_particle_slot(kr_read32(c, 0x8c337c58u));
    if (slot >= 200 || rs.particle[slot] != ROBOT_SMOKE ||
        kr_read32(c, 0x8c2f7208u + 132u * slot + 48) != 0x258u) {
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

void mkg_cyber_particle_draw(kr_ctx *c) {
    /* 8C167A40 visits each object through 8C167DA0. Limit this custom
     * oil tint to tagged bursts and droplets. 8C1688A0 builds the grayscale
     * vertex modifier from the 0..256 scene intensity. Preserve fades. */
    uint32_t handle = kr_read32(c, 0x8c2f3104u);
    unsigned slot = robot_particle_slot(handle);
    uint32_t type = slot < 200u ? kr_read32(c, 0x8c2f7208u + 132u * slot + 48u) : 0;
    if (type == 0x258u && rs.particle[slot] == ROBOT_SMOKE) {
        robot_vapor(c, slot);
    }
    if (slot >= 200u || rs.particle[slot] != ROBOT_OIL || (type != 0xc2u && type != 0x72u)) {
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
