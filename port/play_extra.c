/* Animation entry points for a scene, including reverse playback with in-between poses.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

/* The director left a pointer to the animation and its frame number on the stack. */
PORT(8c096a80, 9500) {
    spend(ROUTINE);
    AR4 = stack_pop();
    AR1 = *VIEW(ref, AR4);
    R0 = *VIEW(uint32_t, AR4 + 1);
    AR4 += 2;
    changes_to_ar1();
    frame_go(c, R0);
}

/* Unlike blend_into, this takes its starting pose from another animation.
 * Keep the animation and frame in the object, and pass just the pose in AR3. */
PORT(8c097020, 4000000) {
    spend(ROUTINE);
    if (!step_now()) {
        struct object *body = OBJECT(AR6);
        const ref animation = body->animation;
        const int32_t frame = body->frame;
        R0 = 0;
        AR1 = AR4;
        object_animate(AR6, AR1, 0);
        if (LEAVE) return;
        body->frame = frame;
        body->animation = R0 = animation;
        R4 = body->pose;
        animation_hold();
        if (LEAVE) return;
        AR0 = body->animation;
    } else {
        F7 = F6 + F7;
        if (F7 > 1.0f) {
            process_return(c);
            return;
        }
        spend(59);
    }
    R0 = R7;
    R1 = R5;
    AR3 = R4;
    port_call(c, 0x8C0693A0u);
    if (LEAVE) return;
    if (AR5) port_call_at(c, AR5, 0x8C097134u);
    if (!LEAVE) process_sleep(1, 0x8C097020u, 1);
}

static void at_end(kr_ctx *c) {
    spend(2 * ROUTINE);
    FLAGS |= CARRY;
    process_return(c);
}

static void previous_pose(kr_ctx *c) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        frame_show(c);
        if (!LEAVE) process_sleep(1, 0x8C097E20u, 1);
        return;
    case 1:
        R1 = (uint32_t)OBJECT(AR6)->frame - 1;
        if ((int32_t)R1 < 0) {
            at_end(c);
            return;
        }
        F0 = 0.5f;
        object_blend();
        if (!LEAVE) process_sleep(1, 0x8C097E20u, 2);
        return;
    default:
        FLAGS &= ~(uint32_t)CARRY;
        process_return(c);
        return;
    }
}
PORT(8c097e20, 20100) { previous_pose(c); }

/* Backwards from the last frame, two ticks per frame. The stop index
 * is unsigned in the original. */
static void play_in_reverse(kr_ctx *c) {
    spend(ROUTINE);
    struct object *body = OBJECT(AR6);
    if (!step_now()) {
        AR5 = body->animation;
        R0 = (uint32_t)VIEW(struct animation, AR5)->count - 1;
        body->frame = (int32_t)R0;
    } else {
        R0 = (uint32_t)body->frame - 1;
        body->frame = (int32_t)R0;
        if (R5 >= R0) {
            process_return(c);
            return;
        }
        spend(72);
    }
    process_call(c, previous_pose, 0x8C097920u, 1);
}
PORT(8c097920, 20300) { play_in_reverse(c); }
PORT(8c0978c0, 20400) { spend(ROUTINE); R5 = 0; play_in_reverse(c); }
PORT(8c0978e0, 20400) { spend(ROUTINE); ++R5; play_in_reverse(c); }

PORT(8c097fa0, 9400) {
    OBJECT(AR6)->animation = AR1;
    play_from_here_fast(c);
}
PORT(8c098000, 9400) { play_from_here_fast(c); }
PORT(8c098380, 9600) {
    spend(ROUTINE);
    OBJECT(AR6)->animation = AR1;
    animation_hold();
    if (LEAVE) return;
    AR0 = OBJECT(AR6)->animation;
    R0 = (uint32_t)VIEW(struct animation, AR0)->count - 2;
    port_go_on(c, 0x8C098280u);
}

static void after_picture(kr_ctx *c, int last) {
    spend(ROUTINE);
    if (!step_now()) {
        process_sleep(1, last ? 0x8C0988A0u : 0x8C098960u, 1);
    } else if (last) {
        at_end(c);
    } else {
        FLAGS &= ~(uint32_t)CARRY;
        process_return(c);
    }
}
PORT(8c0988a0, 96) { after_picture(c, 1); }
PORT(8c098960, 48) { after_picture(c, 0); }
PORT(8c0984a0, 9300) {
    spend(ROUTINE);
    OBJECT(AR6)->frame = (int32_t)R0;
    frame_play(c);
    if (!LEAVE) after_picture(c, FLAGS & CARRY);
}
