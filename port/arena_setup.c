/* Getting the arena ready, and the explosion after a round.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

#define rounds_to_win  GLOBAL(uint32_t, 0x8C3369A0u)
#define kode_arena     GLOBAL(uint32_t, 0x8C3161F4u)
#define alternate_1    GLOBAL(uint32_t, 0x8C3162B8u)
#define alternate_2    GLOBAL(uint32_t, 0x8C3162C0u)
#define body_loads     GLOBAL(uint8_t, 0x8C33620Cu)

/* R4 and R5 are sticky. The arcade effects option clears them on the way in. */
PORT(8c08a400, 24000) {
    (void)c;
    spend(ROUTINE);
    R0 = GLOBAL(uint32_t, 0x8C31626Cu);
    if (R0 == rounds_to_win) return;
    R0 = GLOBAL(uint32_t, 0x8C316270u);
    if (R0 == rounds_to_win) return;

    R2 = 38;
    AR2 = 0x8C08A560u;
    F0 = health_1;
    if (F0 == 0.0f) {
        R4 = 1;
        spend(ROUTINE);
        process_create(AR2);
        if (LEAVE) return;
    }
    AR2 = 0x8C08A5C0u;
    F0 = health_2;
    if (F0 == 0.0f) {
        R5 = 1;
        spend(ROUTINE);
        process_create(AR2);
        if (LEAVE) return;
    }

    AR1 = 0x8C08A840u;
    if (!!R4 == !!R5) return;
    AR0 = R4 ? fighter_2_process : fighter_1_process;
    R0 = VIEW(struct process, AR0)->doing;
    if (R0 != 0x2012) {
        spend(ROUTINE);
        process_restart();
    }
}

/* Let the ladder process return before making the players. */
static void before_fighters(kr_ctx *c) {
    spend(ROUTINE);
    process_return(c);
}

static int kode_in_force(uint32_t flag) {
    R0 = kodes;
    REGISTER(0x8C2F3100u) = R0 & flag;
    return (R0 & flag) != 0;
}

/* The weapons already lying on the floor have a separate list for each of three arenas. */
static void loose_weapons(kr_ctx *c) {
    if (character_1 == GORO || character_2 == GORO || alternate_1 == GORO || alternate_2 == GORO) return;
    if (kode_in_force(KODE_MANY_WEAPONS)) return;

    R1 = (uint32_t)the_arena;
    AR5 = REF(0x8C316078u);
    if (R1 == 0) {
        port_call(c, 0x8C08C300u);
        if (LEAVE) return;
    }
    AR5 = REF(0x8C316044u);
    if (R1 == 1) {
        port_call(c, 0x8C08C300u);
        if (LEAVE) return;
    }
    AR5 = REF(0x8C316010u);
    if (R1 == 3) port_call(c, 0x8C08C300u);
}

PORT(8c08bec0, 4000000) {
    spend(ROUTINE);
    if (!step_now()) {
        process_call(c, before_fighters, 0x8C08BEC0u, 1);
        return;
    }

    R0 = kode_arena;
    if (R0) {
        the_arena = (int32_t)--R0;
        port_call(c, 0x8C098FE0u);
        if (LEAVE) { spend(39); return; }
    }
    port_call(c, 0x8C08B780u);
    if (LEAVE) { spend(45); return; }
    if (plays_in_pairs()) nobody_is_meat();
    if (kode_in_force(KODE_CHANGELINGS)) nobody_is_meat();

    R0 = character_1;
    R1 = character_2;
    lights_init();
    if (LEAVE) { spend(90); return; }
    port_call(c, 0x8C08BDC0u);
    if (LEAVE) { spend(96); return; }
    camera_begin();
    if (LEAVE) { spend(103); return; }

    /* All four model places start empty, including their owners and the spare slots. */
    body_loads = 1;
    *EDIT(struct pointers, REF(0x8C2F21A4u)) = (struct pointers){0};
    port_call(c, 0x8C08C460u);
    if (LEAVE) return;
    port_call(c, 0x8C08C540u);
    if (LEAVE) return;
    if (plays_in_pairs()) {
        port_call(c, 0x8C08C620u);
        if (LEAVE) return;
    }
    if (plays_in_pairs()) {
        port_call(c, 0x8C08C740u);
        if (LEAVE) return;
    }
    body_loads = 0;
    R1 = GLOBAL(uint32_t, 0x8C21FD54u);
    if (R1) {
        R0 = (uint32_t)the_arena;
        port_call(c, 0x8C098FE0u);
        if (LEAVE) return;
    }
    R0 = (uint32_t)the_arena;
    port_call(c, 0x8C08CE80u);
    if (LEAVE) return;
    port_call(c, 0x8C08C9E0u);
    if (LEAVE) return;

    process_start(0x8C08CAE0u, 1);
    fighter_1_process = AR0;
    process_start(0x8C08CB80u, 2);
    fighter_2_process = AR0;
    if (plays_in_pairs()) {
        port_call(c, 0x8C08C860u);
        if (LEAVE) return;
    }
    process_start(0x8C0A4440u, 18);
    GLOBAL(ref, 0x8C316290u) = AR0;
    if (!kode_in_force(KODE_NO_RAIN)) {
        R0 = 2;
        R1 = (uint32_t)the_arena;
        if (R1 == 4) {
            port_call(c, 0x8C130080u);
            if (LEAVE) return;
            port_call(c, 0x8C1300E0u);
        }
    }
    loose_weapons(c);
    if (LEAVE) return;
    port_call(c, 0x8C0E8000u);
    if (LEAVE) return;
    port_call(c, 0x8C0E8AE0u);
    if (LEAVE) return;
    if (!practising && game_phase != 2) {
        port_call(c, 0x8C10E7A0u);
        if (LEAVE) return;
    }
    process_return(c);
}
