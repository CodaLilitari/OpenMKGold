/* What the players press.
 *
 * Once a frame the arcade's three input ports are compared with how they were. A button that goes down puts a process into
 * a queue, and so do some when they come up. At the end of the frame's work the processes in the queue are started. What
 * such a process does depends on the phase of the game: in a fight it looks for a move that ends with the button, and
 * notes the button in the player's history. The histories are how moves are recognised.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

/* The numbers of the buttons in the histories. */
enum { UP = 1, DOWN, LEFT, RIGHT, HIGH_PUNCH, LOW_PUNCH, BLOCK, HIGH_KICK, LOW_KICK, RUN };

/* ---- the queue ------------------------------------------------------------------------------------------------ */

enum { QUEUE = 0x000C8FFE, QUEUE_LIMIT = 0x000C9012 };                  /* a ring of 20 routines */
#define queue_end   GLOBAL(ref, 0x8C32404Cu)
#define queue_first GLOBAL(ref, 0x8C324050u)

struct watched { uint32_t button, routine; };      /* a button and the process it starts; the list ends with 0 */

/* A port has a 0 for a button that is down. It must have been up twice before it counts: the contacts bounce. */
static void watch_port(ref last, ref before, ref presses, ref releases, ref port) {
    spend(ROUTINE);
    AR0 = last;
    AR1 = before;
    AR2 = presses;
    AR3 = releases;
    AR6 = port;
    uint32_t now = R0 = *VIEW(uint32_t, port) & 0xFFFF, was = R6 = *VIEW(uint32_t, last);
    R2 = *VIEW(uint32_t, before);
    *EDIT(uint32_t, last) = now;
    *EDIT(uint32_t, before) = was;
    uint32_t changed = R1 = was ^ now;
    if (!changed) return;
    R4 = ~now;
    R5 = R4 & changed;
    if (R5) {
        R6 = R2 & was;
        R5 &= R6;
    } else {
        AR2 = releases;
        R5 = changed;
    }
    ref to = queue_end;
    for (AR1 = AR2;; AR1 += sizeof(struct watched) / 4) {
        const struct watched *w = VIEW(struct watched, AR1);
        R0 = w->button;
        if (!w->button) break;
        R1 = R5 & w->button;
        if (!R1) {
            spend(19);
            continue;
        }
        AR3 = w->routine;
        *EDIT(uint32_t, to) = AR3;
        AR4 = QUEUE_LIMIT;
        if (++to == QUEUE_LIMIT) to = QUEUE;
        if (R5 == w->button) break;                /* there is no other */
        spend(48);
    }
    queue_end = AR5 = to;
}
PORT(8c0e1140, 1400) { (void)c; watch_port(AR0, AR1, AR2, AR3, AR6); }
PORT(8c0e1020, 4300) {
    (void)c;
    spend(ROUTINE);
    watch_port(0x000C8FF8, 0x000C8FF9, 0x000C8B4D, 0x000C8B6A, REF(0x8C2F3078u));
    watch_port(0x000C8FFA, 0x000C8FFB, 0x000C8B6F, 0x000C8B7C, REF(0x8C2F307Cu));
    watch_port(0x000C8FFC, 0x000C8FFD, 0x000C8B81, 0x000C8B8E, REF(0x8C2F3084u));
}

/* Starts what is in the queue. */
static void queue_done(void) { spend(ROUTINE); queue_first = AR1; }
static void queue_run(void) {
    for (;;) {
        spend(ROUTINE);
        AR4 = queue_end;
        if (AR4 == AR1) break;
        AR2 = *VIEW(uint32_t, AR1);
        R2 = 17;
        spend(ROUTINE);
        process_create(AR2);
        *EDIT(uint32_t, AR1) = R0 = 0;
        if (++AR1 == AR3) AR1 = QUEUE;
    }
    queue_done();
}
PORT(8c0e13a0, 24) { (void)c; queue_done(); }
PORT(8c0e12e0, 75000) { (void)c; queue_run(); }
PORT(8c0e12a0, 75000) {
    (void)c;
    spend(ROUTINE);
    AR1 = queue_first;
    AR3 = QUEUE_LIMIT;
    queue_run();
}

/* ---- the histories ---------------------------------------------------------------------------------------------- */

/* The last eight buttons and when each was pressed, the newest first. A player has one for the stick and one for the
 * other buttons. */
enum { ALL = 8, STICK_1 = 0x000C8FB8, STICK_2 = 0x000C8FC0, HANDS_1 = 0x000C8FC8, HANDS_2 = 0x000C8FD0, TIMES = 0x20 };

static void history_shift(ref history, uint32_t newest) {
    spend(ROUTINE);
    AR3 = history;
    R2 = newest;
    uint32_t *words = &EDIT(struct { uint32_t word[ALL]; }, history)->word[0];
    for (int i = ALL - 1; i; i--) words[i] = words[i - 1];
    words[0] = newest;
    R1 = words[1];
}
PORT(8c0e2fa0, 24) { (void)c; history_shift(AR3, R2); }

/* Notes a button, and the process is done. */
static void note_press(ref history, uint32_t button) {
    AR0 = history;
    AR1 = history + TIMES;
    R0 = button;
    spend(ROUTINE);
    history_shift(AR1, frames_passed);
    history_shift(AR0, button);
    process_end();
}
PORT(8c0e2f20, 120) {
    (void)c;
    spend(ROUTINE);
    history_shift(AR1, frames_passed);
    history_shift(AR0, R0);
    process_end();
}
PORT(8c0e2e20, 144) { (void)c; spend(ROUTINE); note_press(STICK_1, R0); }
PORT(8c0e2ea0, 144) { (void)c; spend(ROUTINE); note_press(STICK_2, R0); }

/* ---- rows of buttons -------------------------------------------------------------------------------------------- */

/* What a button may begin besides its usual blow. Each character has a list of these for each button, up to one with 0. */
struct row {
    uint32_t buttons;                              /* those before it, a byte each, the last one lowest; all ones: any */
    uint32_t unused;
    uint32_t move;                                 /* its number and the bit of its list (moves.c), and what has to be so: */
};
enum { TOWARD = 0xDD, AWAY = 0xAA };               /* the stick, as seen from where he stands */
#define ROW_FRAMES(move)    ((move) >> 8 & 0xFFu)  /* so long may it all have taken, if it is not 0, */
#define ROW_IN_AIR          0x100000u              /* he need not be on the ground, */
#define ROW_BLOCKING        0x400000u              /* he may hold block, */
#define ROW_CONDITION(move) ((move) >> 24)         /* and the routine with this number says yes (stances.c), if it is not 0 */
enum { CONDITIONS = 0x000C8F0F };
enum { IN_ANY_HEIGHT = 512, MAY_NOT = 1 | 4 };     /* of his state */

/* R7 is set if the opponent stands on his left. */
static void toward_him(void) { spend(ROUTINE); R3 = R7 ? LEFT : RIGHT; }
static void away_from_him(void) { spend(ROUTINE); R3 = R7 ? RIGHT : LEFT; }
PORT(8c0e3840, 24) { (void)c; toward_him(); }
PORT(8c0e3880, 24) { (void)c; away_from_him(); }

/* Are the buttons R0 his last ones? AR3 is his last button and AR4 when it was; both are left at the first of the row. */
static int row_pressed(void) {
    R2 = R0;
    for (R3 = 0; R2 >>= 8; R3++) spend(9);
    AR3 += R3;
    for (;; AR4++) {
        R3 = R0 & 0xFF;
        if (R3 == TOWARD) toward_him();
        if (R3 == AWAY) away_from_him();
        R2 = *VIEW(uint32_t, AR3--);
        if (R3 != R2) return 0;
        R0 >>= 8;
        if (!R0) return 1;
        spend(48);
    }
}
static int holds_block(void) {
    R1 = AR6 == fighter_1 ? 32 : 0x2000;
    R0 = ~REGISTER(0x8C2F3078u) & 0xFFFF;
    TESTED = R1 & R0;
    return TESTED != 0;
}
static int on_the_ground(void) {
    const struct object *he = VIEW(struct object, AR6);
    R2 = he->state;
    TESTED = he->state & IN_ANY_HEIGHT;
    if (TESTED) return 1;
    F2 = he->ground;
    F3 = he->position.y;
    return F3 == F2;
}
static int condition_holds(kr_ctx *c) {            /* number R1 */
    spend(ROUTINE);
    stack_push(AR0);
    stack_push(AR3);
    stack_push(R0);
    AR0 = R1 + CONDITIONS;
    AR0 = *VIEW(uint32_t, AR0);
    port_call(c, AR0);
    if (LEAVE) return 0;
    R0 = stack_pop();
    AR3 = stack_pop();
    AR0 = stack_pop();
    return (FLAGS & CARRY) != 0;
}
/* The first move on the list AR0 whose buttons he has pressed and that he may begin: R0, or 0. */
static void find_row(kr_ctx *c) {
    for (;;) {
        spend(ROUTINE);
        const struct row *row = VIEW(struct row, AR0);
        ref next = AR0 + sizeof *row / 4;
        R0 = row->buttons;
        if (!R0) {
            AR0++;
            return;
        }
        R1 = row->unused;
        int pressed = 1;
        if (R0 != 0xFFFFFFFFu) {
            pressed = row_pressed();
            if (pressed) {
                R1 = row->move >> 16;
                TESTED = row->move & ROW_BLOCKING;
                pressed = TESTED || !holds_block();
            }
        }
        AR0 = next;
        if (pressed) {
            R0 = row->move;
            R1 = ROW_FRAMES(R0);
            if (R1) {
                R2 = *VIEW(uint32_t, AR4);
                R3 = frames_passed - R2;
                if ((int32_t)R3 > (int32_t)R1) {   /* he took too long, and nothing else counts then */
                    R0 = 0;
                    return;
                }
            }
            R1 = R0 >> 16 & 16;
            if (R1 || on_the_ground()) {
                R2 = VIEW(struct object, AR6)->state;
                TESTED = R2 & 1;
                if (!TESTED) TESTED = R2 & 4;
                if (TESTED) {
                    R0 = 0;
                    return;
                }
                R1 = ROW_CONDITION(R0);
                if (!R1 || condition_holds(c) || LEAVE) return;
                spend(ROUTINE);
            }
        } else {
            spend(ROUTINE);
        }
        spend(ROUTINE);
        AR3 = SELF->spare[5];
        AR4 = SELF->spare[6];
    }
}
PORT(8c0e35a0, 30000) { find_row(c); }
static void find_again(kr_ctx *c) {                /* from the beginning of his last buttons */
    spend(ROUTINE);
    AR3 = SELF->spare[5];
    AR4 = SELF->spare[6];
    find_row(c);
}
PORT(8c0e3a00, 30000) { find_again(c); }
PORT(8c0e39c0, 30000) { spend(ROUTINE); AR0++; find_again(c); }
PORT(8c0e38c0, 72) { (void)c; spend(2 * ROUTINE); process_end_self(); }
PORT(8c0e2e60, 144) { (void)c; spend(ROUTINE); note_press(HANDS_1, R0); }
PORT(8c0e2ee0, 144) { (void)c; spend(ROUTINE); note_press(HANDS_2, R0); }

/* No button was pressed, and nothing is in the queue. */
#define pressed_at(address) GLOBAL(uint32_t, address)  /* when each of the other buttons was pressed last */
void buttons_reset(void) {
    spend(ROUTINE);
    words_clear(0x8C323FE0u, 27);
    for (uint32_t i = 0; i < 8; i++) words_clear(0x8C323EE0u + 4 * ALL * i, ALL);
    static const uint32_t times[] = {0x8C324068u, 0x8C324064u, 0x8C324060u, 0x8C323EDCu, 0x8C323ED8u, 0x8C324070u,
                                     0x8C32405Cu, 0x8C324058u, 0x8C324054u, 0x8C323ED4u, 0x8C323ED0u, 0x8C32406Cu};
    for (unsigned i = 0; i < sizeof times / 4; i++) pressed_at(times[i]) = 0;
    AR0 = queue_end = queue_first = QUEUE;
    R0 = 0xFFFFFFFFu;
    for (uint32_t i = 0; i < 6; i++) GLOBAL(uint32_t, 0x8C323FE0u + 4 * i) = R0;
}
PORT(8c0e13c0, 1200) { (void)c; buttons_reset(); }

/* ---- a press, by the phase of the game ----------------------------------------------------------------------------- */

/* A button has a list with a word for each phase, which points at the routine to go on with. */
static void by_phase(kr_ctx *c, uint32_t list) {
    spend(ROUTINE);
    R0 = game_phase;
    AR0 = *VIEW(uint32_t, HALVED(list) + R0);
    port_go_on(c, AR0);
}
PORT(8c1365c0, 24) { by_phase(c, c->r[4]); }

/* Only the buttons of a side that a player has do something. */
static void press(kr_ctx *c, uint32_t human, uint32_t list) {
    spend(ROUTINE);
    R0 = human;
    if (human) by_phase(c, list);
    else process_end();
}
static void press_1(kr_ctx *c, uint32_t list) { spend(ROUTINE); press(c, first_human, list); }
static void press_2(kr_ctx *c, uint32_t list) { spend(ROUTINE); press(c, second_human, list); }
PORT(8c136540, 72) { press(c, first_human, c->r[4]); }
PORT(8c136580, 72) { press(c, second_human, c->r[4]); }

PORT(8c0e1500, 96) { press_1(c, 0x8C32245Cu); }                         /* up */
PORT(8c0e15a0, 96) { press_1(c, 0x8C3224F0u); }                         /* down */
PORT(8c0e15e0, 96) { press_1(c, 0x8C322524u); }                         /* left */
PORT(8c0e1620, 96) { press_1(c, 0x8C322558u); }                         /* right */
PORT(8c0e1660, 96) { press_1(c, 0x8C32258Cu); }                         /* high punch */
PORT(8c0e1740, 96) { press_1(c, 0x8C322620u); }                         /* and when it comes up */
PORT(8c0e1840, 96) { press_1(c, 0x8C322700u); }                         /* low punch */
PORT(8c0e1960, 96) { press_1(c, 0x8C322794u); }                         /* block */
PORT(8c0e1aa0, 96) { press_1(c, 0x8C322828u); }                         /* high kick */
PORT(8c0e1b60, 96) { press_1(c, 0x8C3228BCu); }                         /* low kick */
PORT(8c0e1c80, 96) { press_1(c, 0x8C322950u); }                         /* and when it comes up */
PORT(8c0e1d80, 96) { press_1(c, 0x8C322A30u); }                         /* run */
PORT(8c0e1e80, 96) { press_2(c, 0x8C322AC4u); }                         /* the second player's, in the same order */
PORT(8c0e1f20, 96) { press_2(c, 0x8C322AF8u); }
PORT(8c0e1f60, 96) { press_2(c, 0x8C322B2Cu); }
PORT(8c0e1fa0, 96) { press_2(c, 0x8C322B60u); }
PORT(8c0e1fe0, 96) { press_2(c, 0x8C322B94u); }
PORT(8c0e1760, 96) { press_2(c, 0x8C322660u); }
PORT(8c0e20c0, 96) { press_2(c, 0x8C322BC8u); }
PORT(8c0e21e0, 96) { press_2(c, 0x8C322BFCu); }
PORT(8c0e2700, 96) { press_2(c, 0x8C322C30u); }
PORT(8c0e27c0, 96) { press_2(c, 0x8C322C64u); }
PORT(8c0e1ca0, 96) { press_2(c, 0x8C322990u); }
PORT(8c0e28e0, 96) { press_2(c, 0x8C322C98u); }

/* ---- in a fight ------------------------------------------------------------------------------------------------------ */

/* Looks for a move of a player that ends with this button: R0 is the move, or 0. The list at r4 has those of each
 * character. The enhancements look on at the search itself. */
static void find_move_1(kr_ctx *c, uint32_t list) {
    spend(ROUTINE);
    AR3 = STICK_1;
    AR4 = STICK_1 + TIMES;
    AR5 = fighter_2;
    AR6 = fighter_1;
    AR0 = fighter_1_process;
    R3 = VIEW(struct process, AR0)->character;
    c->r[4] = list;
    port_call_at(c, 0x8C0E3480u, 0x8C0E3388u);
}
static void find_move_2(kr_ctx *c, uint32_t list) {
    spend(ROUTINE);
    AR3 = STICK_2;
    AR4 = STICK_2 + TIMES;
    AR5 = fighter_1;
    AR6 = fighter_2;
    AR0 = fighter_2_process;
    R3 = VIEW(struct process, AR0)->character;
    c->r[4] = list;
    port_call_at(c, 0x8C0E3480u, 0x8C0E3426u);
}
PORT(8c0e3340, 310000) { find_move_1(c, c->r[4]); }
PORT(8c0e33e0, 200000) { find_move_2(c, c->r[4]); }

/* The same for fighter AR2, who also stops if he is on the ground. */
static void fighter_interrupt(void) {
    spend(ROUTINE);
    uint32_t ar0 = AR0, ar1 = AR1, ar7 = AR7;
    AR6 = AR2;
    AR7 = AR6 == fighter_1 ? fighter_1_process : fighter_2_process;
    fighter_ready_kept();
    spend(ROUTINE);
    test_in_air(AR6);
    if (!(FLAGS & CARRY)) fighter_stop(AR6);
    AR7 = ar7;
    AR1 = ar1;
    AR0 = ar0;
}
PORT(8c0e31a0, 900) { (void)c; fighter_interrupt(); }

/* Process AR0 of fighter AR2 starts over: with the move R0, or if that is 0 with entry R1 of the plain ones at AR1. */
#define DO_MOVE 0x8C0E5680u
static void begin_move(void) {
    spend(ROUTINE);
    R2 = OBJECT(AR2)->state;
    if (R0) {
        EDIT(struct process, AR0)->r4 = R0;
        AR1 = DO_MOVE;
        spend(ROUTINE);
        process_restart();
        return;
    }
    if (!AR1) return;
    AR1 = *VIEW(uint32_t, R1 + AR1);
    if (!AR1) return;
    fighter_interrupt();
    spend(2 * ROUTINE);
    process_restart();
}
PORT(8c0e30e0, 1000) { (void)c; begin_move(); }
PORT(8c0e30c0, 72) { (void)c; spend(2 * ROUTINE); process_restart(); }

#define plain_moves_1 GLOBAL(ref, 0x8C316314u)
#define plain_moves_2 GLOBAL(ref, 0x8C316318u)
static void begin_move_1(void) {
    spend(ROUTINE);
    AR0 = fighter_1_process;
    AR2 = fighter_1;
    AR1 = plain_moves_1;
    begin_move();
}
static void begin_move_2(void) {
    spend(ROUTINE);
    AR0 = fighter_2_process;
    AR2 = fighter_2;
    AR1 = plain_moves_2;
    begin_move();
}
PORT(8c0e3000, 1100) { (void)c; begin_move_1(); }
PORT(8c0e3060, 1100) { (void)c; begin_move_2(); }

/* The stick. Only up may end a move. */
PORT(8c0e1520, 310000) {
    spend(ROUTINE);
    find_move_1(c, 0x8C322490u);
    if (LEAVE) return;
    if (R0) {
        R1 = 0;
        begin_move_1();
    }
    spend(ROUTINE);
    note_press(STICK_1, UP);
}
PORT(8c0e1ea0, 200000) {
    spend(ROUTINE);
    find_move_2(c, 0x8C322490u);
    if (LEAVE) return;
    if (R0) {
        R1 = 0;
        begin_move_2();
    }
    spend(ROUTINE);
    note_press(STICK_2, UP);
}
PORT(8c0e15c0, 170) { (void)c; spend(2 * ROUTINE); note_press(STICK_1, DOWN); }
PORT(8c0e1600, 170) { (void)c; spend(2 * ROUTINE); note_press(STICK_1, LEFT); }
PORT(8c0e1640, 170) { (void)c; spend(2 * ROUTINE); note_press(STICK_1, RIGHT); }
PORT(8c0e1f40, 170) { (void)c; spend(2 * ROUTINE); note_press(STICK_2, DOWN); }
PORT(8c0e1f80, 170) { (void)c; spend(2 * ROUTINE); note_press(STICK_2, LEFT); }
PORT(8c0e1fc0, 170) { (void)c; spend(2 * ROUTINE); note_press(STICK_2, RIGHT); }

/* The other buttons end a move, or make a plain one. */
static void hit_1(kr_ctx *c, uint32_t button, uint32_t plain, uint32_t list) {
    find_move_1(c, list);
    if (LEAVE) return;
    R1 = plain;
    begin_move_1();
    spend(ROUTINE);
    note_press(HANDS_1, button);
}
static void hit_2(kr_ctx *c, uint32_t button, uint32_t plain, uint32_t list) {
    find_move_2(c, list);
    if (LEAVE) return;
    R1 = plain;
    begin_move_2();
    spend(ROUTINE);
    note_press(HANDS_2, button);
}
#define NOW(address) (pressed_at(address) = R3 = frames_passed)
PORT(8c0e16c0, 310000) { spend(ROUTINE); NOW(0x8C323ED0u); NOW(0x8C32406Cu); hit_1(c, HIGH_PUNCH, 0, 0x8C3225C0u); }
PORT(8c0e1860, 310000) { spend(ROUTINE); NOW(0x8C323ED4u); hit_1(c, LOW_PUNCH, 1, 0x8C322734u); }
PORT(8c0e1980, 310000) { spend(ROUTINE); NOW(0x8C324054u); hit_1(c, BLOCK, 2, 0x8C3227C8u); }
PORT(8c0e1ac0, 310000) { spend(ROUTINE); hit_1(c, HIGH_KICK, 3, 0x8C32285Cu); }
PORT(8c0e1b80, 310000) { spend(ROUTINE); NOW(0x8C324058u); hit_1(c, LOW_KICK, 4, 0x8C3228F0u); }
PORT(8c0e2000, 200000) { spend(ROUTINE); NOW(0x8C323ED8u); NOW(0x8C324070u); hit_2(c, HIGH_PUNCH, 0, 0x8C3225C0u); }
PORT(8c0e20e0, 200000) { spend(ROUTINE); NOW(0x8C323EDCu); hit_2(c, LOW_PUNCH, 1, 0x8C322734u); }
PORT(8c0e2600, 200000) { spend(ROUTINE); NOW(0x8C324060u); hit_2(c, BLOCK, 2, 0x8C3227C8u); }
PORT(8c0e2720, 200000) { spend(ROUTINE); hit_2(c, HIGH_KICK, 3, 0x8C32285Cu); }
PORT(8c0e27e0, 200000) { spend(ROUTINE); NOW(0x8C324064u); hit_2(c, LOW_KICK, 4, 0x8C3228F0u); }

/* For run the time is noted after the search, so the search still sees the press before. */
PORT(8c0e1da0, 310000) {
    spend(ROUTINE);
    find_move_1(c, 0x8C322A64u);
    if (LEAVE) return;
    pressed_at(0x8C32405Cu) = frames_passed;
    R1 = 5;
    begin_move_1();
    spend(ROUTINE);
    note_press(HANDS_1, RUN);
}
PORT(8c0e2900, 200000) {
    spend(ROUTINE);
    find_move_2(c, 0x8C322A64u);
    if (LEAVE) return;
    pressed_at(0x8C324068u) = frames_passed;
    R1 = 5;
    begin_move_2();
    spend(ROUTINE);
    note_press(HANDS_2, RUN);
}

/* High punch or low kick comes up: some moves are made by holding one of them for a while. */
static void let_go_1(kr_ctx *c, uint32_t list) {
    spend(ROUTINE);
    find_move_1(c, list);
    if (LEAVE) return;
    if (R0) begin_move_1();
    process_end();
}
static void let_go_2(kr_ctx *c, uint32_t list) {
    spend(ROUTINE);
    find_move_2(c, list);
    if (LEAVE) return;
    if (R0) begin_move_2();
    process_end();
}
PORT(8c0e1780, 200000) { let_go_1(c, 0x8C3226A0u); }
PORT(8c0e17e0, 200000) { let_go_2(c, 0x8C3226A0u); }
PORT(8c0e1cc0, 200000) { let_go_1(c, 0x8C3229D0u); }
PORT(8c0e1d20, 200000) { let_go_2(c, 0x8C3229D0u); }

/* The Dreamcast's two triggers: a move he can make once in two seconds, when he stands on the ground and is free to. */
enum { FIGHTING = 4 };                             /* the phase of the game */
static void trigger(ref fighter, ref process, uint32_t human, uint32_t which, uint32_t say, uint32_t last) {
    spend(ROUTINE);
    if (human && game_phase == FIGHTING) {
        AR6 = fighter;
        spend(ROUTINE);
        test_in_air(AR0 = AR6);
        if (!(FLAGS & CARRY)) {
            R2 = OBJECT(fighter)->state;
            if (!(R2 & 1) && !(R2 & 4) && (int32_t)GLOBAL(uint32_t, last) < (int32_t)(frames_passed - 120)) {
                AR0 = process;
                EDIT(struct process, AR0)->r4 = 0x1D01000F;
                AR1 = DO_MOVE;
                spend(ROUTINE);
                process_restart();
                GLOBAL(uint32_t, say) = which;
                GLOBAL(uint32_t, last) = frames_passed;
            }
        }
    }
    process_end();
}
PORT(8c0e2200, 200) { (void)c; trigger(fighter_1, fighter_1_process, first_human, 1, 0x8C3375B0u, 0x8C3375B8u); }
PORT(8c0e2300, 200) { (void)c; trigger(fighter_1, fighter_1_process, first_human, 2, 0x8C3375B0u, 0x8C3375B8u); }
PORT(8c0e2400, 200) { (void)c; trigger(fighter_2, fighter_2_process, second_human, 1, 0x8C3375B4u, 0x8C3375BCu); }
PORT(8c0e2500, 200) { (void)c; trigger(fighter_2, fighter_2_process, second_human, 2, 0x8C3375B4u, 0x8C3375BCu); }

/* ---- in the other phases ------------------------------------------------------------------------------------------------ */

/* Any of these does the same on the selection screen, in a routine an enhancement stands at. */
static void on_selection_at(kr_ctx *c, uint32_t routine, uint32_t back) {
    spend(ROUTINE);
    port_call_at(c, routine, back);
    if (!LEAVE) process_end();
}
static void on_selection(kr_ctx *c, uint32_t routine) { on_selection_at(c, routine, c->pr); }
PORT(8c0e1680, 400000) { on_selection(c, 0x8C1548C0u); }
PORT(8c0e18e0, 400000) { on_selection(c, 0x8C1548C0u); }
PORT(8c0e1a00, 400000) { on_selection(c, 0x8C1548C0u); }
PORT(8c0e1b20, 400000) { on_selection(c, 0x8C1548C0u); }
PORT(8c0e1c00, 400000) { on_selection(c, 0x8C1548C0u); }
PORT(8c0e1e20, 400000) { on_selection_at(c, 0x8C1548C0u, 0x8C0E1E2Au); }
PORT(8c0e2080, 400000) { on_selection(c, 0x8C154B60u); }
PORT(8c0e2160, 400000) { on_selection(c, 0x8C154B60u); }
PORT(8c0e2680, 400000) { on_selection(c, 0x8C154B60u); }
PORT(8c0e2780, 400000) { on_selection(c, 0x8C154B60u); }
PORT(8c0e2860, 400000) { on_selection(c, 0x8C154B60u); }
PORT(8c0e2980, 400000) { on_selection_at(c, 0x8C154B60u, 0x8C0E298Au); }

/* The icons before a match between two players, which turn with the punches, kicks and block. */
PORT(8c0e1920, 400000) { on_selection(c, 0x8C13B620u); }
PORT(8c0e1a40, 400000) { on_selection(c, 0x8C13B6A0u); }
PORT(8c0e1c40, 400000) { on_selection(c, 0x8C13B720u); }
PORT(8c0e21a0, 400000) { on_selection(c, 0x8C13B7A0u); }
PORT(8c0e26c0, 400000) { on_selection(c, 0x8C13B820u); }
PORT(8c0e28a0, 400000) { on_selection(c, 0x8C13B8A0u); }

/* And nothing at all. */
static void press_ignored(void) { spend(ROUTINE); process_end(); }
PORT(8c0e1a80, 72) { (void)c; press_ignored(); }
PORT(8c0e1e60, 72) { (void)c; press_ignored(); }
PORT(8c0e2ca0, 72) { (void)c; press_ignored(); }
PORT(8c0e2d00, 72) { (void)c; press_ignored(); }
PORT(8c0e2da0, 72) { (void)c; press_ignored(); }
PORT(8c0e2e00, 72) { (void)c; press_ignored(); }
