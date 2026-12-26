/* Start and join actions, and the direction check before looking up a move.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

/* Endurance can reserve one side, and the demonstration plays itself. */
static void start_button(kr_ctx *c, int other, uint32_t handlers) {
    spend(ROUTINE);
    int reserved = GLOBAL(uint32_t, 0x8C3377A8u) && !GLOBAL(uint32_t, 0x8C3377B0u) &&
                   GLOBAL(int8_t, 0x8C3378CFu) == other;
    if (reserved || GLOBAL(uint32_t, 0x8C3377C0u)) {
        process_end();
        return;
    }
    c->r[4] = handlers;
    port_go_on(c, 0x8C1365C0u);
}
PORT(8c0e29c0, 96) { start_button(c, 2, 0x8C322CCCu); }
PORT(8c0e2d20, 96) { start_button(c, 1, 0x8C322D00u); }

static void at_selection(kr_ctx *c, uint32_t join) {
    spend(ROUTINE);
    port_call(c, join);
    if (!LEAVE) process_end();
}
PORT(8c0e2cc0, 310000) { at_selection(c, 0x8C154560u); }
PORT(8c0e2dc0, 310000) { at_selection(c, 0x8C154620u); }

/* Back to the start of a two-player game. Preserve the game's two entry
 * steps into the next arena, including the direct one after a fade. */
static void restart_match(kr_ctx *c) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        process_kill_all_of(0x4000);
        game_phase = 0;
        *EDIT(uint32_t, AR0) = 0;
        first_human = second_human = R0 = 0;
        process_kill_others();
        R2 = 4;
        play_numbered(c);
        if (LEAVE) return;
        R1 = 10;
        process_call(c, screen_gets_dark, 0x8C0E2B00u, 1);
        return;
    case 1:
        first_human = second_human = R0 = 2;
        scene_clear();
        if (LEAVE) return;
        /* fall through */
    case 2:
        SELF->id = R0 = 0x1000;
        port_go_on(c, 0x8C088D60u);
        return;
    default:
        process_sleep(8, 0x8C0E2B00u, 3);
        return;
    }
}
PORT(8c0e2b00, 4000000) { restart_match(c); }

static void in_a_match(kr_ctx *c, uint32_t human, ref side) {
    spend(ROUTINE);
    R0 = human;
    AR0 = side;
    if (human) process_end();
    else restart_match(c);
}
PORT(8c0e2a40, 4000000) { in_a_match(c, second_human, REF(0x8C316254u)); }
PORT(8c0e2aa0, 4000000) { in_a_match(c, first_human, REF(0x8C316250u)); }

/* R7 tells the move search which direction is forward. R3 selects a
 * character's list, followed by the common entries after the 23 lists. */
PORT(8c0e3480, 31000) {
    spend(ROUTINE);
    if (!AR6) {
        port_go_on(c, 0x8C0E38C0u);
        return;
    }
    F0 = VIEW(struct object, AR5)->position.x;
    F1 = VIEW(struct object, AR6)->position.x;
    R2 = sides_swapped;
    if (R2) {
        R5 = R0;
        R0 = R1;
        R1 = R5;
    }
    R7 = F1 > F0;
    SELF->spare[5] = AR3;
    SELF->spare[6] = AR4;
    ref lists = HALVED(c->r[4]);
    AR2 = lists + 23;
    AR0 = HALVED(*VIEW(uint32_t, lists + R3));
    port_go_on(c, 0x8C0E35A0u);
}

/* The separately callable condition test. If it fails, continue looking
 * from the same place in the button history. */
PORT(8c0e38e0, 62000) {
    spend(ROUTINE);
    stack_push(AR0);
    stack_push(AR3);
    stack_push(R0);
    AR0 = *VIEW(uint32_t, REF(0x8C323C3Cu) + R1);
    port_call_at(c, AR0, 0x8C0E393Eu);
    if (LEAVE) return;
    R0 = stack_pop();
    AR3 = stack_pop();
    AR0 = stack_pop();
    if (!(FLAGS & CARRY)) {
        --AR0;
        port_go_on(c, 0x8C0E39C0u);
    }
}
