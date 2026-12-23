/* What the computer's fighter can do, and how he waits for the right moment. thinking.c and answers.c choose from it.
 *
 * All of it goes over several frames. Those that say "for process_call" come back to the routine that began them;
 * the others go on somewhere else for good. Meanwhile he keeps looking whether the opponent begins something.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "drone.h"

/* ---- lists of routines ---------------------------------------------------------------------------------------- */

/* One of them, by chance. The first word says how many there are. */
void one_of(kr_ctx *c, uint32_t list) {
    spend(ROUTINE);
    AR0 = HALVED(list);
    R0 = *VIEW(uint32_t, AR0);
    AR0++;
    random_below(R0);
    AR0 = R0 + AR0;
    AR0 = *VIEW(uint32_t, AR0);
    port_go_on(c, AR0);
}
PORT(8c0b1ae0, 210000) { one_of(c, c->r[4]); }

/* The one with number R0. */
void one_by_number(kr_ctx *c, uint32_t list) {
    spend(ROUTINE);
    AR0 = HALVED(list);
    AR0 = R0 + AR0;
    AR0 = *VIEW(uint32_t, AR0);
    port_go_on(c, AR0);
}
PORT(8c0b35c0, 210000) { one_by_number(c, c->r[4]); }

/* Goro, whom only the computer plays, does something of his own instead (goro.c). */
void goro_instead(kr_ctx *c, uint32_t routine) {
    spend(ROUTINE);
    R0 = SELF->character;
    if (R0 == GORO) port_call(c, routine);
}
PORT(8c0b3bc0, 210000) { goro_instead(c, c->r[4]); }

/* ---- what he looks at ------------------------------------------------------------------------------------------- */

/* The square of how far he is from the edge of the arena. */
void from_edge(void) {
    spend(ROUTINE);
    own_from_centre();
    F1 = edge;
    F0 = F0 - F1;
    if (0.0f > F0) F0 = -F0;
}
PORT(8c0b1f80, 48) { (void)c; from_edge(); }

/* Of two numbers, the one for his side. */
static void number_of(ref first, ref second) {
    spend(ROUTINE);
    AR0 = first;
    if (AR6 != fighter_1) AR0 = second;
    R0 = *VIEW(uint32_t, AR0);
}
PORT(8c0a83a0, 24) { (void)c; number_of(c->r[4], c->r[5]); }

/* How fast the opponent comes closer. */
void opponent_closing_in(void) { spend(ROUTINE); number_of(REF(0x8C3162A8u), REF(0x8C3162A4u)); }
PORT(8c0b1b60, 48) { (void)c; opponent_closing_in(); }

/* Does the opponent move over the ground? */
void opponent_moves(void) {
    spend(ROUTINE);
    AR0 = SELF->opponent;
    const struct vector *v = &VIEW(struct object, AR0)->velocity;
    F0 = v->x * v->x;
    F1 = v->z * v->z + F0;
    set_flag(CARRY, F1 != 0.0f);
}
PORT(8c0b2020, 24) { (void)c; opponent_moves(); }

/* Is he on the way up, or not any more? */
void opponent_rises(void) {
    spend(ROUTINE);
    AR0 = SELF->opponent;
    F0 = VIEW(struct object, AR0)->velocity.y;
    set_flag(CARRY, 0.0f > F0);
}
PORT(8c0b20e0, 24) { (void)c; opponent_rises(); }
PORT(8c0b20a0, 48) { (void)c; spend(ROUTINE); opponent_rises(); FLAGS ^= CARRY; }
PORT(8c0b1fe0, 300) { (void)c; spend(ROUTINE); opponent_in_air(); FLAGS ^= CARRY; }                      /* on the ground */
PORT(8c0ae2e0, 100) { (void)c; spend(ROUTINE); opponent_height(); set_flag(CARRY, !(F0 > 2.0f)); }  /* not higher than 2 */

/* Does he duck, or strike from down there? */
void opponent_ducks(void) {
    spend(ROUTINE);
    opponent_doing();
    set_flag(CARRY, R0 == 0x2001 || R0 == 262 || R0 == 260 || R0 == 263);
}
PORT(8c0b2220, 48) { (void)c; opponent_ducks(); }
PORT(8c0b2e00, 72) {                               /* only if he is not too near */
    (void)c;
    spend(ROUTINE);
    F0 = apart;
    if (1.2f > F0) set_flag(CARRY, 0);
    else opponent_ducks();
}
PORT(8c0acb80, 48) { (void)c; spend(ROUTINE); opponent_doing(); set_flag(CARRY, R0 == 0x1006); }         /* is his blow over? */

/* The opponent's missile, if there is one: AR5, and carry. */
enum { MISSILE = 67 };                             /* its kind */
static void missile_on_list(void) {
    spend(ROUTINE);
    while (AR5) {
        const struct object *o = VIEW(struct object, AR5);
        R0 = o->kind;
        if (R0 == MISSILE) {
            set_flag(CARRY, 1);
            return;
        }
        AR5 = o->shown.previous;
        if (AR5) spend(18);
    }
    set_flag(CARRY, 0);
}
PORT(8c0b21a0, 8000) { (void)c; missile_on_list(); }
void missile_comes(void) {
    spend(ROUTINE);
    AR5 = GLOBAL(ref, 0x8C309A7Cu);
    missile_on_list();
    if (FLAGS & CARRY) return;
    AR5 = GLOBAL(ref, 0x8C309A9Cu);
    missile_on_list();
}
PORT(8c0b2140, 16000) { (void)c; missile_comes(); }

/* The square of how far away it is: R2. */
static void missile_distance(void) {
    spend(ROUTINE);
    const struct vector *it = &VIEW(struct object, AR5)->position, *me = &VIEW(struct object, AR6)->position;
    F0 = it->x;
    F1 = it->z;
    F2 = me->x - F0;
    F3 = me->z - F1;
    F2 = F2 * F2;
    F3 = F3 * F3;
    F2 = F3 + F2;
}
PORT(8c0b1e80, 24) { (void)c; missile_distance(); }

/* Is his own missile gone? Each side's has an id. */
void own_missile_gone(void) {
    spend(ROUTINE);
    process_find_id(AR6 == fighter_1 ? 70 : 69);
    set_flag(CARRY, FLAGS & ZERO);
}
PORT(8c0b2960, 2500) { (void)c; own_missile_gone(); }

/* Would the opponent's blow reach him where he is? Carry says so. There is a list for each kind of blow. */
static void test_ar5(kr_ctx *c) {
    spend(ROUTINE);
    uint32_t r5 = R5;
    port_call(c, AR5);
    if (!LEAVE) R5 = r5;
}
PORT(8c0b1f00, 100000) { test_ar5(c); }
void blow_would_land(kr_ctx *c) {
    enum { TESTS = 0x000C781A };                   /* routines, for five lists */
    spend(ROUTINE);
    ref me = AR6, my_process = AR7;
    AR6 = SELF->opponent;
    AR7 = SELF->opponent_process;
    R0 = SELF->spare[6];
    R1 = R0 >> 8 & 15;
    if (R1 > 4) R1 = 0;
    AR1 = *VIEW(uint32_t, R1 + TESTS);
    R0 &= 0xFF;
    AR5 = AR1;
    test_ar5(c);
    if (LEAVE) return;
    AR7 = my_process;
    AR6 = me;
}
PORT(8c0b22a0, 100000) { blow_would_land(c); }
PORT(8c0b3620, 100000) { spend(ROUTINE); AR0 = BLOWS_1; test_blow(c); }
PORT(8c0b3660, 100000) { spend(ROUTINE); AR0 = BLOWS_2; test_blow(c); }
PORT(8c0b36a0, 100000) { spend(ROUTINE); AR0 = BLOWS_FROM_AFAR; test_blow(c); }
PORT(8c0b36e0, 100000) { spend(ROUTINE); AR0 = BLOWS_3; test_blow(c); }
PORT(8c0b3720, 100000) { spend(ROUTINE); AR0 = BLOWS_4; test_blow(c); }

/* ---- on his feet --------------------------------------------------------------------------------------------------- */

/* R6 stays as it is in the first, and R5 in the next two. */
void stand_still(void) {
    spend(ROUTINE);
    uint32_t r6 = R6;
    fighter_stop(AR6);
    face_opponent();
    sway();
    R6 = r6;
}
PORT(8c0b0d60, 5000) { (void)c; stand_still(); }
static void walk_at(float speed) {
    spend(ROUTINE);
    uint32_t r5 = R5;
    go_towards(F0 = speed);
    walks();
    R5 = r5;
}
void walk_closer(void) { walk_at(0.06f); }
void walk_away(void) { walk_at(-0.06f); }
PORT(8c0b1be0, 5000) { (void)c; walk_closer(); }
PORT(8c0b1c60, 5000) { (void)c; walk_away(); }
static void run_ahead(void) { spend(ROUTINE); animation_runs(RUNNING); go_towards(F0 = 0.13f); }
PORT(8c0b1ba0, 5000) { (void)c; run_ahead(); }

/* ---- the next state, and then on --------------------------------------------------------------------------------------- */

/* The arcade's stack has the routine to go on with. These come back (for process_call) or are over then. */
void duck(kr_ctx *c) { spend(ROUTINE); stack_push(0x8C0B0220u); go_through(c, 0); }
PORT(8c0b01e0, 210000) { duck(c); }
PORT(8c0b0220, 100) { spend(ROUTINE); process_return(c); }
static void jump_ahead(kr_ctx *c) { spend(ROUTINE); stack_push(0x8C0B0280u); go_through(c, 3); }
PORT(8c0b0240, 210000) { jump_ahead(c); }
PORT(8c0b0280, 100) { spend(ROUTINE); process_return(c); }
void leap_over(kr_ctx *c) { spend(ROUTINE); stack_push(0x8C0B02E0u); go_through(c, 4); }
PORT(8c0b02a0, 210000) { leap_over(c); }
PORT(8c0b02e0, 100) { spend(ROUTINE); process_return(c); }
void ducked_kick(kr_ctx *c) { spend(ROUTINE); stack_push(0x8C0B01C0u); go_through(c, 6); }
PORT(8c0b0180, 210000) { ducked_kick(c); }
PORT(8c0b01c0, 100) { spend(ROUTINE); process_return(c); }

#define DONE 0x8C0B1680u
static void done(kr_ctx *c) { spend(ROUTINE); forget_seen(); next_move(c); }
PORT(8c0b1680, 210000) { done(c); }
PORT(8c0b16c0, 300000) { spend(ROUTINE); forget_seen(); move_over(c); }
void jump_at_him(kr_ctx *c) { spend(ROUTINE); stack_push(DONE); go_through(c, 3); }
PORT(8c0b1160, 210000) { jump_at_him(c); }
void get_up(kr_ctx *c) { spend(ROUTINE); stack_push(0x8C0B16C0u); go_through(c, 1); }
PORT(8c0b1240, 210000) { get_up(c); }

void uppercut_him(kr_ctx *c) {
    spend(ROUTINE);
    goro_instead(c, 0x8C0B4F00u);
    if (!LEAVE) go_into(c, 1);
}
PORT(8c0b1280, 210000) { uppercut_him(c); }
void knee_him(kr_ctx *c) { spend(ROUTINE); go_into(c, 4); }
PORT(8c0b12c0, 210000) { knee_him(c); }
void sweep_him(kr_ctx *c) { spend(ROUTINE); go_into(c, 6); }
PORT(8c0b1300, 210000) { sweep_him(c); }

/* He throws the opponent, or strikes if that can't be. */
void throw_or_punch(kr_ctx *c) {
    spend(ROUTINE);
    opponent_in_air();
    if (FLAGS & CARRY) {
        in_the_air(c);
        return;
    }
    fighter_ready();
    fighter_stop(AR6);
    port_go_on(c, 0x8C09E1A0u);
}
PORT(8c0b1560, 210000) { throw_or_punch(c); }
void throw_or_knee(kr_ctx *c) {
    spend(ROUTINE);
    opponent_in_air();
    if (FLAGS & CARRY) {
        in_the_air(c);
        return;
    }
    opponent_holds_back(c);
    if (LEAVE) return;
    if (FLAGS & CARRY) {
        knee_him(c);
        return;
    }
    fighter_ready();
    fighter_stop(AR6);
    port_go_on(c, 0x8C09CA40u);
}
PORT(8c0b15e0, 210000) { throw_or_knee(c); }
void throw_him(kr_ctx *c) {                        /* if he is still near */
    spend(ROUTINE);
    F0 = apart;
    if (F0 > 0.8f) {
        done(c);
        return;
    }
    opponent_holds_back(c);
    if (LEAVE) return;
    if (FLAGS & CARRY) near_enough(c);
    else throw_or_punch(c);
}
PORT(8c0b14e0, 210000) { throw_him(c); }

/* ---- blocking ------------------------------------------------------------------------------------------------------------- */

/* For as long as the opponent strikes, or R5 frames (for process_call). */
#define WAIT_OUT 0x8C0B1700u
void wait_out_blow(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        if (!--R5) {
            process_return(c);
            return;
        }
        spend(35);
    }
    AR0 = SELF->opponent_process;
    R0 = VIEW(struct process, AR0)->doing & 0xF00;
    if (R0) process_sleep(1, WAIT_OUT, 1);
    else process_return(c);
}
PORT(8c0b1700, 1000) { wait_out_blow(c); }

/* For as long as there is a missile's process: their ids are 64 to 79 (for process_call). */
#define WAIT_OUT_MISSILE 0x8C0B17C0u
static void wait_out_missile(kr_ctx *c) {
    spend(ROUTINE);
    SELF->step = 0;
    R1 = 240;
    R0 = 64;
    spend(ROUTINE);
    process_find_exact();
    if (FLAGS & ZERO) process_return(c);
    else process_sleep(1, WAIT_OUT_MISSILE, 1);
}
PORT(8c0b17c0, 2600) { wait_out_missile(c); }

#define BLOCKS_BLOW 0x8C0B1380u
PORT(8c0b1380, 210000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        R5 = 120;
        process_call(c, wait_out_blow, BLOCKS_BLOW, 1);
        break;
    case 1:
        process_call(c, lower_block, BLOCKS_BLOW, 2);
        break;
    default:
        done(c);
    }
}
void block_it(kr_ctx *c) {
    spend(ROUTINE);
    process_forget_callers();
    stack_push(BLOCKS_BLOW);
    go_through(c, 12);
}
PORT(8c0b1320, 210000) { block_it(c); }

#define BLOCKS_MISSILE 0x8C0B0FA0u
PORT(8c0b0fa0, 210000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        R5 = 80;
        process_call(c, wait_out_blow, BLOCKS_MISSILE, 1);
        break;
    case 1:
        process_call(c, wait_out_missile, BLOCKS_MISSILE, 2);
        break;
    case 2:
        process_call(c, lower_block, BLOCKS_MISSILE, 3);
        break;
    default:
        done(c);
    }
}
void block_missile(kr_ctx *c) {
    spend(ROUTINE);
    process_forget_callers();
    stack_push(BLOCKS_MISSILE);
    go_through(c, 12);
}
PORT(8c0b0f40, 210000) { block_missile(c); }

/* ---- every frame he may see something to answer ---------------------------------------------------------------------------------- */

/* If he does not, he goes on in the routine `on`. */
void watch(kr_ctx *c, uint32_t routine, uint32_t on) {
    spend(ROUTINE);
    if (!step_now()) {
        process_sleep(1, routine, 1);
        return;
    }
    stack_push(on);
    look_and_go_on(c);
}

/* Up to the opponent until he is nearer than R6, or R5 frames are over. All these are for process_call. */
#define WALKS_UP 0x8C0B03A0u
static void walks_up(kr_ctx *c) { watch(c, WALKS_UP, 0x8C0B0420u); }
PORT(8c0b03a0, 210000) { walks_up(c); }
PORT(8c0b0420, 210000) {
    spend(ROUTINE);
    if (!run_too_long()) {
        F0 = apart;
        if (F0 > F6) {
            walks_up(c);
            return;
        }
    }
    run_over(c);
}
void walk_up_to(kr_ctx *c) {
    spend(ROUTINE);
    F0 = apart;
    if (F6 > F0) {
        process_return(c);
        return;
    }
    walk_closer();
    walks_up(c);
}
PORT(8c0b0300, 210000) { walk_up_to(c); }

/* And back until he is farther away. */
#define WALKS_BACK 0x8C0B0520u
static void walks_back(kr_ctx *c) { watch(c, WALKS_BACK, 0x8C0B05A0u); }
PORT(8c0b0520, 210000) { walks_back(c); }
PORT(8c0b05a0, 210000) {
    spend(ROUTINE);
    if (!run_too_long()) {
        F0 = apart;
        if (F6 > F0) {
            walks_back(c);
            return;
        }
    }
    run_over(c);
}
PORT(8c0b04c0, 210000) {
    spend(ROUTINE);
    F0 = apart;
    if (F0 > F6) {
        process_return(c);
        return;
    }
    walk_away();
    walks_back(c);
}

#define BACKS_OFF 0x8C0AFB40u
static void backs_off(kr_ctx *c) { watch(c, BACKS_OFF, 0x8C0AFBC0u); }
PORT(8c0afb40, 210000) { backs_off(c); }
PORT(8c0afbc0, 210000) {
    spend(ROUTINE);
    F0 = apart;
    if (F0 > F6) run_over(c);
    else if (--R5) backs_off(c);
    else process_return(c);
}
static void back_off(kr_ctx *c) { spend(ROUTINE); walk_away(); R5 = 120; backs_off(c); }                 /* two seconds at most */
PORT(8c0afb00, 210000) { back_off(c); }

/* These three as a step of the running process. */
void run_up(kr_ctx *c, uint32_t routine, uint32_t step, float distance, uint32_t frames) {
    F6 = distance;
    R5 = frames;
    process_call(c, run_at_opponent, routine, step);
}
void walk_up(kr_ctx *c, uint32_t routine, uint32_t step, float distance, uint32_t frames) {
    F6 = distance;
    R5 = frames;
    process_call(c, walk_up_to, routine, step);
}
void go_back(kr_ctx *c, uint32_t routine, uint32_t step, float distance, uint32_t frames) {
    F6 = distance;
    R5 = frames;
    process_call(c, back_off, routine, step);
}

/* He stands and looks, for R5 frames (for process_call). */
#define LOOKS_OUT 0x8C0B0AE0u
static void looks_out(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        process_sleep(1, LOOKS_OUT, 1);
        return;
    }
    if (round_is_over(c)) return;
    stack_push(0x8C0B0B80u);
    look_and_go_on(c);
}
PORT(8c0b0ae0, 210000) { looks_out(c); }
void look_out(kr_ctx *c) {
    spend(ROUTINE);
    stand_still();
    if ((int32_t)R5 > 99) R5 = 30;
    looks_out(c);
}
PORT(8c0b0aa0, 210000) { look_out(c); }
PORT(8c0b0b80, 210000) {
    spend(ROUTINE);
    keep_facing(c);
    if (LEAVE) return;
    if (--R5) look_out(c);
    else process_return(c);
}

/* Until a missile is there, and until AR5 is near: R6 is the square of the distance (for process_call). */
#define WAITS_FOR_MISSILE 0x8C0B0BE0u
void wait_for_missile(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) stand_still();
    missile_comes();
    if (FLAGS & CARRY) process_return(c);
    else process_sleep(1, WAITS_FOR_MISSILE, 1);
}
PORT(8c0b0be0, 22000) { wait_for_missile(c); }
#define WAITS_UNTIL_NEAR 0x8C0B0CA0u
void wait_until_near(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) stand_still();
    missile_distance();
    if (F6 > F2) process_return(c);
    else process_sleep(1, WAITS_UNTIL_NEAR, 1);
}
PORT(8c0b0ca0, 6000) { wait_until_near(c); }

/* ---- until something is so ---------------------------------------------------------------------------------------------------------- */

/* AR4 points to a test, a number of frames and the routine to go on with then. */
static void take_test(void) {
    AR5 = *VIEW(uint32_t, AR4++);
    R5 = *VIEW(uint32_t, AR4++);
    AR0 = SELF->stack;
    *EDIT(uint32_t, AR0) = *VIEW(uint32_t, AR4);
    SELF->stack = ++AR0;
}
static void wait_by_test(kr_ctx *c, uint32_t routine, uint32_t carry) {
    spend(ROUTINE);
    uint32_t again = step_now();
    if (!again) take_test();
    test_ar5(c);
    if (LEAVE) return;
    if ((FLAGS & CARRY) == carry) {
        process_return(c);
        return;
    }
    if (again) spend(35);
    else stand_still();
    process_sleep(1, routine, 1);
}
static void waits_for(kr_ctx *c) { wait_by_test(c, 0x8C0AD300u, CARRY); }
static void waits_while(kr_ctx *c) { wait_by_test(c, 0x8C0AD440u, 0); }
PORT(8c0ad300, 110000) { waits_for(c); }
PORT(8c0ad440, 110000) { waits_while(c); }
void wait_for(kr_ctx *c, uint32_t list) { AR4 = HALVED(list); waits_for(c); }
void wait_while(kr_ctx *c, uint32_t list) { AR4 = HALVED(list); waits_while(c); }

/* He walks back meanwhile, and gives up after R5 frames. */
#define BACKS_OFF_UNTIL 0x8C0AFE80u
static void backs_off_until(kr_ctx *c) { watch(c, BACKS_OFF_UNTIL, 0x8C0AFF00u); }
PORT(8c0afe80, 210000) { backs_off_until(c); }
PORT(8c0aff00, 210000) {
    spend(ROUTINE);
    test_ar5(c);
    if (LEAVE) return;
    if (FLAGS & CARRY) process_return(c);
    else if (run_too_long()) run_over(c);
    else backs_off_until(c);
}
void back_off_until(kr_ctx *c, uint32_t list) {
    spend(ROUTINE);
    AR1 = HALVED(list);
    AR5 = *VIEW(uint32_t, AR1++);
    R5 = *VIEW(uint32_t, AR1++);
    AR0 = SELF->stack;
    *EDIT(uint32_t, AR0) = *VIEW(uint32_t, AR1);
    SELF->stack = ++AR0;
    walk_away();
    backs_off_until(c);
}
PORT(8c0afdc0, 210000) { back_off_until(c, c->r[4]); }

/* The opponent comes down again, or is as high or as near as R6. R5 counts the frames; carry says whether he is
 * (for process_call). */
static void too_late(kr_ctx *c) { spend(ROUTINE); set_flag(CARRY, 0); process_return(c); }
static void now(kr_ctx *c) { spend(ROUTINE); set_flag(CARRY, 1); process_return(c); }
PORT(8c0b1960, 100) { too_late(c); }
PORT(8c0b19a0, 100) { now(c); }
#define UNTIL_NEAR 0x8C0B1880u
void in_air_until_near(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        if (!--R5) {
            too_late(c);
            return;
        }
        spend(51);
    }
    opponent_in_air();
    if (!(FLAGS & CARRY)) {
        too_late(c);
        return;
    }
    F0 = apart;
    if (F6 > F0) now(c);
    else process_sleep(1, UNTIL_NEAR, 1);
}
PORT(8c0b1880, 1000) { in_air_until_near(c); }
#define UNTIL_LOW 0x8C0B19E0u
void in_air_until_low(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        if (!--R5) {
            too_late(c);
            return;
        }
        spend(65);
    }
    opponent_in_air();
    if (!(FLAGS & CARRY)) {
        too_late(c);
        return;
    }
    F0 = OBJECT(AR6)->position.y;
    AR0 = SELF->opponent;
    F1 = VIEW(struct object, AR0)->position.y - F0;
    if (0.0f > F1) F1 = -F1;
    if (F6 > F1) now(c);
    else process_sleep(1, UNTIL_LOW, 1);
}
PORT(8c0b19e0, 1000) { in_air_until_low(c); }

/* He runs through under an opponent in the air, until they are farther apart than R6 (for process_call). */
#define RUNS_THROUGH 0x8C0B1CE0u
void run_through(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        run_ahead();
        R5 = 60;
    } else {
        if (!--R5) {
            process_return(c);
            return;
        }
        F0 = apart;
        if (!(F6 > F0)) {
            process_return(c);
            return;
        }
        spend(33);
    }
    process_sleep(1, RUNS_THROUGH, 1);
}
PORT(8c0b1ce0, 6000) { run_through(c); }

/* Where the opponent will come down: how far that is from him, as a square, in R4. The place he jumped from is in R3. */
static void landing_distance(void) {
    spend(ROUTINE);
    AR0 = 0x000C78E3;
    AR1 = 0x000C78DF;
    if (AR6 != fighter_1) AR0 = 0x000C78DF;
    const struct vector *me = &VIEW(struct object, AR6)->position;
    const struct flat *place = VIEW(struct { struct flat at[2]; }, AR0)->at;
    F2 = me->x;
    F3 = me->z;
    F0 = place[1].x;
    F1 = place[1].z;
    F0 = F0 - F2;
    F1 = F1 - F3;
    F0 = F0 * F0;
    F1 = F1 * F1;
    F4 = F1 + F0;
    F0 = place[0].x;
    F1 = place[0].z;
    F0 = F0 - F2;
    F1 = F1 - F3;
    F0 = F0 * F0;
    F1 = F1 * F1;
    F3 = F1 + F0;
    F0 = 2.45f * 2.45f;
}
PORT(8c0b1da0, 24) { (void)c; landing_distance(); }

/* He goes there: runs, or walks either way (for process_call). */
#define GOES_THERE 0x8C0AFCE0u
static void goes_there(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        R5 = 48;
    } else {
        if (run_too_long()) {
            run_over(c);
            return;
        }
        landing_distance();
        if (!(F4 > 0.05f)) {
            process_return(c);
            return;
        }
        spend(37);
    }
    process_sleep(1, GOES_THERE, 1);
}
PORT(8c0afce0, 1000) { goes_there(c); }
PORT(8c0afc20, 6000) { spend(ROUTINE); walk_away(); goes_there(c); }
void run_there(kr_ctx *c) { spend(ROUTINE); run_ahead(); goes_there(c); }
void walk_there(kr_ctx *c) { spend(ROUTINE); walk_closer(); goes_there(c); }
PORT(8c0afc60, 6000) { run_there(c); }
PORT(8c0afca0, 6000) { walk_there(c); }
