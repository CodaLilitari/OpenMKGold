/* Special move lists for the built-in variants, Gold US V1.006.
 * See docs/local-robots.md for inputs and disc references.
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKG_SPECIAL_H
#define MKG_SPECIAL_H

#include "mkg_invisibility.h"
#include "mkg_freeze_bomb.h"

enum { SPECIAL_LP = 0x8c322734u, SPECIAL_BLOCK = 0x8c3227c8u, SPECIAL_LK = 0x8c3228f0u };

/* The command reader at 0E35A0 consumes triples (directions, mask,
 * handler) through a zero terminator. Use a separate guest list for each
 * player and button after the arena scratch. Leave every original table
 * intact, including the unmodified fighter on the other side of a mirror. */
static void robot_move_list(kr_ctx *c, unsigned p, unsigned id, uint32_t table) {
    uint32_t src = kr_read32(c, table + 4 * id);
    /* Each 48-byte cell fits a pointer, three records and a terminator. */
    uint32_t cell = 0x8c00eec0u + 144 * p +
                    (table == SPECIAL_BLOCK ? 96 : table == SPECIAL_LK ? 48 : 0);
    uint32_t dst = cell + 4;
    if (table == SPECIAL_BLOCK) {
        /* Append Cyrax's D,F,Block after the fighter's own entries.
         * Sektor's longer F,F,D,F,Block finisher must win at Finish Him.
         * The native move handles the Low Punch follow-up in the air. */
        /* Once a winner is set, leave the entire finisher window to
         * Gold. A missed finisher must never become a flying grab. */
        if (kr_read32(c, 0x8c31622cu)) return;
        uint32_t cyrax = kr_read32(c, SPECIAL_BLOCK + 4 * 20);
        uint32_t expected = id == 22 ? 0x8c323a44u : id ? 0x8c323564u : 0x8c323418u;
        if (src != expected || kr_read32(c, src + 24) || cyrax != 0x8c323938u ||
            kr_read32(c, cyrax + 24) != 0xdd02u || kr_read32(c, cyrax + 32) != 0x0054282bu) return;
        for (unsigned i = 0; i < 24; i += 4)
            kr_write32(c, dst + i, kr_read32(c, src + i));
        for (unsigned i = 24; i < 36; i += 4)
            kr_write32(c, dst + i, kr_read32(c, cyrax + i));
        kr_write32(c, dst + 36, 0);
    } else if (table == SPECIAL_LK) {
        /* Prepend only Sektor's F,F,LK. His finisher stays with him.
         * The original two commands and terminator still follow. */
        if (src != (id ? 0x8c32359cu : 0x8c323434u) || kr_read32(c, src + 24)) return;
        uint32_t sektor = kr_read32(c, SPECIAL_LK + 4 * 22);
        if (sektor != 0x8c323a0cu) return;
        for (unsigned i = 0; i < 12; i += 4)
            kr_write32(c, dst + i, kr_read32(c, sektor + i));
        dst += 12;
        for (unsigned i = 0; i <= 24; i += 4)
            kr_write32(c, dst + i, kr_read32(c, src + i));
    } else {
        /* Preserve the normal ice blast. Only the D,B,LP record changes. */
        if (src != MKG_BOMB_COMMAND_ADDR - 32 || kr_read32(c, src + 36) ||
            kr_read32(c, MKG_BOMB_COMMAND_ADDR) != MKG_CLONE_COMMAND) return;
        for (unsigned i = 0; i <= 36; i += 4)
            kr_write32(c, dst + i, i == 32 ? MKG_BOMB_COMMAND : kr_read32(c, src + i));
    }
    kr_write32(c, cell, cell + 4);
    c->r[4] = cell - id * 4;
}

/* The two input tasks publish their fighter ID and actor before calling
 * 0E3480. Keep the native history, facing, timers and eligibility tests. */
void mkg_special_input(kr_ctx *c) {
    if (!c->resume && (c->pr == 0x8c0e3388u || c->pr == 0x8c0e3426u)) {
        unsigned p = c->pr == 0x8c0e3426u;
        uint32_t id = kr_read32(c, 0x8c2f313cu);
        uint32_t actor = kr_read32(c, 0x8c2f311cu);
        if (actor && actor == kr_read32(c, 0x8c3162f4u + 4 * p) &&
            id == kr_read32(c, RAM_P1_FIGHTER + 8*p) && !kr_overlay_classic_mode()) {
            uint32_t table = c->r[4];
            int extra = id == mkg_robot_id(p) && id != UINT32_MAX;
            if (extra && id == 0 && smoke_invisibility(c, p, table)) return;
            if ((id == 22 && table == SPECIAL_BLOCK) ||
                (extra && !human_smoke(c, p) &&
                 (table == SPECIAL_BLOCK || table == SPECIAL_LK || (id == 4 && table == SPECIAL_LP))))
                robot_move_list(c, p, id, table);
        }
    }
    f_8c0e3480(c);
}

#endif
