/* How the computer's fighter answers what the opponent begins.
 *
 * look_and_go_on (drone.c) sees something new and picks an answer by its number, from one of six lists: the opponent's
 * stance (0x2000 and up), something he has to get over (0x1000 and up), a blow (0x100), a special move that strikes
 * (0x200), a missile (0x300), a blow with a weapon (0x400) or one from the air (0x600). Most answers choose again by how
 * far apart the two are, in steps.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "drone.h"

/* ---- does he see it in time? ------------------------------------------------------------------------------------- */

static void goes_on(kr_ctx *c) { spend(ROUTINE); take_up_and_go_on(c); }
PORT(8c0b2520, 210000) { goes_on(c); }

/* By the difficulty set. If not, he goes on with what he was about to do, and there is nothing left to do here. After
 * the last round he never does. */
static int misses_it(kr_ctx *c) {
    spend(ROUTINE);
    R0 = game_phase;
    if (R0 != 2) {
        drone_answers();
        if (FLAGS & CARRY) return 0;
    }
    goes_on(c);
    return 1;
}
PORT(8c0b23a0, 210000) { c->r[0] = (uint32_t)misses_it(c); }
void may_miss_it(kr_ctx *c) { misses_it(c); }
static int gets_up_himself(kr_ctx *c) {
    spend(ROUTINE);
    R4 = SELF->doing;
    if (R4 != 0x200E) return 0;
    goes_on(c);
    return 1;
}
PORT(8c0b2400, 210000) { c->r[0] = (uint32_t)gets_up_himself(c); }

/* The answer with number R1. */
static void answer(kr_ctx *c, ref list) {
    spend(ROUTINE);
    AR1 = R1 + list;
    AR1 = *VIEW(uint32_t, AR1);
    port_go_on(c, AR1);
}
PORT(8c0a9080, 210000) { answer(c, AR1); }
PORT(8c0a9040, 210000) { spend(ROUTINE); R1 >>= 8; answer(c, 0x000C7684u); }
PORT(8c0a8f20, 210000) { spend(ROUTINE); R1 = R0 & 0xFF; answer(c, 0x000C766Du); }
PORT(8c0a90c0, 210000) {
    spend(ROUTINE);
    if (gets_up_himself(c)) return;
    R1 = R0 & 0xFF;
    answer(c, 0x000C7695u);
}
static void by_low_byte(kr_ctx *c, uint32_t list) {
    spend(ROUTINE);
    R0 &= 0xFF;
    one_by_number(c, list);
}
PORT(8c0aaf40, 210000) { by_low_byte(c, 0x8C31DAE0u); }
PORT(8c0ab100, 210000) { by_low_byte(c, 0x8C31DB30u); }
PORT(8c0acfc0, 210000) { by_low_byte(c, 0x8C31DCA4u); }
PORT(8c0abfc0, 210000) {
    spend(ROUTINE);
    AR0 = SELF->opponent;
    R1 = VIEW(struct object, AR0)->state;
    if (R1 & 0x200) {                              /* his blow has already been blocked */
        block_it(c);
        return;
    }
    R0 &= 0xFF;
    one_by_number(c, 0x8C31DBD8u);
}

/* ---- he takes his time ----------------------------------------------------------------------------------------------- */

static void later(kr_ctx *c, uint32_t routine, float distance, uint32_t frames, void (*then)(kr_ctx *c)) {
    spend(ROUTINE);                                /* runs up first */
    if (step_now()) then(c);
    else run_up(c, routine, 1, distance, frames);
}
static void after_walk(kr_ctx *c, uint32_t routine, float distance, void (*then)(kr_ctx *c)) {
    spend(ROUTINE);
    if (step_now()) then(c);
    else walk_up(c, routine, 1, distance, 30);
}
static void from_farther(kr_ctx *c, uint32_t routine, float distance, void (*then)(kr_ctx *c)) {
    spend(ROUTINE);
    if (step_now()) then(c);
    else go_back(c, routine, 1, distance, 60);
}

/* ---- the opponent gets over something --------------------------------------------------------------------------------- */

PORT(8c0a8f60, 210000) {                           /* stance 0x2014 */
    spend(ROUTINE);
    if (!step_now()) {
        if (misses_it(c)) return;
        fighter_stop(AR6);
        sway();
        process_sleep(10, 0x8C0A8F60u, 1);
        return;
    }
    face_opponent();
    drone_answers();
    if (FLAGS & CARRY) run_and_throw(c);
    else next_move(c);
}
PORT(8c0a9120, 210000) {                           /* 0x1006: a blow of his is over */
    spend(ROUTINE);
    AR0 = SELF->opponent_process;
    R0 = VIEW(struct process, AR0)->weapon;
    if (!R0) {
        take_up_and_go_on(c);
        return;
    }
    F0 = apart;
    if (F0 > 3.0f) move_b(c);
    else run_and_knee(c);
}
PORT(8c0a91a0, 210000) {
    spend(ROUTINE);
    float far = F0 = apart;
    if (far > 2.0f) take_up_and_go_on(c);
    else if (1.0f > far) throw_or_punch(c);
    else close_in(c);
}
#define STILL_IN_AIR 0x8C0A9220u
static void still_in_air(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        wait_for(c, 0x8C31DAC8u);
        return;
    }
    if (misses_it(c)) return;
    walk_up(c, STILL_IN_AIR, 1, 0.3f, 30);
}
PORT(8c0a9220, 210000) { still_in_air(c); }
PORT(8c0a9200, 210000) { spend(ROUTINE); still_in_air(c); }
#define UPPERCUT_FALLING 0x8C0A9320u
PORT(8c0a9320, 210000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        process_call(c, duck, UPPERCUT_FALLING, 1);
        break;
    case 1:
        process_sleep(4, UPPERCUT_FALLING, 2);
        break;
    default:
        uppercut_him(c);
    }
}
PORT(8c0a9420, 210000) {
    spend(ROUTINE);
    if (misses_it(c)) return;
    F0 = apart;
    if (F0 > 3.0f) take_up_and_go_on(c);
    else run_and_uppercut(c);
}
PORT(8c0a9480, 210000) {
    spend(ROUTINE);
    if (!step_now()) {
        if (!misses_it(c)) run_up(c, 0x8C0A9480u, 1, 0.8f, 30);
        return;
    }
    opponent_in_air();
    if (FLAGS & CARRY) {
        jump_at_him(c);
        return;
    }
    F0 = apart;
    if (0.9f > F0) in_the_air(c);
    else close_in(c);
}
PORT(8c0a95c0, 210000) { spend(ROUTINE); if (!misses_it(c)) move_b(c); }
PORT(8c0a9600, 210000) { spend(ROUTINE); go_into(c, 43); }
static void move_40009(kr_ctx *c) { R4 = 0x40009; do_move(c); }
PORT(8c0a9620, 210000) { after_walk(c, 0x8C0A9620u, 1.5f, move_40009); }
PORT(8c0a9720, 210000) {
    spend(ROUTINE);
    if (misses_it(c)) return;
    float far = F0 = apart;
    if (far > 2.0f) {
        move_b(c);
    } else if (1.5f > far) {
        run_and_throw_or_knee(c);
    } else {
        spend(ROUTINE);
        move_from_list(c, 0x8C31DE60u);
    }
}

/* His missile is on its way too, so the opponent will have something to do. */
static void over_missile(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        jump_at_him(c);
        return;
    }
    if (misses_it(c)) return;
    missile_comes();
    if (!(FLAGS & CARRY)) {
        take_up_and_go_on(c);
        return;
    }
    F6 = 7.5f;
    process_call(c, wait_until_near, 0x8C0A9840u, 1);
}
PORT(8c0a9840, 210000) { over_missile(c); }
PORT(8c0a9780, 210000) {
    spend(ROUTINE);
    if (misses_it(c)) return;
    F0 = apart;
    if (F0 > 3.0f) {
        over_missile(c);
        return;
    }
    missile_comes();
    if (!(FLAGS & CARRY)) move_b(c);
    else if (random_chance(500)) jump_at_him(c);
    else close_in(c);
}
PORT(8c0a9a20, 210000) { spend(ROUTINE); close_in(c); }

PORT(8c0a9960, 210000) {                           /* 0x1008: he stands dizzy */
    spend(ROUTINE);
    decided = 0;
    port_hold(c, may_finish_him);
    if (LEAVE || decided || misses_it(c)) return;
    R0 = SELF->character;
    if (R0 != SCORPION) {
        run_and_uppercut(c);
    } else if (random_chance(500)) {
        run_and_strike(c);
    } else {
        R4 = 0x10028;
        do_move(c);
    }
}

/* ---- finish him ----------------------------------------------------------------------------------------------------------- */

/* The distance for each character's two fatalities, and for a third of the time the arena's: those are done from near. */
enum { FATALITY_1_FROM = 0x000C781F, FATALITY_2_FROM = 0x000C7838 };
static void fatality(kr_ctx *c) {
    spend(ROUTINE);
    AR0 = SELF->stack - 1;
    R0 = *VIEW(uint32_t, AR0);
    SELF->stack = AR0;
    R3 = 0x10043;
    R4 = R0 ? 0x10043 : 0x10040;
    fighter_stop(AR6);
    do_move(c);
}
PORT(8c0a9f80, 210000) { fatality(c); }
static void run_for_fatality(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        fatality(c);
        return;
    }
    R5 = 60;
    process_call(c, run_at_opponent, 0x8C0A9EC0u, 1);
}
PORT(8c0a9ec0, 210000) { run_for_fatality(c); }
static void go_near_for_fatality(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        fatality(c);
        return;
    }
    float far = F0 = F0 - F6;
    if (0.0f > far) F0 = -far;
    if (F0 > 2.0f) {
        run_for_fatality(c);
        return;
    }
    R5 = 80;
    process_call(c, walk_up_to, 0x8C0A9DA0u, 1);
}
PORT(8c0a9da0, 210000) { go_near_for_fatality(c); }
#define GOES_BACK_FOR_IT 0x8C0A9CC0u
static void goes_back_for_it(kr_ctx *c) { watch(c, GOES_BACK_FOR_IT, 0x8C0A9D40u); }
PORT(8c0a9cc0, 210000) { goes_back_for_it(c); }
PORT(8c0a9d40, 210000) {
    spend(ROUTINE);
    F0 = apart;
    if (F0 > F6 || !--R5) fatality(c);
    else goes_back_for_it(c);
}
static void begin_fatality(kr_ctx *c) {
    spend(ROUTINE);
    random_chance(600);
    R1 = FLAGS & CARRY ? 1 : 0;
    R0 = game_phase;
    if (R0 == 2) R1 = 1;
    AR0 = SELF->stack;
    *EDIT(uint32_t, AR0) = R1;
    SELF->stack = ++AR0;
    AR0 = FATALITY_1_FROM;
    AR1 = FATALITY_2_FROM;
    if (R1) AR0 = FATALITY_2_FROM;
    R0 = SELF->character;
    AR0 = AR0 + R0;
    R6 = *VIEW(uint32_t, AR0);
    F0 = apart;
    if (F0 > F6) {
        go_near_for_fatality(c);
        return;
    }
    walk_away();
    R5 = 120;
    goes_back_for_it(c);
}
PORT(8c0a9b80, 210000) { begin_fatality(c); }

/* With the arena: he runs up, and gives the other one a moment. */
#define FOR_THE_ARENA 0x8C0AA1E0u
static void for_the_arena(kr_ctx *c) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        run_up(c, FOR_THE_ARENA, 1, 0.8f, 30);
        break;
    case 1:
        R5 = 32;
        process_call(c, look_out, FOR_THE_ARENA, 2);
        break;
    default:
        fighter_stop(AR6);
        process_return(c);
    }
}
PORT(8c0aa1e0, 210000) { for_the_arena(c); }
static void arena_fatality(kr_ctx *c, uint32_t routine, uint32_t move) {
    spend(ROUTINE);
    if (!step_now()) {
        process_call(c, for_the_arena, routine, 1);
        return;
    }
    R4 = move;
    do_move(c);
}
static void with_arena_0(kr_ctx *c) { arena_fatality(c, 0x8C0AA020u, 0x10042); }
static void with_arena_8(kr_ctx *c) { arena_fatality(c, 0x8C0AA100u, 0x10041); }
PORT(8c0aa020, 210000) { with_arena_0(c); }
PORT(8c0aa100, 210000) { with_arena_8(c); }
static void any_fatality(kr_ctx *c) {
    spend(ROUTINE);
    R0 = the_arena;
    if (R0 == 8) with_arena_8(c);
    else if (R0 == 0) with_arena_0(c);
    else begin_fatality(c);
}
PORT(8c0a9b20, 210000) { any_fatality(c); }
static void no_fatality(kr_ctx *c) { spend(ROUTINE); run_and_throw_or_knee(c); }
PORT(8c0a9a40, 210000) { no_fatality(c); }
void finish_him(kr_ctx *c) {                       /* 0x1009: he waits for the end */
    spend(ROUTINE);
    goro_instead(c, 0x8C0B4740u);
    if (LEAVE) return;
    may_finish();
    if (!(FLAGS & CARRY)) {
        no_fatality(c);
        return;
    }
    R0 = game_phase;
    if (R0 == 2) begin_fatality(c);
    else if (random_chance(150)) any_fatality(c);
    else run_and_throw_or_knee(c);
}
PORT(8c0a9a60, 410000) { finish_him(c); }

/* ---- the opponent's special moves that strike -------------------------------------------------------------------------------- */

/* Under it, and then up again with a blow. */
static void from_below(kr_ctx *c) {
    spend(ROUTINE);
    F0 = apart;
    if (1.15f > F0) uppercut_him(c);
    else run_and_strike(c);
}
PORT(8c0ac340, 210000) { from_below(c); }
#define DUCKS_IT_OUT 0x8C0AC1E0u
static void duck_it_out(kr_ctx *c) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        process_call(c, duck, DUCKS_IT_OUT, 1);
        break;
    case 1:
        R5 = 120;
        process_call(c, wait_out_blow, DUCKS_IT_OUT, 2);
        break;
    default:
        from_below(c);
    }
}
PORT(8c0ac1e0, 210000) { duck_it_out(c); }
static void duck_it(kr_ctx *c) { spend(ROUTINE); duck_it_out(c); }
PORT(8c0aa800, 210000) { duck_it(c); }

static void soon_from_below(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) from_below(c);
    else process_sleep(8, 0x8C0AA640u, 1);
}
PORT(8c0aa640, 210000) { soon_from_below(c); }
#define DUCKS_AND_TURNS 0x8C0AA4C0u
static void duck_until_past(kr_ctx *c) {           /* until he is through, and behind him */
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        process_call(c, duck, DUCKS_AND_TURNS, 1);
        return;
    case 1:
        test_at_edge();
        if (FLAGS & CARRY) {
            soon_from_below(c);
            return;
        }
        R5 = 16;
        break;
    default: {
        uint32_t r5 = R5;
        int looks = looks_at_opponent();
        R5 = r5;
        if (!looks || !--R5) {
            from_below(c);
            return;
        }
        spend(45);
    }
    }
    process_sleep(1, DUCKS_AND_TURNS, 2);
}
PORT(8c0aa4c0, 210000) { duck_until_past(c); }
#define DUCKS_UNDER 0x8C0AA6A0u
static void duck_until_low(kr_ctx *c) {            /* until he comes down to him */
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        process_call(c, duck, DUCKS_UNDER, 1);
        return;
    case 1:
        R5 = 30;
        break;
    default:
        if (!--R5) {
            get_up(c);
            return;
        }
        AR0 = SELF->opponent;
        F0 = VIEW(struct object, AR0)->position.y;
        if (!(-1.0f > F0)) {
            uppercut_him(c);
            return;
        }
        spend(42);
    }
    process_sleep(1, DUCKS_UNDER, 2);
}
PORT(8c0aa6a0, 210000) { duck_until_low(c); }

/* He stays down there until he can strike, and slides at him from two steps. */
static void down_again(kr_ctx *c);
static void kick_from_below(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) down_again(c);
    else process_call(c, ducked_kick, 0x8C0AAC60u, 1);
}
PORT(8c0aac60, 210000) { kick_from_below(c); }
static void stay_down(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        float far = F0 = apart;
        if (0.9f > far) {
            kick_from_below(c);
            return;
        }
        if (!--R5) {
            F0 = far;
            if (1.0f > far) {
                throw_or_punch(c);
            } else {
                stack_push(0x8C0B1240u);
                look_and_go_on(c);
            }
            return;
        }
        spend(26);
    }
    process_sleep(1, 0x8C0AABA0u, 1);
}
PORT(8c0aaba0, 210000) { stay_down(c); }
static void down_again(kr_ctx *c) { spend(ROUTINE); show_ducked(); R5 = 30; stay_down(c); }
PORT(8c0aab60, 210000) { down_again(c); }
static void go_down_and_stay(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) stay_down(c);
    else process_call(c, duck, 0x8C0AA8A0u, 1);
}
PORT(8c0aa8a0, 210000) { go_down_and_stay(c); }
static void sweep_or_go_down(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) down_again(c);
    else if (random_chance(500)) sweep_him(c);
    else process_call(c, duck, 0x8C0AAA60u, 1);
}
PORT(8c0aaa60, 210000) { sweep_or_go_down(c); }
static void run_and_sweep(kr_ctx *c) { later(c, 0x8C0AA960u, 1.5f, 30, sweep_or_go_down); }
PORT(8c0aa960, 210000) { run_and_sweep(c); }
static void answer_540(kr_ctx *c) {
    spend(ROUTINE);
    goro_instead(c, 0x8C0B5720u);
    if (LEAVE) return;
    float far = F0 = apart;
    if (far > 2.0f) run_and_sweep(c);
    else if (far > 1.5f) sweep_or_go_down(c);
    else if (far > 1.0f) go_down_and_stay(c);
    else throw_or_punch(c);
}
PORT(8c0aa820, 410000) { answer_540(c); }

/* One that rises: he runs under it, and waits until they look at each other again. */
static void while_he_looks(kr_ctx *c) { wait_while(c, 0x8C31DAD4u); }
static void run_under(kr_ctx *c) { later(c, 0x8C0AAD80u, 0.4f, 30, while_he_looks); }
PORT(8c0aad80, 210000) { run_under(c); }
static void answer_rising(kr_ctx *c) {
    spend(ROUTINE);
    opponent_height();
    if (F0 > 1.2f) run_under(c);
    else run_blocking(c);
}
PORT(8c0aad20, 210000) { answer_rising(c); }
PORT(8c0aae80, 210000) {
    spend(ROUTINE);
    F0 = apart;
    if (1.0f > F0) run_and_uppercut(c);
    else run_and_punch(c);
}
static void run_at_it(kr_ctx *c) { spend(ROUTINE); run_blocking(c); }
static void answer_522(kr_ctx *c) {
    spend(ROUTINE);
    F0 = apart;
    if (F0 > 2.0f) move_b(c);
    else run_blocking(c);
}
static void only_block(kr_ctx *c) { spend(ROUTINE); block_it(c); }
PORT(8c0aaec0, 210000) { run_at_it(c); }
PORT(8c0aaee0, 210000) { answer_522(c); }
PORT(8c0aa4a0, 210000) { only_block(c); }

/* The numbers are those of the moves, as they set `doing`. */
static void answer_special(kr_ctx *c) {
    spend(ROUTINE);
    switch (opponent_doing()) {
    case 524: duck_until_past(c); return;
    case 536: duck_it(c); return;
    case 514:
    case 544: answer_rising(c); return;
    case 522: answer_522(c); return;
    case 540: answer_540(c); return;
    case 534: run_at_it(c); return;
    case 526: duck_until_low(c); return;
    case 521: only_block(c); return;
    }
    F0 = apart;
    if (F0 > 3.0f) move_b(c);
    else block_it(c);
}
PORT(8c0aa3a0, 410000) { answer_special(c); }
PORT(8c0aa360, 410000) { spend(ROUTINE); if (!misses_it(c)) answer_special(c); }

/* ---- blows from the air ---------------------------------------------------------------------------------------------------------- */

PORT(8c0aaf20, 210000) { spend(ROUTINE); take_up_and_go_on(c); }
PORT(8c0aaf80, 210000) {
    spend(ROUTINE);
    if (misses_it(c)) return;
    F0 = apart;
    if (F0 > 2.6f) take_up_and_go_on(c);
    else block_it(c);
}
static void block_if_near(kr_ctx *c, float distance) {
    spend(ROUTINE);
    F0 = apart;
    if (F0 > distance) take_up_and_go_on(c);
    else block_it(c);
}
PORT(8c0ab0c0, 210000) { block_if_near(c, 2.0f); }
static void block_from_air(kr_ctx *c) {
    spend(ROUTINE);
    if (misses_it(c)) return;
    opponent_closing_in();
    if (0.0f > F0) {                               /* he moves away */
        block_if_near(c, 2.0f);
        return;
    }
    F0 = apart;
    if (F0 > 3.0f) take_up_and_go_on(c);
    else block_it(c);
}
PORT(8c0ab040, 210000) { block_from_air(c); }
PORT(8c0aafe0, 210000) { spend(ROUTINE); block_from_air(c); }
PORT(8c0ab000, 210000) { spend(ROUTINE); block_from_air(c); }
PORT(8c0ab020, 210000) { spend(ROUTINE); block_from_air(c); }

/* ---- missiles ------------------------------------------------------------------------------------------------------------------------ */

/* Under it: he goes down and stays there for a second, or until it is past. */
#define DUCKS_MISSILE 0x8C0ADE60u
static void duck_missile(kr_ctx *c) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        process_forget_callers();
        fighter_stop(AR6);
        doing(0x2001);
        animation_for(0x0014D099, 0x0014D024);
        animation_run();
        R5 = 60;
        break;
    case 1: {
        uint32_t r5 = --R5;
        if (!r5) {
            get_up(c);
            return;
        }
        missile_comes();
        R5 = r5;
        if (FLAGS & CARRY) {
            process_sleep(40, DUCKS_MISSILE, 2);
            return;
        }
        spend(55);
        break;
    }
    default:
        get_up(c);
        return;
    }
    process_sleep(1, DUCKS_MISSILE, 1);
}
PORT(8c0ade60, 210000) { duck_missile(c); }

/* Around it: he steps aside. */
static void side_step(kr_ctx *c) {
    spend(ROUTINE);
    process_forget_callers();
    stack_push(0x8C0AD580u);
    go_through(c, 10);
}
PORT(8c0ad5c0, 210000) { side_step(c); }
PORT(8c0ad580, 410000) {
    spend(ROUTINE);
    goro_instead(c, 0x8C0B3C20u);
    if (!LEAVE) run_and_strike(c);
}
static void around_or_over(kr_ctx *c) {
    spend(ROUTINE);
    if (random_chance(500)) side_step(c);
    else jump_at_him(c);
}
PORT(8c0ab320, 210000) { around_or_over(c); }

#define ANSWERS_MISSILE 0x8C0AB140u
PORT(8c0ab140, 410000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        goro_instead(c, 0x8C0B58C0u);
        if (LEAVE || misses_it(c)) return;
        R0 = SELF->doing;
        if (R0 == 0x200E) {
            duck_missile(c);
            return;
        }
        float far = F0 = apart;
        if (2.0f > far) block_missile(c);
        else if (4.0f > far) around_or_over(c);
        else process_call(c, wait_for_missile, ANSWERS_MISSILE, 1);
        return;
    case 1:
        F6 = 7.0f;
        process_call(c, wait_until_near, ANSWERS_MISSILE, 2);
        return;
    default:
        jump_at_him(c);
    }
}
PORT(8c0ab380, 210000) { spend(ROUTINE); run_blocking(c); }

/* One he can duck under. */
#define DUCKS_HIGH 0x8C0AB3A0u
#define DUCKS_OR_STEPS 0x8C0AB5E0u
static void ducks_high(kr_ctx *c, uint32_t routine, uint32_t step) {
    switch (step) {
    case 2:
        process_call(c, duck, routine, 3);
        break;
    case 3:
        process_sleep(12, routine, 4);
        break;
    default:
        doing(0);
        drone_begins(c);
    }
}
PORT(8c0ab3a0, 210000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step == 0) {
        if (!misses_it(c)) process_call(c, wait_for_missile, DUCKS_HIGH, 1);
    } else if (step == 1) {
        F0 = VIEW(struct object, AR5)->position.y;
        if (-2.2f > F0) {                          /* it flies over him anyway */
            close_in(c);
            return;
        }
        F6 = 6.0f;
        process_call(c, wait_until_near, DUCKS_HIGH, 2);
    } else {
        ducks_high(c, DUCKS_HIGH, step);
    }
}
PORT(8c0ab5e0, 210000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step == 0) {
        if (misses_it(c)) return;
        if (random_chance(500)) side_step(c);
        else process_call(c, wait_for_missile, DUCKS_OR_STEPS, 1);
    } else if (step == 1) {
        F6 = 6.0f;
        process_call(c, wait_until_near, DUCKS_OR_STEPS, 2);
    } else {
        ducks_high(c, DUCKS_OR_STEPS, step);
    }
}

/* One that takes the opponent a while: he runs up and strikes. */
static void run_at_shooter(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        if (!misses_it(c)) run_up(c, 0x8C0AB840u, 1, 0.8f, 30);
        return;
    }
    opponent_in_air();
    if (FLAGS & CARRY) jump_and_uppercut(c);
    else uppercut_him(c);
}
PORT(8c0ab840, 210000) { run_at_shooter(c); }
PORT(8c0ab820, 210000) { spend(ROUTINE); run_at_shooter(c); }

/* One that comes down at a certain distance: he sees to it that he is somewhere else, and has a move of his own. */
static void back_to_3(kr_ctx *c) { from_farther(c, 0x8C0AB9C0u, 3.3f, move_b); }
static void up_to_3(kr_ctx *c) { later(c, 0x8C0ABAC0u, 3.31f, 30, move_b); }
PORT(8c0ab9c0, 210000) { back_to_3(c); }
PORT(8c0abac0, 210000) { up_to_3(c); }
PORT(8c0ab960, 210000) {
    spend(ROUTINE);
    if (misses_it(c)) return;
    float far = F0 = apart;
    if (far > 3.31f) up_to_3(c);
    else if (far > 2.8f) back_to_3(c);
    else block_missile(c);
}
static void back_to_2(kr_ctx *c) { from_farther(c, 0x8C0ABD20u, 1.8f, move_b); }
static void back_to_6(kr_ctx *c) { from_farther(c, 0x8C0ABE40u, 5.8f, move_b); }
static void stay_and_move(kr_ctx *c) { spend(ROUTINE); move_b(c); }
PORT(8c0abd20, 210000) { back_to_2(c); }
PORT(8c0abe40, 210000) { back_to_6(c); }
PORT(8c0abe20, 210000) { stay_and_move(c); }
PORT(8c0abbc0, 210000) {
    spend(ROUTINE);
    if (step_now()) {
        move_b(c);
        return;
    }
    if (misses_it(c)) return;
    float far = F0 = apart;
    if (1.0f > far) throw_or_punch(c);
    else if (1.2f > far) back_to_2(c);
    else if (2.0f > far) stay_and_move(c);
    else if (4.5f > far) close_in(c);
    else if (5.8f > far) back_to_6(c);
    else run_up(c, 0x8C0ABBC0u, 1, 5.8f, 30);
}
PORT(8c0abf40, 210000) {
    spend(ROUTINE);
    if (misses_it(c)) return;
    float far = F0 = apart;
    if (1.0f > far) throw_or_punch(c);
    else if (2.0f > far) block_missile(c);
    else if (4.0f > far) around_or_over(c);
    else run_blocking(c);
}

/* ---- blows ----------------------------------------------------------------------------------------------------------------------------- */

static void block_unless_far(kr_ctx *c) {
    spend(ROUTINE);
    const struct vector *v = &OBJECT(AR6)->velocity;
    F0 = v->x * v->x;
    F1 = v->z * v->z + F0;
    if (F1 != 0.0f) {                              /* he moves himself */
        block_if_near(c, 3.0f);
        return;
    }
    float far = F0 = apart;
    if (!(1.2f > far) && far > 2.5f) take_up_and_go_on(c);
    else block_it(c);
}
PORT(8c0ac540, 210000) { block_if_near(c, 3.0f); }
PORT(8c0ac0a0, 210000) { block_unless_far(c); }
static void answer_blow(kr_ctx *c) {
    spend(ROUTINE);
    if (misses_it(c)) return;
    opponent_moves();
    if (FLAGS & CARRY) block_it(c);
    else block_unless_far(c);
}
PORT(8c0ac040, 210000) { answer_blow(c); }
PORT(8c0ac140, 210000) { spend(ROUTINE); answer_blow(c); }
PORT(8c0ac160, 210000) { spend(ROUTINE); answer_blow(c); }
PORT(8c0ac180, 210000) {
    spend(ROUTINE);
    if (misses_it(c)) return;
    float far = F0 = apart;
    if (far > 2.7f) move_b(c);
    else if (1.3f > far) run_and_throw(c);
    else duck_it_out(c);
}
PORT(8c0ac380, 410000) {
    spend(ROUTINE);
    if (!step_now()) {
        goro_instead(c, 0x8C0B5760u);
        if (!LEAVE && !misses_it(c)) process_sleep(1, 0x8C0AC380u, 1);
        return;
    }
    opponent_moves();
    if (FLAGS & CARRY) {
        answer_special(c);
        return;
    }
    F0 = apart;
    if (2.0f > F0) run_and_knee(c);
    else move_b(c);
}
PORT(8c0ac480, 210000) {
    spend(ROUTINE);
    if (misses_it(c)) return;
    F0 = apart;
    if (1.3f > F0) run_and_throw(c);
    else block_it(c);
}
PORT(8c0ac4e0, 210000) {
    spend(ROUTINE);
    if (misses_it(c)) return;
    float far = F0 = apart;
    if (1.3f > far) run_and_throw(c);
    else if (far > 2.7f) move_b(c);
    else block_it(c);
}
PORT(8c0ac680, 210000) {
    spend(ROUTINE);
    if (misses_it(c)) return;
    float far = F0 = apart;
    if (1.3f > far) run_and_throw(c);
    else if (far > 2.0f) move_b(c);
    else block_it(c);
}
PORT(8c0ac6e0, 210000) {
    spend(ROUTINE);
    if (misses_it(c)) return;
    float far = F0 = apart;
    if (far > 2.0f) move_b(c);
    else if (1.6f > far) sweep_him(c);
    else block_it(c);
}
PORT(8c0ac580, 210000) {                           /* over a low one */
    spend(ROUTINE);
    if (misses_it(c)) return;
    stack_push(DRONE_BEGINS);
    go_through(c, 2);
}
static void at_him_ducked(kr_ctx *c) { spend(ROUTINE); pause_and_run(c); }
PORT(8c0ac660, 210000) { at_him_ducked(c); }
static void answer_from_below(kr_ctx *c) {
    spend(ROUTINE);
    if (misses_it(c)) return;
    float far = F0 = apart;
    if (far > 3.0f) take_up_and_go_on(c);
    else if (1.5f > far) at_him_ducked(c);
    else block_unless_far(c);
}
PORT(8c0ac600, 210000) { answer_from_below(c); }
PORT(8c0ac5e0, 210000) { spend(ROUTINE); answer_from_below(c); }

/* A row of punches: he waits behind his block, or outside of them, and then strikes low. */
static void low_blow(kr_ctx *c) { spend(ROUTINE); one_of(c, 0x8C31DC3Cu); }
PORT(8c0ac900, 210000) { low_blow(c); }
static void walk_and_low_blow(kr_ctx *c) { after_walk(c, 0x8C0AC800u, 1.5f, low_blow); }
PORT(8c0ac800, 210000) { walk_and_low_blow(c); }
#define BLOCKS_AND_LOW 0x8C0AC960u
PORT(8c0ac960, 210000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        R5 = 120;
        process_call(c, wait_out_blow, BLOCKS_AND_LOW, 1);
        break;
    case 1:
        go_back(c, BLOCKS_AND_LOW, 2, 1.6f, 60);
        break;
    default:
        low_blow(c);
    }
}
static void block_and_low_blow(kr_ctx *c) { spend(ROUTINE); stack_push(BLOCKS_AND_LOW); go_through(c, 12); }
PORT(8c0ac920, 210000) { block_and_low_blow(c); }
static void answer_punches(kr_ctx *c) {
    spend(ROUTINE);
    if (misses_it(c)) return;
    goro_instead(c, 0x8C0B5960u);
    if (LEAVE) return;
    float far = F0 = apart;
    if (far > 2.0f) walk_and_low_blow(c);
    else if (far > 1.45f) low_blow(c);
    else if (far > 1.0f) block_and_low_blow(c);
    else throw_or_punch(c);
}
PORT(8c0ac760, 410000) { answer_punches(c); }
PORT(8c0ac740, 410000) { spend(ROUTINE); answer_punches(c); }
PORT(8c0acac0, 410000) {
    spend(ROUTINE);
    goro_instead(c, 0x8C0B5900u);
    if (LEAVE || misses_it(c)) return;
    float far = F0 = apart;
    if (far > 3.0f) {
        take_up_and_go_on(c);
        return;
    }
    if (1.8f > far) {
        sweep_him(c);
        return;
    }
    blow_would_land(c);
    if (LEAVE) return;
    if (FLAGS & CARRY) block_it(c);
    else wait_for(c, 0x8C31DC48u);
}

/* ---- jumps ---------------------------------------------------------------------------------------------------------------------------------- */

static void leaps_into_corner(kr_ctx *c) {
    spend(ROUTINE);
    float far = F0 = apart;
    if (far > 3.8f) take_up_and_go_on(c);
    else if (1.5f > far) jump_and_uppercut(c);
    else one_of(c, 0x8C31DC54u);
}
PORT(8c0acc60, 210000) { leaps_into_corner(c); }
PORT(8c0acbe0, 210000) {                           /* stance 0x200A: he leaps over */
    spend(ROUTINE);
    if (misses_it(c)) return;
    test_opponent_at_edge();
    if (FLAGS & CARRY) {
        leaps_into_corner(c);
        return;
    }
    F0 = apart;
    if (F0 > 4.0f) run_and_think(c);
    else take_up_and_go_on(c);
}
static void jump_from_far(kr_ctx *c) { spend(ROUTINE); one_of(c, 0x8C31DC68u); }
static void jump_from_3(kr_ctx *c) { spend(ROUTINE); one_of(c, 0x8C31DC74u); }
static void jump_from_near(kr_ctx *c) { spend(ROUTINE); one_of(c, 0x8C31DC8Cu); }
PORT(8c0acf60, 210000) { jump_from_far(c); }
PORT(8c0acf80, 210000) { jump_from_3(c); }
PORT(8c0acfa0, 210000) { jump_from_near(c); }
PORT(8c0acce0, 210000) {                           /* stance 0x2009: he jumps at him */
    spend(ROUTINE);
    if (misses_it(c)) return;
    opponent_rises();
    if (FLAGS & CARRY) {
        float far = F0 = apart;
        if (1.5f > far) {
            jump_from_near(c);
            return;
        }
        if (3.0f > far) {
            jump_from_3(c);
            return;
        }
        if (4.0f > far) {
            jump_from_far(c);
            return;
        }
    }
    take_up_and_go_on(c);
}

/* To the place where he will come down. */
static void where_he_lands(kr_ctx *c) { F6 = 1.0f; duck_where_he_lands(c); }
static void run_to_landing(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) where_he_lands(c);
    else process_call(c, run_there, 0x8C0ACE80u, 1);
}
PORT(8c0ace80, 210000) { run_to_landing(c); }
PORT(8c0acd80, 210000) {
    spend(ROUTINE);
    if (step_now()) where_he_lands(c);
    else if (F4 > 2.5f) run_to_landing(c);
    else process_call(c, walk_there, 0x8C0ACD80u, 1);
}

/* ---- blows with a weapon ------------------------------------------------------------------------------------------------------------------------ */

PORT(8c0ad000, 210000) { spend(ROUTINE); if (!misses_it(c)) run_blocking(c); }
PORT(8c0ad040, 210000) {
    spend(ROUTINE);
    F0 = apart;
    if (F0 > 2.0f) move_b(c);
    else move_c(c);
}
PORT(8c0ad080, 210000) {
    spend(ROUTINE);
    if (misses_it(c)) return;
    F0 = apart;
    if (2.0f > F0) close_in(c);
    else block_it(c);
}
PORT(8c0ad0e0, 210000) { spend(ROUTINE); if (!misses_it(c)) block_it(c); }
PORT(8c0ad120, 210000) {
    spend(ROUTINE);
    if (misses_it(c)) return;
    if (random_chance(500)) {
        run_blocking(c);
        return;
    }
    F0 = apart;
    if (F0 > 2.0f) move_b(c);
    else leap_or_air_move(c);
}
PORT(8c0ad1c0, 210000) {
    spend(ROUTINE);
    if (misses_it(c)) return;
    F0 = apart;
    if (3.0f > F0) move_b(c);
    else take_up_and_go_on(c);
}
static void at_thrower(kr_ctx *c) { spend(ROUTINE); move_b(c); }
static void wait_for_weapon(kr_ctx *c) { spend(ROUTINE); after_missile(c); }
PORT(8c0ad280, 210000) { at_thrower(c); }
PORT(8c0ad2a0, 210000) { wait_for_weapon(c); }
PORT(8c0ad220, 210000) {
    spend(ROUTINE);
    if (misses_it(c)) return;
    F0 = apart;
    if (3.0f > F0) at_thrower(c);
    else wait_for_weapon(c);
}
