/* The fighter the computer plays; the arcade calls him a drone.
 *
 * He looks at what the opponent does. When that is something new he may answer it, and otherwise he goes on with what he
 * was about to do.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

/* ---- what he remembers: a set for each side ----------------------------------------------------------------- */

struct plan { uint32_t r[4]; ref ar4, ar5; uint32_t unused; };      /* the registers of what he was about to do */
enum { PLAN_1 = 0x000C78E7, PLAN_2 = 0x000C78EE, SEEN_1 = 0x000C78F5, SEEN_2 = 0x000C78F6 };

/* AR0 for his side, and AR1 for the second. */
static ref for_side(ref first, ref second) {
    AR1 = second;
    return AR0 = AR6 == fighter_1 ? first : second;
}

static void plan_keep(void) {
    *EDIT(struct plan, for_side(PLAN_1, PLAN_2)) = (struct plan){{R4, R5, R6, R7}, AR4, AR5,
                                                                 VIEW(struct plan, AR0)->unused};
}
static void plan_take_up(void) {
    spend(ROUTINE);
    const struct plan *plan = VIEW(struct plan, for_side(PLAN_1, PLAN_2));
    R4 = plan->r[0];
    R5 = plan->r[1];
    R6 = plan->r[2];
    R7 = plan->r[3];
    AR4 = plan->ar4;
    AR5 = plan->ar5;
    AR0 = SELF->opponent_process;
    R0 = VIEW(struct process, AR0)->doing;
}

/* What he saw the opponent do. */
static void note(uint32_t doing) {
    spend(ROUTINE);
    *EDIT(uint32_t, for_side(SEEN_1, SEEN_2)) = doing;
}
PORT(8c0a8ea0, 24) { (void)c; note(R0); }
void forget_seen(void) { R0 = 0; note(0); }
PORT(8c0a8d20, 24) { (void)c; forget_seen(); }
PORT(8c0a8da0, 24) { (void)c; plan_take_up(); }

/* ---- what to do ------------------------------------------------------------------------------------------------ */

static void go_on(kr_ctx *c) {
    spend(ROUTINE);
    AR0 = SELF->otherwise;
    port_go_on(c, AR0);
}
static void note_and_go_on(kr_ctx *c) {
    spend(ROUTINE);
    note(R0);
    go_on(c);
}
static void take_up_and_go_on(kr_ctx *c) {
    spend(ROUTINE);
    plan_take_up();
    note_and_go_on(c);
}
PORT(8c0a8c80, 24) { go_on(c); }
PORT(8c0a8c40, 72) { note_and_go_on(c); }
PORT(8c0a8c00, 120) { take_up_and_go_on(c); }

/* The top of the arcade's stack is the routine to go on with. */
void look_and_go_on(kr_ctx *c) {
    spend(ROUTINE);
    F0 = AR6 == fighter_1 ? health_1 : health_2;
    if (F0 == 0.0f) {
        AR0 = stack_pop();
        port_go_on(c, AR0);
        return;
    }
    SELF->otherwise = stack_pop();
    AR0 = SELF->opponent_process;
    R0 = VIEW(struct process, AR0)->doing;
    if (!R0) {
        note_and_go_on(c);
        return;
    }
    R1 = *VIEW(uint32_t, for_side(SEEN_1, SEEN_2));
    if (R1 == R0) {
        go_on(c);
        return;
    }
    plan_keep();
    note(R0);
    R1 = R0 & 0xF000;
    if (R1 == 0x2000) port_go_on(c, 0x8C0A8F20u);
    else if (R1 == 0x1000) port_go_on(c, 0x8C0A90C0u);
    else if ((R1 = R0 & 0xF00)) port_go_on(c, 0x8C0A9040u);
    else take_up_and_go_on(c);
}
PORT(8c0a89e0, 170) { look_and_go_on(c); }

/* ---- how good he is ---------------------------------------------------------------------------------------------- */

/* Does he answer? Carry says so. The odds grow with each fight a player has won, and with the difficulty set. */
static void drone_answers(void) {
    spend(ROUTINE);
    int32_t step = GLOBAL(int32_t, 0x8C336B98u);
    int32_t odds = GLOBAL(int32_t, 0x8C3249D4u) * GLOBAL(int32_t, 0x8C336B9Cu) + GLOBAL(int32_t, 0x8C336B94u);
    if (GLOBAL(uint32_t, 0x8C3377C0u))
        odds += (AR7 == fighter_1_process ? GLOBAL(int32_t, 0x8C3377C4u) : GLOBAL(int32_t, 0x8C3377C8u)) * step;
    odds += GLOBAL(int32_t, 0x8C324734u) * step;
    odds += GLOBAL(int32_t, 0x8C316204u) * GLOBAL(int32_t, 0x8C336BA0u);
    random_chance((uint32_t)(odds > 975 ? 975 : odds));
}
PORT(8c0b2460, 72) { (void)c; drone_answers(); }

/* Does the computer, as the opponent, see through a player? */
void drone_sees_through(void) {
    spend(ROUTINE);
    opponent_doing();
    if (R0 != 0x1003 && is_human(AR6) && !is_human(AR0 = SELF->opponent)) {
        F0 = AR6 == fighter_1 ? health_2 : health_1;
        if (F0 != 0.0f) {
            drone_answers();
            return;
        }
    }
    set_flag(CARRY, 0);
}
PORT(8c09df40, 200) { (void)c; drone_sees_through(); }

/* ---- he runs at the opponent ---------------------------------------------------------------------------------------- */

/* Until he is nearer than R6, or R5 frames are over. R4 counts the frames until his next step sounds. All the while he
 * may see something to answer; otherwise he goes on in the routine that is on top of the arcade's stack. */
enum { RUNNING = 0x0014D12C, STARTS_TO_RUN = 0x0014D14A };              /* the animations */
#define START    0x8C0B0780u
#define START_ON 0x8C0B0800u
#define RUN      0x8C0B0920u
#define RUN_ON   0x8C0B0A00u

static void run_over(kr_ctx *c) { spend(ROUTINE); fighter_stop(AR6); process_return(c); }
PORT(8c0b0480, 100) { run_over(c); }

static int run_too_long(void) {
    spend(ROUTINE);
    int so = (int32_t)R5 < 0 || (int32_t)R5 > 240;
    R5 = so ? 0 : R5 - 1;
    set_flag(ZERO, so);
    return so;
}
PORT(8c0b0600, 24) { (void)c; run_too_long(); }

static void run_sounds(kr_ctx *c) {
    spend(ROUTINE);
    if (--R4) return;
    play_from_list(c, SOUNDS_1, 24);
    if (!LEAVE) R4 = 13;
}
PORT(8c0b0a40, 100100) { run_sounds(c); }

/* He keeps turned to the opponent. If he looks the other way, he turns round first. */
static void turn_round(kr_ctx *c) { stack_push(0x8C1029A0u); go_through(c, 5); }
void keep_facing(kr_ctx *c) {
    spend(ROUTINE);
    uint32_t r6 = R6;
    turn_to_opponent();
    int looks = looks_at_opponent();
    R6 = r6;
    if (!looks) port_hold(c, turn_round);
}
PORT(8c0e6f60, 15000) { keep_facing(c); }

static void run(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        process_sleep(1, RUN, 1);
        return;
    }
    if (run_too_long()) {
        run_over(c);
        return;
    }
    uint32_t r5 = R5;
    keep_facing(c);
    if (LEAVE) return;
    run_sounds(c);
    if (LEAVE) return;
    R5 = r5;
    stack_push(RUN_ON);
    look_and_go_on(c);
}
PORT(8c0b0920, 102000) { run(c); }
PORT(8c0b0a00, 120) {
    spend(ROUTINE);
    F0 = apart;
    if (F0 > F6) run(c);
    else run_over(c);
}

static void start_to_run(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        process_sleep(1, START, 1);
        return;
    }
    stack_push(START_ON);
    look_and_go_on(c);
}
PORT(8c0b0780, 200) { start_to_run(c); }
PORT(8c0b0800, 110000) {
    spend(ROUTINE);
    uint32_t r5 = R5;
    run_sounds(c);
    if (LEAVE) return;
    R5 = r5;
    F0 = apart;
    if (F6 > F0) {
        process_return(c);
        return;
    }
    frame_play(c);
    if (LEAVE) return;
    R5 = r5;
    if (!(FLAGS & CARRY)) {
        start_to_run(c);
        return;
    }
    animation_runs(RUNNING);
    R5 = r5;
    R0 = 11;
    OBJECT(AR6)->frame = 11;
    run(c);
}

static void run_at_opponent(kr_ctx *c) {
    spend(ROUTINE);
    F0 = apart;
    if (F6 > F0) {
        process_return(c);
        return;
    }
    uint32_t r5 = R5;
    go_towards(F0 = 0.13f);
    R5 = r5;
    AR1 = RUNNING;
    AR0 = OBJECT(AR6)->animation;
    if (AR0 == RUNNING) {
        run(c);
        return;
    }
    R4 = 13;
    animation_waits(STARTS_TO_RUN);
    R5 = r5;
    start_to_run(c);
}
PORT(8c0b0660, 400) { run_at_opponent(c); }

/* ---- what he does when a move is over ---------------------------------------------------------------------------------- */

/* Is the opponent doing one of these? */
int one_of_these(uint32_t doing) {
    spend(ROUTINE);
    int so = doing == 0x2001 || doing == 0x2002 || doing == 0x2010 || doing == 262 || doing == 263;
    set_flag(CARRY, so);
    return so;
}
PORT(8c136740, 24) { (void)c; one_of_these(R0); }
static int opponent_does_one(void) {
    spend(ROUTINE);
    AR0 = SELF->opponent_process;
    R0 = VIEW(struct process, AR0)->doing;
    return one_of_these(R0);
}
PORT(8c1366a0, 48) { (void)c; opponent_does_one(); }

/* Near enough, he does something: which depends on the opponent. */
static void in_the_air(kr_ctx *c) { spend(ROUTINE); go_into(c, 5); }
static void then_12(kr_ctx *c) {
    spend(ROUTINE);
    opponent_in_air();
    if (FLAGS & CARRY) in_the_air(c);
    else go_into(c, 12);
}
static void near_enough(kr_ctx *c) {
    spend(ROUTINE);
    opponent_in_air();
    if (FLAGS & CARRY) in_the_air(c);
    else if (opponent_does_one()) then_12(c);
    else go_into(c, 9);
}
PORT(8c0b12e0, 1000) { in_the_air(c); }
PORT(8c0b0ee0, 1100) { then_12(c); }
PORT(8c0b0e60, 1200) { near_enough(c); }

#define CLOSE_IN 0x8C0AF460u
static void close_in(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        near_enough(c);
        return;
    }
    process_forget_callers();
    F6 = 0.7f;
    R5 = 30;
    process_call(c, run_at_opponent, CLOSE_IN, 1);
}
PORT(8c0af460, 110000) { close_in(c); }
static void close_in_instead(kr_ctx *c) { spend(ROUTINE); close_in(c); }
PORT(8c0b35a0, 110000) { close_in_instead(c); }

/* A move for each character, if the list has one for him. */
static void move_from_list(kr_ctx *c, uint32_t list) {
    spend(ROUTINE);
    AR0 = HALVED(list);
    R0 = SELF->character;
    if (R0 <= 23) {
        AR0 = R0 + AR0;
        R4 = *VIEW(uint32_t, AR0);
        if (R4) {
            do_move(c);
            return;
        }
    }
    close_in_instead(c);
}
PORT(8c0b2540, 110000) { move_from_list(c, c->r[4]); }
static void move_a(kr_ctx *c) { spend(ROUTINE); move_from_list(c, 0x8C31DE00u); }
static void move_b(kr_ctx *c) { spend(ROUTINE); move_from_list(c, 0x8C31DFE0u); }
static void move_a_or_b(kr_ctx *c) {
    spend(ROUTINE);
    R0 = SELF->character;
    if (R0 == 5 || R0 == 6) move_a(c);
    else move_b(c);
}
PORT(8c0b0e40, 110000) { move_a(c); }
PORT(8c0b1220, 110000) { move_b(c); }
PORT(8c0b0de0, 110000) { move_a_or_b(c); }

/* A player can only do something else again. The computer goes on at once when it has landed two blows or more. */
static void free_again(void) {
    spend(ROUTINE);
    R0 = OBJECT(AR6)->state;
    if (R0 & 0x200) state_clear(1);
}
PORT(8c103820, 48) { (void)c; free_again(); }
static void drone_after_move(kr_ctx *c) {
    spend(ROUTINE);
    free_again();
    R0 = OBJECT(AR6)->state;
    if (!(R0 & 0x200)) return;
    AR0 = SELF->opponent_process;
    R0 = VIEW(struct process, AR0)->blows;
    if ((int32_t)R0 <= 1) return;
    if (random_chance(R0 = 500)) move_a_or_b(c);
    else move_a(c);
}
PORT(8c103880, 110000) { drone_after_move(c); }
void after_move(kr_ctx *c) {
    spend(ROUTINE);
    if (is_human(AR6)) free_again();
    else drone_after_move(c);
}
PORT(8c1037c0, 110000) { after_move(c); }

/* ---- he thinks of something --------------------------------------------------------------------------------------------- */

#define THINKS 0x8C0A84A0u
void drone_begins(kr_ctx *c) {
    spend(ROUTINE);
    process_forget_callers();
    fighter_stand(AR6);
    if (round_is_over(c)) return;
    stack_push(THINKS);
    look_and_go_on(c);
}
PORT(8c0a8420, 200000) { drone_begins(c); }
