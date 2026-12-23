/* The characters' special moves that strike: those that do_move finds in the list with bit 4.
 *
 * Each character has two to five moves in this list or in the one with bit 2, whose missiles are in shots.c. Here he is
 * his own missile: he slides, spins or flies at the opponent. If the opponent blocks, he bounces off.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

/* ---- what several of them do --------------------------------------------------------------------------------------- */

/* A move that a script has the rest of. */
static void move_script(kr_ctx *c, uint32_t what, uint32_t script) {
    spend(ROUTINE);
    doing(what);
    do_script(c, script);
}
static void script(kr_ctx *c, uint32_t address) { spend(ROUTINE); do_script(c, address); }

/* What the end of such a script comes back to. */
static void lands_and_over(kr_ctx *c, uint32_t routine) {
    spend(ROUTINE);
    if (step_now()) move_over(c);
    else process_call(c, landing, routine, 1);
}
static void arm_back_and_over(kr_ctx *c, uint32_t routine) {
    spend(ROUTINE);
    if (step_now()) move_over(c);
    else process_call(c, play_back, routine, 1);
}

/* The stick moves him a little to its side meanwhile. F7 is how much. */
void steered(void) {
    spend(ROUTINE);
    F6 = 0.0f;
    test_left_held();
    if (FLAGS & CARRY) F6 = -0.1f;
    test_right_held();
    if (FLAGS & CARRY) F6 = 0.1f;
    F6 = F7 * F6;
    go_right(F0 = F6);
}
PORT(8c141780, 600) { (void)c; steered(); }

/* For R5 frames he only gets slower (for process_call). */
void slows_down(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        if (!--R5) {
            process_return(c);
            return;
        }
        spend(34);
    }
    doing(0x100F);
    speed_up(F0 = 0.9f);
    process_sleep(1, 0x8C1404C0u, 1);
}
PORT(8c1404c0, 200) { slows_down(c); }
#define SLOWER 0x8C114020u                          /* a hook */
PORT(8c114020, 100) { (void)c; spend(ROUTINE); speed_up(F0 = 0.9f); }

/* Until he is higher than R4, or lower (for process_call). */
void until_higher(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        F0 = OBJECT(AR6)->position.y;
        if (!(F0 > F4)) {
            process_return(c);
            return;
        }
        spend(24);
    }
    process_sleep(1, 0x8C11A2A0u, 1);
}
PORT(8c11a2a0, 200) { until_higher(c); }
void until_lower(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        F0 = OBJECT(AR6)->position.y;
        if (!(F4 > F0)) {
            process_return(c);
            return;
        }
        spend(24);
    }
    process_sleep(1, 0x8C11A340u, 1);
}
PORT(8c11a340, 200) { until_lower(c); }

/* Where the opponent is: F0 and F1. And to the far side of a place, if the arena has room there. */
void opponent_place(void) {
    spend(ROUTINE);
    AR0 = SELF->opponent;
    F0 = OBJECT(AR0)->position.x;
    F1 = OBJECT(AR0)->position.z;
}
PORT(8c11a520, 24) { (void)c; opponent_place(); }
static void appear_behind(void) {
    spend(ROUTINE);
    float x = F0, z = F1;
    direction_to_opponent();
    F0 = x = F4 + x;
    F1 = z = F5 + z;
    F2 = F4 + x;
    F3 = F5 + z;
    F2 = F2 * F2;
    F3 = F3 * F3 + F2;
    F2 = 5.0f * 5.0f;
    int room = F2 > F3;
    if (room) {
        F2 = x * x;
        F3 = z * z + F2;
        F2 = edge - 20.0f;
        room = F2 > F3;
    }
    if (!room) {
        F0 = F0 - F4;
        F1 = F1 - F5;
        F0 = F0 - F4;
        F1 = F1 - F5;
    }
    OBJECT(AR6)->position.x = F0;
    OBJECT(AR6)->position.z = F1;
}
PORT(8c11a3e0, 200) { (void)c; appear_behind(); }

/* He is blocked, and thrown back in a wide arc. */
static void tumbles(kr_ctx *c) {
    spend(ROUTINE);
    show_last_picture(c, SOMERSAULT);
    F7 = OBJECT(AR6)->spin.x = -0.3f;
    shift_height(F0 = 0.2f);
    set_hook(0x8C102EC0u);
}
PORT(8c116580, 10000) { tumbles(c); }
static void on_his_feet_script(kr_ctx *c, uint32_t address) {
    spend(ROUTINE);
    object_stop_turning(AR6);
    look_straight();
    face_opponent();
    do_script(c, address);
}
static void until_nearly_down(kr_ctx *c, uint32_t then) {
    spend(ROUTINE);
    F6 = -2.5f;
    stack_push(then);
    wait_for_height(c);
}
static void falls(kr_ctx *c, uint32_t then) { stack_push(then); wait_to_fall(c); }
static void both_apart(kr_ctx *c, float speed) {
    doing(0x1011);
    finish_timer = R0 = 5;
    F0 = speed;
    F1 = 0.0f;
    before_opponent(c);
}
static void bounce(kr_ctx *c) { spend(ROUTINE); tumbles(c); falls(c, 0x8C119520u); }
PORT(8c1194c0, 20000) { bounce(c); }
PORT(8c119520, 200) { until_nearly_down(c, 0x8C119560u); }
PORT(8c119560, 10000) { on_his_feet_script(c, 0x8C329030u); }
PORT(8c1195c0, 100000) { lands_and_over(c, 0x8C1195C0u); }
static void bounce_off_low(kr_ctx *c) {
    spend(ROUTINE);
    both_apart(c, 0.5f);
    if (LEAVE) return;
    leap(-0.01f, -0.1f, 0.007f);
    bounce(c);
}
void bounce_off(kr_ctx *c) {
    spend(ROUTINE);
    both_apart(c, 0.5f);
    if (LEAVE) return;
    leap(-0.01f, -0.13f, 0.007f);
    bounce(c);
}
static void bounce_off_flat(kr_ctx *c) {
    spend(ROUTINE);
    both_apart(c, 0.5f);
    if (LEAVE) return;
    leap(-0.0075f, -0.075f, 0.007f);
    falls(c, 0x8C119520u);
}
PORT(8c119380, 100000) { bounce_off_low(c); }
PORT(8c119420, 100000) { bounce_off(c); }
PORT(8c11d140, 100000) { bounce_off_flat(c); }

static void slower_ahead(void) { spend(ROUTINE); F0 = OBJECT(AR6)->velocity.x = OBJECT(AR6)->velocity.x * 0.6f; }
PORT(8c116620, 24) { (void)c; slower_ahead(); }
void bounce_off_far(kr_ctx *c) {
    spend(ROUTINE);
    doing(0x1010);
    clear_hook();
    finish_timer = R0 = 5;
    F0 = 0.5f;
    F1 = 0.0f;
    before_opponent(c);
    if (LEAVE) return;
    leap(-0.05f, -0.14f, 0.0055f);
    R0 = SELF->character;
    if (R0 == REIKO) slower_ahead();
    if (R0 == CAGE) slower_ahead();
    if (R0 == JAREK) slower_ahead();
    if (R0 == TANYA) slower_ahead();
    tumbles(c);
    falls(c, 0x8C116420u);
}
PORT(8c1162e0, 100000) { bounce_off_far(c); }
PORT(8c116420, 200) { until_nearly_down(c, 0x8C116460u); }
PORT(8c116460, 10000) { on_his_feet_script(c, 0x8C328D44u); }
PORT(8c1164c0, 100000) { lands_and_over(c, 0x8C1164C0u); }

/* A blow that shakes both of them: a push on the opponent, four frames each way (for process_call). */
static void jolt(kr_ctx *c, uint32_t routine, float up) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        F0 = 0.3f;
        F1 = up;
        opponent_in_front();
        put_velocity_aside();
        process_sleep(4, routine, 1);
        break;
    case 1:
        take_velocity_back();
        speed_up(F0 = 0.9f);
        process_sleep(4, routine, 2);
        break;
    default:
        R5 = 17;
        frame_go(c, 17);
        if (!LEAVE) process_return(c);
    }
}

/* ---- Scorpion: gone on one side, and there from the other (40000) ------------------------------------------------------ */

PORT(8c1190e0, 10000) {
    spend(ROUTINE);
    R0 = SELF->spare[6] = 1028;
    doing(521);
    face_away();
    state_set(0x40);
    do_script(c, 0x8C328FECu);
}
/* While he flies off, a hook waits until he is far enough out, or stands still, and puts him on the other side of the
 * opponent, from where he flies on towards him. */
static void to_place_near(kr_ctx *c) {             /* F1 steps from the opponent, or right to him if that is outside */
    spend(ROUTINE);
    F4 = F4 * F1;
    F5 = F5 * F1;
    AR0 = SELF->opponent;
    F0 = OBJECT(AR0)->position.x;
    F1 = OBJECT(AR0)->position.z;
    F0 = F4 + F0;
    F1 = F5 + F1;
    OBJECT(AR6)->position.x = F0;
    OBJECT(AR6)->position.z = F1;
    F2 = F0 * F0;
    F3 = F1 * F1 + F2;
    F2 = edge;
    if (F3 > F2) {
        AR0 = SELF->opponent;
        F0 = OBJECT(AR0)->position.x;
        F1 = OBJECT(AR0)->position.z;
        OBJECT(AR6)->position.x = F0;
        OBJECT(AR6)->position.z = F1;
    }
    show_last(c);
    if (LEAVE) return;
    go_towards(F0 = -0.15f);
    AR7 = stack_pop();
    clear_hook();
}
PORT(8c119880, 20000) { to_place_near(c); }
static void to_other_side(kr_ctx *c) {
    spend(ROUTINE);
    stack_push(AR7);
    AR7 = AR6 == fighter_2 ? fighter_2_process : fighter_1_process;
    direction_to_opponent();
    float far = F0 = apart;
    F1 = 2.4f;
    if (!(far > 4.0f)) {
        F0 = far - 4.0f;
        if (0.0f > F0) F0 = -F0;
        F1 = F0 + 2.4f;
    }
    to_place_near(c);
}
PORT(8c1197c0, 20000) { to_other_side(c); }
PORT(8c119680, 30000) {
    spend(ROUTINE);
    AR0 = AR6;
    off_centre(AR0);
    if (!(F0 > 0.35f)) {
        AR0 = REF(0x8C3162ACu);
        AR1 = REF(0x8C3162B0u);
        if (AR6 != fighter_1) AR0 = REF(0x8C3162B0u);
        F0 = *VIEW(float, AR0);
        F1 = edge - 5.0f;
        if (!(F0 > F1)) {
            F0 = apart;
            F1 = 5.9f;
            if (F1 > F0) {
                F0 = OBJECT(AR6)->velocity.x;
                F1 = OBJECT(AR6)->velocity.z + F0;
                if (F1 != 0.0f) {
                    AR0 = OBJECT(AR6)->animation;
                    R0 = (uint32_t)OBJECT(AR6)->frame;
                    if ((int32_t)R0 <= VIEW(struct animation, AR0)->count) frame_play(c);
                    return;
                }
            }
        }
    }
    to_other_side(c);
}
#define FLIES_ON 0x8C119160u
PORT(8c119160, 200000) {
    spend(ROUTINE);
    if (!step_now()) {
        happens_now(1);
        process_sleep(1, FLIES_ON, 1);
        return;
    }
    R0 = OBJECT(AR6)->hook;
    if (R0) {
        spend(31);
        process_sleep(1, FLIES_ON, 1);
        return;
    }
    face_opponent();
    tries_from_air(c, 0x8C329018u);
}
PORT(8c119240, 100000) {                           /* he has hit */
    spend(ROUTINE);
    if (!step_now()) {
        state_clear(0x40);
        if (R7 == 1) {
            bounce_off(c);
            return;
        }
        fighter_stop(AR6);
        process_sleep(6, 0x8C119240u, 1);
        return;
    }
    F0 = OBJECT(AR6)->fall = 0.1f;
    stack_push(0x8C119340u);
    wait_to_land(c);
}
PORT(8c119340, 300000) { spend(ROUTINE); face_opponent(); move_over(c); }

/* ---- Sub-Zero: a copy of himself made of ice (40001), and a slide (40002) ------------------------------------------------- */

enum { ICE = 0x00162BC9, ICE_CLONE = 115 };        /* its model, and its kind */
#define LEAPS_BACK 0x8C1189A0u
static void leaps_back(kr_ctx *c) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        leap(-0.09f, -0.16f, 0.01f);
        play_from_list(c, SOUNDS_2, 10);
        if (LEAVE) return;
        play_from_list(c, SOUNDS_4, 6);
        if (LEAVE) return;
        animation_waits(SOMERSAULT);
        R5 = 3;
        process_call(c, play_from_first_until, LEAPS_BACK, 1);
        break;
    case 1:
        F7 = OBJECT(AR6)->spin.x = -0.38f;
        shift_height(F0 = 0.2f);
        process_call(c, play_from_here, LEAPS_BACK, 2);
        break;
    default:
        falls(c, 0x8C118BA0u);
    }
}
PORT(8c1189a0, 210000) { leaps_back(c); }
PORT(8c118ba0, 100000) {
    spend(ROUTINE);
    if (step_now()) {
        stack_push(0x8C118CA0u);
        wait_to_land(c);
        return;
    }
    object_stop_turning(AR6);
    look_straight();
    face_opponent();
    process_call(c, play_back, 0x8C118BA0u, 1);
}
PORT(8c118ca0, 100000) { lands_and_over(c, 0x8C118CA0u); }
PORT(8c1187a0, 400000) {
    spend(ROUTINE);
    happens_now(6);
    doing(1030);
    F0 = apart;
    if (!(1.0f > F0)) {
        doing(1029);
        AR1 = ICE;
        ref me = AR6;
        object_from_model_numbered(c);
        if (LEAVE) return;
        AR6 = me;
        if (!(FLAGS & ZERO)) {
            object_draw_solid();
            struct object *clone = OBJECT(AR0);
            const struct object *he = VIEW(struct object, AR6);
            AR1 = clone->numbered;
            AR1 = *VIEW(ref, AR1 + 4);
            PART(AR1)->position.y = 0.0f;
            clone->kind = ICE_CLONE;
            clone->position = he->position;
            clone->angles = he->angles;
            clone->flags = he->flags;
            clone->animation = he->animation;
            clone->frame = he->frame;
            R0 = clone->light = the_camera;
            AR4 = AR0;
            R2 = 69;
            R0 = SELF->id;
            if (R0 != 1) R2 = 70;
            AR2 = 0x8C118D60u;
            spend(ROUTINE);
            process_create(AR2);
            AR0 = AR4;
            if (FLAGS & CARRY) object_free(AR0);
        }
    }
    leaps_back(c);
}

/* The clone stands there for a while, with a light that goes round it. Whoever touches it freezes. */
enum { TIME_LEFT = 11 };
static void clone_ends(void) {
    spend(ROUTINE);
    object_free_quietly(AR6);
    ref light = AR4;
    if (light) {
        AR0 = light;
        object_free(AR0);
    }
    process_end();
}
PORT(8c119080, 40000) { (void)c; clone_ends(); }
#define CLONE 0x8C118FC0u
#define CLONE_LIT 0x8C118EE0u                       /* an enhancement stands there: the clone glitters again (arcade-effects.md) */
static void clone_waits(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        R0 = 5;
        try_blow(c, BLOWS_4);
        if (LEAVE) return;
        if (FLAGS & CARRY) clone_ends();
        else process_sleep(1, CLONE, 1);
        return;
    }
    AR0 = SELF->local[TIME_LEFT] - 1;
    if ((int32_t)AR0 < 0) clone_ends();
    else port_go_on(c, CLONE_LIT);
}
PORT(8c118fc0, 100000) { clone_waits(c); }
static void clone_shown(kr_ctx *c) {
    spend(ROUTINE);
    AR0 = AR6;
    spend(ROUTINE);
    list_append(world_objects, AR0);
    AR0 = 74;
    uint32_t frames = AR0;
    int human = is_human(AR0 = SELF->opponent);
    AR0 = frames;
    if (!human) AR0 = 53;
    port_go_on(c, CLONE_LIT);
}
PORT(8c118e40, 100000) { clone_shown(c); }
PORT(8c118d60, 200000) {
    spend(ROUTINE);
    ref clone = AR4;
    missile_begins();
    AR6 = clone;
    frame_show(c);
    if (LEAVE) return;
    AR4 = object_create();
    if (AR4) {
        struct object *light = OBJECT(AR4);
        light->position.y = -25.0f;
        F0 = 1.0f;
        light->brightness = 1.0f;
        OBJECT(AR6)->light = AR4;
    }
    clone_shown(c);
}

#define SLIDES 0x8C1166C0u
static void slide_blocked(kr_ctx *c) { script(c, 0x8C328DACu); }
static void slide_lands(kr_ctx *c) {
    spend(ROUTINE);
    if (R7 == 1) {
        slide_blocked(c);
        return;
    }
    happens_now(2);
    finish_timer = R0 = 15;
    do_script(c, 0x8C328D78u);
}
static void slide_over(kr_ctx *c) { arm_back_and_over(c, 0x8C116880u); }
PORT(8c1169c0, 100) { slide_blocked(c); }
PORT(8c116940, 200) { slide_lands(c); }
PORT(8c116880, 100000) { slide_over(c); }
PORT(8c116660, 200) { spend(ROUTINE); R0 = SELF->spare[6] = 1031; doing(516); do_script(c, 0x8C328D5Cu); }
PORT(8c1166c0, 300000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        R5 = 8;
        process_call(c, play_from_first_until, SLIDES, 1);
        return;
    case 1:
        frame_go_next(c);
        if (!LEAVE) process_sleep(1, SLIDES, 2);
        return;
    case 2:
        R0 = 7;
        try_blow(c, BLOWS_4);
        if (LEAVE) return;
        if (FLAGS & CARRY) {
            slide_lands(c);
            return;
        }
        R5 = 16;
        break;
    default: {
        uint32_t r5 = R5;
        R0 = 7;
        try_blow(c, BLOWS_4);
        if (LEAVE) return;
        R5 = r5;
        if (FLAGS & CARRY) {
            slide_lands(c);
            return;
        }
        if (!--R5) {
            fighter_stop(AR6);
            slide_over(c);
            return;
        }
        spend(49);
    }
    }
    process_sleep(1, SLIDES, 3);
}

/* ---- Liu Kang: a flying kick (40003), and the bicycle (40004) ------------------------------------------------------------------ */

PORT(8c117d40, 200) { spend(ROUTINE); R0 = SELF->spare[6] = 1036; doing(519); do_script(c, 0x8C328F14u); }
static void kick_blocked(kr_ctx *c) { script(c, 0x8C328F7Cu); }
static void kick_lands(kr_ctx *c) {
    spend(ROUTINE);
    if (R7 == 1) kick_blocked(c);
    else do_script(c, 0x8C328F4Cu);
}
PORT(8c117f60, 100) { kick_blocked(c); }
PORT(8c117f20, 200) { kick_lands(c); }
PORT(8c117f80, 100000) { lands_and_over(c, 0x8C117F80u); }

/* Two pictures, and on in the routine that is on top of the arcade's stack. */
static void picture_and_on(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        port_go_on(c, AR4);
        return;
    }
    AR4 = stack_pop();
    frame_play(c);
    if (LEAVE) return;
    finish_timer = R0 = 2;
    process_sleep(1, 0x8C118040u, 1);
}
PORT(8c118040, 200000) { picture_and_on(c); }
#define KICKS 0x8C117E00u
static void next_kick(kr_ctx *c) { spend(ROUTINE); stack_push(KICKS); picture_and_on(c); }
PORT(8c117dc0, 20000) { next_kick(c); }
PORT(8c117da0, 20000) { spend(ROUTINE); R5 = 6; next_kick(c); }
PORT(8c117e00, 200000) {
    spend(ROUTINE);
    if (!step_now()) {
        if (--R5) {
            next_kick(c);
            return;
        }
    } else {
        F0 = OBJECT(AR6)->fall;
        if (F0 == 0.0f) {
            do_script(c, 0x8C328F38u);
            return;
        }
        spend(60);
    }
    R0 = 12;
    try_blow(c, BLOWS_4);
    if (LEAVE) return;
    if (FLAGS & CARRY) kick_lands(c);
    else process_sleep(1, KICKS, 1);
}

/* The bicycle carries the opponent along for a second. */
PORT(8c117980, 200) { spend(ROUTINE); R0 = SELF->spare[6] = 1030; doing(518); do_script(c, 0x8C328E88u); }
PORT(8c1179e0, 200000) { spend(ROUTINE); tries_from_air(c, 0x8C328ECCu); }
PORT(8c117c80, 100000) { lands_and_over(c, 0x8C117C80u); }
static void bicycle_over(kr_ctx *c) { script(c, 0x8C328EE4u); }
static void bicycle_blocked(kr_ctx *c) { script(c, 0x8C328EF4u); }
PORT(8c117c40, 100) { bicycle_over(c); }
PORT(8c117c60, 100) { bicycle_blocked(c); }
static void pedal_sound(kr_ctx *c) {
    spend(ROUTINE);
    EDIT(struct process, AR1)->spare[3] = 7;
    play_from_list(c, SOUNDS_1, 41);
}
PORT(8c11a7e0, 100000) { pedal_sound(c); }
static void pedals(kr_ctx *c) {
    spend(ROUTINE);
    frame_run(c);
    if (LEAVE) return;
    if (FLAGS & ZERO) OBJECT(AR6)->frame = (int32_t)(R0 = 7);
}
PORT(8c11a780, 10000) { pedals(c); }
PORT(8c11a840, 200000) {                           /* the hook that keeps his legs going */
    spend(ROUTINE);
    pedals(c);
    if (LEAVE) return;
    own_process();
    int32_t left = (int32_t)VIEW(struct process, AR1)->spare[3] - 1;
    TESTED = (uint32_t)left;
    R0 = left < 0 ? 1 : (uint32_t)left;
    EDIT(struct process, AR1)->spare[3] = R0;
    if (!left) pedal_sound(c);
}
#define PEDALS 0x8C117A20u
PORT(8c117a20, 300000) {
    spend(ROUTINE);
    if (!step_now()) {
        if (R7 == 1) {
            bicycle_blocked(c);
            return;
        }
        doing(518);
        R0 = 20;
        after_finish(0x8C0A59C0u);
        if (LEAVE) return;
        R0 = SELF->spare[3] = 1;
        set_hook(0x8C11A840u);
        F0 = OBJECT(AR6)->position.y;
        F2 = -1.35f;
        if (F0 > -1.35f) F0 = -1.35f;
        OBJECT(AR6)->position.y = F0;
        speed_up(F0 = 0.5f);
        F0 = OBJECT(AR6)->velocity.y = 0.0f;
        OBJECT(AR6)->fall = 0.0f;
        R4 = 58;
    } else {
        if (!--R4) {
            clear_hook();
            R0 = 81;
            opponent_reacts(c);
            if (LEAVE) return;
            fighter_stand(AR6);
            empty_whole_run_meter();
            bicycle_over(c);
            return;
        }
        spend(62);
    }
    F0 = 0.9f;
    F1 = 0.0f;
    opponent_in_front();
    from_centre_of(AR0);
    F1 = edge;
    if (F0 > F1) fighter_stop(AR6);
    process_sleep(1, PEDALS, 1);
}

/* ---- Sonya and Kitana: up, and down on him in a flight (40005) ---------------------------------------------------------------------- */

#define THEN_LANDS 0x8C1177A0u
void flight_over(kr_ctx *c) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        face_opponent();
        F0 = OBJECT(AR6)->fall = 0.005f;
        R0 = 7;
        AR1 = 0x0014D135;
        changes_to_ar1();
        frame_go(c, R0);
        if (!LEAVE) process_sleep(8, THEN_LANDS, 1);
        return;
    case 1:
        break;
    case 2:
        frame_go_on(c);
        if (LEAVE) return;
        he_in_air();
        if (!(FLAGS & CARRY)) {
            process_call(c, landing, THEN_LANDS, 3);
            return;
        }
        spend(36);
        break;
    default:
        move_over(c);
        return;
    }
    process_sleep(1, THEN_LANDS, 2);
}
PORT(8c1177a0, 300000) { flight_over(c); }
static void has_flown(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        flight_over(c);
        return;
    }
    fighter_stop(AR6);
    show_last(c);
    if (!LEAVE) process_sleep(10, 0x8C117600u, 1);
}
PORT(8c117600, 300000) { has_flown(c); }
static void flies_past(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        R5 = 12;
    } else {
        spark_near(c);
        if (LEAVE) return;
        uint32_t r5 = R5;
        R0 = 1;
        try_blow(c, BLOWS_4);
        if (LEAVE) return;
        R5 = r5;
        if (FLAGS & CARRY) {
            has_flown(c);
            return;
        }
        if (!--R5) {
            fighter_stop(AR6);
            flight_over(c);
            return;
        }
        spend(53);
    }
    process_sleep(1, 0x8C1176A0u, 1);
}
PORT(8c1176a0, 400000) { flies_past(c); }
static void flies(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        spark_near(c);
        if (LEAVE) return;
        R0 = 1;
        try_blow(c, BLOWS_4);
        if (LEAVE) return;
        if (FLAGS & CARRY) {
            has_flown(c);
            return;
        }
        spend(49);
    }
    frame_play(c);
    if (LEAVE) return;
    if (FLAGS & CARRY) flies_past(c);
    else process_sleep(1, 0x8C117520u, 1);
}
PORT(8c117520, 500000) { flies(c); }
PORT(8c117380, 500000) {
    spend(ROUTINE);
    if (!step_now()) {
        R0 = SELF->spare[6] = 1025;
        doing(517);
        play_from_list(c, SOUNDS_2, 6);
        if (LEAVE) return;
        play_from_list(c, SOUNDS_4, 12);
        if (LEAVE) return;
        show_first_picture(c, 0x0014D135);
        if (LEAVE) return;
        F0 = OBJECT(AR6)->velocity.y = -0.15f;
    } else {
        spark_near(c);
        if (LEAVE) return;
        F0 = OBJECT(AR6)->position.y;
        if (!(F0 > -2.5f)) {
            fighter_stop(AR6);
            go_towards(F0 = 0.2f);
            animation_waits(0x0014CEC2);
            flies(c);
            return;
        }
        spend(43);
    }
    process_sleep(1, 0x8C117380u, 1);
}

/* ---- Sonya: a kick upwards (40006), a grip with the legs (40007), and a cartwheel (40013) ----------------------------------------------- */

PORT(8c116d20, 300) { spend(ROUTINE); R0 = SELF->spare[6] = 1026; doing(513); state_set(0x20); do_script(c, 0x8C328E38u); }
static void height_and_wait(void) { spend(ROUTINE); finish_timer = R0 = 3; own_height(); }
PORT(8c117340, 100) { (void)c; height_and_wait(); }
static void slows_all(void) { spend(ROUTINE); speed_up(F4); F0 = OBJECT(AR6)->velocity.y = F4 * OBJECT(AR6)->velocity.y; }
PORT(8c1172c0, 100) { (void)c; slows_all(); }
#define UP_KICK_ENDS 0x8C116EC0u
static void up_kick_ends(kr_ctx *c) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        break;
    case 1:
        F0 = OBJECT(AR6)->velocity.y;
        if (0.0f > F0) {
            spend(28);
            break;
        }
        height_and_wait();
        if (F0 > 1.55f) {
            spend(39);
            break;
        }
        animation_hold();
        AR1 = 0x0014CE6B;
        process_call(c, play_new_back, UP_KICK_ENDS, 2);
        return;
    default:
        move_over(c);
        return;
    }
    process_sleep(1, UP_KICK_ENDS, 1);
}
PORT(8c116ec0, 300000) { up_kick_ends(c); }
static void up_kick_blocked(kr_ctx *c) { spend(ROUTINE); doing(0x1017); state_clear(0x20); do_script(c, 0x8C328E70u); }
PORT(8c117260, 300) { up_kick_blocked(c); }
#define CARRIES_UP 0x8C117020u
static void carries_up(kr_ctx *c) {                /* the opponent hangs on to his feet */
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        if (R7 == 1) {
            up_kick_blocked(c);
            return;
        }
        F4 = 0.6f;
        slows_all();
        break;
    case 1:
        height_and_wait();
        if (!(2.1f > F0)) {
            R5 = 32;
            goto holds;
        }
        spend(43);
        break;
    case 2:
        if (--R5) {
            spend(54);
            goto holds;
        }
        R0 = SELF->doing = R5;
        AR1 = 0x0014CE6B;
        process_call(c, play_new_back, CARRIES_UP, 3);
        return;
    default:
        flight_over(c);
        return;
    }
    F0 = F1 = 0.1f;
    opponent_in_front();
    process_sleep(1, CARRIES_UP, 1);
    return;
holds:
    F0 = F1 = 0.1f;
    opponent_in_front();
    height_and_wait();
    F4 = 0.1f;
    slows_all();
    process_sleep(1, CARRIES_UP, 2);
}
PORT(8c117020, 300000) { carries_up(c); }
PORT(8c116da0, 300000) {
    spend(ROUTINE);
    if (step_now()) {
        R0 = 2;
        try_blow(c, BLOWS_4);
        if (LEAVE) return;
        if (FLAGS & CARRY) {
            carries_up(c);
            return;
        }
        height_and_wait();
        if (!(2.4f > F0)) {
            state_clear(0x20);
            speed_up(F0 = 0.3f);
            F0 = OBJECT(AR6)->fall = 0.01f;
            up_kick_ends(c);
            return;
        }
        spend(39);
    }
    process_sleep(1, 0x8C116DA0u, 1);
}

#define LEG_GRIP 0x8C1169E0u
static void grip_misses(kr_ctx *c) { spend(ROUTINE); doing(0x1012); state_set(8); do_script(c, 0x8C328E20u); }
PORT(8c116cc0, 300) { grip_misses(c); }
PORT(8c1169e0, 400000) {
    spend(ROUTINE);
    if (!step_now()) {
        R0 = SELF->spare[6] = 1027;
        doing(515);
        hook_with(0x8C328DE4u);
        if (LEAVE) return;
        play_from_list(c, SOUNDS_2, 9);
        if (LEAVE) return;
        animation_waits(0x0014CEC5);
        play_from_list(c, SOUNDS_4, 15);
        if (LEAVE) return;
        R5 = 11;
        process_call(c, play_frames, LEG_GRIP, 1);
        return;
    }
    R0 = 3;
    try_blow(c, BLOWS_4);
    if (LEAVE) return;
    if (R7 == 0 || R7 == 1) {
        grip_misses(c);
        return;
    }
    F2 = 2.0f;
    watch_edge();
    opponent_changes_back(c);
    if (LEAVE) return;
    take_hold(c);
    if (LEAVE) return;
    hook_timer();
    do_script(c, 0x8C328DF0u);
}
PORT(8c116be0, 300000) {
    spend(ROUTINE);
    if (step_now()) {
        clear_hook();
        move_over(c);
        return;
    }
    process_call(c, play_from_here, 0x8C116BE0u, 1);
}

#define CARTWHEEL 0x8C113500u
#define WHEEL_LANDS 0x8C113720u
PORT(8c1134a0, 200) { move_script(c, 531, 0x8C328A94u); }
static void wheel_blocked(kr_ctx *c) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        state_set(8);
        doing(0x100E);
        process_call(c, play_from_next, WHEEL_LANDS, 1);
        break;
    case 1:
        fighter_stop(AR6);
        AR4 = R0 = own_animations();
        R4 = 0;
        F6 = 0.05f;
        process_call(c, blend_to, WHEEL_LANDS, 2);
        break;
    default:
        next_move(c);
    }
}
PORT(8c113720, 100000) { wheel_blocked(c); }
PORT(8c113500, 400000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        happens_now(9);
        frame_go_next(c);
        if (LEAVE) return;
        R0 = 18;
        try_blow(c, BLOWS_4);
        if (LEAVE) return;
        if (R7 == 1) {
            wheel_blocked(c);
            return;
        }
        R5 = 6;
        process_call(c, play_frames, CARTWHEEL, 1);
        break;
    case 1: {
        frame_go_next(c);
        if (LEAVE) return;
        uint32_t before = R0 = struck;
        R0 = 18;
        try_blow(c, BLOWS_4);
        if (LEAVE) return;
        R0 = struck = before;                      /* the second hit does not count as one */
        if (R7 == 1) {
            wheel_blocked(c);
            return;
        }
        R0 = 18;
        process_call(c, play_from_next, CARTWHEEL, 2);
        break;
    }
    default:
        move_over(c);
    }
}

/* ---- a move that nobody has the buttons for (40019) ------------------------------------------------------------------------------------------ */

/* He hits every twelve frames for as long as the button is held, and the stick steers him. */
#define HITS_ON 0x8C119FC0u
PORT(8c119f20, 100000) { spend(ROUTINE); R0 = SELF->spare[6] = 790; doing(1031); do_script(c, 0x8C329068u); }
static void hits_over(kr_ctx *c) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        state_set(8);
        doing(0x100F);
        go_backwards(0.1f);
        spend(ROUTINE);
        object_stop(AR0 = AR6);
        process_sleep(4, 0x8C11A180u, 1);
        return;
    case 1:
        fighter_stop(AR6);
        process_sleep(8, 0x8C11A180u, 2);
        return;
    default:
        move_over(c);
    }
}
PORT(8c11a180, 200000) { hits_over(c); }
static void hit_again(kr_ctx *c) {
    spend(ROUTINE);
    play_from_list(c, SOUNDS_2, R0 = 29);
    if (LEAVE) return;
    R0 = 22;
    try_blow(c, BLOWS_3);
}
PORT(8c11a140, 200000) { hit_again(c); }
static void hits_on(kr_ctx *c) {
    for (;;) {
        spend(ROUTINE);
        if (!step_now()) {
            process_sleep(1, HITS_ON, 1);
            return;
        }
        if (round_is_over(c)) return;
        uint32_t left = --R5;
        if ((int32_t)left <= 0) R5 = 12;
        uint32_t frames = R5;
        if (!left) {
            hit_again(c);
            if (LEAVE) return;
        }
        if (R7 == 1 || (int32_t)opponent_blows() > 2) {
            hits_over(c);
            return;
        }
        speed_up(0.7f);
        F7 = 0.6f;
        steered();
        both_ports();
        R5 = frames;
        R2 = AR6 == fighter_1 ? 1 : 16;
        TESTED = R2 & R1;
        if (!TESTED) {
            move_over(c);
            return;
        }
    }
}
PORT(8c119fc0, 200000) { hits_on(c); }
PORT(8c119f80, 200000) {
    spend(ROUTINE);
    play_from_list(c, SOUNDS_2, R0 = 29);
    if (LEAVE) return;
    R5 = 12;
    hits_on(c);
}

/* ---- Fujin: into a whirl (40008), a blow that shakes (40009), and a flying knee (40010, Kung Lao's too) ------------------------------------ */

#define WHIRLS 0x8C119A20u
PORT(8c1199c0, 10000) { spend(ROUTINE); doing(522); whirlwind(); do_script(c, 0x8C329048u); }
static void whirl_sound(kr_ctx *c) {
    spend(ROUTINE);
    R0 = 62;
    R1 = SELF->spare[6] - 1;
    if (!R1) R1 = 70;
    SELF->spare[6] = R1;
    if (R1 == 20) play_from_list(c, SOUNDS_2, 62);
}
PORT(8c119ea0, 100000) { whirl_sound(c); }
static void whirl_blocked(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        happens_now(8);
        move_over(c);
        return;
    }
    doing(0x1015);
    R0 = 7;
    opponent_reacts(c);
    if (LEAVE) return;
    state_set(8);
    fighter_stop(AR6);
    animation_runs(0x0014CDBA);
    process_sleep(60, 0x8C119D80u, 1);
}
PORT(8c119d80, 300000) { whirl_blocked(c); }
#define WHIRLS_HIM 0x8C119BE0u
static void whirls_him(kr_ctx *c) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        opponent_guards();
        if (FLAGS & CARRY) {
            whirl_blocked(c);
            return;
        }
        fighter_stop(AR6);
        R0 = 5;
        after_finish(0x8C0A59C0u);
        doing(0x1000);
        R0 = 98;
        opponent_reacts(c);
        if (LEAVE) return;
        play_from_list(c, SOUNDS_2, 62);
        if (!LEAVE) process_sleep(51, WHIRLS_HIM, 1);
        break;
    case 1:
        doing(0);
        F0 = 0.12f;
        take_health(c);
        if (LEAVE) return;
        happens_now(8);
        process_sleep(14, WHIRLS_HIM, 2);
        break;
    default:
        move_over(c);
    }
}
PORT(8c119be0, 300000) { whirls_him(c); }
/* For as long as a player holds the button. Its bit is 0 then. */
static int lets_go(uint32_t bits) { R2 = AR6 == fighter_1 ? bits : bits << 4; return R2 & R1; }
PORT(8c119a20, 300000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        R0 = SELF->spare[6] = 40;
        break;
    case 1:
        F0 = apart;
        if (1.0f > F0) {
            whirls_him(c);
            return;
        }
        whirl_sound(c);
        if (LEAVE) return;
        speed_up(F0 = 0.6f);
        F7 = 1.0f;
        steered();
        both_ports();
        if (!lets_go(1)) {
            fighter_stop(AR6);
            state_set(8);
            process_sleep(12, WHIRLS, 2);
            return;
        }
        spend(80);
        break;
    default:
        happens_now(8);
        move_over(c);
        return;
    }
    process_sleep(1, WHIRLS, 1);
}

#define SHOVES 0x8C1181A0u
#define SHAKES 0x8C1182A0u
#define SHOVE_OVER 0x8C118480u
PORT(8c118100, 200000) {
    spend(ROUTINE);
    R0 = SELF->spare[6] = 1033;
    doing(520);
    play_from_list(c, SOUNDS_2, 66);
    if (!LEAVE) do_script(c, 0x8C328FA0u);
}
PORT(8c118180, 100) { script(c, 0x8C328FCCu); }
static void shove_over(kr_ctx *c) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        R5 = 21;
        process_call(c, play_until, SHOVE_OVER, 1);
        break;
    case 1:
        fighter_stop(AR6);
        process_call(c, play_from_here, SHOVE_OVER, 2);
        break;
    default:
        move_over(c);
    }
}
PORT(8c118480, 200000) { shove_over(c); }
static void jolt_down(kr_ctx *c) { jolt(c, 0x8C1185E0u, -0.3f); }
PORT(8c1185e0, 20000) { jolt_down(c); }
PORT(8c118720, 45000) { spend(ROUTINE); shake(R4 = 0); leap(-0.02f, -0.1f, 0.005f); stack_push(0x8C117F80u); wait_to_land(c); }
static void shakes_him(kr_ctx *c) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step == 0) {
        if (R7 == 1) {
            spend(ROUTINE);
            shake(R4 = 0);
            leap(-0.02f, -0.1f, 0.005f);
            stack_push(0x8C117F80u);
            wait_to_land(c);
            return;
        }
    } else if (step <= 2) {
        R0 = step == 1 ? 94 : 95;
        opponent_reacts(c);
        if (LEAVE) return;
    } else {
        shove_over(c);
        return;
    }
    process_call(c, jolt_down, SHAKES, step + 1);
}
PORT(8c1182a0, 200000) { shakes_him(c); }
PORT(8c1181a0, 300000) {
    spend(ROUTINE);
    if (!step_now()) {
        R5 = 4;
    } else {
        if (!--R5) {
            shove_over(c);
            return;
        }
        spend(62);
    }
    frame_go_next(c);
    if (LEAVE) return;
    uint32_t r5 = R5;
    R0 = 9;
    try_blow(c, BLOWS_4);
    if (LEAVE) return;
    R5 = r5;
    if (FLAGS & CARRY) shakes_him(c);
    else process_sleep(1, SHOVES, 1);
}

PORT(8c114060, 200) { move_script(c, 527, 0x8C328B0Cu); }
PORT(8c1140c0, 200000) { spend(ROUTINE); tries_from_air(c, 0x8C328B30u); }
static void knee_lands(kr_ctx *c) {
    spend(ROUTINE);
    if (R7 == 1) bounce_off(c);
    else do_script(c, 0x8C328B48u);
}
PORT(8c114100, 100000) { knee_lands(c); }
PORT(8c114140, 100000) { lands_and_over(c, 0x8C114140u); }

/* ---- Raiden: he flies at the opponent (4000a), and goes from one place to the other (4000c) ------------------------------------------------- */

static void torpedo_low(kr_ctx *c) { script(c, 0x8C328CF0u); }
PORT(8c115f40, 100) { torpedo_low(c); }
static void torpedo(kr_ctx *c) {
    spend(ROUTINE);
    R0 = SELF->spare[6] = 1024;
    doing(514);
    go_towards(F0 = 0.15f);
    put_velocity_aside();
    finish_timer = R0 = 10;
    he_in_air();
    if (FLAGS & CARRY) do_script(c, 0x8C328CDCu);
    else torpedo_low(c);
}
PORT(8c115e60, 1000) { torpedo(c); }
static void torpedo_over(kr_ctx *c) {
    spend(ROUTINE);
    speed_up(F0 = 0.25f);
    clear_hook();
    he_in_air();
    F0 = 0.01f;
    F1 = 0.0f;
    if (FLAGS & CARRY) hop_back(c);
    else move_over(c);
}
PORT(8c115f60, 200000) { torpedo_over(c); }
PORT(8c116000, 10000) {
    spend(ROUTINE);
    finish_timer = R0 = 2;
    frame_run(c);
    if (LEAVE) return;
    if (FLAGS & ZERO) OBJECT(AR6)->frame = (int32_t)(R0 = 20);
}
PORT(8c116080, 200000) {                           /* far out, and still on the way out? then it is over */
    spend(ROUTINE);
    const struct object *he = OBJECT(AR6);
    float x = he->position.x, z = he->position.z;
    float far = z * z + x * x;
    F0 = far;
    F1 = z * z;
    if (100.0f > far) return;
    F1 = he->velocity.x;
    F2 = he->velocity.z;
    F3 = F1 + x;
    F4 = F2 + z;
    F3 = F3 * F3;
    F4 = F4 * F4 + F3;
    if (!(far > F4)) torpedo_over(c);
}
static void torpedo_and_away(kr_ctx *c) { spend(ROUTINE); state_set(4); bounce_off_far(c); }
PORT(8c1162a0, 100000) { torpedo_and_away(c); }
PORT(8c116140, 300000) {                           /* he pushes him to the edge */
    spend(ROUTINE);
    int over = 0;
    if (!step_now()) {
        if (R7 == 1) {
            bounce_off_far(c);
            return;
        }
        play_from_list(c, SOUNDS_2, 13);
        if (LEAVE) return;
        R5 = 50;
    } else {
        over = !--R5;
        if (!over) spend(60);
    }
    if (!over) {
        F0 = 1.5f;
        F1 = -0.1f;
        opponent_in_front();
        AR0 = SELF->opponent;
        from_centre_of(AR0);
        F1 = edge;
        over = F0 > F1;
    }
    if (!over) {
        finish_timer = R0 = 3;
        process_sleep(1, 0x8C116140u, 1);
        return;
    }
    R0 = 83;
    opponent_reacts(c);
    if (LEAVE) return;
    play_from_list(c, SOUNDS_2, 12);
    if (!LEAVE) torpedo_and_away(c);
}

#define TELEPORTS 0x8C1153A0u
static void torpedo_instead(kr_ctx *c) {           /* the computer, right after another move */
    spend(ROUTINE);
    frames_since(4);
    if ((int32_t)R0 <= 24) torpedo(c);
}
PORT(8c115600, 2000) { torpedo_instead(c); }
PORT(8c1153a0, 300000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        if (!is_human(AR6)) {
            port_hold(c, torpedo_instead);
            if (LEAVE) return;
        }
        doing(524);
        sway();
        show_first(c);
        if (LEAVE) return;
        play_from_list(c, SOUNDS_2, 48);
        if (LEAVE) return;
        F0 = OBJECT(AR6)->velocity.y = 0.3f;
        process_sleep(1, TELEPORTS, 1);
        return;
    case 1:
        F0 = OBJECT(AR6)->position.y;
        if (1.0f > F0) {
            spend(33);
            process_sleep(1, TELEPORTS, 1);
            return;
        }
        opponent_place();
        appear_behind();
        face_opponent();
        state_set(8);
        F0 = OBJECT(AR6)->velocity.y = -0.27f;
        break;
    case 2:
        F0 = OBJECT(AR6)->position.y;
        F1 = OBJECT(AR6)->ground;
        if (!(F0 > F1)) {
            fighter_stand(AR6);
            process_sleep(4, TELEPORTS, 3);
            return;
        }
        spend(34);
        break;
    default:
        happens_now(4);
        next_move(c);
        return;
    }
    process_sleep(1, TELEPORTS, 2);
}

/* ---- Quan Chi: up, and down on the opponent's head (4000b), and a slide (4001a) ------------------------------------------------------------------ */

enum { TARGET_X = 11, TARGET_Z = 12 };             /* where in the process the place is */
#define STAMPS 0x8C115660u
PORT(8c115da0, 5000) {                             /* the hook puts him over him when he is high enough */
    (void)c;
    spend(ROUTINE);
    struct object *he = OBJECT(AR6);
    F0 = he->position.y;
    if (0.6f > F0) return;
    AR0 = AR6 == fighter_1 ? fighter_1_process : fighter_2_process;
    F0 = VIEW(struct process, AR0)->number[TARGET_X];
    F1 = VIEW(struct process, AR0)->number[TARGET_Z];
    he->position.x = F0;
    he->position.z = F1;
    he->position.y = -4.0f;
    F0 = he->fall = 0.04f;
    clear_hook();
}
static void stamp_misses(kr_ctx *c) {
    spend(ROUTINE);
    shake(R4 = 0);
    play_from_list(c, SOUNDS_1, 19);
    if (LEAVE) return;
    play_then(c, 0x8C328CD4u);
    if (!LEAVE) move_over(c);
}
PORT(8c115d20, 300000) { stamp_misses(c); }
PORT(8c115660, 400000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        R0 = SELF->spare[6] = 1034;
        doing(1024);
        set_hook(0x8C115DA0u);
        play_from_list(c, SOUNDS_2, 36);
        if (LEAVE) return;
        play_from_list(c, SOUNDS_4, 22);
        if (LEAVE) return;
        F0 = OBJECT(AR6)->velocity.y = 0.1f;
        animation_waits(0x0014CE98);
        R5 = 15;
        process_call(c, play_from_first_until, STAMPS, 1);
        return;
    case 1:
        AR0 = SELF->opponent;
        F0 = SELF->number[TARGET_X] = OBJECT(AR0)->position.x;
        F1 = SELF->number[TARGET_Z] = OBJECT(AR0)->position.z;
        process_sleep(1, STAMPS, 2);
        return;
    case 2:
        R0 = OBJECT(AR6)->hook;
        if (R0) {
            spend(37);
            process_sleep(1, STAMPS, 2);
            return;
        }
        break;
    default:
        F0 = OBJECT(AR6)->fall;
        if (F0 == 0.0f) {
            stamp_misses(c);
            return;
        }
        R0 = 10;
        try_blow(c, BLOWS_4);
        if (LEAVE) return;
        if (FLAGS & CARRY) {
            if (R7 == 1) {
                bounce_off_low(c);
                return;
            }
            set_hook(0x8C11A8E0u);
            play_then(c, 0x8C328CC4u);
            return;
        }
        spend(98);
    }
    process_sleep(1, STAMPS, 3);
}
PORT(8c11a8e0, 24) { (void)c; spend(ROUTINE); finish_timer = R0 = 1; }
#define STAMPS_ON 0x8C115940u
static void stamp_sound(kr_ctx *c) {
    spend(ROUTINE);
    uint32_t r4 = R4;
    play_from_list(c, SOUNDS_3, 12);
    if (!LEAVE) R4 = r4;
}
PORT(8c115cc0, 100000) { stamp_sound(c); }
PORT(8c115940, 200000) {                           /* three times */
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        R4 = 3;
        break;
    case 1:
        stamp_sound(c);
        if (LEAVE) return;
        R0 = (uint32_t)++OBJECT(AR6)->frame;
        process_call(c, play_from_here, STAMPS_ON, 2);
        return;
    default:
        stamp_sound(c);
        if (LEAVE) return;
        if (!--R4) {
            play_then(c, 0x8C328CCCu);
            return;
        }
        spend(139);
    }
    animation_waits(0x0014CE9E);
    R5 = 7;
    process_call(c, play_frames, STAMPS_ON, 1);
}
#define OFF_HIS_HEAD 0x8C115B20u
PORT(8c115b20, 300000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        doing(0);
        AR0 = SELF->opponent;
        F0 = OBJECT(AR0)->position.x;
        F1 = OBJECT(AR0)->position.z;
        F0 = F0 * 0.98f;
        F1 = F1 * 0.98f;
        OBJECT(AR6)->position.x = F0;
        OBJECT(AR6)->position.z = F1;
        process_sleep(1, OFF_HIS_HEAD, 1);
        break;
    case 1:
        leap(-0.1f, -0.2f, 0.01f);
        show_last_of(c, SOMERSAULT);
        if (LEAVE) return;
        F7 = OBJECT(AR6)->spin.x = 0.3f;
        process_call(c, somersault, OFF_HIS_HEAD, 2);
        break;
    default:
        move_over(c);
    }
}

#define SLIDING 0x8C111C40u
PORT(8c111be0, 300) { spend(ROUTINE); doing(535); set_hook(SLOWER); do_script(c, 0x8C3289DCu); }
static void slide_ends(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) move_over(c);
    else process_call(c, play_from_here, 0x8C111EE0u, 1);
}
PORT(8c111ee0, 200000) { slide_ends(c); }
static void slide_waits(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) slide_ends(c);
    else process_sleep(10, 0x8C111E80u, 1);
}
PORT(8c111e80, 200000) { slide_waits(c); }
static void slide_may_hit(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        R0 = 24;
        try_blow(c, BLOWS_4);
        if (LEAVE || !(FLAGS & CARRY)) return;
        R5 = 19;
        frame_go(c, 19);
        if (LEAVE) return;
        fighter_stop(AR6);
        state_set(8);
        if (R7 == 1) {
            process_sleep(5, 0x8C111DA0u, 1);
            return;
        }
    }
    slide_waits(c);
}
PORT(8c111da0, 300000) { slide_may_hit(c); }
PORT(8c111c40, 300000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step > 3) {
        slide_ends(c);
        return;
    }
    port_hold(c, slide_may_hit);
    if (LEAVE) return;
    frame_go_next(c);
    if (!LEAVE) process_sleep(step == 3 ? 8 : 1, SLIDING, step + 1);
}

/* ---- Kai: a walk on his hands, with kicks from there (4000d), a kick from a leap (40011), and a blow (40021) ----------------------------------------- */

enum { ON_HANDS = 0x0014CD9F, ON_HANDS_STILL = 0x0014CDA2, HAND_KICK = 0x0014CD99 };
#define ON_HANDS_WAITS 0x8C114A40u
#define HAND_KICKS 0x8C114D60u
static void off_his_hands(kr_ctx *c) { script(c, 0x8C328C9Cu); }
PORT(8c115380, 100) { off_his_hands(c); }
static uint32_t hand_sound(kr_ctx *c) {
    spend(ROUTINE);
    play_from_list(c, SOUNDS_2, 55);
    if (!LEAVE) R0 = 7;
    return R0;
}
PORT(8c114ca0, 100000) { hand_sound(c); }
static void walks_on_hands(kr_ctx *c);
static void on_hands_waits(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        if (is_human(AR6)) process_sleep(1, ON_HANDS_WAITS, 1);
        else off_his_hands(c);
        return;
    }
    R0 = round_winner;
    if (R0) {
        off_his_hands(c);
        return;
    }
    uint32_t held = stick();
    R1 = held & 9;
    if (R1 == 9) {
        jump_right(c);
        return;
    }
    R1 = held & 5;
    if (R1 == 5) {
        jump_left(c);
        return;
    }
    speed_up(F0 = 0.7f);
    F7 = 1.5f;
    steered();
    test_nearer();
    F0 = FLAGS & CARRY ? 1.0f : 0.5f;
    speed_up(F0);
    AR0 = REF(0x8C3162A4u);
    AR1 = REF(0x8C3162A8u);
    if (AR6 != fighter_1) AR0 = REF(0x8C3162A8u);
    F0 = *VIEW(float, AR0);
    if (F0 == 0.0f) {
        walks_on_hands(c);
        return;
    }
    AR0 = OBJECT(AR6)->animation = ON_HANDS_STILL;
    R0 = SELF->spare[6] - 1;
    if (!R0) {
        hand_sound(c);
        if (LEAVE) return;
    }
    SELF->spare[6] = R0;
    on_hands_waits(c);
}
PORT(8c114a40, 300000) { on_hands_waits(c); }
static void walks_on_hands(kr_ctx *c) {
    spend(ROUTINE);
    R0 = SELF->spare[6] = 1;
    AR1 = ON_HANDS;
    AR0 = OBJECT(AR6)->animation;
    if (AR0 != ON_HANDS) animation_runs(ON_HANDS);
    on_hands_waits(c);
}
PORT(8c1149c0, 300000) { walks_on_hands(c); }
static void on_his_hands(kr_ctx *c) {
    spend(ROUTINE);
    doing(0x200D);
    AR0 = 0x000CA32B;
    set_moves();
    walks_on_hands(c);
}
PORT(8c114940, 300000) { on_his_hands(c); }
static void from_a_row(kr_ctx *c) { spend(ROUTINE); interrupt_opponent(c); if (!LEAVE) do_script(c, 0x8C328C08u); }
PORT(8c1151c0, 60000) { from_a_row(c); }
PORT(8c114880, 60000) {
    spend(ROUTINE);
    state_clear(0x200);
    face_opponent();
    doing(0x200D);
    test_opponent_open();
    if (FLAGS & CARRY) from_a_row(c);
    else do_script(c, 0x8C328BDCu);
}

PORT(8c114ce0, 200) { move_script(c, 1032, 0x8C328BF0u); }
static void try_hand_kick(kr_ctx *c) {
    spend(ROUTINE);
    AR5 = stack_pop();
    R0 = opponent_doing() & 0xF00;
    if (R0 != 512) {
        R0 = 13;
        try_blow(c, BLOWS_4);
        if (LEAVE) return;
    }
    stack_push(AR5);
    play_from_list(c, SOUNDS_2, 53);
    if (!LEAVE) R5 = 8;
}
PORT(8c115000, 300000) { try_hand_kick(c); }
static void hand_kick_blocked(kr_ctx *c);
static void hand_kick_on(kr_ctx *c);
static void hand_kicks(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        process_sleep(1, HAND_KICKS, 1);
        return;
    }
    R7 = 0;
    if (!--R5) {
        try_hand_kick(c);
        if (LEAVE) return;
    }
    if (R7 == 1) {
        hand_kick_blocked(c);
        return;
    }
    if ((int32_t)R7 > 0) {
        opponent_blows();
        if ((int32_t)R0 > 2) {
            hand_kick_blocked(c);
            return;
        }
    }
    hand_kick_on(c);
}
PORT(8c114d60, 400000) { hand_kicks(c); }
PORT(8c114d40, 400000) { spend(ROUTINE); R5 = 8; hand_kicks(c); }
static void hand_kick_on(kr_ctx *c) {              /* as long as he holds the button */
    spend(ROUTINE);
    if (step_now()) {
        on_his_hands(c);
        return;
    }
    R0 = round_winner;
    if (R0) {
        off_his_hands(c);
        return;
    }
    uint32_t r5 = R5;
    speed_up(F0 = 0.7f);
    F7 = 1.1f;
    steered();
    R5 = r5;
    both_ports();
    if (lets_go(1)) {
        hand_kicks(c);
        return;
    }
    AR0 = OBJECT(AR6)->animation = HAND_KICK;
    process_call(c, play_back, 0x8C114E40u, 1);
}
PORT(8c114e40, 400000) { hand_kick_on(c); }
static void hand_kick_blocked(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        R5 = 8;
        hand_kicks(c);
        return;
    }
    go_backwards(0.4f);
    R5 = 12;
    process_call(c, slows_down, 0x8C1150C0u, 1);
}
PORT(8c1150c0, 400000) { hand_kick_blocked(c); }

static void hand_blow(kr_ctx *c, uint32_t what, uint32_t script) {
    spend(ROUTINE);
    doing(what);
    animation_hold();
    do_script(c, script);
}
PORT(8c115200, 300) { hand_blow(c, 271, 0x8C328C20u); }
PORT(8c115260, 210000) { spend(ROUTINE); show_frames(c, 0x8C328C34u); }
PORT(8c1152a0, 100) { script(c, 0x8C328C50u); }
PORT(8c1152c0, 300) { hand_blow(c, 276, 0x8C328C60u); }
PORT(8c115320, 210000) { spend(ROUTINE); show_frames(c, 0x8C328C74u); }
PORT(8c115360, 100) { script(c, 0x8C328C90u); }

PORT(8c113cc0, 200) { move_script(c, 528, 0x8C328AD0u); }
PORT(8c113d20, 200000) { spend(ROUTINE); tries_from_air(c, 0x8C328AF4u); }
static void hops_off(kr_ctx *c) { F0 = 0.01f; F1 = OBJECT(AR6)->velocity.y; hop_back(c); }
PORT(8c113d60, 100000) {
    spend(ROUTINE);
    if (step_now()) {
        clear_hook();
        hops_off(c);
        return;
    }
    set_hook(SLOWER);
    F0 = OBJECT(AR6)->fall = 0.01f;
    process_call(c, play_from_here, 0x8C113D60u, 1);
}
PORT(8c113ea0, 100000) {
    spend(ROUTINE);
    if (step_now()) {
        hops_off(c);
        return;
    }
    fighter_stop(AR6);
    process_sleep(10, 0x8C113EA0u, 1);
}
PORT(8c113f60, 100000) { lands_and_over(c, 0x8C113F60u); }

PORT(8c1101e0, 200) { move_script(c, 523, 0x8C328938u); }
PORT(8c110240, 210000) { spend(ROUTINE); show_frames(c, 0x8C328968u); }
PORT(8c110280, 300000) {
    spend(ROUTINE);
    if (step_now()) {
        move_over(c);
        return;
    }
    fighter_stop(AR6);
    process_call(c, play_from_next, 0x8C110280u, 1);
}

/* ---- Reiko and Noob Saibot: from below, and down on the opponent (4000e). Reiko: a dash (4001f), and round him (40020) --------------------------------- */

static void in_air_and_over(kr_ctx *c, uint32_t routine) {      /* he can do nothing more until he is down */
    spend(ROUTINE);
    if (step_now()) {
        he_in_air();
        if (!(FLAGS & CARRY)) {
            move_over(c);
            return;
        }
        spend(22);
    }
    process_sleep(1, routine, 1);
}
static void comes_from_above(kr_ctx *c) { in_air_and_over(c, 0x8C114480u); }
PORT(8c114480, 200000) { comes_from_above(c); }
#define SINKS 0x8C1142A0u
static void through_the_ground(kr_ctx *c) {
    spend(ROUTINE);
    doing(526);
    do_script(c, 0x8C328B68u);
}
PORT(8c114240, 200) { through_the_ground(c); }
PORT(8c114200, 300) { spend(ROUTINE); SELF->doing = R0; through_the_ground(c); }
PORT(8c1142a0, 200000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        opponent_place();
        F6 = F0;
        F7 = F1;
        F4 = -4.0f;
        process_call(c, until_higher, SINKS, 1);
        return;
    case 1:
        F0 = OBJECT(AR6)->position.y = 0.0f;
        F0 = F6;
        F1 = F7;
        appear_behind();
        face_opponent();
        break;
    default:
        F0 = OBJECT(AR6)->position.y;
        F1 = OBJECT(AR6)->ground;
        if (!(F0 > F1)) {
            AR0 = 0x000CA2E4;
            set_moves();
            F0 = OBJECT(AR6)->fall = 0.02f;
            comes_from_above(c);
            return;
        }
        spend(34);
    }
    process_sleep(1, SINKS, 2);
}
/* From up there he can take hold of the opponent and drop him. */
PORT(8c114520, 300000) {
    spend(ROUTINE);
    F0 = OBJECT(AR6)->velocity.y;
    if (0.0f > F0) {
        F0 = OBJECT(AR6)->position.y;
        if (!(-2.2f > F0)) {
            R0 = 14;
            try_blow(c, BLOWS_4);
            if (LEAVE) return;
            if (FLAGS & CARRY) {
                if (R7 == 1) {
                    bounce_off(c);
                    return;
                }
                face_opponent();
                finish_timer = R0 = 90;
                R0 = 8;
                opponent_suffers(c);
                if (LEAVE) return;
                take_hold(c);
                if (!LEAVE) do_script(c, 0x8C328BA8u);
                return;
            }
        }
    }
    comes_from_above(c);
}
static void both_fall(float faster) {              /* a hook: he and the one he holds */
    spend(ROUTINE);
    AR0 = AR6 == fighter_1 ? fighter_2 : fighter_1;
    F0 = OBJECT(AR6)->velocity.y + faster;
    OBJECT(AR6)->velocity.y = F0;
    OBJECT(AR0)->velocity.y = F0;
}
PORT(8c114800, 100) { (void)c; both_fall(0.02f); }
PORT(8c114640, 200) { spend(ROUTINE); set_hook(0x8C114800u); do_script(c, 0x8C328BD0u); }
PORT(8c114680, 100000) {
    spend(ROUTINE);
    if (!step_now()) {
        F4 = 3.0f;
        process_call(c, until_lower, 0x8C114680u, 1);
        return;
    }
    clear_hook();
    AR0 = SELF->opponent;
    F0 = OBJECT(AR6)->position.y = -4.0f;
    OBJECT(AR0)->position.y = F0;
    F0 = OBJECT(AR6)->fall = 0.02f;
    OBJECT(AR0)->fall = F0;
    stack_push(0x8C1147C0u);
    wait_to_land(c);
}
static void hurts_and_jumps_back(kr_ctx *c) {
    spend(ROUTINE);
    F0 = 0.11f;
    take_health(c);
    if (!LEAVE) jump_back_after(c);
}
PORT(8c1147c0, 200000) { hurts_and_jumps_back(c); }

#define DASHES 0x8C110640u
PORT(8c110640, 400000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    switch (step) {
    case 0:
        happens_now(16);
        play_from_list(c, SOUNDS_2, 98);
        if (LEAVE) return;
        doing(542);
        go_towards(F0 = 0.2f);
        set_hook(SLOWER);
        animation_waits(0x0014CEDD);
        R5 = 7;
        process_call(c, play_from_first_until, DASHES, 1);
        return;
    case 1:
        break;
    case 2:
    case 3:
    case 4:                                        /* three pictures can hit */
        R0 = 29;
        try_blow(c, BLOWS_4);
        if (LEAVE) return;
        if (FLAGS & CARRY) {
            if (R7 == 1) {
                state_set(8);
                process_call(c, play_from_next, DASHES, 6);
                return;
            }
            spend(53);
            step = 4;
        }
        if (step < 4) break;
        process_call(c, play_from_next, DASHES, 5);
        return;
    case 6:
        process_sleep(16, DASHES, 7);
        return;
    default:
        move_over(c);
        return;
    }
    R5 = 7 + step;
    frame_go(c, R5);
    if (!LEAVE) process_sleep(1, DASHES, step + 1);
}

#define CIRCLES 0x8C110380u
PORT(8c110380, 300000) {
    enum { DISTANCE = 11 };                        /* where in the process that is */
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        happens_now(17);
        doing(0x2014);
        R0 = GLOBAL(uint32_t, 0x8C316324u) = 22;
        play_from_list(c, SOUNDS_2, 99);
        if (LEAVE) return;
        animation_runs(0x0014D129);
        AR5 = SELF->opponent;
        F0 = OBJECT(AR6)->position.x;
        F1 = OBJECT(AR6)->position.z;
        F2 = OBJECT(AR5)->position.x;
        F3 = OBJECT(AR5)->position.z;
        F2 = F2 - F0;
        F3 = F3 - F1;
        direction_of(F2, F3);
        F3 = half_turn;
        F0 = F0 + F3;
        F7 = F0;
        F5 = apart;
        F6 = (F5 - 1.2f) * 0.05f;
        SELF->number[DISTANCE] = F5;
        R4 = 20;
        break;
    case 1:
        F5 = SELF->number[DISTANCE];
        F7 = F7 - 0.15714f;
        if (!--R4) {
            face_opponent();
            sway();
            process_sleep(20, CIRCLES, 2);
            return;
        }
        spend(100);
        break;
    default:
        next_move(c);
        return;
    }
    uint32_t r4 = R4;
    F2 = F7;
    F3 = OBJECT(AR5)->position.x;
    F4 = OBJECT(AR5)->position.z;
    on_spiral();
    OBJECT(AR6)->position.x = F1;
    OBJECT(AR6)->position.z = F0;
    R4 = r4;
    F5 = F5 - F6;
    SELF->number[DISTANCE] = F5;
    process_sleep(1, CIRCLES, 1);
}

/* ---- Tanya: a split kick (40012), and a drill (4001e) ----------------------------------------------------------------------------------------------------- */

#define SPLIT_ENDS 0x8C113B40u
PORT(8c1138e0, 200) { move_script(c, 529, 0x8C328AB4u); }
static void split_ends(kr_ctx *c) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        frame_play(c);
        if (LEAVE) return;
        R5 = 20;
        process_call(c, play_until, SPLIT_ENDS, 1);
        break;
    case 1:
        fighter_stop(AR6);
        play_some(c, 0x8C32C138u);
        if (LEAVE) return;
        shake(R4 = 0);
        process_call(c, play_from_next, SPLIT_ENDS, 2);
        break;
    default:
        next_move(c);
    }
}
PORT(8c113b40, 200000) { split_ends(c); }
static void split_lands(kr_ctx *c) {               /* and hits a second time if he stood */
    spend(ROUTINE);
    if (!step_now()) {
        shake(R4 = 0);
        if (R7 != 1) {
            opponent_in_air();
            if (!(FLAGS & CARRY)) {
                R5 = 6;
                process_call(c, play_frames, 0x8C1139E0u, 1);
                return;
            }
        }
    } else {
        AR0 = SELF->opponent_process;
        R0 = ++EDIT(struct process, AR0)->blows;
        shake(R4 = 0);
        R0 = 95;
        opponent_reacts(c);
        if (LEAVE) return;
    }
    split_ends(c);
}
PORT(8c1139e0, 300000) { split_lands(c); }
PORT(8c113940, 400000) {
    spend(ROUTINE);
    for (int i = 0; i < 2; i++) {
        frame_go_next(c);
        if (LEAVE) return;
        R0 = 17;
        try_blow(c, BLOWS_4);
        if (LEAVE) return;
        if (FLAGS & CARRY) {
            split_lands(c);
            return;
        }
    }
    split_ends(c);
}

#define DRILLS 0x8C110A00u
PORT(8c110cc0, 10000) {                            /* the hook: pictures 14 to 28, over and over */
    spend(ROUTINE);
    R5 = (uint32_t)OBJECT(AR6)->frame + 1;
    if ((int32_t)R5 > 28) R5 = 14;
    OBJECT(AR6)->frame = (int32_t)R5;
    frame_go(c, R5);
}
PORT(8c110a00, 300000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        happens_now(13);
        doing(539);
        animation_waits(0x0014CEDA);
        set_hook(0x8C110CC0u);
        go_towards(F0 = 0.15f);
        process_sleep(8, DRILLS, 1);
        return;
    case 1:
        play_from_list(c, SOUNDS_4, 53);
        if (LEAVE) return;
        play_from_list(c, SOUNDS_2, 87);
        if (LEAVE) return;
        R5 = 15;
        process_sleep(1, DRILLS, 2);
        return;
    case 2: {
        uint32_t r5 = R5;
        R0 = 28;
        try_blow(c, BLOWS_4);
        if (LEAVE) return;
        R5 = r5;
        if (FLAGS & CARRY) {
            if (R7 == 1) bounce_off_far(c);
            else process_sleep(12, DRILLS, 4);
            return;
        }
        if (--R5) {
            spend(47);
            process_sleep(1, DRILLS, 2);
            return;
        }
        break;
    }
    case 3:
        move_over(c);
        return;
    }
    clear_hook();
    fighter_stop(AR6);
    state_set(8);
    R0 = 10;
    OBJECT(AR6)->frame = 10;
    process_call(c, play_back_from_here, DRILLS, 3);
}

/* ---- Jarek: the ground shakes (40014), a ball (40015), and one from above (4001d) ------------------------------------------------------------------------------- */

PORT(8c113360, 200) { move_script(c, 261, 0x8C328A70u); }
static void after_shake(kr_ctx *c) { script(c, 0x8C328A8Cu); }
PORT(8c113480, 100) { after_shake(c); }
PORT(8c1133c0, 200000) {                           /* whoever stands on it */
    spend(ROUTINE);
    doing(0x200F);
    ring_of_flames();
    opponent_in_air();
    if (!(FLAGS & CARRY)) {
        F0 = 0.14f;
        take_health(c);
        if (LEAVE) return;
        R0 = 136;
        opponent_reacts(c);
        if (LEAVE) return;
    }
    after_shake(c);
}

/* He is upright again. */
static void unrolled(kr_ctx *c) {
    struct object *he = OBJECT(AR6);
    settle_height();
    fighter_free(c);
    if (LEAVE) return;
    F0 = 0.0f;
    he->spin.x = he->spin.z = 0.0f;
    he->angles.x = he->angles.z = 0.0f;
}
#define ROLLS 0x8C113000u
static void rolls(kr_ctx *c) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        doing(532);
        play_from_list(c, SOUNDS_4, 34);
        if (LEAVE) return;
        play_from_list(c, SOUNDS_2, 69);
        if (LEAVE) return;
        animation_waits(SOMERSAULT);
        process_call(c, play_fast, ROLLS, 1);
        return;
    case 1:
        shift_height(F0 = 0.2f);
        F7 = OBJECT(AR6)->spin.x = 0.3f;
        go_towards(F0 = 0.2f);
        R5 = 19;
        break;
    case 2: {
        uint32_t r5 = R5;
        R0 = 19;
        try_blow(c, BLOWS_4);
        if (LEAVE) return;
        R5 = r5;
        if (FLAGS & CARRY) {
            bounce_off_far(c);
            return;
        }
        if (!--R5) {
            unrolled(c);
            if (LEAVE) return;
            fighter_stop(AR6);
            fighter_stand(AR6);
            process_call(c, play_back_from_here, ROLLS, 3);
            return;
        }
        spend(117);
        break;
    }
    default:
        face_opponent();
        move_over(c);
        return;
    }
    process_sleep(1, ROLLS, 2);
}
PORT(8c113000, 300000) { port_keep_fr12(c, rolls); }
PORT(8c110fc0, 300000) {
    spend(ROUTINE);
    if (step_now()) {
        move_over(c);
        return;
    }
    struct object *he = OBJECT(AR6);
    F0 = 0.0f;
    he->spin.x = he->spin.z = 0.0f;
    he->angles.x = he->angles.z = 0.0f;
    settle_height();
    fighter_free(c);
    if (!LEAVE) process_call(c, landing, 0x8C110FC0u, 1);
}
static void rolls_above(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        R0 = 19;
        try_blow(c, BLOWS_4);
        if (LEAVE) return;
        if (FLAGS & CARRY) {
            bounce_off_far(c);
            return;
        }
        F0 = OBJECT(AR6)->velocity.y;
        if (!(-0.01f > F0)) {
            stack_push(0x8C110FC0u);
            wait_to_land(c);
            return;
        }
        spend(41);
    }
    process_sleep(1, 0x8C110EE0u, 1);
}
PORT(8c110ee0, 300000) { rolls_above(c); }
PORT(8c110d20, 300000) {
    spend(ROUTINE);
    if (!step_now()) {
        doing(538);
        play_from_list(c, SOUNDS_4, 34);
        if (LEAVE) return;
        play_from_list(c, SOUNDS_2, 69);
        if (LEAVE) return;
        go_towards(F0 = 0.16f);
        animation_waits(SOMERSAULT);
        process_call(c, play_fast, 0x8C110D20u, 1);
        return;
    }
    shift_height(F0 = 0.2f);
    F7 = OBJECT(AR6)->spin.x = 0.4f;
    F0 = OBJECT(AR6)->velocity.y = -0.2f;
    F0 = OBJECT(AR6)->fall = 0.009f;
    set_hook(SLOWER);
    rolls_above(c);
}

/* ---- Reptile: a slide (40016), and a run at the opponent (40018) ------------------------------------------------------------------------------------------------------- */

#define CRAWLS 0x8C112CA0u
PORT(8c112c40, 200) { move_script(c, 525, 0x8C328A44u); }
/* Picture R5, unless one has hit already. R4 is 1 then. It does not count as a blow of this round. */
static void crawl_picture(kr_ctx *c) {
    spend(ROUTINE);
    if (R4) return;
    uint32_t r4 = R4;
    frame_go(c, R5);
    if (LEAVE) return;
    uint32_t before = R0 = struck;
    R0 = 21;
    try_blow(c, BLOWS_4);
    if (LEAVE) return;
    R0 = struck = before;
    R4 = r4;
    if (R7) R4 = 1;
}
PORT(8c112f40, 200000) { crawl_picture(c); }
PORT(8c112ca0, 300000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step == 0) R4 = 0;
    switch (step) {
    case 0:
    case 1:
    case 2:
        R5 = step == 1 ? 19 : 18;
        crawl_picture(c);
        if (!LEAVE) process_sleep(1, CRAWLS, step + 1);
        return;
    case 3:
        R4 = 6;
        break;
    case 4:
        R5 = 19;
        process_call(c, play_back_until, CRAWLS, 5);
        return;
    case 5:
        if (!--R4) {
            process_call(c, play_back_from_here, CRAWLS, 6);
            return;
        }
        spend(98);
        break;
    default:
        move_over(c);
        return;
    }
    process_call(c, play_from_next, CRAWLS, 4);
}

/* So fast that he leaves the opponent no time: F7 is 1 if the opponent blocks. */
#define RUSHES 0x8C112020u
static void rush_over(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        next_move(c);
        return;
    }
    animation_hold();
    animation_waits(0x0014D11D);
    process_call(c, play_back, 0x8C112140u, 1);
}
PORT(8c112140, 200000) { rush_over(c); }
static void nudge(void) { spend(ROUTINE); F0 = OBJECT(AR6)->position.x = F6 + OBJECT(AR6)->position.x; }
PORT(8c112500, 24) { (void)c; nudge(); }
#define TREMBLES 0x8C112400u
static void trembles(kr_ctx *c) {                  /* for process_call */
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        F6 = 0.05f;
        nudge();
        process_sleep(2, TREMBLES, 1);
        break;
    case 1:
        F6 = -F6;
        nudge();
        process_sleep(2, TREMBLES, 2);
        break;
    default:
        process_return(c);
    }
}
PORT(8c112400, 200) { trembles(c); }
static void rush_blocked(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        doing(0x100E);
        fighter_stop(AR6);
        state_set(8);
        animation_hold();
        R5 = 8;
    } else {
        if (!--R5) {
            rush_over(c);
            return;
        }
        spend(47);
    }
    process_call(c, trembles, 0x8C1122E0u, 1);
}
PORT(8c1122e0, 200000) { rush_blocked(c); }
static void rush_lands(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) rush_over(c);
    else if (R7 == 1) rush_blocked(c);
    else process_sleep(8, 0x8C112240u, 1);
}
PORT(8c112240, 200000) { rush_lands(c); }
PORT(8c112540, 200000) {                           /* the hook: a step sounds every fifth frame */
    spend(ROUTINE);
    AR0 = AR6 == fighter_1 ? fighter_1_process : fighter_2_process;
    uint32_t left = VIEW(struct process, AR0)->spare[3] - 1;
    TESTED = left;
    R0 = left ? left : 5;
    EDIT(struct process, AR0)->spare[3] = R0;
    if (!left) play_random_step(c);
}
PORT(8c111fa0, 1000) { spend(ROUTINE); happens_now(11); doing(534); do_script(c, 0x8C328A00u); }
PORT(8c112020, 300000) {
    spend(ROUTINE);
    if (!step_now()) {
        R0 = SELF->spare[3] = 1;
        set_hook(0x8C112540u);
        R5 = 16;
    } else {
        uint32_t r5 = R5;
        face_opponent();
        R0 = 23;
        try_blow(c, BLOWS_4);
        if (LEAVE) return;
        R5 = r5;
        if (FLAGS & CARRY) {
            rush_lands(c);
            return;
        }
        if (!--R5) {
            rush_over(c);
            return;
        }
        spend(53);
    }
    process_sleep(1, RUSHES, 1);
}

/* ---- Jax: a dash with a fist that drills (40017) ----------------------------------------------------------------------------------------------------------------------- */

#define FISTS 0x8C112660u
#define FIST_DRILLS 0x8C112840u
PORT(8c1125e0, 1000) { spend(ROUTINE); happens_now(12); doing(533); do_script(c, 0x8C328A20u); }
static void fist_slows(kr_ctx *c) {
    spend(ROUTINE);
    speed_up(F0 = 0.9f);
    frame_play(c);
    if (LEAVE) return;
    if (FLAGS & CARRY) OBJECT(AR6)->frame = (int32_t)(R0 = 23);
}
PORT(8c112bc0, 10000) { fist_slows(c); }
static void fist_ends(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        move_over(c);
        return;
    }
    R0 = 168;
    opponent_reacts(c);
    if (LEAVE) return;
    fighter_stop(AR6);
    process_sleep(20, 0x8C112A40u, 1);
}
PORT(8c112a40, 200000) { fist_ends(c); }
static void fist_blocked(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        move_over(c);
        return;
    }
    fighter_stop(AR6);
    state_set(8);
    doing(0x100E);
    process_sleep(40, 0x8C112AE0u, 1);
}
PORT(8c112ae0, 200000) { fist_blocked(c); }
static void fist_drills(kr_ctx *c) {               /* twice, with a push each time */
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        if (R7 == 1) {
            fist_blocked(c);
            return;
        }
        opponent_in_air();
        if (FLAGS & CARRY) {
            fist_ends(c);
            return;
        }
        R0 = (uint32_t)OBJECT(AR6)->frame;
        if ((int32_t)R0 <= 24) R0 = 24;
        OBJECT(AR6)->frame = (int32_t)R0;
        R5 = 2;
        break;
    case 1:
        take_velocity_back();
        speed_up(F0 = 0.9f);
        process_sleep(5, FIST_DRILLS, 2);
        return;
    default:
        R0 = 157;
        opponent_reacts(c);
        if (LEAVE) return;
        AR0 = SELF->stack - 1;
        R5 = *VIEW(uint32_t, AR0);
        SELF->stack = AR0;
        if (!--R5) {
            fist_ends(c);
            return;
        }
        spend(116);
    }
    AR0 = SELF->stack;
    *EDIT(uint32_t, AR0) = R5;
    SELF->stack = ++AR0;
    shake(R4 = 6);
    put_velocity_aside();
    process_sleep(5, FIST_DRILLS, 1);
}
PORT(8c112840, 200000) { fist_drills(c); }
PORT(8c112660, 300000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        set_hook(0x8C112BC0u);
        R5 = 15;
        break;
    case 1:
        fist_slows(c);
        if (LEAVE) return;
        if (!--R5) {
            state_set(8);
            clear_hook();
            process_call(c, play_back, FISTS, 2);
            return;
        }
        spend(70);
        break;
    default:
        move_over(c);
        return;
    }
    uint32_t r5 = R5;
    R0 = 22;
    try_blow(c, BLOWS_4);
    if (LEAVE) return;
    R5 = r5;
    if (FLAGS & CARRY) fist_drills(c);
    else process_sleep(1, FISTS, 1);
}

/* ---- Cage: a kick with his shadow behind him (4001b), and a punch like that (4001c) ------------------------------------------------------------------------------------- */

static void shadow_colour(void) {                  /* by how often he has done it */
    spend(ROUTINE);
    R0 = GLOBAL(uint32_t, AR6 == fighter_1 ? 0x8C315474u : 0x8C315478u) & 1;
    shadow_is_other = R0;
}
PORT(8c1110e0, 24) { (void)c; shadow_colour(); }
#define SHADOW_KICK 0x8C1111C0u
#define SHADOW_LANDS 0x8C111440u
PORT(8c111140, 10000) {
    spend(ROUTINE);
    doing(536);
    shadow_colour();
    spend(ROUTINE);
    process_start(0x8C075C00u, 141);               /* the shadow */
    do_script(c, 0x8C328998u);
}
static void shadow_kick_lands(kr_ctx *c) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        fighter_stop(AR6);
        R5 = 24;
        frame_go(c, 24);
        if (!LEAVE) process_sleep(10, SHADOW_LANDS, 1);
        break;
    case 1:
        process_call(c, play_back, SHADOW_LANDS, 2);
        break;
    default:
        move_over(c);
    }
}
PORT(8c111440, 200000) { shadow_kick_lands(c); }
PORT(8c1111c0, 300000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    switch (step) {
    case 0:
    case 1:
        break;
    case 2:
        set_hook(SLOWER);
        R5 = 12;
        break;
    case 3:
        if (!--R5) {
            doing_1006();
            process_sleep(10, SHADOW_KICK, 4);
            return;
        }
        spend(63);
        break;
    case 4:
        fighter_stop(AR6);
        process_call(c, play_back, SHADOW_KICK, 5);
        return;
    default:
        move_over(c);
        return;
    }
    uint32_t r5 = R5;
    R0 = 25;
    try_blow(c, BLOWS_4);
    if (LEAVE) return;
    if (step >= 2) R5 = r5;
    if (FLAGS & CARRY) {
        shadow_kick_lands(c);
        return;
    }
    if (step < 2) {
        frame_go_next(c);
        if (LEAVE) return;
    }
    process_sleep(1, SHADOW_KICK, step < 2 ? step + 1 : 3);
}

#define SHADOW_PUNCH 0x8C1115E0u
#define SHADOW_SHAKES 0x8C111760u
#define SHADOW_FALLS 0x8C111920u
PORT(8c111580, 1000) { spend(ROUTINE); doing(537); shadow_colour(); do_script(c, 0x8C3289B8u); }
static void shadow_falls(kr_ctx *c) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        state_clear(0x20);
        set_hook(SLOWER);
        R5 = 29;
        process_call(c, play_until, SHADOW_FALLS, 1);
        break;
    case 1:
        process_call(c, play_from_here, SHADOW_FALLS, 2);
        break;
    default:
        move_over(c);
    }
}
PORT(8c111920, 200000) { shadow_falls(c); }
static void jolt_up(kr_ctx *c) { jolt(c, 0x8C111AA0u, -0.6f); }
PORT(8c111aa0, 20000) { jolt_up(c); }
static void shadow_shakes(kr_ctx *c) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        state_clear(0x20);
        if (R7 == 1) {
            bounce_off_far(c);
            return;
        }
        process_call(c, jolt_up, SHADOW_SHAKES, 1);
        break;
    case 1:
        R0 = 94;
        opponent_reacts(c);
        if (!LEAVE) process_call(c, jolt_up, SHADOW_SHAKES, 2);
        break;
    default:
        R0 = 95;
        opponent_reacts(c);
        if (LEAVE) return;
        F0 = OBJECT(AR6)->fall = 0.02f;
        shadow_falls(c);
    }
}
PORT(8c111760, 200000) { shadow_shakes(c); }
PORT(8c1115e0, 300000) {
    spend(ROUTINE);
    if (!step_now()) {
        spend(ROUTINE);
        process_start(0x8C075E80u, 142);           /* the shadow */
        state_set(0x20);
        F0 = OBJECT(AR6)->velocity.y = -0.12f;
        volatile float slowly = 0.1f;              /* multiplied while the game runs, which may round otherwise */
        F0 = OBJECT(AR6)->fall = -0.01f * slowly;
        R5 = 6;
    } else {
        if (!--R5) {
            F0 = OBJECT(AR6)->fall = 0.01f;
            shadow_falls(c);
            return;
        }
        spend(62);
    }
    uint32_t r5 = R5;
    R0 = 26;
    try_blow(c, BLOWS_4);
    if (LEAVE) return;
    R5 = r5;
    if (FLAGS & CARRY) shadow_shakes(c);
    else process_sleep(1, SHADOW_PUNCH, 1);
}

/* ---- Kung Lao: through the ground (40022, from there 4002a), and a spin with his hat (40025) ------------------------------------------------------------------------------- */

static void falls_and_over(kr_ctx *c) { in_air_and_over(c, 0x8C11B3C0u); }
PORT(8c11b3c0, 200000) { falls_and_over(c); }
#define DIVES 0x8C11B1A0u
static void dives(kr_ctx *c) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        opponent_place();
        F6 = F0;
        F7 = F1;
        animation_waits(JUMP);
        R5 = 17;
        frame_go(c, 17);
        if (LEAVE) return;
        F4 = -4.0f;
        process_call(c, until_higher, DIVES, 1);
        return;
    case 1:
        F0 = OBJECT(AR6)->position.y = 0.0f;
        F0 = F6;
        F1 = F7;
        appear_behind();
        face_opponent();
        break;
    default:
        F0 = OBJECT(AR6)->position.y;
        F1 = OBJECT(AR6)->ground;
        if (!(F0 > F1)) {
            AR0 = 0x000CA45F;
            set_moves();
            F0 = OBJECT(AR6)->fall = 0.02f;
            falls_and_over(c);
            return;
        }
        spend(34);
    }
    process_sleep(1, DIVES, 2);
}
PORT(8c11b1a0, 200000) { dives(c); }
static void dive_begins(kr_ctx *c) {
    sway();
    show_first(c);
    if (LEAVE) return;
    doing(547);
    R2 = 0x1DA1;
    play_numbered(c);
    OBJECT(AR6)->velocity.y = -0.2f;
}
PORT(8c11b460, 300000) { spend(ROUTINE); dive_begins(c); if (!LEAVE) dives(c); }
PORT(8c11b500, 300000) {
    spend(ROUTINE);
    if (!step_now()) {
        dive_begins(c);
        if (LEAVE) return;
        F4 = -4.0f;
        process_call(c, until_higher, 0x8C11B500u, 1);
        return;
    }
    F0 = OBJECT(AR6)->position.y = 0.0f;
    OBJECT(AR6)->velocity.y = -0.2f;
    dives(c);
}

/* What goes round him while he spins. */
#define SPIN_CLOUD 0x8C11B680u
PORT(8c11b680, 100000) {
    spend(ROUTINE);
    if (!step_now()) {
        AR1 = 0x0015C273;
        object_from_model(c);
        if (LEAVE) return;
        OBJECT(AR0)->position = OBJECT(AR6)->position;
        AR1 = OBJECT(AR0)->parts;
        PART(AR1)->number = 1;
        R0 = PART(AR1)->flags |= 0x600;
        object_show_world(c, AR0);
        if (LEAVE) return;
        AR4 = AR0;
    } else {
        AR0 = AR4;
        F0 = OBJECT(AR6)->position.x;
        F1 = OBJECT(AR6)->position.z;
        OBJECT(AR0)->position.x = F0;
        OBJECT(AR0)->position.z = F1;
        R0 = VIEW(struct process, AR5)->doing;
        if (R0 != 548) {
            object_free(AR0);
            process_end();
            return;
        }
        spend(53);
    }
    process_sleep(1, SPIN_CLOUD, 1);
}
#define SPINS 0x8C11B880u
#define SPIN_HITS 0x8C11BA60u
PORT(8c11b800, 200000) {
    spend(ROUTINE);
    doing(548);
    R2 = 0x1DA6;
    play_numbered(c);
    AR5 = AR7;
    process_start(SPIN_CLOUD, 169);
    do_script(c, 0x8C329194u);
}
static void spin_blocked(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        happens_now(8);
        move_over(c);
        return;
    }
    doing(0x1015);
    R0 = 7;
    opponent_reacts(c);
    if (LEAVE) return;
    state_set(8);
    fighter_stop(AR6);
    animation_runs(0x0014CDBA);
    process_sleep(60, 0x8C11BC20u, 1);
}
PORT(8c11bc20, 300000) { spin_blocked(c); }
static void spin_hits(kr_ctx *c) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        opponent_guards();
        if (FLAGS & CARRY) {
            spin_blocked(c);
            return;
        }
        R0 = 5;
        after_finish(0x8C0A59C0u);
        R0 = 34;
        opponent_reacts(c);
        if (LEAVE) return;
        play_from_list(c, SOUNDS_2, 62);
        if (!LEAVE) process_sleep(2, SPIN_HITS, 1);
        break;
    case 1:
        doing(0);
        F0 = 0.12f;
        take_health(c);
        if (LEAVE) return;
        happens_now(8);
        AR0 = SELF->opponent;
        R0 = EDIT(struct process, AR0)->blows += 1;             /* the game means his process, but this is his object */
        process_sleep(1, SPIN_HITS, 2);
        break;
    default:
        move_over(c);
    }
}
PORT(8c11ba60, 300000) { spin_hits(c); }
static void spin_sound(kr_ctx *c) {
    spend(ROUTINE);
    R1 = SELF->spare[6] - 1;
    if (!R1) R1 = 20;
    SELF->spare[6] = R1;
    if (R1 != 20) return;
    R2 = 0x1DA6;
    play_numbered(c);
}
PORT(8c11bd40, 100000) { spin_sound(c); }
PORT(8c11b880, 400000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        R0 = SELF->spare[6] = 40;
        break;
    case 1:
        F0 = apart;
        if (1.0f > F0) {
            spin_hits(c);
            return;
        }
        spin_sound(c);
        if (LEAVE) return;
        speed_up(F0 = 0.6f);
        F7 = 1.0f;
        steered();
        both_ports();
        if (lets_go(2)) {                          /* either of two buttons keeps it going */
            spend(80);
        } else if (lets_go(4)) {
            spend(94);
        } else {
            fighter_stop(AR6);
            state_set(8);
            process_sleep(12, SPINS, 2);
            return;
        }
        break;
    default:
        happens_now(20);
        move_over(c);
        return;
    }
    process_sleep(1, SPINS, 1);
}

/* ---- Cyrax: he falls to pieces and is somewhere else (40023), and grips from above (4002b) ----------------------------------------------------------------------------------- */

/* The pieces: a list of models, each with a process of its own. */
enum { PIECES = 0x8C32946C };
static void piece_ahead(float speed) {
    spend(ROUTINE);
    F0 = speed;
    AR0 = VIEW(struct process, AR5)->toward_x;
    F6 = *VIEW(float, AR0);
    AR0 = VIEW(struct process, AR5)->toward_z;
    F7 = *VIEW(float, AR0);
    F6 = F6 * speed;
    F7 = speed * F7;
    OBJECT(AR6)->velocity.x = F6;
    OBJECT(AR6)->velocity.z = F7;
}
PORT(8c11c3a0, 24) { (void)c; piece_ahead(F0); }
#define PIECE 0x8C11C420u
PORT(8c11c420, 100000) {
    spend(ROUTINE);
    if (!step_now()) {
        R0 = R4;
        part_to_model(c);
        if (LEAVE) return;
        if (!(FLAGS & ZERO)) {
            AR6 = AR0;
            piece_ahead(R5 & 1 ? -0.1f : 0.1f);
            OBJECT(AR6)->velocity.y = (int32_t)R5 > 5 ? 0.1f : -0.1f;
            process_sleep(45, PIECE, 1);
            return;
        }
    } else {
        object_free_quietly(AR6);
    }
    process_end();
}
static void to_pieces(void) {
    spend(ROUTINE);
    R6 = GLOBAL(uint32_t, ADDRESS(AR6) + 0x6C);
    R7 = GLOBAL(uint32_t, ADDRESS(AR6) + 0x74);
    R5 = 0;
    for (uint32_t at = PIECES; GLOBAL(uint32_t, at) != 0xFFFFFFFFu; at += 4) {
        if (at != PIECES) spend(22);
        R4 = GLOBAL(uint32_t, at);
        R5++;
        AR2 = PIECE;
        R2 = 0;
        AR5 = AR7;
        spend(ROUTINE);
        process_create(AR2);
    }
}
PORT(8c11c580, 60000) { (void)c; to_pieces(); }
#define VANISHES 0x8C11C660u
PORT(8c11c660, 300000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        animation_runs(0x0015638D);
        doing(546);
        process_sleep(10, VANISHES, 1);
        break;
    case 1:
        R2 = 0x1CC0;
        play_numbered(c);
        orange_flash(c);
        if (LEAVE) return;
        to_pieces();
        R0 = OBJECT(AR6)->flags ^= HIDDEN;
        process_sleep(20, VANISHES, 2);
        break;
    case 2:
        fighter_stop(AR6);
        opponent_place();
        appear_behind();
        face_opponent();
        fighter_stand(AR6);
        process_sleep(10, VANISHES, 3);
        break;
    case 3:
        R2 = 0x1CC0;
        play_numbered(c);
        process_sleep(5, VANISHES, 4);
        break;
    default:
        R0 = OBJECT(AR6)->flags &= ~(uint32_t)HIDDEN;
        happens_now(4);
        next_move(c);
    }
}

PORT(8c11d440, 100000) {
    spend(ROUTINE);
    doing(552);
    R2 = 0x1E0A;
    play_numbered(c);
    do_script(c, 0x8C3294D8u);
}
static void drops_and_over(kr_ctx *c) { in_air_and_over(c, 0x8C11D520u); }
PORT(8c11d520, 200000) { drops_and_over(c); }
PORT(8c11d4a0, 200000) {
    spend(ROUTINE);
    AR0 = 0x000CA53E;
    set_moves();
    F0 = OBJECT(AR6)->fall = 0.02f;
    drops_and_over(c);
}
PORT(8c11d5c0, 400000) {
    spend(ROUTINE);
    R0 = 14;
    try_blow(c, BLOWS_4);
    if (LEAVE) return;
    if (!(FLAGS & CARRY)) {
        drops_and_over(c);
        return;
    }
    if (R7 == 1) {
        bounce_off(c);
        return;
    }
    face_opponent();
    finish_timer = R0 = 90;
    R0 = 8;
    opponent_suffers(c);
    if (LEAVE) return;
    take_hold(c);
    if (LEAVE) return;
    R2 = 0x1CE3;
    play_numbered(c);
    do_script(c, 0x8C329510u);
}
PORT(8c11d7e0, 100) { (void)c; both_fall(0.02f); }
PORT(8c11d6c0, 200) { spend(ROUTINE); set_hook(0x8C11D7E0u); do_script(c, 0x8C329534u); }
PORT(8c11d700, 1000) {
    spend(ROUTINE);
    clear_hook();
    AR0 = SELF->opponent;
    F0 = OBJECT(AR6)->fall = 0.02f;
    OBJECT(AR0)->fall = F0;
    stack_push(0x8C11D7A0u);
    wait_to_land(c);
}
PORT(8c11d7a0, 200000) { hurts_and_jumps_back(c); }

/* ---- Mileena: a roll (40024), and down from above on his other side (40026) ------------------------------------------------------------------------------------------------------ */

#define MILEENA_ROLLS 0x8C11CDC0u
PORT(8c11cdc0, 300000) {
    spend(ROUTINE);
    uint32_t next = 2;
    switch (step_now()) {
    case 0:
        happens_now(21);
        doing(544);
        R2 = 0x1E0F;
        play_numbered(c);
        animation_waits(SOMERSAULT);
        process_call(c, play_fast, MILEENA_ROLLS, 1);
        return;
    case 1:
        F0 = OBJECT(AR6)->position.y = -0.5f;
        F7 = OBJECT(AR6)->spin.x = 0.4f;
        go_towards(F0 = 0.2f);
        R5 = 24;
        break;
    case 2: {
        uint32_t r5 = R5;
        R0 = 39;
        try_blow(c, BLOWS_4);
        if (LEAVE) return;
        R5 = r5;
        if (FLAGS & CARRY) {
            if (R7 == 1) {
                bounce_off(c);
                return;
            }
            R5 = 8;
            next = 3;
        } else {
            if (!--R5) goto over;
            spend(69);
        }
        break;
    }
    case 3:
        if (!--R5) goto over;
        spend(69);
        next = 3;
        break;
    default:
        face_opponent();
        move_over(c);
        return;
    }
    process_sleep(1, MILEENA_ROLLS, next);
    return;
over:
    unrolled(c);
    if (LEAVE) return;
    fighter_stop(AR6);
    fighter_stand(AR6);
    process_call(c, play_back_from_here, MILEENA_ROLLS, 4);
}

PORT(8c11d240, 200000) { spend(ROUTINE); tries_from_air(c, 0x8C3294A0u); }
PORT(8c11d200, 100000) {
    spend(ROUTINE);
    if (R7 == 1) bounce_off_flat(c);
    else do_script(c, 0x8C328B48u);
}
PORT(8c11d280, 200000) {
    spend(ROUTINE);
    if (!step_now()) {
        sway();
        show_first(c);
        if (LEAVE) return;
        doing(545);
        R2 = 0x1E0A;
        play_numbered(c);
        OBJECT(AR6)->velocity.y = 0.2f;
        F4 = 0.0f;
        process_call(c, until_lower, 0x8C11D280u, 1);
        return;
    }
    OBJECT(AR6)->position.y = -4.0f;
    happens_now(4);
    F0 = 0.8f;
    F1 = 0.0f;
    before_opponent(c);
    if (LEAVE) return;
    face_opponent();
    do_script(c, 0x8C3294B8u);
}

/* ---- Kitana: her fans lift the opponent (40027) ------------------------------------------------------------------------------------------------------------------------------------ */

#define LIFTS 0x8C11A960u
#define FAN_WIND 0x8C11AD60u
enum { LIFT_LEFT = 12 };                           /* where in the process the time is */
PORT(8c11a900, 300) { spend(ROUTINE); doing(279); finish_timer = R0 = 1; do_script(c, 0x8C329130u); }
PORT(8c11ace0, 500) {                              /* what each ring of the wind does by itself: it fades and grows */
    (void)c;
    spend(ROUTINE);
    part_shade(AR1);
    if (paused_by) return;
    R0 = MOTION(AR1)->shade -= 8;
    F0 = MOTION(AR1)->size += 0.05f;
}
static void wind_ring(kr_ctx *c) {
    spend(ROUTINE);
    ref she = AR6;
    motions_start_over();
    parts_find_places(c);
    if (LEAVE) return;
    R0 = 10;
    motion_with(10);
    if (!(FLAGS & ZERO)) {
        AR2 = AR1;
        if (object_from_script(c, 0x000CA453)) {
            struct object *ring = OBJECT(AR6);
            const float *hand = VIEW(struct { float at[19]; }, AR2)->at;
            ring->kind = 171;
            F0 = ring->position.x = hand[15];
            F0 = ring->position.y = hand[16];
            F0 = ring->position.z = hand[17];
            ring->velocity.y = -0.01f;
            ref made = AR0;
            go_backwards(-0.01f);
            AR0 = made;
            ring->fall = 0.4f;
            R5 = OBJECT(she)->flags & MIRRORED;
            R0 = ring->flags |= R5;
            AR1 = OBJECT(AR0)->parts;
            PART(AR1)->number = 1;
            R0 = PART(AR1)->flags |= 0x600;
            AR0 = ring->parts;
            AR1 = PART(AR0)->motion;
            MOTION(AR1)->flags |= SIZED;
            MOTION(AR1)->size = 0.7f;
            MOTION(AR1)->shade = 255;
            R0 = MOTION(AR1)->draw = 0x8C11ACE0u;
            AR0 = AR6;
            spend(ROUTINE);
            list_append(list_7174, AR0);
        }
        if (LEAVE) return;
    }
    AR6 = she;
}
PORT(8c11afa0, 200000) { wind_ring(c); }
static int wind_ring_now(kr_ctx *c) {              /* every sixteenth frame */
    if (!--AR4) {
        wind_ring(c);
        AR4 = 16;
    }
    return !LEAVE;
}
static void fan_picture(kr_ctx *c) {               /* the next of 18 */
    pose(c);
    if (LEAVE) return;
    R0 = (uint32_t)OBJECT(AR6)->frame + 1;
    if ((int32_t)R0 > 18) R0 = 0;
}
PORT(8c11a960, 500000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        AR5 = AR7;
        process_start(FAN_WIND, 129);
        SELF->local[LIFT_LEFT] = 96;
        R2 = 0x1D15;
        play_numbered(c);
        AR4 = 1;
        process_sleep(1, LIFTS, 1);
        return;
    case 1:
        if (!wind_ring_now(c)) return;
        fan_picture(c);
        if (LEAVE) return;
        R0 = opponent_doing() & 0xF00;
        if (R0 != 512) {
            OBJECT(AR6)->frame = (int32_t)R0;
            R0 = 37;
            try_blow(c, BLOWS_4);
            if (LEAVE) return;
            if (FLAGS & CARRY) {
                if (R7 != 1) SELF->local[LIFT_LEFT] = 48;
                break;
            }
        }
        R0 = --SELF->local[LIFT_LEFT];
        if ((int32_t)R0 >= 0) {
            spend(103);
            process_sleep(1, LIFTS, 1);
            return;
        }
        goto over;
    case 2:
        R0 = --SELF->local[LIFT_LEFT];
        if ((int32_t)R0 < 0) {
            AR5 = SELF->opponent;
            F0 = OBJECT(AR5)->position.y;
            if (!(F0 > -2.8f)) goto over;
        }
        spend(135);
        break;
    default:
        doing(0);
        move_over(c);
        return;
    }
    if (!wind_ring_now(c)) return;
    fan_picture(c);
    if (LEAVE) return;
    OBJECT(AR6)->frame = (int32_t)R0;
    process_sleep(1, LIFTS, 2);
    return;
over:
    animation_waits(0x001563ED);
    R5 = 13;
    frame_go(c, 13);
    if (!LEAVE) process_call(c, play_back_from_here, LIFTS, 3);
}
/* The wind round her, as long as she is at it. */
PORT(8c11ad60, 200000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0: {
        missile_begins();
        aims();
        AR1 = 0x0015C173;
        object_from_model(c);
        if (LEAVE) return;
        object_show_world(c, AR0);
        if (LEAVE) return;
        OBJECT(AR0)->kind = 67;
        OBJECT(AR0)->spin.z = -0.2f;
        const struct vector *she = &OBJECT(AR6)->position;
        F0 = she->x;
        F1 = she->y + -0.2f;
        F2 = she->z;
        OBJECT(AR0)->position = (struct vector){F0, F1, F2};
        AR1 = OBJECT(AR0)->parts;
        PART(AR1)->number = 1;
        R0 = PART(AR1)->flags |= 0x600;
        AR4 = AR6;
        AR6 = AR0;
        process_sleep(1, FAN_WIND, 1);
        return;
    }
    case 1:
        break;
    default: {
        AR0 = AR6;
        AR6 = AR4;
        const struct vector *she = &OBJECT(AR6)->position;
        F0 = she->x;
        F1 = she->y + -0.2f;
        F2 = she->z;
        OBJECT(AR0)->position = (struct vector){F0, F1, F2};
        AR4 = AR6;
        AR6 = AR0;
        R0 = VIEW(struct process, AR5)->doing;
        if (R0 != 279) {
            object_free_quietly(AR6);
            process_end();
            return;
        }
        spend(68);
    }
    }
    process_sleep(1, FAN_WIND, 2);
}

/* ---- Sektor: up from under the ground, with a fist (40028) ------------------------------------------------------------------------------------------------------------------------------ */

#define FROM_UNDER 0x8C11CAA0u
#define FIST_FALLS 0x8C11C860u
static void still_up(void) { F0 = OBJECT(AR6)->position.y; F1 = OBJECT(AR6)->ground; }
static void falls_on(float fall) { animation_runs(0x0015637B); F0 = OBJECT(AR6)->fall = fall; }
static void fist_falls(kr_ctx *c) {
    spend(ROUTINE);
    uint32_t next;
    switch (step_now()) {
    case 0:
        R2 = 0x40000000;                           /* 2.0 */
        if (R7 == 1) {
            state_clear(0x20);
            next = 1;
            break;
        }
        R0 = 202;
        opponent_reacts(c);
        if (LEAVE) return;
        state_set(0x20);
        next = 2;
        break;
    case 1:
        still_up();
        if (F0 > F1) {
            spend(32);
            state_clear(0x20);
            next = 1;
            break;
        }
        falls_on(0.01f);
        next = 3;
        break;
    case 2:
        still_up();
        if (F0 > F1) {
            spend(31);
            next = 2;
            break;
        }
        falls_on(0.02f);
        next = 3;
        break;
    default:
        he_in_air();
        if (!(FLAGS & CARRY)) {
            state_clear(0x20);
            face_opponent();
            move_over(c);
            return;
        }
        spend(31);
        next = 3;
    }
    process_sleep(1, FIST_FALLS, next);
}
PORT(8c11c860, 200000) { fist_falls(c); }
static void from_under(kr_ctx *c) {
    spend(ROUTINE);
    uint32_t next = 2;
    switch (step_now()) {
    case 0:
        show_first_picture(c, 0x001563D8);
        if (LEAVE) return;
        R2 = 0x1E9B;
        play_numbered(c);
        doing(551);
        state_set(0x20);
        OBJECT(AR6)->velocity.y = 0.1f;
        F4 = 0.0f;
        process_call(c, until_lower, FROM_UNDER, 1);
        return;
    case 1:
        animation_runs(0x00156375);
        F0 = OBJECT(AR6)->position.y = 0.0f;
        opponent_place();
        appear_behind();
        F0 = -0.2f;
        F1 = 0.0f;
        before_opponent(c);
        if (LEAVE) return;
        OBJECT(AR6)->velocity.y = -0.15f;
        F0 = OBJECT(AR6)->fall = 0.0f;
        animation_runs(0x00156378);
        break;
    case 2:
        R0 = 40;
        try_blow(c, BLOWS_4);
        if (LEAVE) return;
        if (FLAGS & CARRY) {
            fist_falls(c);
            return;
        }
        still_up();
        if (F0 > F1) {
            spend(38);
            break;
        }
        falls_on(0.01f);
        next = 3;
        break;
    default:
        he_in_air();
        if (!(FLAGS & CARRY)) {
            state_clear(0x20);
            face_opponent();
            move_over(c);
            return;
        }
        spend(94);
        next = 3;
    }
    process_sleep(1, FROM_UNDER, next);
}
PORT(8c11caa0, 300000) { port_keep_fr12(c, from_under); }

/* ---- Baraka: his blades (40029) ------------------------------------------------------------------------------------------------------------------------------------------------------------- */

/* They are parts of their own, with numbers below zero, that take the place of his hands. */
struct blade { uint32_t hand; int32_t number; ref model; };
static const struct blade blades[2] = {{8, -28, 0x0015C2DB}, {7, -29, 0x0015C2E3}};
void blades_out(kr_ctx *c) {
    spend(ROUTINE);
    for (int i = 0; i < 2; i++) {
        for (;;) {
            R0 = (uint32_t)blades[i].number;
            object_find_part(AR6, R0);
            if (!(FLAGS & ZERO)) break;
            R0 = blades[i].hand;
            AR0 = part_with(AR6, R0);
            AR2 = AR0;
            AR1 = blades[i].model;
            parts_from_model();
            if (FLAGS & ZERO) {
                if (i == 0) break;
                spend(42);                         /* the second one it tries again and again */
                continue;
            }
            R0 = PART(AR0)->number = (uint32_t)blades[i].number;
            R0 = PART(AR2)->flags |= UNSEEN;
            AR1 = AR2;
            spend(ROUTINE);
            list_prepend(AR1, AR0);
            break;
        }
    }
    R2 = 0x1C02;
    play_numbered(c);
}
PORT(8c14f540, 300000) { blades_out(c); }
void blades_in(void) {
    spend(ROUTINE);
    for (int i = 0; i < 2; i++) {
        R0 = blades[i].hand;
        AR0 = part_with(AR6, R0);
        if (!AR0) continue;
        PART(AR0)->flags &= ~4u;
        R0 = (uint32_t)blades[i].number;
        object_find_part(AR6, R0);
        if (!(FLAGS & ZERO)) part_free(AR0, AR6);
    }
}
PORT(8c14f6c0, 60000) { (void)c; blades_in(); }

#define BLADES 0x8C11BE20u
#define BLADES_HIT 0x8C11C060u
PORT(8c11bdc0, 200) { move_script(c, 550, 0x8C3291ACu); }
static void blade_sound(kr_ctx *c) {
    spend(ROUTINE);
    R0 = 34;
    R1 = SELF->spare[6] - 1;
    if (!R1) R1 = 10;
    SELF->spare[6] = R1;
    if (R1 == 10) play_from_list(c, SOUNDS_2, 34);
}
PORT(8c11c320, 100000) { blade_sound(c); }
static void blades_blocked(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        happens_now(8);
        move_over(c);
        return;
    }
    doing(0x1015);
    R0 = 7;
    opponent_reacts(c);
    if (LEAVE) return;
    state_set(8);
    fighter_stop(AR6);
    blades_in();
    animation_runs(0x0014CDBA);
    process_sleep(60, 0x8C11C200u, 1);
}
PORT(8c11c200, 300000) { blades_blocked(c); }
static void blades_on(kr_ctx *c);
static void blades_hit(kr_ctx *c) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        opponent_guards();
        if (FLAGS & CARRY) {
            blades_blocked(c);
            return;
        }
        R0 = 5;
        after_finish(0x8C0A59C0u);
        R0 = 206;
        opponent_reacts(c);
        if (LEAVE) return;
        R2 = 0x1C48;
        play_numbered(c);
        process_sleep(2, BLADES_HIT, 1);
        break;
    case 1:
        doing(0);
        F0 = 0.12f;
        take_health(c);
        if (LEAVE) return;
        happens_now(8);
        process_sleep(1, BLADES_HIT, 2);
        break;
    default:
        opponent_blows();
        if ((int32_t)R0 > 2) {
            blades_in();
            move_over(c);
        } else {
            blades_on(c);
        }
    }
}
PORT(8c11c060, 300000) { blades_hit(c); }
static void blades_on(kr_ctx *c) {
    enum { UNTIL_NEXT = 15 };                      /* where in the process the frames are until he may hit again */
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        R0 = SELF->spare[6] = 20;
        R5 = SELF->local[UNTIL_NEXT] = 8;
        process_sleep(1, BLADES, 1);
        return;
    case 1:
        R5 = --SELF->local[UNTIL_NEXT];
        if (!R5) {
            R5 = SELF->local[UNTIL_NEXT] = 8;
            R0 = opponent_doing() & 0xF00;
            if (R0 != 512) {
                F0 = apart;
                if (1.5f > F0) {
                    blades_hit(c);
                    return;
                }
            }
        }
        blade_sound(c);
        if (LEAVE) return;
        opponent_blows();
        if ((int32_t)R0 <= 2) {
            speed_up(F0 = 0.6f);
            F7 = 1.0f;
            steered();
            both_ports();
            R2 = AR6 == fighter_1 ? 32 : 0x2000;
            if (R2 & R0) {
                spend(126);
                process_sleep(1, BLADES, 1);
                return;
            }
        }
        fighter_stop(AR6);
        state_set(8);
        blades_in();
        process_sleep(1, BLADES, 2);
        return;
    default:
        happens_now(20);
        move_over(c);
    }
}
PORT(8c11be20, 400000) { blades_on(c); }
