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
static void hold(void) { spend(ROUTINE); AR0 = AR6; object_stop(AR0); }

/* ---- to the end ------------------------------------------------------------------------------------------- */

static void play_to_end(kr_ctx *c, player *play, uint32_t routine) {
    spend(ROUTINE);
    if (!step_now()) hold();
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
PORT(8c0974e0, 9400) { play_from_here(c); }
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
        hold();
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
        hold();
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

static void show_last(kr_ctx *c) {
    spend(ROUTINE);
    AR0 = OBJECT(AR6)->animation;
    R0 = *VIEW(uint32_t, AR0 + 1) - 1;
    frame_go(c, R0);
}
PORT(8c098d60, 9300) { show_last(c); }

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
    hold();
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
        hold();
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
