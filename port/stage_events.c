/* Model preloading and the background tasks in Wind World and The Prison.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

/* Versus has its own entry for the normal model reader. */
PORT(8c0ec620, 32000000) { spend(ROUTINE); model_read(c); }

/* Like arena_read in rounds.c, but keep R0 and name each of the two
 * destinations, including the one for the foreground. */
PORT(8c099320, 4000000) {
    spend(ROUTINE);
    struct pointers saved = pointers_push();
    uint32_t arena = R0;
    arena_words();
    for (uint32_t i = 0; i < 2; ++i) {
        AR0 = *VIEW(uint32_t, AR5 + i);
        AR2 = REF(0x8C31BF3Cu) + i;
        spend(ROUTINE);
        model_read(c);
        if (LEAVE) return;
    }
    R0 = arena;
    pointers_pop(saved);
}

PORT(8c099600, 26000) {
    (void)c;
    spend(ROUTINE);
    R0 = 1;
    part_and_motion_with(R0);
    if (LEAVE) return;
    struct motion *sky = MOTION(AR1);
    sky->spin.y = -0.00035f;
    sky->flags |= TURNS;
    GLOBAL(uint32_t, 0x8C2F71CCu) = R0 = 0x60000000u;
    process_start(0x8C099780u, 36);
    R0 = kodes;
    REGISTER(0x8C2F3100u) = R0 & KODE_NO_RAIN;
    if (!(R0 & KODE_NO_RAIN)) {
        process_start(0x8C099A00u, 35);
        process_start(0x8C099FA0u, 196);
    }
}

/* A fan and two spotlights. The enhanced game can also run the dormant
 * steam task below, after this setup returns. */
PORT(8c09a580, 25000) {
    (void)c;
    spend(ROUTINE);
    process_start(0x8C09AC40u, 129);
    R4 = 1;
    process_start(0x8C09A5E0u, 131);
    R4 = 2;
    process_start(0x8C09A5E0u, 131);
}

enum { STEAM = 0x8C09A960u };

static void steam_rises(void) {
    struct object *puff = OBJECT(AR6);
    puff->kind = 68;
    AR0 = puff->parts;
    struct part *part = PART(AR0);
    part->flags = (part->flags | 0x400u) & ~0x80u;
    AR1 = part->motion;
    struct motion *motion = MOTION(AR1);
    motion->shade = 112;
    motion->draw = 0x8C167BA0u;
    puff->velocity.y = -0.015f;
    puff->position.y = 0.35f;
    puff->position.x = random_around(1.3f);
    puff->position.z = random_around(1.3f);
    AR0 = AR6;
    object_show(list_7174, AR0);
}

PORT(8c09a960, 41000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (!step) {
        process_sleep(240, STEAM, 1);
        return;
    }
    if (step == 1) {
        AR4 = 20;
    } else {
        /* There used to be three chances to defer a puff. The console's
         * load check always sets ZERO, so the first one normally succeeds. */
        F0 = step == 2 ? 0.8f : step == 3 ? 0.85f : 0.9f;
        never_busy();
        if (LEAVE) {
            spend(step == 2 ? 31 : step == 3 ? 63 : 47);
            return;
        }
        if (!(FLAGS & ZERO)) {
            if (step < 4) {
                process_sleep(15, STEAM, step + 1);
                return;
            }
        } else {
            R0 = round_winner;
            if (R0) {
                process_end();
                return;
            }
            if (object_from_script_at(c, REF(0x8C31BEDCu), 0x8C09AADCu)) {
                steam_rises();
                if (LEAVE) return;
                if ((int32_t)--AR4 < 0) {
                    spend(256);
                    process_sleep(240, STEAM, 1);
                    return;
                }
            }
            if (LEAVE) return;
        }
        spend(237);
    }
    process_sleep(15, STEAM, 2);
}
