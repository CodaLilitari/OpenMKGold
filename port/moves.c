/* What a fighter does: moves, and the scripts they are written in.
 *
 * A script is a row of words. The top byte of each is a command, and the rest a number or two for it. Some commands take
 * the words that follow as well: a float, or the address of an animation or a routine. Most are done at once, and the next
 * follows in the same frame. Others wait, for some frames or until an animation has played.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

/* ---- reading a script ----------------------------------------------------------------------------------------- */

static uint32_t next_word(void) {
    spend(ROUTINE);
    AR3 = SELF->script;
    R0 = *VIEW(uint32_t, AR3);
    SELF->script = ++AR3;
    return R0;
}
static float next_float(void) { next_word(); return F0; }
PORT(8c0e08e0, 24) { (void)c; next_word(); }
PORT(8c0e0940, 24) { (void)c; next_word(); }

/* Goes on with the next command. The table has the routine for each. */
#define COMMANDS 0x000C889Au
#define NEXT_COMMAND 0x8C0DC960u
static void next_command(kr_ctx *c) {
    spend(ROUTINE);
    R1 = next_word();
    R0 = R1 >> 24;
    AR0 = *VIEW(uint32_t, COMMANDS + R0);
    port_go_on(c, AR0);
}
static void and_next(kr_ctx *c) { if (!LEAVE) next_command(c); }
PORT(8c0dc960, 48) { next_command(c); }            /* also the command that does nothing */

/* Begins a script. It may come back, if a command does not go on with the next. */
void do_script(kr_ctx *c, uint32_t script) {
    spend(ROUTINE);
    SELF->script = AR3 = HALVED(script);
    next_command(c);
}
PORT(8c0dc920, 72) { do_script(c, c->r[4]); }

/* The number in a command's lowest byte, or the two of twelve bits. */
static uint32_t number(void) { return R1 = (uint8_t)R1; }
static void two_numbers(void) {
    spend(ROUTINE);
    R0 = R1 & 0xFFF;
    R1 = R1 >> 12 & 0xFFF;
}
PORT(8c0e09a0, 24) { (void)c; two_numbers(); }

/* An animation, whose address follows. */
static void next_animation(void) { OBJECT(AR6)->animation = next_word(); }

/* ---- to go on somewhere else ------------------------------------------------------------------------------------- */

static void jump(kr_ctx *c) {
    spend(ROUTINE);
    SELF->script = next_word();
    next_command(c);
}
static void jump_if(kr_ctx *c, int so) {           /* or over the word that says where to */
    if (so) {
        jump(c);
    } else {
        next_word();
        next_command(c);
    }
}
static void jump_if_carry(kr_ctx *c) { spend(ROUTINE); jump_if(c, FLAGS & CARRY); }
PORT(8c0df740, 100) { jump(c); }
PORT(8c0dfa40, 120) { jump_if_carry(c); }

PORT(8c0df8a0, 72) {                               /* a script for each character */
    spend(ROUTINE);
    R0 = SELF->character;
    AR3 = R0 + SELF->script;
    SELF->script = R0 = *VIEW(uint32_t, AR3);
    next_command(c);
}

/* Repeats a part of the script. Command 3A says how often, and the part begins after it. */
enum { REPEAT = 0x3A };
PORT(8c0df7a0, 72) { spend(ROUTINE); SELF->turns = number(); next_command(c); }
PORT(8c0df800, 25000) {
    spend(ROUTINE);
    R1 = --SELF->turns;
    if (R1) {
        ref at = SELF->script;
        for (;;) {
            R0 = *VIEW(uint32_t, --at) >> 24;
            if (R0 == REPEAT) break;
            spend(15);
        }
        SELF->script = AR0 = at + 1;
    }
    next_command(c);
}

/* A routine whose address follows: to go on in, to call, or to ask where to go on. */
PORT(8c0dcfa0, 48) { spend(ROUTINE); port_go_on(c, next_word()); }
static void call_next_word(kr_ctx *c) { AR0 = next_word(); port_call(c, AR0); }
PORT(8c0dd0c0, 100000) { spend(ROUTINE); call_next_word(c); and_next(c); }
PORT(8c0df9c0, 100000) {
    spend(ROUTINE);
    call_next_word(c);
    if (!LEAVE) jump_if(c, FLAGS & ZERO);
}
PORT(8c0dfaa0, 100000) {
    spend(ROUTINE);
    call_next_word(c);
    if (!LEAVE) jump_if_carry(c);
}
PORT(8c0ded40, 100000) {                           /* it gets the number */
    spend(ROUTINE);
    number();
    AR0 = next_word();
    R0 = R1;
    port_call(c, AR0);
    if (LEAVE) return;
    next_word();
    if (FLAGS & CARRY) SELF->script = R0;
    next_command(c);
}
PORT(8c0dd120, 8100) {                             /* a process of its own */
    spend(ROUTINE);
    R2 = next_word();
    AR2 = next_word();
    spend(ROUTINE);
    process_create(AR2);
    next_command(c);
}
PORT(8c0dcee0, 48) { spend(ROUTINE); process_return(c); }

/* He stands as he is until something else begins. */
PORT(8c0df960, 24) {
    (void)c;
    spend(ROUTINE);
    step_now();
    process_sleep(60, 0x8C0DF960u, 1);
}

/* ---- questions ------------------------------------------------------------------------------------------------------ */

PORT(8c0df900, 120) { spend(ROUTINE); jump_if(c, R7 == 1); }
PORT(8c0dcde0, 200) {                              /* is he in the air? */
    spend(ROUTINE);
    he_in_air();
    jump_if(c, FLAGS & CARRY);
}
PORT(8c0dce40, 200) { spend(ROUTINE); test_opponent_at_edge(); jump_if(c, FLAGS & CARRY); }
PORT(8c0dfb00, 250) {                              /* does the player hold down? */
    spend(ROUTINE);
    test_down_held();
    if (FLAGS & CARRY) {
        jump_if_carry(c);
    } else {
        next_word();
        next_command(c);
    }
}
PORT(8c0dfb60, 200) {
    spend(ROUTINE);
    opponent_in_air();
    int so;
    if (FLAGS & CARRY) {
        AR0 = SELF->opponent;
        R1 = OBJECT(AR0)->state;
        so = (R1 & 4) != 0;
    } else {
        R0 = OBJECT(AR6)->state;
        so = (R0 & 0x200) != 0;
    }
    if (!so) spend(33);
    jump_if(c, so);
}

/* ---- waiting ----------------------------------------------------------------------------------------------------------- */

PORT(8c0dcf00, 72) {
    spend(ROUTINE);
    if (step_now()) next_command(c);
    else process_sleep(number(), 0x8C0DCF00u, 1);
}

/* One of two times: the second if carry is set. */
static uint32_t one_of_two(void) { two_numbers(); return FLAGS & CARRY ? R1 : R0; }
PORT(8c0dec60, 96) {
    spend(ROUTINE);
    if (step_now()) next_command(c);
    else process_sleep(one_of_two(), 0x8C0DEC60u, 1);
}
PORT(8c0dcfe0, 96) {
    spend(ROUTINE);
    if (!step_now()) {
        AR2 = one_of_two();
        if (AR2) {
            process_sleep(AR2, 0x8C0DCFE0u, 1);
            return;
        }
    }
    next_command(c);
}

/* Until he does not fall any more. The arcade's stack has the routine to go on with. */
void wait_to_land(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) AR4 = stack_pop();
    F0 = OBJECT(AR6)->fall;
    if (F0 == 0.0f) port_go_on(c, AR4);
    else process_sleep(1, 0x8C1377C0u, 1);
}
PORT(8c1377c0, 24) { wait_to_land(c); }
PORT(8c0df5e0, 48) { spend(ROUTINE); stack_push(NEXT_COMMAND); wait_to_land(c); }

/* ---- pictures ------------------------------------------------------------------------------------------------------------ */

PORT(8c0de820, 72) { spend(ROUTINE); OBJECT(AR6)->frame = (int32_t)number(); next_command(c); }
PORT(8c0ddfe0, 72) { spend(ROUTINE); R0 = (uint32_t)(OBJECT(AR6)->frame += (int32_t)number()); next_command(c); }
PORT(8c0de880, 72) {                               /* the last one */
    spend(ROUTINE);
    AR0 = OBJECT(AR6)->animation;
    OBJECT(AR6)->frame = (int32_t)(R0 = *VIEW(uint32_t, AR0 + 1) - 1);
    next_command(c);
}
PORT(8c0de8e0, 9300) {
    spend(ROUTINE);
    AR0 = OBJECT(AR6)->animation;
    R5 = *VIEW(uint32_t, AR0 + 1) - 1;
    frame_go(c, R5);
    and_next(c);
}
PORT(8c0de040, 9300) { spend(ROUTINE); R5 = number(); frame_go(c, R5); and_next(c); }
PORT(8c0de5a0, 100) {
    spend(ROUTINE);
    OBJECT(AR6)->frame = (int32_t)number();
    AR5 = OBJECT(AR6)->animation = next_word();
    next_command(c);
}
PORT(8c0de760, 200) {                              /* one that goes on by itself */
    spend(ROUTINE);
    number();
    next_animation();
    object_start(AR6);
    OBJECT(AR6)->frame = (int32_t)R1;
    next_command(c);
}
PORT(8c0de520, 100) {                              /* the opponent's */
    spend(ROUTINE);
    ref opponent = SELF->opponent;
    OBJECT(opponent)->frame = 0;
    AR0 = opponent;
    OBJECT(opponent)->animation = next_word();
    next_command(c);
}
static void show_new(kr_ctx *c) { spend(ROUTINE); frame_run_new(c); and_next(c); }
PORT(8c0de120, 9400) { show_new(c); }
PORT(8c0de0a0, 9500) { spend(ROUTINE); OBJECT(AR6)->frame = (int32_t)number(); AR5 = next_word(); show_new(c); }

/* ---- playing an animation ------------------------------------------------------------------------------------------------- */

/* Each of these begins with this. When the animation has played, the process comes back to the routine, and the next
 * command follows. */
static int played(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) return 0;
    next_command(c);
    return 1;
}
PORT(8c0dd1a0, 9600) {                             /* from a frame on */
    if (played(c)) return;
    OBJECT(AR6)->frame = (int32_t)number();
    next_animation();
    process_call(c, play_from_here, 0x8C0DD1A0u, 1);
}
PORT(8c0de360, 9600) { if (played(c)) return; frame_next(); process_call(c, play_from_here, 0x8C0DE360u, 1); }
PORT(8c0de460, 9500) { if (played(c)) return; process_call(c, play_from_here_fast, 0x8C0DE460u, 1); }
PORT(8c0dd2c0, 9500) { if (played(c)) return; next_animation(); process_call(c, play_back, 0x8C0DD2C0u, 1); }
PORT(8c0dd4c0, 9500) {
    spend(ROUTINE);
    if (!step_now()) {
        R0 = (uint32_t)OBJECT(AR6)->frame;
        if (R0) {
            OBJECT(AR6)->frame = (int32_t)--R0;
            process_call(c, play_back_from_here, 0x8C0DD4C0u, 1);
            return;
        }
    }
    next_command(c);
}

/* For a number of frames. */
PORT(8c0ddde0, 9500) { if (played(c)) return; R5 = number(); process_call(c, play_frames, 0x8C0DDDE0u, 1); }
PORT(8c0dd3c0, 9500) { if (played(c)) return; R5 = number(); process_call(c, play_back_frames, 0x8C0DD3C0u, 1); }
PORT(8c0dd740, 9500) {
    if (played(c)) return;
    R0 = 0;
    OBJECT(AR6)->frame = 0;
    R5 = number();
    next_animation();
    process_call(c, play_frames, 0x8C0DD740u, 1);
}
PORT(8c0dd5c0, 9500) {                             /* the one picture R5, for as long as it says or for as long */
    if (played(c)) return;
    number();
    next_animation();
    uint32_t which = R1 ? 2 : 1;
    if (which == 2) R5 = R1;
    process_call(c, show_frame_for, 0x8C0DD5C0u, which);
}

/* Up to a frame. */
PORT(8c0de160, 9500) { if (played(c)) return; R5 = number(); process_call(c, play_until, 0x8C0DE160u, 1); }
PORT(8c0de260, 18500) { if (played(c)) return; R5 = number(); process_call(c, play_until_fast, 0x8C0DE260u, 1); }
PORT(8c0e0180, 9500) { if (played(c)) return; R5 = number(); process_call(c, play_back_until, 0x8C0E0180u, 1); }

/* From the beginning. The second number says whether a new animation follows, or the one he has is meant. */
static void maybe_new(void) {
    spend(ROUTINE);
    R0 = R1 >> 8 & 0xFF;
    if (R0 == 2) next_animation();
}
PORT(8c0e0860, 48) { (void)c; maybe_new(); }
PORT(8c0e0020, 9500) { if (played(c)) return; maybe_new(); process_call(c, play_from_first, 0x8C0E0020u, 1); }
PORT(8c0dff20, 9500) { if (played(c)) return; maybe_new(); R5 = number(); process_call(c, play_from_first_until, 0x8C0DFF20u, 1); }
PORT(8c0dfd20, 20500) { if (played(c)) return; maybe_new(); R5 = number(); process_call(c, play_slowly, 0x8C0DFD20u, 1); }
PORT(8c0dfe20, 20500) { if (played(c)) return; maybe_new(); R5 = number(); process_call(c, play_slowly_frames, 0x8C0DFE20u, 1); }
PORT(8c0dfc60, 20500) { if (played(c)) return; process_call(c, play_slowly_on, 0x8C0DFC60u, 1); }
PORT(8c0e0120, 9500) { spend(ROUTINE); maybe_new(); R5 = number(); frame_go(c, R5); and_next(c); }
PORT(8c0ddee0, 18600) {
    if (played(c)) return;
    AR5 = next_word();
    OBJECT(AR6)->animation = AR5;
    process_call(c, play_new_fast, 0x8C0DDEE0u, 1);
}

/* From how he stands into animation AR4, a 25th of the way more in each frame, and a quarter at once. */
static void blend_to_first(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        R0 = 1;
        OBJECT(AR6)->frame = 1;
        process_return(c);
        return;
    }
    R5 = AR5 = 0;
    F6 = 0.04f;
    F7 = 0.25f;
    process_call(c, blend_into, 0x8C0E0580u, 1);
}
PORT(8c0e0580, 30100) { blend_to_first(c); }
PORT(8c0e0480, 30200) { if (played(c)) return; AR4 = next_word(); process_call(c, blend_to_first, 0x8C0E0480u, 1); }

/* The two fighters together: for a number of frames, or until one of them is at a frame. */
PORT(8c0de640, 18600) {
    spend(ROUTINE);
    if (!step_now()) {
        R5 = number();
    } else {
        if (!--R5) {
            next_command(c);
            return;
        }
        spend(68);
    }
    frame_run(c);
    if (LEAVE) return;
    uint32_t ar5 = AR5, ar6 = AR6;
    AR6 = SELF->opponent;
    frame_run(c);
    if (LEAVE) return;
    AR6 = ar6;
    AR5 = ar5;
    process_sleep(1, 0x8C0DE640u, 1);
}
PORT(8c0e02c0, 18500) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step > 1) {
        next_command(c);
        return;
    }
    if (!step) R5 = number();
    both_play(c, frame_play);
    if (LEAVE) return;
    int there = (int32_t)R0 >= (int32_t)R5 || (int32_t)R1 >= (int32_t)R5;
    process_sleep(1, 0x8C0E02C0u, there ? 2 : 1);
}
PORT(8c0e03a0, 18500) {                            /* backwards, and only his own counts */
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step > 1) {
        next_command(c);
        return;
    }
    if (!step) R5 = number();
    both_play(c, frame_play_back);
    if (LEAVE) return;
    process_sleep(1, 0x8C0E03A0u, (int32_t)R0 > (int32_t)R5 ? 1 : 2);
}

/* Two pictures a frame, but each is shown: the arcade's stack has the routine to go on with after them. */
#define TWO_SHOWN 0x8C0DD920u
static void show_two(kr_ctx *c) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        AR4 = stack_pop();
        for (int i = 0; i < 2; i++) {
            if (i) frame_run_new(c);
            else frame_run(c);
            if (LEAVE) return;
            if (FLAGS & ZERO) {
                process_sleep(1, TWO_SHOWN, 2);
                return;
            }
        }
        process_sleep(1, TWO_SHOWN, 1);
        return;
    case 1:
        port_go_on(c, AR4);
        return;
    default:
        next_command(c);
    }
}
static void two_a_frame(kr_ctx *c) { spend(ROUTINE); stack_push(0x8C0DD8E0u); show_two(c); }
PORT(8c0dd920, 18200) { show_two(c); }
PORT(8c0dd8a0, 18300) { two_a_frame(c); }
PORT(8c0dd8e0, 18400) {
    spend(ROUTINE);
    R5--;
    if (R5) R5--;
    if (R5) two_a_frame(c);
    else next_command(c);
}
PORT(8c0dd860, 18400) { spend(ROUTINE); R5 = number(); two_a_frame(c); }

/* Half the pace, for R5 pictures. */
#define ONE_SHOWN 0x8C0DDCE0u
static void show_one(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        AR4 = stack_pop();
        frame_run(c);
        if (!LEAVE) process_sleep(1, ONE_SHOWN, 1);
        return;
    }
    if (!--R5) {
        next_command(c);
        return;
    }
    R0 = (uint32_t)OBJECT(AR6)->frame;
    AR0 = OBJECT(AR6)->animation;
    set_flag(ZERO, *VIEW(uint32_t, AR0 + 1) == R0);
    port_go_on(c, AR4);
}
static void one_and_between(kr_ctx *c) { spend(ROUTINE); stack_push(0x8C0DDB80u); show_one(c); }
PORT(8c0ddce0, 9200) { show_one(c); }
PORT(8c0ddb40, 9300) { one_and_between(c); }
PORT(8c0ddb80, 20200) {
    spend(ROUTINE);
    if (!step_now()) {
        R1 = R0 + 1;
        if (R1 == *VIEW(uint32_t, AR0 + 1)) {
            stack_push(NEXT_COMMAND);
            show_one(c);
            return;
        }
        AR4 = OBJECT(AR6)->animation;
        F0 = 0.5f;
        object_blend();
        process_sleep(1, 0x8C0DDB80u, 1);
        return;
    }
    for (int i = 0; i < 2; i++) {
        frame_count_up();
        if (FLAGS & ZERO || !--R5) {
            next_command(c);
            return;
        }
    }
    one_and_between(c);
}
PORT(8c0ddb00, 9400) { spend(ROUTINE); R5 = number(); one_and_between(c); }
PORT(8c0dda60, 9400) { spend(ROUTINE); next_animation(); R0 = 0; OBJECT(AR6)->frame = 0; R5 = 200; one_and_between(c); }
PORT(8c0ddac0, 48) { (void)c; spend(ROUTINE); R5 = number(); next_word(); }    /* the script stops here */

/* ---- how he moves ------------------------------------------------------------------------------------------------------------ */

PORT(8c0df0c0, 150) { spend(ROUTINE); fighter_stop(AR6); next_command(c); }
PORT(8c0df080, 150) { spend(ROUTINE); go_towards(next_float()); next_command(c); }
PORT(8c0df020, 150) { spend(ROUTINE); next_float(); go_towards(F0 = -F0); next_command(c); }
static void rise_and_fall(void) {
    OBJECT(AR6)->velocity.y = next_float();
    OBJECT(AR6)->fall = next_float();
}
PORT(8c0def00, 200) { spend(ROUTINE); go_towards(next_float()); rise_and_fall(); next_command(c); }
PORT(8c0dee60, 500) { spend(ROUTINE); next_float(); driven(); rise_and_fall(); next_command(c); }
PORT(8c0defa0, 150) { spend(ROUTINE); AR0 = SELF->script; go_four_ways(); SELF->script = AR0 = SELF->script + 4; next_command(c); }
PORT(8c0df200, 150) { spend(ROUTINE); R1 = next_word(); next_word(); shift_towards(); next_command(c); }
PORT(8c0df260, 100) { spend(ROUTINE); OBJECT(AR6)->fall = next_float(); next_command(c); }
PORT(8c0dee20, 200) { spend(ROUTINE); next_float(); send_opponent_away(); next_command(c); }
PORT(8c0df6c0, 300) { spend(ROUTINE); face_opponent(); next_command(c); }

/* A routine to call for him every frame, or none. */
PORT(8c0df2c0, 100) { spend(ROUTINE); OBJECT(AR6)->hook = next_word(); next_command(c); }
PORT(8c0df320, 72) { spend(ROUTINE); R0 = OBJECT(AR6)->hook = 0; next_command(c); }
PORT(8c0df140, 200) {
    spend(ROUTINE);
    fighter_stop(AR6);
    two_numbers();
    SELF->spare[3] = R0;
    SELF->spare[5] = R1;
    SELF->spare[4] = next_word();
    OBJECT(AR6)->hook = AR0 = 0x8C13DD20u;
    next_command(c);
}

/* ---- what he is doing, for the others to see ------------------------------------------------------------------------------------ */

PORT(8c0dcd60, 72) { spend(ROUTINE); R0 = SELF->doing = 0x1007; next_command(c); }
void doing_1006(void) { spend(ROUTINE); SELF->doing = 0x1006; }
PORT(8c103760, 24) { (void)c; doing_1006(); }
PORT(8c0df360, 100) { spend(ROUTINE); doing_1006(); next_command(c); }
PORT(8c0dcda0, 150) { spend(ROUTINE); state_set(8); next_command(c); }
PORT(8c0df700, 100) { spend(ROUTINE); state_clear(1); next_command(c); }
PORT(8c0dca60, 100) { spend(ROUTINE); SELF->spare[6] = next_word(); next_command(c); }
PORT(8c0deb80, 72) { spend(ROUTINE); GLOBAL(ref, 0x8C316244u) = AR6; next_command(c); }
PORT(8c0e0280, 72) { spend(ROUTINE); R0 = GLOBAL(uint32_t, 0x8C3161F0u) = 1; next_command(c); }
PORT(8c0dcea0, 15000) { spend(ROUTINE); port_hold(c, after_move); and_next(c); }

/* The process of fighter AR6. */
PORT(8c0df440, 24) { (void)c; spend(ROUTINE); AR7 = AR6 == fighter_1 ? fighter_1_process : fighter_2_process; }

/* ---- blows ------------------------------------------------------------------------------------------------------------------------ */

/* Does it land? Carry says so. The number is that of the blow, in one of four lists. */
static void blow(kr_ctx *c, ref list) { spend(ROUTINE); R0 = number(); try_blow(c, list); and_next(c); }
PORT(8c0dea00, 200000) { blow(c, BLOWS_1); }
PORT(8c0de9a0, 200000) { blow(c, BLOWS_2); }
PORT(8c0dea60, 200000) { blow(c, BLOWS_3); }
PORT(8c0de940, 200000) { spend(ROUTINE); R0 = number(); try_blow(c, BLOWS_4); and_next(c); }
PORT(8c0debc0, 200000) {                           /* and then goes on somewhere else */
    spend(ROUTINE);
    AR4 = next_word();
    R0 = number();
    try_blow(c, BLOWS_2);
    if (LEAVE) return;
    if (FLAGS & CARRY) SELF->script = AR4;
    next_command(c);
}
PORT(8c0df680, 1000) { spend(ROUTINE); next_float(); take_health(c); and_next(c); }

/* What the opponent does now: a number of the same list as in a blow. */
PORT(8c0df480, 61000) { spend(ROUTINE); R0 = number(); opponent_reacts(c); and_next(c); }
PORT(8c0df4e0, 13000) { spend(ROUTINE); R0 = number(); opponent_begins(c); and_next(c); }
PORT(8c0df540, 61000) {                              /* if he is near enough, and carry says so */
    spend(ROUTINE);
    number();
    float near = next_float();
    F2 = apart;
    int so = !(F2 > near);
    if (so) {
        R0 = R1;
        opponent_reacts(c);
        if (LEAVE) return;
    }
    set_flag(CARRY, so);
    next_command(c);
}
static void opponent_changes_back(kr_ctx *c) { spend(ROUTINE); for_opponent(c, 0x8C13D8E0u); }
PORT(8c122da0, 100000) { opponent_changes_back(c); }
PORT(8c0df100, 100000) { spend(ROUTINE); opponent_changes_back(c); and_next(c); }

/* ---- sounds and effects -------------------------------------------------------------------------------------------------------------- */

static void say(kr_ctx *c, int list) { spend(ROUTINE); play_from_list(c, list, number()); and_next(c); }
PORT(8c0dca00, 100100) { say(c, SOUNDS_1); }
PORT(8c0dcbe0, 100100) { say(c, SOUNDS_2); }
PORT(8c0dcc40, 100100) { say(c, SOUNDS_3); }
PORT(8c0dcca0, 100100) { say(c, SOUNDS_4); }
PORT(8c0dcb80, 100200) { spend(ROUTINE); R0 = number(); play_voice(c); and_next(c); }
PORT(8c0dcb20, 100100) { spend(ROUTINE); R0 = number(); play_by_character(c); and_next(c); }
PORT(8c0dcd00, 100200) { spend(ROUTINE); R0 = number(); for_opponent(c, 0x8C12FF00u); and_next(c); }
PORT(8c0e0ac0, 100100) { spend(ROUTINE); uint32_t r2 = R2; R2 = 1575; play_numbered(c); R2 = r2; next_command(c); }
PORT(8c0e0a20, 100200) {
    spend(ROUTINE);
    uint32_t r0 = R0, r2 = R2;
    R2 = random_word() & 1 ? 1645 : 1610;
    play_numbered(c);
    R0 = r0;
    R2 = r2;
    next_command(c);
}
static void say_as_9(kr_ctx *c, uint32_t which) {  /* only character 9 does */
    spend(ROUTINE);
    if (AR6 != fighter_1 && AR6 != fighter_2) return;
    if ((AR6 == fighter_1 ? character_1 : character_2) == 9) play_from_list(c, SOUNDS_4, which);
    and_next(c);
}
PORT(8c0e0b20, 100100) { say_as_9(c, 26); }
PORT(8c0e0ba0, 100100) { say_as_9(c, 28); }

PORT(8c0dcac0, 40000) { spend(ROUTINE); shake(number()); next_command(c); }
PORT(8c0df3a0, 150000) { spend(ROUTINE); fighter_lands(c); and_next(c); }
PORT(8c0df3e0, 72) { spend(ROUTINE); AR0 = SELF->on_landing = FIGHTER_LANDS; next_command(c); }
PORT(8c0df620, 200000) { spend(ROUTINE); R0 = number(); bleed(c); and_next(c); }
PORT(8c0e0c20, 200000) { spend(ROUTINE); R0 = number(); for_opponent(c, 0x8C06C0E0u); and_next(c); }
PORT(8c0deac0, 11000) { spend(ROUTINE); R0 = number(); after_finish(0x8C0A59C0u); next_command(c); }
PORT(8c0deb20, 11000) { spend(ROUTINE); R0 = number(); after_finish(0x8C0A5900u); next_command(c); }
PORT(8c0e09e0, 9000) { spend(ROUTINE); F2 = 2.0f; watch_edge(); next_command(c); }

/* ---- to begin a move ------------------------------------------------------------------------------------------------------------------- */

/* Move R4: a number in its lowest byte, and bits that say in which list and whether he stops first. */
#define STANDS 0x8C0E5AE0u
void do_move(kr_ctx *c) {
    spend(ROUTINE);
    uint32_t move = R4;
    R0 = OBJECT(AR6)->state;
    if (R0 & 0x200) fighter_stand(AR6);
    static const struct { uint32_t bit; ref list; int stops; } lists[] = {
        {1, 0x000C9D7C, 1}, {2, 0x000CBECB, 1}, {4, 0x000CA420, 1}, {8, 0x000C9DD5, 0}, {32, 0x000C762C, 0}};
    R1 = move >> 16 & 0xFF;
    R4 = move & 0xFF;
    for (unsigned i = 0; i < sizeof lists / sizeof lists[0]; i++) {
        if (!(R1 & lists[i].bit)) continue;
        fighter_ready();
        if (lists[i].stops) fighter_stop(AR6);
        AR0 = *VIEW(uint32_t, lists[i].list + R4);
        set_flag(ZERO, !AR0);
        if (!AR0) break;
        port_go_on(c, AR0);
        return;
    }
    port_go_on(c, STANDS);
}
PORT(8c0e5680, 900) { do_move(c); }

/* States he can be put into, by number. */
void go_into(kr_ctx *c, uint32_t state) {
    R0 = state;
    spend(ROUTINE);
    AR0 = *VIEW(uint32_t, STATES + state);
    uint32_t routine = AR0;
    fighter_stop(AR6);
    if (state == 4 || state == 5 || state == 8 || state == 11) fighter_ready_kept();
    else fighter_ready();
    AR0 = routine;
    port_go_on(c, AR0);
}
PORT(8c103b20, 900) { go_into(c, R0); }

/* The same from another list, and then goes on in a routine, which is on top of the arcade's stack. */
void go_through(kr_ctx *c, uint32_t state) {
    R0 = state;
    spend(ROUTINE);
    AR1 = stack_pop();
    struct process *self = SELF;
    *EDIT(uint32_t, self->stack) = AR1;
    self->stack++;
    fighter_stop(AR6);
    fighter_ready();
    R0 = state;
    AR0 = *VIEW(uint32_t, 0x000C9DDAu + state);
    port_go_on(c, AR0);
}
PORT(8c103c40, 900) { go_through(c, R0); }
