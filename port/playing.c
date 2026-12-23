/* Playing an animation while a move waits for it.
 *
 * A move is a process, and these are routines it calls: each runs over many frames, and then the process goes on where it
 * was called from. A step of theirs lasts one frame. Animations play at one picture a frame, or two.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

typedef void player(kr_ctx *c);                    /* shows the next picture; carry is set at the end */

/* The animation is at its end: one frame more, and back. */
#define PLAY_OVER 0x8C098840u
static void play_over(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) process_return(c);
    else process_sleep(1, PLAY_OVER, 1);
}
PORT(8c098840, 72) { play_over(c); }

/* Shows the next picture, and goes on in the same routine unless it was the last. */
static void play_one(kr_ctx *c, player *play, uint32_t routine) {
    play(c);
    if (LEAVE) return;
    if (FLAGS & CARRY) play_over(c);
    else process_sleep(1, routine, 1);
}

/* It does not go on by itself any more. */
void animation_hold(void) { spend(ROUTINE); AR0 = AR6; object_stop(AR0); }

/* ---- to the end ------------------------------------------------------------------------------------------- */

static void play_to_end(kr_ctx *c, player *play, uint32_t routine) {
    spend(ROUTINE);
    if (!step_now()) animation_hold();
    play_one(c, play, routine);
}
static void to_end(kr_ctx *c) { play_to_end(c, frame_play, 0x8C098600u); }
static void to_end_fast(kr_ctx *c) { play_to_end(c, frame_play_fast, 0x8C0986C0u); }
static void to_begin(kr_ctx *c) { play_to_end(c, frame_play_back, 0x8C098780u); }
PORT(8c098600, 9300) { to_end(c); }
PORT(8c0986c0, 9300) { to_end_fast(c); }
PORT(8c098780, 9300) { to_begin(c); }

static void frame_noted(void) { spend(ROUTINE); R0 = (uint32_t)OBJECT(AR6)->frame; }
static void from_first(void) { spend(ROUTINE); R0 = 0; OBJECT(AR6)->frame = 0; }
void play_from_here(kr_ctx *c) { frame_noted(); to_end(c); }
void play_from_here_fast(kr_ctx *c) { frame_noted(); to_end_fast(c); }
void play_back_from_here(kr_ctx *c) { frame_noted(); to_begin(c); }
void play_from_first(kr_ctx *c) { from_first(); to_end(c); }
void play_fast(kr_ctx *c) { spend(ROUTINE); R0 = 0; to_end_fast(c); }
PORT(8c0974e0, 9400) { play_from_here(c); }
PORT(8c097f80, 9400) { play_fast(c); }
PORT(8c097f40, 9400) { play_from_here_fast(c); }
PORT(8c098240, 9400) { play_back_from_here(c); }
PORT(8c097560, 9400) { play_from_first(c); }

static void back_from(kr_ctx *c) { spend(ROUTINE); OBJECT(AR6)->frame = (int32_t)R0; to_begin(c); }
void play_back(kr_ctx *c) {                        /* all of it */
    spend(ROUTINE);
    AR0 = OBJECT(AR6)->animation;
    R0 = *VIEW(uint32_t, AR0 + 1) - 1;
    back_from(c);
}
PORT(8c098280, 9400) { back_from(c); }
PORT(8c098440, 9400) { play_back(c); }

/* ---- for R5 frames ------------------------------------------------------------------------------------------- */

void play_frames(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        animation_hold();
    } else if (--R5) {
        spend(44);
    } else {
        process_return(c);
        return;
    }
    play_one(c, frame_play, 0x8C098520u);
}
PORT(8c098520, 9400) { play_frames(c); }

void play_back_frames(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        if (!--R5) {
            process_return(c);
            return;
        }
        spend(35);
    }
    play_one(c, frame_play_back, 0x8C0982C0u);
}
PORT(8c0982c0, 9400) { play_back_frames(c); }

/* The same picture for all of them. */
void show_frame_for(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        if (!--R5) {
            process_return(c);
            return;
        }
        spend(35);
    }
    frame_go(c, R5);
    if (!LEAVE) process_sleep(1, 0x8C096620u, 1);
}
PORT(8c096620, 9400) { show_frame_for(c); }

/* ---- up to frame R5 --------------------------------------------------------------------------------------------- */

void play_until(kr_ctx *c) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step > 1) {
        process_return(c);
        return;
    }
    if (step) {
        R1 = (uint32_t)OBJECT(AR6)->frame;
        if ((int32_t)R1 >= (int32_t)R5) {
            frame_show(c);
            if (!LEAVE) process_sleep(1, 0x8C0975A0u, 2);
            return;
        }
        spend(45);
    }
    play_one(c, frame_play, 0x8C0975A0u);
}
void play_from_first_until(kr_ctx *c) { from_first(); play_until(c); }
PORT(8c0975a0, 9400) { play_until(c); }
PORT(8c097520, 9400) { play_from_first_until(c); }

void play_until_fast(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now() > 1) {
        process_return(c);
        return;
    }
    frame_play_fast(c);
    if (LEAVE) return;
    if (FLAGS & CARRY) {
        play_over(c);
        return;
    }
    R0 = (uint32_t)OBJECT(AR6)->frame;
    if ((int32_t)R0 >= (int32_t)R5) {
        frame_go(c, R5);
        if (!LEAVE) process_sleep(1, 0x8C098040u, 2);
        return;
    }
    process_sleep(1, 0x8C098040u, 1);
}
PORT(8c098040, 18400) { play_until_fast(c); }

void play_back_until(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        animation_hold();
    } else {
        R1 = (uint32_t)OBJECT(AR6)->frame;
        if ((int32_t)R1 <= (int32_t)R5) {
            process_return(c);
            return;
        }
        spend(52);
    }
    play_one(c, frame_play_back, 0x8C098140u);
}
PORT(8c098140, 9400) { play_back_until(c); }

/* ---- at half the pace --------------------------------------------------------------------------------------------- */

static void back_with_end(kr_ctx *c) { spend(ROUTINE); process_return(c); }
static void back_at_end(kr_ctx *c) { spend(ROUTINE); FLAGS |= CARRY; back_with_end(c); }
PORT(8c098940, 48) { back_with_end(c); }
PORT(8c098900, 72) { back_at_end(c); }

/* One picture, and one half way to the next. Carry is set if there is no next. */
#define HALF_PACE 0x8C097D00u
static void one_and_a_half(kr_ctx *c) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        frame_show(c);
        if (!LEAVE) process_sleep(1, HALF_PACE, 1);
        return;
    case 1:
        R1 = (uint32_t)OBJECT(AR6)->frame + 1;
        AR4 = OBJECT(AR6)->animation;
        if ((int32_t)R1 >= (int32_t)*VIEW(uint32_t, AR4 + 1)) {
            back_at_end(c);
            return;
        }
        F0 = 0.5f;
        object_blend();
        process_sleep(1, HALF_PACE, 2);
        return;
    default:
        FLAGS &= ~(uint32_t)CARRY;
        process_return(c);
    }
}
PORT(8c097d00, 20100) { one_and_a_half(c); }
void play_faster_until(kr_ctx *c) {                /* that way until picture R5 */
    spend(ROUTINE);
    if (step_now()) {
        if (FLAGS & CARRY) {
            back_with_end(c);
            return;
        }
        frame_next();
        R1 = (uint32_t)OBJECT(AR6)->frame;
        if ((int32_t)R1 >= (int32_t)R5) {
            frame_show(c);
            if (!LEAVE) process_return(c);
            return;
        }
        spend(84);
    }
    process_call(c, one_and_a_half, 0x8C097A60u, 1);
}
PORT(8c097a60, 20100) { play_faster_until(c); }

void show_last(kr_ctx *c) {
    spend(ROUTINE);
    AR0 = OBJECT(AR6)->animation;
    R0 = *VIEW(uint32_t, AR0 + 1) - 1;
    frame_go(c, R0);
}
PORT(8c098d60, 9300) { show_last(c); }

/* The next picture. The last one stays. */
void frame_go_on(kr_ctx *c) {
    spend(ROUTINE);
    AR0 = OBJECT(AR6)->animation;
    R0 = (uint32_t)OBJECT(AR6)->frame + 1;
    if ((int32_t)R0 >= VIEW(struct animation, AR0)->count) show_last(c);
    else frame_go(c, R0);
}
PORT(8c098c00, 9400) { frame_go_on(c); }

void play_slowly_on(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        if (!(FLAGS & CARRY)) frame_next();
        if (FLAGS & CARRY) {
            show_last(c);
            if (!LEAVE) process_return(c);
            return;
        }
        spend(71);
    }
    process_call(c, one_and_a_half, 0x8C0977A0u, 1);
}
void play_slowly(kr_ctx *c) { from_first(); play_slowly_on(c); }
PORT(8c0977a0, 20300) { play_slowly_on(c); }
PORT(8c097760, 20300) { play_slowly(c); }

/* For R5 pictures. */
void play_slowly_frames(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        if (FLAGS & CARRY || !--R5) {
            back_with_end(c);
            return;
        }
        AR0 = OBJECT(AR6)->animation;
        frame_next();
        if (FLAGS & CARRY) {
            process_return(c);
            return;
        }
        spend(92);
    }
    process_call(c, one_and_a_half, 0x8C097BC0u, 1);
}
PORT(8c097bc0, 20300) { play_slowly_frames(c); }

/* ---- from one animation into another --------------------------------------------------------------------------------- */

/* From how he stands into picture R5 of AR4, R6 of the way more in each frame, beginning at R7. AR5 is a routine to call
 * every frame, or 0. */
static void blend_begin(kr_ctx *c) {
    spend(ROUTINE);
    animation_hold();
    AR0 = OBJECT(AR6)->animation;
    int32_t count = *VIEW(int32_t, AR0 + 1);
    R0 = (uint32_t)OBJECT(AR6)->frame;
    if ((int32_t)R0 >= count) R0 = (uint32_t)(count - 1);
    OBJECT(AR6)->frame = (int32_t)R0;
    frame_show(c);
}
PORT(8c0972e0, 9200) { blend_begin(c); }

void blend_into(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        blend_begin(c);
        if (LEAVE) return;
    } else {
        F7 = F6 + F7;
        if (F7 > 1.0f) {
            process_return(c);
            return;
        }
        spend(46);
    }
    R0 = R7;
    R1 = R5;
    object_blend();
    if (AR5) port_call(c, AR5);
    if (!LEAVE) process_sleep(1, 0x8C097200u, 1);
}
PORT(8c097200, 30000) { blend_into(c); }

/* Two pictures of animation AR5 a frame, but shown one after the other. */
void play_new_fast(kr_ctx *c) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step > 1) {
        process_return(c);
        return;
    }
    if (!step) {
        animation_hold();
        R0 = 0;
        OBJECT(AR6)->frame = 0;
    }
    for (int i = 0; i < 2; i++) {
        frame_run_new(c);
        if (LEAVE) return;
        if (FLAGS & ZERO) {
            process_sleep(1, 0x8C0963E0u, 2);
            return;
        }
    }
    process_sleep(1, 0x8C0963E0u, 1);
}
PORT(8c0963e0, 18500) { play_new_fast(c); }

/* The number of the next picture. Zero is set if there is none. */
void frame_count_up(void) {
    spend(ROUTINE);
    struct object *o = OBJECT(AR6);
    R0 = (uint32_t)++o->frame;
    AR0 = o->animation;
    set_flag(ZERO, *VIEW(int32_t, AR0 + 1) == o->frame);
}
PORT(8c0967c0, 24) { (void)c; frame_count_up(); }

/* A new one, from the beginning or back from its end. */
void play_from_frame(kr_ctx *c) { spend(ROUTINE); OBJECT(AR6)->frame = (int32_t)R1; to_end(c); }
void play_from_next(kr_ctx *c) { spend(ROUTINE); R1 = (uint32_t)OBJECT(AR6)->frame + 1; play_from_frame(c); }
void play_new(kr_ctx *c) { spend(ROUTINE); R1 = 0; OBJECT(AR6)->animation = AR1; play_from_frame(c); }
void play_new_back(kr_ctx *c) { spend(ROUTINE); OBJECT(AR6)->animation = AR1; play_back(c); }
void play_three(kr_ctx *c) { spend(ROUTINE); R5 = 3; play_frames(c); }
PORT(8c097720, 9400) { play_from_frame(c); }
PORT(8c0974a0, 9500) { play_from_next(c); }
PORT(8c0976c0, 9500) { play_new(c); }
PORT(8c098400, 9500) { play_new_back(c); }
PORT(8c097480, 9500) { play_three(c); }
void show_last_of(kr_ctx *c, ref animation) {
    spend(ROUTINE);
    AR0 = OBJECT(AR6)->animation = animation;
    show_last(c);
}
PORT(8c0a8160, 9400) { show_last_of(c, c->r[4]); }
void show_first(kr_ctx *c) { spend(ROUTINE); R0 = 0; frame_go(c, 0); }
PORT(8c098e40, 9200) { show_first(c); }
void changes_to_ar1(void) { spend(ROUTINE); OBJECT(AR6)->animation = AR1; }
void show_last_picture(kr_ctx *c, ref animation) { AR1 = animation; changes_to_ar1(); show_last(c); }
void show_first_picture(kr_ctx *c, ref animation) { AR1 = animation; changes_to_ar1(); show_first(c); }
PORT(8c098d20, 9400) { changes_to_ar1(); show_last(c); }
PORT(8c098dc0, 9200) { changes_to_ar1(); frame_go(c, R0); }
PORT(8c098e00, 9300) { changes_to_ar1(); show_first(c); }
PORT(8c096a20, 9400) { spend(ROUTINE); AR3 = HALVED(c->r[4]); AR0 = *VIEW(ref, AR3++); OBJECT(AR6)->animation = AR0; show_last(c); }

/* The next picture of AR5, and then on in the routine on top of the arcade's stack: zero says that it was the last. */
#define ONE_NEW 0x8C096940u
void show_one_new(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        AR4 = stack_pop();
        frame_run_new(c);
        if (!LEAVE) process_sleep(1, ONE_NEW, 1);
        return;
    }
    R0 = (uint32_t)OBJECT(AR6)->frame;
    AR5 = OBJECT(AR6)->animation;
    set_flag(ZERO, *VIEW(uint32_t, AR5 + 1) == R0);
    port_go_on(c, AR4);
}
PORT(8c096940, 9200) { show_one_new(c); }

/* From how he stands into his own way to stand. AR5 is a routine to call every frame, or 0. */
void blend_into_stand(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        blend_begin(c);
        if (LEAVE) return;
        AR4 = own_animations();
    } else {
        F7 = F6 + F7;
        if (F7 > 1.0f) {
            process_return(c);
            return;
        }
        spend(52);
    }
    R0 = R7;
    R1 = 0;
    object_blend();
    REGISTER(0x8C2F30D0u) = AR5;
    if (AR5) port_call(c, AR5);
    if (!LEAVE) process_sleep(1, 0x8C097360u, 1);
}
PORT(8c097360, 120000) { blend_into_stand(c); }

/* The same into picture R4 of animation AR4. */
void blend_to(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        frame_show(c);
        if (LEAVE) return;
        F7 = 0.0f;
    } else if (1.0f > F7) {
        spend(41);
    } else {
        process_return(c);
        return;
    }
    F7 = F6 + F7;
    if (!(1.0f > F7)) F7 = 1.0f;
    R0 = R7;
    R1 = R4;
    object_blend();
    process_sleep(1, 0x8C138620u, 1);
}
PORT(8c138620, 29000) { blend_to(c); }

/* ---- waiting ---------------------------------------------------------------------------------------------------------- */

/* Nothing more happens in this process, until another one gives it something to do. */
void wait_forever(void) {
    spend(ROUTINE);
    step_now();
    process_sleep(40, WAIT_FOREVER, 1);
}
PORT(8c0a5700, 24) { (void)c; wait_forever(); }

/* Until he is as high as R6, or does not rise any more. The arcade's stack has the routine to go on with. Heights are
 * negative. */
void wait_for_height(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        AR4 = stack_pop();
    } else {
        F0 = OBJECT(AR6)->position.y;
        if (!(F6 > F0)) {
            port_go_on(c, AR4);
            return;
        }
        spend(36);
    }
    process_sleep(1, 0x8C137880u, 1);
}
PORT(8c137880, 100) { wait_for_height(c); }
void wait_to_fall(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        AR4 = stack_pop();
    } else {
        F0 = OBJECT(AR6)->velocity.y;
        if (!(0.0f > F0)) {
            port_go_on(c, AR4);
            return;
        }
        spend(35);
    }
    process_sleep(1, 0x8C137940u, 1);
}
PORT(8c137940, 100) { wait_to_fall(c); }

/* These return when it is so. */
void wait_until_rising(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        F0 = OBJECT(AR6)->velocity.y;
        if (0.0f > F0) {
            process_return(c);
            return;
        }
        spend(23);
    }
    process_sleep(1, 0x8C137A00u, 1);
}
PORT(8c137a00, 100) { wait_until_rising(c); }
static void glow_until(kr_ctx *c, int higher, uint32_t routine) {
    spend(ROUTINE);
    if (step_now()) {
        glow_add(0x201000);
        glow_from(AR6);
        F0 = OBJECT(AR6)->position.y;
        if (!(higher ? F6 > F0 : F0 > F6)) {
            process_return(c);
            return;
        }
        spend(31);
    }
    process_sleep(1, routine, 1);
}
void glow_until_lower(kr_ctx *c) { glow_until(c, 1, 0x8C137AA0u); }
PORT(8c137aa0, 300) { glow_until_lower(c); }
void glow_while_above(kr_ctx *c) { glow_until(c, 0, 0x8C137B60u); }
PORT(8c137b60, 300) { glow_while_above(c); }

/* Takes R6 off the number at AR5 in every frame, until it is not above R7. */
PORT(8c139b40, 100) {
    spend(ROUTINE);
    if (step_now()) {
        F0 = *EDIT(float, AR5) = *VIEW(float, AR5) - F6;
        if (!(F0 > F7)) {
            process_return(c);
            return;
        }
        spend(29);
    }
    process_sleep(1, 0x8C139B40u, 1);
}

/* The new animation AR5, for R5 pictures or to its end. */
static void new_picture(kr_ctx *c) { spend(ROUTINE); stack_push(0x8C096580u); show_one_new(c); }
void play_new_frames(kr_ctx *c) { spend(ROUTINE); animation_hold(); new_picture(c); }
PORT(8c096540, 9400) { new_picture(c); }
PORT(8c096500, 9600) { play_new_frames(c); }
PORT(8c096580, 9400) {
    spend(ROUTINE);
    if (!(FLAGS & ZERO) && --R5) new_picture(c);
    else process_return(c);
}

/* The new animation AR5 to its end. */
static void new_to_end(kr_ctx *c) { spend(ROUTINE); stack_push(0x8C0962A0u); show_one_new(c); }
PORT(8c096260, 9400) { new_to_end(c); }
PORT(8c0962a0, 9500) { spend(ROUTINE); if (FLAGS & ZERO) process_return(c); else new_to_end(c); }
static void hold_and_new(kr_ctx *c) { spend(ROUTINE); animation_hold(); new_to_end(c); }
PORT(8c096220, 9500) { hold_and_new(c); }
PORT(8c0962e0, 9500) { hold_and_new(c); }
static void new_from(kr_ctx *c, uint32_t frame) { spend(ROUTINE); OBJECT(AR6)->frame = (int32_t)(R0 = frame); hold_and_new(c); }
PORT(8c0961e0, 9600) { new_from(c, R0); }
void play_new_from_first(kr_ctx *c) { spend(ROUTINE); OBJECT(AR6)->animation = AR5; new_from(c, 0); }
PORT(8c096180, 9600) { play_new_from_first(c); }
PORT(8c096320, 9600) {                             /* which one stands behind the call, with its first picture */
    spend(ROUTINE);
    AR3 = stack_pop();
    AR5 = *VIEW(ref, AR3++);
    OBJECT(AR6)->animation = AR5;
    R0 = *VIEW(uint32_t, AR3++);
    OBJECT(AR6)->frame = (int32_t)R0;
    AR0 = SELF->stack;
    *EDIT(uint32_t, AR0) = AR3;
    SELF->stack = ++AR0;
    hold_and_new(c);
}
static void new_for(kr_ctx *c, uint32_t less) {
    spend(ROUTINE);
    animation_hold();
    R5 = *VIEW(uint32_t, AR5 + 1) - less;
    show_frame_for(c);
}
PORT(8c0965c0, 9500) { new_for(c, 1); }
PORT(8c0966c0, 9500) { new_for(c, 2); }
PORT(8c096720, 9400) {                             /* R5 pictures backwards, while it stands still in between */
    spend(ROUTINE);
    if (step_now()) {
        if (!--R5) {
            process_return(c);
            return;
        }
        spend(35);
    }
    frame_run_back(c);
    if (!LEAVE) process_sleep(1, 0x8C096720u, 1);
}

/* To the end, whose last R1 pictures run over into the first of it: for one that goes round. */
PORT(8c096ba0, 20000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step == 0) {
        R3 = R1;
        SELF->spare[3] = R3;
        F1 = (float)(int32_t)R1;
        F0 = divide_of(100.0f, F1);
        F6 = F0 = F0 * 0.01f;
        AR0 = OBJECT(AR6)->animation;
        R5 = *VIEW(uint32_t, AR0 + 1) - R3 - 1;
        process_call(c, play_until, 0x8C096BA0u, 1);
        return;
    }
    if (step == 1) {
        F7 = F6;
        R5 = 0;
        R0 = (uint32_t)OBJECT(AR6)->frame;
    } else {
        R5++;
        F7 = F6 + F7;
        R0 = (uint32_t)OBJECT(AR6)->frame;
        AR0 = OBJECT(AR6)->animation;
        R0++;
        R1 = *VIEW(uint32_t, AR0 + 1);
        if ((int32_t)R0 >= (int32_t)R1) {
            R3 = SELF->spare[3];
            OBJECT(AR6)->frame = (int32_t)R3;
            process_return(c);
            return;
        }
        spend(65);
    }
    OBJECT(AR6)->frame = (int32_t)R0;
    R1 = R5;
    F0 = F7;
    object_blend();
    if (!LEAVE) process_sleep(1, 0x8C096BA0u, 2);
}

/* Picture R1 and on, while the computer may already begin something else. */
#define PLAYS_ON 0x8C096FC0u
static void one_or_thinks(kr_ctx *c);
static void plays_on(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) one_or_thinks(c);
    else process_sleep(1, PLAYS_ON, 1);
}
PORT(8c096fc0, 9500) { plays_on(c); }
static void goes_on(kr_ctx *c) {                   /* a player's stick begins it by itself */
    if (is_human(AR6)) {
        plays_on(c);
    } else {
        stack_push(PLAYS_ON);
        look_and_go_on(c);
    }
}
static void one_or_thinks(kr_ctx *c) {
    spend(ROUTINE);
    frame_play(c);
    if (LEAVE) return;
    if (FLAGS & CARRY) play_over(c);
    else goes_on(c);
}
PORT(8c096e40, 9500) { one_or_thinks(c); }
void play_or_think(kr_ctx *c) { spend(ROUTINE); animation_hold(); OBJECT(AR6)->frame = (int32_t)R1; one_or_thinks(c); }
PORT(8c096de0, 9600) { play_or_think(c); }

/* The same, and the stick may too. */
#define BY_STICK_THEN 0x8C31B7E8u
void play_unless_moved(kr_ctx *c);
static void one_unless_moved(kr_ctx *c) {
    spend(ROUTINE);
    frame_play(c);
    if (LEAVE) return;
    if (FLAGS & CARRY) {
        play_over(c);
        return;
    }
    by_stick(c, BY_STICK_THEN);
    if (!LEAVE) goes_on(c);
}
PORT(8c096f20, 120000) { one_unless_moved(c); }
void play_unless_moved(kr_ctx *c) { spend(ROUTINE); animation_hold(); OBJECT(AR6)->frame = (int32_t)R1; one_unless_moved(c); }
PORT(8c096ec0, 120000) { play_unless_moved(c); }
