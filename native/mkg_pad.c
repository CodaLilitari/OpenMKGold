/* OpenMKGold: native Shinobi 1.43 controller library (US V1.006).
 *
 * Replaces pdInitPeripheral, pdExecPeripheralServer, pdGetPeripheral, pdExitPeripheral,
 * and pdVibMxIsReady directly on katana-recomp's live controller model
 * (kr_maple_port_read in kr/kr_maple.h), eliminating Maple controller DMA traffic while
 * preserving exact Shinobi 1.43 VBlank sampling cadence, PDS_PERIPHERAL layout,
 * edge-triggered press/release masks, analog sticks, triggers, peripheral service
 * callbacks (native buServe), KR_MAPLE_SCRIPT, save states, rewind, and online rollback.
 *
 * Every field lives inside Shinobi's own guest-RAM peripheral BSS (0x8C5F2A54..0x8C5F2FC0),
 * so save states and dirty-page rewind capture controller state automatically with zero
 * hidden host state.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "kr/kr.h"
#include "kr/kr_lib.h"
#include "kr/kr_maple.h"

#define CALL_ON_EVENT 0x8C045CA0u     /* syChainAddHandler: R4 event, R5 fn, R6 priority, R7 arg */
#define CALL_NO_MORE  0x8C045FA8u     /* syChainDeleteHandler: R4 handle */
#define EVERY_FRAME   0x0900u         /* VBlank-In event */
#define ON_VBLANK     0x8C04D30Cu     /* mkg_pad_vblank, by pad-us-v1.006.csv */

#define PERIPH_BASE   0x8C5F2A54u     /* 24 x 52-byte PDS_PERIPHERAL slots (0x4E0 bytes) */
#define INFO_BASE     0x8C5F2F34u     /* 24 x 4-byte PDS_PERIPHERALINFO type words */
#define VBLANK_HANDLE 0x8C5F2F94u     /* syChain handle for mkg_pad_vblank */
#define SNAP_BASE     0x8C5F2F98u     /* 4 x 8-byte VBlank controller snapshots */
#define SERVICE_TABLE 0x8C602D54u     /* 32-slot Shinobi peripheral service callback table */
#define SERVICE_SLOTS 32u
#define SLOTS         24u
#define STRIDE        52u

#define DEVTYPE_CONTROLLER 0x00000001u /* PDD_DEVTYPE_CONTROLLER */
#define SUPPORT_CONTROLLER 0x000F06FEu /* standard Dreamcast controller capability mask */
#define TRIGGER_THRESHOLD  0x40u       /* analog trigger digital press threshold (25%) */
#define BIT_RIGHT_TRIGGER  0x00010000u /* PDD_DGT_TR (Run) */
#define BIT_LEFT_TRIGGER   0x00020000u /* PDD_DGT_TL (Block) */

static void sample_vblank_snapshots(kr_ctx *c) {
    for (unsigned port = 0; port < 4u; port++) {
        uint16_t buttons = 0;
        uint8_t x = 128, y = 128, left = 0, right = 0;
        int connected = kr_maple_port_read(port, &buttons, &x, &y, &left, &right);
        uint32_t snap = SNAP_BASE + port * 8u;
        kr_write32(c, snap + 0u, (uint32_t)buttons | ((uint32_t)(connected != 0) << 16));
        kr_write32(c, snap + 4u, (uint32_t)x | ((uint32_t)y << 8) |
                                 ((uint32_t)left << 16) | ((uint32_t)right << 24));
    }
}

static void publish_ports(kr_ctx *c) {
    for (unsigned port = 0; port < 4u; port++) {
        unsigned slot = port * 6u;    /* PDD_PORT_A0=0, B0=6, C0=12, D0=18 */
        uint32_t p = PERIPH_BASE + slot * STRIDE;
        uint32_t info = INFO_BASE + slot * 4u;
        uint32_t snap = SNAP_BASE + port * 8u;
        uint32_t w0 = kr_read32(c, snap + 0u);
        uint32_t w1 = kr_read32(c, snap + 4u);
        uint32_t old = kr_read32(c, p + 8u);
        kr_write32(c, p + 44u, old);
        kr_write32(c, p + 48u, info);

        if (!(w0 >> 16)) {
            kr_write32(c, info, 0u);
            kr_write32(c, p + 0u, 0u);
            kr_write32(c, p + 4u, 0u);
            kr_write32(c, p + 8u, 0u);
            kr_write32(c, p + 12u, 0xFFFFFFFFu);
            kr_write32(c, p + 16u, 0u);
            kr_write32(c, p + 20u, old);
            kr_write16(c, p + 24u, 0u);
            kr_write16(c, p + 26u, 0u);
            kr_write16(c, p + 28u, 0u);
            kr_write16(c, p + 30u, 0u);
            continue;
        }

        uint32_t on = w0 & 0xFFFFu;
        uint8_t x = (uint8_t)(w1 & 0xFFu);
        uint8_t y = (uint8_t)((w1 >> 8) & 0xFFu);
        uint8_t left = (uint8_t)((w1 >> 16) & 0xFFu);
        uint8_t right = (uint8_t)((w1 >> 24) & 0xFFu);
        if (right >= TRIGGER_THRESHOLD) on |= BIT_RIGHT_TRIGGER;
        if (left >= TRIGGER_THRESHOLD) on |= BIT_LEFT_TRIGGER;

        kr_write32(c, info, DEVTYPE_CONTROLLER);
        kr_write32(c, p + 0u, DEVTYPE_CONTROLLER);
        kr_write32(c, p + 4u, SUPPORT_CONTROLLER);
        kr_write32(c, p + 8u, on);
        kr_write32(c, p + 12u, ~on);
        kr_write32(c, p + 16u, on & ~old);
        kr_write32(c, p + 20u, ~on & old);
        kr_write16(c, p + 24u, (uint16_t)right);
        kr_write16(c, p + 26u, (uint16_t)left);
        kr_write16(c, p + 28u, (uint16_t)(int16_t)((int)x - 128));
        kr_write16(c, p + 30u, (uint16_t)(int16_t)((int)y - 128));
    }
}

/* 0x8C04D30C (registered on VBlank-In 0x0900): sample live/scripted controller state
 * every vertical blank and dispatch registered peripheral services (such as buServe). */
void mkg_pad_vblank(kr_ctx *c) {
    sample_vblank_snapshots(c);
    for (unsigned i = 0; i < SERVICE_SLOTS; i++) {
        uint32_t fn = kr_read32(c, SERVICE_TABLE + i * 4u);
        if (fn) kr_lib_call(c, fn, 0u, 0u, 0u, 0u);
    }
}

/* pdInitPeripheral (0x8C043DE0): initialise peripheral slots, clear the service table,
 * register mkg_pad_vblank on VBlank-In, and take an initial snapshot. */
void mkg_pad_init(kr_ctx *c) {
    for (unsigned slot = 0; slot < SLOTS; slot++) {
        uint32_t p = PERIPH_BASE + slot * STRIDE;
        uint32_t info = INFO_BASE + slot * 4u;
        for (unsigned off = 0; off < STRIDE; off += 4u) kr_write32(c, p + off, 0u);
        kr_write32(c, p + 12u, 0xFFFFFFFFu);
        kr_write32(c, p + 48u, info);
        kr_write32(c, info, 0u);
    }
    for (unsigned i = 0; i < SERVICE_SLOTS; i++)
        kr_write32(c, SERVICE_TABLE + i * 4u, 0u);
    if (!kr_read32(c, VBLANK_HANDLE))
        kr_write32(c, VBLANK_HANDLE, kr_lib_call(c, CALL_ON_EVENT, EVERY_FRAME, ON_VBLANK, 96u, 0u));
    sample_vblank_snapshots(c);
    publish_ports(c);
}

/* pdExecPeripheralServer (0x8C0441D6): publish the latest VBlank snapshots to game RAM. */
void mkg_pad_exec(kr_ctx *c) {
    publish_ports(c);
}

/* pdGetPeripheral (0x8C044306): return guest pointer to slot's PDS_PERIPHERAL. */
void mkg_pad_get(kr_ctx *c) {
    uint32_t slot = c->r[4];
    if (slot >= SLOTS) slot = 0u;
    c->r[0] = PERIPH_BASE + slot * STRIDE;
}

/* pdExitPeripheral (0x8C044330): detach VBlank handler cleanly. */
void mkg_pad_exit(kr_ctx *c) {
    uint32_t h = kr_read32(c, VBLANK_HANDLE);
    if (h) {
        kr_lib_call(c, CALL_NO_MORE, h, 0u, 0u, 0u);
        kr_write32(c, VBLANK_HANDLE, 0u);
    }
}

/* pdVibMxIsReady (0x8C0444D4): report no Purupuru vibration pack attached. */
void mkg_pad_vib_ready(kr_ctx *c) {
    c->r[0] = 0u;
}
