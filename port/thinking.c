/* What the computer's fighter does when the opponent gives him nothing to answer.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "drone.h"

/* ---- up to the opponent, and then a blow ------------------------------------------------------------------------ */

/* Whatever he was about to do is forgotten. He runs until he is near enough, for half a second at most, and then... */
static void run_and(kr_ctx *c, uint32_t routine, float distance, void (*then)(kr_ctx *c)) {
    spend(ROUTINE);
    if (step_now()) {
        then(c);
        return;
    }
    process_forget_callers();
    run_up(c, routine, 1, distance, 30);
}
void run_and_knee(kr_ctx *c) { run_and(c, 0x8C0AEA40u, 1.2f, knee_him); }
void run_and_punch(kr_ctx *c) { run_and(c, 0x8C0AEB40u, 1.2f, in_the_air); }
void run_and_throw_or_knee(kr_ctx *c) { run_and(c, 0x8C0AEF40u, 0.7f, throw_or_knee); }
void run_and_throw(kr_ctx *c) { run_and(c, 0x8C0AF040u, 0.7f, throw_him); }
void run_and_strike(kr_ctx *c) { run_and(c, 0x8C0AF560u, 0.7f, then_12); }
static void run_and_jump(kr_ctx *c) { run_and(c, 0x8C0AF140u, 2.0f, jump_at_him); }
static void run_and_throw_early(kr_ctx *c) { run_and(c, 0x8C0AF9C0u, 0.8f, throw_him); }
PORT(8c0aea40, 210000) { run_and_knee(c); }
PORT(8c0aeb40, 210000) { run_and_punch(c); }
PORT(8c0aef40, 210000) { run_and_throw_or_knee(c); }
PORT(8c0af040, 210000) { run_and_throw(c); }
PORT(8c0af560, 210000) { run_and_strike(c); }
PORT(8c0af140, 210000) { run_and_jump(c); }
PORT(8c0af9c0, 210000) { run_and_throw_early(c); }
static void weapon_blow_far(kr_ctx *c) { port_go_on(c, 0x8C13ED60u); }
static void weapon_blow_near(kr_ctx *c) { port_go_on(c, 0x8C13ED20u); }
PORT(8c0ad620, 210000) { run_and(c, 0x8C0AD620u, 2.1f, weapon_blow_far); }
PORT(8c0ad720, 210000) { run_and(c, 0x8C0AD720u, 1.4f, weapon_blow_near); }
void run_and_think(kr_ctx *c) { run_and(c, 0x8C0AE0C0u, 2.0f, drone_begins); }
PORT(8c0ae0c0, 210000) { run_and_think(c); }

/* He runs as if he were blocking, for whoever looks at what he does. */
#define RUNS_BLOCKING 0x8C0AEE20u
void run_blocking(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        near_enough(c);
        return;
    }
    process_forget_callers();
    doing(0x2005);
    run_up(c, RUNS_BLOCKING, 1, 0.7f, 30);
}
PORT(8c0aee20, 210000) { run_blocking(c); }

PORT(8c0af240, 210000) {
    spend(ROUTINE);
    if (step_now()) {
        jump_at_him(c);
        return;
    }
    process_forget_callers();
    walk_up(c, 0x8C0AF240u, 1, 2.0f, 30);
}
PORT(8c0af340, 210000) {                           /* his special move, from any distance between 1.5 and 3.5 */
    spend(ROUTINE);
    if (step_now()) {
        move_b(c);
        return;
    }
    process_forget_callers();
    F0 = random_float(2.0f) + 1.5f;
    run_up(c, 0x8C0AF340u, 1, F0, 30);
}

/* He runs, ducks and strikes from down there. */
#define RUNS_AND_DUCKS 0x8C0AECA0u
void run_and_uppercut(kr_ctx *c) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        process_forget_callers();
        run_up(c, RUNS_AND_DUCKS, 1, 0.8f, 30);
        break;
    case 1:
        process_call(c, duck, RUNS_AND_DUCKS, 2);
        break;
    default:
        uppercut_him(c);
    }
}
PORT(8c0aeca0, 210000) { run_and_uppercut(c); }
void jump_and_uppercut(kr_ctx *c) {                /* after a jump on the spot */
    spend(ROUTINE);
    process_forget_callers();
    stack_push(RUNS_AND_DUCKS);
    go_through(c, 2);
}
PORT(8c0aec40, 210000) { jump_and_uppercut(c); }

/* One of five: how near he goes, and what he does there. */
#define RUNS_BY_CHANCE 0x8C0AF880u
static void what_he_chose(kr_ctx *c) { spend(ROUTINE); port_go_on(c, AR5); }
PORT(8c0afac0, 210000) { what_he_chose(c); }
static void run_by_chance(kr_ctx *c) {
    enum { CHOICES = 0x000C7776 };                 /* two words for each */
    spend(ROUTINE);
    if (step_now()) {
        what_he_chose(c);
        return;
    }
    process_forget_callers();
    random_below(5);
    R0 = R0 + R0;
    AR1 = R0 + CHOICES;
    R6 = *VIEW(uint32_t, AR1);
    AR5 = *VIEW(uint32_t, AR1 + 1);
    R5 = 30;
    process_call(c, run_at_opponent, RUNS_BY_CHANCE, 1);
}
PORT(8c0af880, 210000) { run_by_chance(c); }

/* ---- an opponent in the air --------------------------------------------------------------------------------------------- */

/* He ducks under him, and strikes when he comes near. */
#define FROM_BELOW 0x8C0AF660u
PORT(8c0af660, 210000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        process_forget_callers();
        walk_up(c, FROM_BELOW, 1, 2.0f, 30);
        break;
    case 1:
        process_call(c, duck, FROM_BELOW, 2);
        break;
    case 2:
        F6 = 0.7f;
        R5 = 30;
        process_call(c, in_air_until_near, FROM_BELOW, 3);
        break;
    default:
        if (FLAGS & CARRY) uppercut_him(c);
        else get_up(c);
    }
}
#define WHERE_HE_LANDS 0x8C0AE800u
void duck_where_he_lands(kr_ctx *c) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        process_forget_callers();
        doing(448);
        process_call(c, duck, WHERE_HE_LANDS, 1);
        break;
    case 1:
        F6 = 1.0f;
        R5 = 30;
        process_call(c, in_air_until_near, WHERE_HE_LANDS, 2);
        break;
    case 2:
        F6 = 1.6f;
        R5 = 30;
        process_call(c, in_air_until_low, WHERE_HE_LANDS, 3);
        break;
    default:
        if (FLAGS & CARRY) {
            stack_push(0x8C0B1280u);
            look_and_go_on(c);
        } else {
            get_up(c);
        }
    }
}
PORT(8c0ae800, 210000) { duck_where_he_lands(c); }

static void until_on_ground(kr_ctx *c) { wait_for(c, 0x8C31DCE8u); }
PORT(8c0ae000, 310000) {
    spend(ROUTINE);
    if (!step_now()) {
        process_forget_callers();
        process_sleep(1, 0x8C0AE000u, 1);
        return;
    }
    port_hold(c, until_on_ground);
    if (!LEAVE) drone_begins(c);
}
PORT(8c0ae1c0, 210000) { spend(ROUTINE); process_forget_callers(); wait_for(c, 0x8C31DCF4u); }
void jump_over(kr_ctx *c) { spend(ROUTINE); process_forget_callers(); stack_push(0x8C0B1680u); go_through(c, 3); }
PORT(8c0ade00, 210000) { jump_over(c); }

/* The special moves that hit somebody in the air, or his others. The lists have one for each character. */
static void air_move(kr_ctx *c) { spend(ROUTINE); move_from_list(c, 0x8C31DD78u); }
PORT(8c0ae7e0, 210000) { air_move(c); }
PORT(8c0ae440, 210000) { spend(ROUTINE); process_forget_callers(); move_from_list(c, 0x8C31DD18u); }
PORT(8c0b11a0, 210000) { spend(ROUTINE); move_from_list(c, 0x8C31DE60u); }
PORT(8c0b11c0, 210000) { spend(ROUTINE); move_from_list(c, 0x8C31DEC0u); }
PORT(8c0b11e0, 210000) { spend(ROUTINE); move_from_list(c, 0x8C31DF20u); }
void move_c(kr_ctx *c) { spend(ROUTINE); move_from_list(c, 0x8C31DF80u); }
PORT(8c0b1200, 210000) { move_c(c); }

/* With his back to the edge he can't walk away. */
enum { AT_EDGE = 20 };
PORT(8c0ae200, 210000) {
    spend(ROUTINE);
    process_forget_callers();
    from_edge();
    if ((float)AT_EDGE > F0) air_move(c);
    else back_off_until(c, 0x8C31DD00u);
}
static void until_low(kr_ctx *c) { back_off_until(c, 0x8C31DD0Cu); }
PORT(8c0ae280, 310000) {
    spend(ROUTINE);
    opponent_in_air();
    if (!(FLAGS & CARRY)) {
        drone_begins(c);
        return;
    }
    port_hold(c, until_low);
    if (!LEAVE) move_b(c);
}
PORT(8c0ae340, 210000) {
    spend(ROUTINE);
    if (!step_now()) {
        process_forget_callers();
        from_edge();
        if ((float)AT_EDGE > F0) {
            air_move(c);
            return;
        }
        walk_away();
    } else {
        opponent_in_air();
        if (!(FLAGS & CARRY)) {
            drone_begins(c);
            return;
        }
        spend(29);
    }
    process_sleep(1, 0x8C0AE340u, 1);
}
PORT(8c0ae480, 210000) {                           /* through under him, and from behind */
    spend(ROUTINE);
    if (step_now()) {
        move_b(c);
        return;
    }
    process_forget_callers();
    F6 = 2.0f;
    process_call(c, run_through, 0x8C0AE480u, 1);
}
PORT(8c0ae580, 210000) {
    spend(ROUTINE);
    if (!step_now()) {
        process_forget_callers();
        F6 = 3.0f;
        process_call(c, run_through, 0x8C0AE580u, 1);
        return;
    }
    if (looks_at_opponent()) {
        drone_begins(c);
    } else {
        stack_push(DRONE_BEGINS);
        go_through(c, 5);
    }
}
void leap_or_air_move(kr_ctx *c) {                 /* a leap over the opponent, if there is room */
    spend(ROUTINE);
    if (step_now()) {
        drone_begins(c);
        return;
    }
    process_forget_callers();
    from_edge();
    if ((float)AT_EDGE > F0) {
        air_move(c);
        return;
    }
    forget_seen();
    process_call(c, leap_over, 0x8C0AE6C0u, 1);
}
PORT(8c0ae6c0, 210000) { leap_or_air_move(c); }

/* ---- he waits ------------------------------------------------------------------------------------------------------------------- */

PORT(8c0ad820, 210000) {                           /* until the opponent lets go of his block */
    spend(ROUTINE);
    if (!step_now()) {
        process_forget_callers();
        fighter_stop(AR6);
        sway();
        R5 = 60;
    } else {
        if (!--R5) {
            throw_or_punch(c);
            return;
        }
        opponent_guards();
        if (!(FLAGS & CARRY)) {
            throw_or_punch(c);
            return;
        }
        spend(40);
    }
    process_sleep(1, 0x8C0AD820u, 1);
}

/* Back and forth in front of him, for a few frames each. */
#define PACES 0x8C0ADCA0u
static void turns_away(kr_ctx *c) { spend(ROUTINE); process_forget_callers(); next_move(c); }
PORT(8c0addc0, 210000) { turns_away(c); }
static void paces(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        process_sleep(1, PACES, 1);
        return;
    }
    uint32_t r5 = R5;
    int looks = looks_at_opponent();
    R5 = r5;
    if (!looks) {
        turns_away(c);
        return;
    }
    stack_push(0x8C0ADD80u);
    look_and_go_on(c);
}
PORT(8c0adca0, 210000) { paces(c); }
PORT(8c0add80, 210000) {
    spend(ROUTINE);
    if (--R5) paces(c);
    else process_return(c);
}
static void pace(kr_ctx *c) {
    spend(2 * ROUTINE);
    R0 = random_below(20) + 1 + 8;
    R5 = R0;
    paces(c);
}
PORT(8c0adc40, 210000) { pace(c); }
#define FEINTS 0x8C0ADA40u
static void feints(kr_ctx *c) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step == 2) random_chance(500);
    if (step > 3 || (step == 2 && FLAGS & CARRY)) {
        next_move(c);
        return;
    }
    if (step & 1) walk_away();
    else walk_closer();
    process_call(c, pace, FEINTS, step + 1);
}
PORT(8c0ada40, 210000) { feints(c); }
PORT(8c0ad920, 210000) {
    spend(ROUTINE);
    if (!step_now()) {
        process_forget_callers();
        F0 = apart;
        if (!(2.0f > F0)) {
            run_up(c, 0x8C0AD920u, 1, 2.0f, 30);
            return;
        }
    }
    feints(c);
}

/* ---- a weapon -------------------------------------------------------------------------------------------------------------------------- */

/* He throws the one in his hand. */
static void throw_weapon(kr_ctx *c) { spend(ROUTINE); R4 = 0x10029; do_move(c); }
PORT(8c0b28e0, 210000) { throw_weapon(c); }
static void throws_weapon(kr_ctx *c) { spend(ROUTINE); throw_weapon(c); }
PORT(8c0b28c0, 210000) { throws_weapon(c); }
static void often_throws_weapon(kr_ctx *c) { spend(ROUTINE); if (random_chance(600)) throws_weapon(c); }
PORT(8c0b2740, 210000) { often_throws_weapon(c); }
static void may_throw_weapon(kr_ctx *c) {          /* not before four seconds, and rather after ten */
    spend(ROUTINE);
    R0 = frames_since(14);
    int32_t frames = (int32_t)R0;
    if (frames <= 239) return;
    F1 = apart;
    if (2.0f > F1) return;
    if (frames > 600) often_throws_weapon(c);
    else if (random_chance(200)) throws_weapon(c);
}
PORT(8c0b26a0, 210000) { may_throw_weapon(c); }

/* He ducks for one that lies at his feet. */
#define TAKES_IT 0x8C0B2860u
PORT(8c0b2860, 410000) {
    spend(ROUTINE);
    find_weapon();
    if (!(FLAGS & CARRY)) {
        get_up(c);
        return;
    }
    take_weapon(c);
    if (!LEAVE) throw_weapon(c);
}
static void weapon_at_his_feet(kr_ctx *c) {
    spend(ROUTINE);
    find_weapon();
    if (!(FLAGS & CARRY)) return;
    decided = 1;
    stack_push(TAKES_IT);
    go_through(c, 0);
}
PORT(8c0b27e0, 210000) { weapon_at_his_feet(c); }
static void rocks(kr_ctx *c) {                     /* two arenas have something to throw */
    spend(ROUTINE);
    R0 = the_arena;
    if (R0 == 0 || R0 == 1) weapon_at_his_feet(c);
}
PORT(8c0b27a0, 210000) { rocks(c); }
static void think_of_weapon(kr_ctx *c) {
    spend(ROUTINE);
    R0 = difficulty;
    if (R0 == 1) return;
    R0 = SELF->weapon;
    if (R0) {
        may_throw_weapon(c);
        return;
    }
    R2 = OBJECT(AR6)->state;
    if (!(R2 & 2)) {
        R0 = frames_passed - fight_began;
        if ((int32_t)R0 > 479 && random_chance(100)) {
            throws_weapon(c);
            return;
        }
    }
    rocks(c);
}
PORT(8c0b25c0, 210000) { think_of_weapon(c); }

/* ---- more thoughts ----------------------------------------------------------------------------------------------------------------------- */

/* The end of a match: he waits for the opponent to stand there dizzy. */
#define WAITS_TO_FINISH 0x8C0B2E60u
void may_finish_him(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        may_finish();
        if (!(FLAGS & CARRY)) return;
        decided = 1;
        stand_still();
        R5 = 120;
    } else {
        if (!--R5) {
            run_and_throw_or_knee(c);
            return;
        }
        spend(42);
    }
    opponent_doing();
    if (R0 == 0x1009) finish_him(c);
    else process_sleep(1, WAITS_TO_FINISH, 1);
}
PORT(8c0b2e60, 210000) { may_finish_him(c); }

/* His own missile is on its way: he waits for what becomes of it. */
void after_missile(kr_ctx *c) { spend(ROUTINE); wait_for(c, 0x8C31DCDCu); }
PORT(8c0ad2c0, 110000) { after_missile(c); }
static void behind_missile(kr_ctx *c) {
    spend(ROUTINE);
    own_missile_gone();
    if (!(FLAGS & CARRY)) after_missile(c);
}
PORT(8c0b2920, 110000) { behind_missile(c); }

/* The opponent ducks. */
#define RUNS_AT_DUCKED 0x8C0B2CA0u
static void run_at_ducked(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        throw_or_punch(c);
        return;
    }
    doing(0x2011);
    run_up(c, RUNS_AT_DUCKED, 1, 0.9f, 30);
}
PORT(8c0b2ca0, 210000) { run_at_ducked(c); }
static void at_ducked(kr_ctx *c) { spend(ROUTINE); run_at_ducked(c); }
PORT(8c0b2be0, 210000) { at_ducked(c); }
void pause_and_run(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        run_at_ducked(c);
        return;
    }
    fighter_stop(AR6);
    doing(0x2011);
    process_sleep(6, 0x8C0B2C00u, 1);
}
PORT(8c0b2c00, 210000) { pause_and_run(c); }
static void throw_by_chance(kr_ctx *c) {
    spend(ROUTINE);
    if (random_chance(500)) throw_or_knee(c);
    else throw_or_punch(c);
}
PORT(8c0b2da0, 210000) { throw_by_chance(c); }
#define RUNS_TWICE 0x8C0B2A60u
static void run_twice(kr_ctx *c) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        run_up(c, RUNS_TWICE, 1, 1.0f, 30);
        break;
    case 1:
        opponent_holds_back(c);
        if (LEAVE) return;
        if (FLAGS & CARRY) run_up(c, RUNS_TWICE, 2, 0.8f, 30);
        else throw_by_chance(c);
        break;
    default:
        then_12(c);
    }
}
PORT(8c0b2a60, 210000) { run_twice(c); }
static void until_ducked(kr_ctx *c) { back_off_until(c, 0x8C31E040u); }
static void think_of_ducked(kr_ctx *c) {
    spend(ROUTINE);
    opponent_ducks();
    if (!(FLAGS & CARRY)) return;
    float far = F0 = apart;
    if (far > 3.0f) return;
    decided = 1;
    if (far > 2.0f) {
        run_twice(c);
        return;
    }
    if (!(far > 1.5f)) {
        port_hold(c, until_ducked);
        if (LEAVE) return;
    }
    at_ducked(c);
}
PORT(8c0b29c0, 310000) { think_of_ducked(c); }

/* When the odds are against an answer, he may give the player an opening: he only stands there, or jumps. */
static void stands_there(kr_ctx *c, uint32_t routine, uint32_t frames) {
    spend(ROUTINE);
    if (step_now()) {
        drone_begins(c);
        return;
    }
    R5 = frames;
    process_call(c, look_out, routine, 1);
}
PORT(8c0b3020, 210000) { stands_there(c, 0x8C0B3020u, 180); }
PORT(8c0b3120, 210000) { stands_there(c, 0x8C0B3120u, 120); }
PORT(8c0b3220, 210000) { stands_there(c, 0x8C0B3220u, 120); }
PORT(8c0b30e0, 210000) { spend(ROUTINE); stack_push(0x8C0B3120u); go_through(c, 3); }
PORT(8c0b31e0, 210000) { spend(ROUTINE); stack_push(0x8C0B3220u); go_through(c, 2); }
#define COMES_AND_STANDS 0x8C0B32E0u
PORT(8c0b32e0, 210000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        walk_up(c, COMES_AND_STANDS, 1, 0.8f, 30);
        break;
    case 1:
        R5 = 180;
        process_call(c, look_out, COMES_AND_STANDS, 2);
        break;
    default:
        drone_begins(c);
    }
}
#define RUNS_AND_STANDS 0x8C0B3440u
PORT(8c0b3440, 210000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        run_up(c, RUNS_AND_STANDS, 1, 0.9f, 30);
        break;
    case 1:
        R5 = 180;
        process_call(c, look_out, RUNS_AND_STANDS, 2);
        break;
    default:
        drone_begins(c);
    }
}
static void give_an_opening(kr_ctx *c) {
    spend(ROUTINE);
    if (GLOBAL(uint32_t, 0x8C3377BCu) || GLOBAL(uint32_t, 0x8C316204u) == 5) return;
    if (GLOBAL(uint32_t, 0x8C3377C0u) && !first_human && !second_human) return;
    drone_answers();
    if (FLAGS & CARRY) return;
    if ((int32_t)R0 <= 1) R0 = 600;
    if (!random_chance(R0)) return;
    decided = 1;
    one_of(c, 0x8C31E04Cu);
}
PORT(8c0b2f60, 210000) { give_an_opening(c); }

/* ---- the choice -------------------------------------------------------------------------------------------------------------------------- */

/* While nothing can hurt the opponent he keeps out of his way: he stands, leaps over him or comes nearer. */
#define KEEPS_AWAY 0x8C0B0040u
static void keeps_away(kr_ctx *c) { watch(c, KEEPS_AWAY, 0x8C0B00C0u); }
PORT(8c0b0040, 210000) { keeps_away(c); }
PORT(8c0b00c0, 210000) {
    spend(ROUTINE);
    if (round_is_over(c)) return;
    opponent_safe();
    if (FLAGS & CARRY) keeps_away(c);
    else process_return(c);
}
static void run_instead(kr_ctx *c) {               /* and does not come back to where he was */
    spend(ROUTINE);
    AR0 = SELF->stack - 1;
    AR1 = *VIEW(uint32_t, AR0);
    SELF->stack = AR0;
    run_by_chance(c);
}
PORT(8c0b0120, 210000) { run_instead(c); }
static void keep_away(kr_ctx *c) {
    spend(ROUTINE);
    opponent_safe();
    if (!(FLAGS & CARRY)) {
        process_return(c);
        return;
    }
    F0 = apart;
    if (F0 > 3.0f) {
        run_instead(c);
        return;
    }
    if (random_chance(650)) {
        leap_over(c);
        return;
    }
    stand_still();
    keeps_away(c);
}
PORT(8c0aff80, 210000) { keep_away(c); }

/* What to do by the distance. With a weapon he first tries something from another list. */
static void with_weapon(kr_ctx *c, uint32_t list) {
    spend(ROUTINE);
    R0 = SELF->weapon;
    if (R0) one_of(c, list);
}
static void weapon_nearer(kr_ctx *c) { with_weapon(c, 0x8C31D968u); }
static void weapon_near(kr_ctx *c) { spend(ROUTINE); weapon_nearer(c); }
static void weapon_far(kr_ctx *c) { with_weapon(c, 0x8C31D98Cu); }
PORT(8c0a8920, 210000) { weapon_nearer(c); }
PORT(8c0a8900, 210000) { weapon_near(c); }
PORT(8c0a8980, 210000) { weapon_far(c); }
static void at_a_distance(kr_ctx *c) {             /* two steps to three */
    spend(ROUTINE);
    port_hold(c, weapon_nearer);
    if (!LEAVE) one_of(c, 0x8C31D8F0u);
}
static void not_far(kr_ctx *c) {                   /* one to two */
    spend(ROUTINE);
    port_hold(c, weapon_near);
    if (!LEAVE) one_of(c, 0x8C31D914u);
}
static void he_blocks_or_ducks(kr_ctx *c) { spend(ROUTINE); one_of(c, 0x8C31D958u); }
static void close_and_hard(kr_ctx *c) {
    spend(ROUTINE);
    if (opponent_does_one()) he_blocks_or_ducks(c);
    else one_of(c, 0x8C31D944u);
}
static void close(kr_ctx *c) {
    spend(ROUTINE);
    R0 = difficulty;
    if ((int32_t)R0 > 3) close_and_hard(c);
    else one_of(c, 0x8C31D92Cu);
}
PORT(8c0a8780, 410000) { at_a_distance(c); }
PORT(8c0a87c0, 410000) { not_far(c); }
PORT(8c0a8800, 210000) { close(c); }
PORT(8c0a8860, 210000) { close_and_hard(c); }
PORT(8c0a88e0, 210000) { he_blocks_or_ducks(c); }

/* Each thought may already lead somewhere. Then he has decided, or his turn is over. */
#define THINKS 0x8C0A84A0u
static int thought(kr_ctx *c, void (*of)(kr_ctx *c)) {
    decided = 0;
    port_hold(c, of);
    return LEAVE || decided;
}
void thinks(kr_ctx *c) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        doing(0);
        goro_instead(c, GORO_THINKS);
        if (LEAVE || thought(c, may_finish_him) || thought(c, think_of_weapon) || thought(c, give_an_opening)) return;
        port_hold(c, behind_missile);
        if (LEAVE || thought(c, think_of_ducked)) return;
        process_call(c, keep_away, THINKS, 1);
        return;
    case 1:
        R0 = difficulty;
        if ((int32_t)R0 > 2) break;
        if (random_chance(500)) {                  /* when it is easy, he often waits a second or more */
            spend(ROUTINE);
            R0 = random_below(180) + 1 + 60;
            R5 = R0;
            process_call(c, look_out, THINKS, 2);
            return;
        }
    }
    float far = F0 = apart;
    if (1.0f > far) {
        close(c);
    } else if (2.0f > far) {
        not_far(c);
    } else if (3.0f > far) {
        at_a_distance(c);
    } else {
        port_hold(c, weapon_far);
        if (!LEAVE) one_of(c, 0x8C31D8D0u);
    }
}
PORT(8c0a84a0, 610000) { thinks(c); }
