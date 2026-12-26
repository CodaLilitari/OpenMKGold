/* The second fatalities of Sonya and Raiden. What they share with the others is in second_fatalities.c and scenes.c.
 *
 * AR4 is the loser and AR5 the winner. Every process of a scene keeps both in its own words FIRST and SECOND, and the
 * camera runs along curves (camera_work.c). The end of most is shown three times, each time from somewhere else.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "effects.h"
#include "scenes.h"

enum { NECK = 3 };
enum { PIECE = 116, PIECE_FALLS = 117, KISS = 118 };       /* kinds of objects */

/* ---- Sonya: a kiss that bursts his head ------------------------------------------------------------------------------ */

#define FLESH_LIES 0x8C0BB0E0u

PORT(8c1308a0, 60000) {                            /* the camera: behind her, */
    spend(ROUTINE);
    keep_two();
    AR5 = SELF->local[FIRST];
    AR4 = SELF->local[SECOND];
    arrow_between(c);
    if (LEAVE) return;
    arrow_goes(0.8f, -1.3f);
    ends();
}
PORT(8c130940, 60000) {                            /* along with the kiss, */
    spend(ROUTINE);
    if (step_now()) {
        ends();
        return;
    }
    AR5 = 0x000CB165;
    F4 = 0.0f;
    F7 = 0.035f;
    look_at = AR4;
    curve_from = look_at;
    AR4 = curve_from;
    process_call(c, curve_looking, 0x8C130940u, 1);
}
static void sees_again(kr_ctx *c, uint32_t routine, ref curve) {
    spend(ROUTINE);
    if (step_now()) {
        ends();
        return;
    }
    AR5 = curve;
    AR4 = look_at;
    F6 = 4.0f;
    process_call(c, curve_at_point, routine, 1);
}
PORT(8c130a40, 60000) { sees_again(c, 0x8C130A40u, 0x000CB175); }      /* and from two other places */
PORT(8c130b40, 60000) { sees_again(c, 0x8C130B40u, 0x000CB185); }

PORT(8c0ba1e0, 60000) {
    spend(ROUTINE);
    if (!step_now()) {
        process_start_as_this(0x8C1308A0u);
        process_start_as_this(0x8C130940u);
        hangings_rise(c);
        if (LEAVE) return;
        AR6 = AR5;
        AR4 = 0x0014D17A;
        process_call(c, changes_to, 0x8C0BA1E0u, 1);
        return;
    }
    hangings_back(c);
    if (!LEAVE) do_script(c, 0x8C31E780u);
}
PORT(8c0ba320, 9000) {
    spend(ROUTINE);
    two_again();
    process_start_as_this(0x8C0BA380u);
    do_script(c, 0x8C31E790u);
}

/* The kiss is an object of its own that glows. It keeps where it is and where he is, for the two other times. */
static void new_kiss(kr_ctx *c) {
    spend(ROUTINE);
    if (!object_from_script(c, 0x000C7B3Eu)) return;
    object_show_world(c, AR0);
    if (LEAVE) return;
    OBJECT(AR0)->kind = KISS;
    AR1 = OBJECT(AR0)->parts;
    PART(AR1)->flags = R0 = PART(AR1)->flags | 0x1600;
    AR6 = AR0;
    glow(0xFB43FB);
    set_flag(ZERO, !AR0);
}
PORT(8c0ba6c0, 60000) { new_kiss(c); }
static void once_more(kr_ctx *c) {
    spend(ROUTINE);
    static const uint8_t kinds[] = {KISS, 123, 119, 193};
    for (unsigned i = 0; i < sizeof kinds; i++) {
        R0 = kinds[i];
        kind_goes(c);
        if (LEAVE) return;
    }
    processes_stop(R0 = 193);
    processes_stop(R0 = 192);
    new_kiss(c);
    if (LEAVE) return;
    stack_push(AR6);                               /* the script below puts it back at its end */
    const struct process *self = SELF;
    OBJECT(AR6)->position = (struct vector){self->number[3], self->number[4], self->number[5]};
    processes_stop(R0 = 147);
    AR4 = self->local[FIRST];
    OBJECT(AR4)->position = (struct vector){self->number[0], self->number[1], self->number[2]};
    AR6 = AR4;
    part_shows_with(NECK);
    R0 = PIECE;
    kind_goes(c);
    if (LEAVE) return;
    R0 = PIECE_FALLS;
    kind_goes(c);
    if (LEAVE) return;
    fighter_stop(AR6);
    do_script(c, 0x8C31E7A0u);
}
PORT(8c0ba7a0, 300000) { once_more(c); }
PORT(8c0ba940, 24) { (void)c; spend(ROUTINE); AR6 = stack_pop(); }

static void kiss_flies(kr_ctx *c) {                /* for process_call: along a curve, to where he is */
    spend(ROUTINE);
    if (step_now()) {
        process_return(c);
        return;
    }
    AR5 = 0x000CB195;
    R4 = 0;
    F7 = 0.06f;
    R5 = 0x8C131BE0u;
    process_call(c, curve_as_it_is, 0x8C130C40u, 1);
}
PORT(8c130c40, 20000) { kiss_flies(c); }
#define THE_KISS 0x8C0BA380u
PORT(8c0ba380, 300000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    struct process *self = SELF;
    if (!step) {
        keep_two();
        AR6 = self->local[SECOND];
        motions_start_over();
        motion_with(R0 = 2);
        MOTION(AR1)->flags |= PLACED;
        MOTION(AR1)->point = (struct vector){0.0f, 0.04f, 0.0f};       /* her mouth */
        parts_find_places(c);
        if (LEAVE) return;
        AR3 = AR1;
        new_kiss(c);
        if (LEAVE) return;
        if (FLAGS & ZERO) {
            ends();
            return;
        }
        R0 = 19;
        scene_sound(c);
        if (LEAVE) return;
        R0 = 20;
        scene_sound(c);
        if (LEAVE) return;
        goes_to(AR6, &MOTION(AR3)->place);
        process_call(c, kiss_flies, THE_KISS, 1);
        return;
    }
    if (step == 1) {
        const struct vector *it = &OBJECT(AR6)->position;
        self->number[3] = it->x;
        self->number[4] = it->y;
        self->number[5] = it->z;
        AR4 = self->local[FIRST];
        const struct vector *he = &OBJECT(AR4)->position;
        self->number[0] = he->x;
        self->number[1] = he->y;
        self->number[2] = F0 = he->z;
        two_again();
        process_start_as_this(FLESH_LIES);
        process_start(0x8C0BA980u, 147);
        process_sleep(38, THE_KISS, 2);
        return;
    }
    port_hold(c, once_more);
    if (LEAVE) return;
    if (step == 2) {
        process_start_as_this(0x8C130A40u);
        process_start(0x8C0BA980u, 147);
        process_sleep(38, THE_KISS, 3);
    } else {
        process_start_as_this(0x8C130B40u);
        process_start(0x8C0BAA60u, 147);
        ends();
    }
}

/* It reaches his neck in five frames, sinks for three more and is gone. */
#define KISS_LANDS 0x8C0BAB40u
static void kiss_lands(kr_ctx *c) {
    spend(ROUTINE);
    uint32_t step = step_now();
    struct object *kiss = OBJECT(AR6);
    if (!step) {
        keep_two();
        ref it = AR6;
        AR6 = AR4;
        if (!places(c)) return;
        motion_with(R0 = NECK);
        AR6 = it;
        const struct vector *neck = &MOTION(AR1)->place;
        kiss->velocity.x = (neck->x - kiss->position.x) * 0.125f;
        kiss->velocity.y = (neck->y - kiss->position.y) * 0.125f;
        F1 = kiss->position.z;
        kiss->velocity.z = F0 = (neck->z - F1) * 0.125f;
        process_sleep(5, KISS_LANDS, 1);
        return;
    }
    if (step == 1) {
        AR4 = 2;
    } else if ((int32_t)--AR4 >= 0) {
        spend(36);
    } else {
        AR4 = SELF->local[FIRST];
        process_start(0x8C0BBAE0u, 147);
        F3 = kiss->velocity.x;
        F4 = kiss->velocity.z;
        F2 = 0.22f;
        AR4 = SELF->local[FIRST];
        R0 = VIEW(struct object, AR4)->flags;
        TESTED = R0 & MIRRORED;
        if (R0 & MIRRORED) {
            turned_left(c);
        } else {
            F2 = F2 - 0.01f;
            turned_right(c);
        }
        if (LEAVE) return;
        SELF->number[15] = F3;                     /* that way his flesh flies */
        SELF->number[17] = F4;
        object_free_quietly(AR6);
        AR6 = SELF->local[FIRST];
        if (!places(c)) return;
        motion_with(R0 = NECK);
        AR1 += offsetof(struct motion, place) / 4;
        R1 = 0x000C9F4C;
        spend(ROUTINE);
        bursts_at(BURSTS);
        shake(R4 = 5);
        process_return(c);
        return;
    }
    kiss->velocity.y = F0 = kiss->velocity.y - 0.05f;
    process_sleep(1, KISS_LANDS, 2);
}
PORT(8c0bab40, 90000) { kiss_lands(c); }
#define NO_HEAD 0x8C0BAE80u
static void no_head(kr_ctx *c) {                   /* pieces by a list, as in the fan; and he falls */
    spend(ROUTINE);
    if (step_now()) {
        do_script(c, 0x8C31E7B0u);
        return;
    }
    R0 = 29;
    scene_sound(c);
    if (LEAVE) return;
    R0 = 1;
    first_speaks(c);
    if (LEAVE) return;
    AR3 = 0x000C7B4E;
    for (;; spend(29)) {
        R0 = *VIEW(uint32_t, AR3++);
        if (!R0) break;
        R1 = *VIEW(uint32_t, AR3++);
        flesh_flies(c);
        if (LEAVE) return;
    }
    AR4 = 0x0014CFFD;
    process_call(c, changes_on_ground, NO_HEAD, 1);
}
PORT(8c0bae80, 900000) { no_head(c); }
PORT(8c0ba980, 900000) {
    spend(ROUTINE);
    if (!step_now()) {
        process_call(c, kiss_lands, 0x8C0BA980u, 1);
        return;
    }
    part_hides_with(NECK);
    no_head(c);
}
PORT(8c0baa60, 900000) {                           /* the last time for good */
    spend(ROUTINE);
    if (!step_now()) {
        process_call(c, kiss_lands, 0x8C0BAA60u, 1);
        return;
    }
    part_withdraws_with(NECK);
    no_head(c);
}
PORT(8c0bb000, 100000) {
    spend(ROUTINE);
    R0 = 24;
    scene_sound(c);
    if (LEAVE) return;
    controller_shakes(c, 2);
    if (!LEAVE) do_script(c, 0x8C31E7C0u);
}
PORT(8c0bb060, 90000) {
    spend(ROUTINE);
    if (!places(c)) return;
    motion_with(R0 = NECK);
    pool_under(c);
    if (!LEAVE) ends();
}

/* What has fallen bounces lower and lower, and then lies in a pool. */
static void bounces(kr_ctx *c) {
    spend(ROUTINE);
    falls_faster();
    struct object *it = OBJECT(AR0);
    F0 = it->position.y;
    if (0.0f > F0) {
        if (-0.05f > F0) drips_now_and_then(c);
        return;
    }
    if (F0 == 0.0f) return;
    it->position.y = 0.0f;
    F1 = it->velocity.y * -0.4f;
    if (F1 > -0.01f) {
        it->velocity = it->spin = (struct vector){0.0f, 0.0f, 0.0f};
        it->fall = 0.0f;
        it->position.y = -0.02f;
        F0 = it->position.x;
        F1 = it->position.z;
        flat_pool(c);
        return;
    }
    R0 = 25;
    scene_sound(c);
    if (LEAVE) return;
    F1 = random_around(0.008f) + F1;
    it->velocity.y = F1;
    F1 = it->velocity.x * 0.4f;
    F1 = random_float(2.0f) * F1;
    it->velocity.x = F1;
    F1 = it->velocity.z * 0.4f;
    F1 = random_float(3.0f) * F1;
    it->velocity.z = F1;
    spin_times(-0.95f);
}
PORT(8c0bb2e0, 60000) { bounces(c); }
PORT(8c0bb0e0, 900000) {                           /* what comes close enough hits the glass first */
    spend(ROUTINE);
    (void)step_now();
    for (AR0 = GLOBAL(ref, 0x8C309A7Cu);; AR0 = *VIEW(ref, AR0)) {
        set_flag(ZERO, !AR0);
        if (!AR0) break;
        struct object *it = OBJECT(AR0);
        R0 = it->kind;
        if (R0 == PIECE_FALLS) {
            bounces(c);
            if (LEAVE) return;
            spend(44);
            continue;
        }
        if (R0 != PIECE) {
            spend(35);
            continue;
        }
        drips_now_and_then(c);
        if (LEAVE) return;
        AR2 = AR0 + offsetof(struct object, position) / 4;
        depth_of_place();
        if (-1.2f > F0) {
            falls_faster();
            spend(16);
        } else {
            F0 = it->position.x;
            F1 = it->position.y;
            F2 = it->position.z;
            blood_picture(c);
            if (LEAVE) return;
            R0 = 23;
            scene_sound(c);
            if (LEAVE) return;
            it->velocity.x = -it->velocity.x;
            it->velocity.z = -it->velocity.z;
            it->velocity.y = it->velocity.y * 0.4f;
            spin_times(-0.9f);
            it->kind = R0 = PIECE_FALLS;
        }
        spend(153);
    }
    process_sleep(1, FLESH_LIES, 1);
}

/* Blood from his neck, for 33 times two drops. */
#define FOUNTAIN 0x8C0BBAE0u
static void drop_from_neck(kr_ctx *c) {            /* along the neck, from its lower end to a step above it */
    spend(ROUTINE);
    AR6 = AR4;
    motions_start_over();
    motion_with(R0 = 5);                           /* the words of two motions are used for the places */
    AR3 = AR1 + offsetof(struct motion, point) / 4;
    motion_with(R0 = 6);
    AR4 = AR1 + offsetof(struct motion, point) / 4;
    motion_with(R0 = NECK);
    MOTION(AR1)->flags |= PLACED;
    MOTION(AR1)->point = (struct vector){0.0f, 0.04f, 0.0f};
    parts_find_places(c);
    if (LEAVE) return;
    motion_with(R0 = NECK);
    *VECTOR(AR3) = MOTION(AR1)->place;
    MOTION(AR1)->point.y = -1.0f;
    parts_find_places(c);
    if (LEAVE) return;
    motion_with(R0 = NECK);
    *VECTOR(AR4) = MOTION(AR1)->place;
    F0 = VECTOR(AR4)->z;
    AR0 = scratch_a;
    AR1 = AR4;
    AR2 = AR3;
    vector_subtract(VECTOR(AR0), VECTOR(AR1), VECTOR(AR2));
    AR5 = AR3;
    AR2 = AR0;
    small_drop_flies(c);
}
PORT(8c0bbda0, 90000) { drop_from_neck(c); }
static void one_drop(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        AR4 = SELF->local[FIRST];
        process_return(c);
        return;
    }
    uint32_t left = R4;
    drop_from_neck(c);
    if (LEAVE) return;
    R4 = left;
    process_sleep(1, 0x8C0BBCC0u, 1);
}
PORT(8c0bbcc0, 90000) { one_drop(c); }
PORT(8c0bbae0, 60000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step == 1) {
        process_call(c, one_drop, FOUNTAIN, 2);
        return;
    }
    if (step == 2) {
        process_sleep(1, FOUNTAIN, 3);
        return;
    }
    if (!step) {
        controller_shakes(c, 3);
        if (LEAVE) return;
        process_start_as_this(0x8C10A720u);
        SELF->local[FIRST] = AR4;
        R4 = 33;
    } else if (!--R4) {
        ends();
        return;
    } else {
        spend(114);
    }
    process_call(c, one_drop, FOUNTAIN, 1);
}

/* ---- Raiden: lightning from both his hands --------------------------------------------------------------------------- */

/* Four balls of light at his hands (AR4 of their motions are kept), two of them the other way round, and bursts there. He
 * keeps it up while a script runs 31 times. Then the other one bursts, and that is shown three times. */
enum { BALL = 145, FLESH = 126, HEAD_OFF = 148 };
enum { HAND_1 = 9, HAND_2 = 10 };

#define SHOCKS 0x8C0BC1C0u
static void shock_script(kr_ctx *c) { script(c, 0x8C31E7DCu); }
PORT(8c0bc1a0, 100) { shock_script(c); }
PORT(8c0bc160, 9000) {
    spend(ROUTINE);
    process_start(0x8C0BC6C0u, 146);
    AR4 = 31;
    shock_script(c);
}
PORT(8c0bbf80, 90000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (!step) {
        process_start(0x8C0BE4E0u, 145);
        process_start_as_this(0x8C0BC500u);
        hangings_rise(c);
        if (LEAVE) return;
        AR6 = AR5;
        F6 = 1.35f;
        comes_near();
        process_sleep(16, 0x8C0BBF80u, 1);
        return;
    }
    if (step == 1) {
        hangings_back(c);
        if (LEAVE) return;
        AR4 = 0x0014D186;
        process_call(c, changes_to, 0x8C0BBF80u, 2);
        return;
    }
    two_again();
    AR6 = AR5;
    if (places(c)) do_script(c, 0x8C31E7CCu);
}
static void balls_shown(int on) {
    spend(ROUTINE);
    ref ar0 = AR0;
    for (AR0 = 0;; spend(39)) {
        R0 = BALL;
        next_in_world();
        if (FLAGS & ZERO) break;
        ref ball = AR0;
        AR0 = OBJECT(AR0)->parts;
        if (on) part_shows();
        else part_hides();
        AR0 = ball;
    }
    AR0 = ar0;
}
PORT(8c0bd0a0, 60000) { (void)c; balls_shown(1); }
PORT(8c0bd180, 60000) { (void)c; balls_shown(0); }
static void as_before(kr_ctx *c) {                 /* for the next time it is shown */
    spend(ROUTINE);
    processes_stop(R0 = 147);
    static const uint8_t kinds[] = {FLESH, 123, HEAD_OFF, 119, 127};
    for (unsigned i = 0; i < sizeof kinds; i++) {
        R0 = kinds[i];
        kind_goes(c);
        if (LEAVE) return;
    }
    AR6 = SELF->local[FIRST];
    OBJECT(AR6)->flags = R0 = OBJECT(AR6)->flags & ~(uint32_t)HIDDEN;
    balls_shown(1);
}
PORT(8c0bcfe0, 300000) { as_before(c); }
static void bursts_once(uint32_t camera) {
    if (camera) process_start(camera, 145);
    process_start(0x8C0BD260u, 147);
    process_start(0x8C0BC4A0u, 147);
}
PORT(8c0bc1c0, 300000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    switch (step) {
    case 0:
        if ((int32_t)--AR4 >= 0) {
            shock_script(c);
            return;
        }
        two_again();
        process_start_as_this(0x8C0BDE20u);
        process_start_as_this(0x8C10A720u);
        processes_stop(R0 = 146);
        bursts_once(0);
        process_sleep(2, SHOCKS, 1);
        return;
    case 1:
    case 3:
    case 5:
        process_start_as_this(0x8C108FE0u);
        if (step == 1) {
            controller_shakes(c, 4);
            if (LEAVE) return;
        }
        shake(R4 = 8);
        process_sleep(step == 5 ? 98 : 28, SHOCKS, step + 1);
        return;
    case 2:
    case 4:
        as_before(c);
        if (LEAVE) return;
        processes_stop(R0 = 145);
        bursts_once(step == 2 ? 0x8C0BE640u : 0x8C0BE740u);
        process_sleep(2, SHOCKS, step + 1);
        return;
    default:
        R0 = BALL;
        objects_free_kind(c);
        if (!LEAVE) ends();
    }
}
PORT(8c0bc4a0, 100) {
    spend(ROUTINE);
    AR6 = AR5;
    OBJECT(AR6)->animation = 0x0014D186;
    OBJECT(AR6)->frame = (int32_t)(R0 = 20);
    do_script(c, 0x8C31E7ECu);
}
PORT(8c0bc500, 60000) {                            /* the one it is done to */
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        keep_two();
        process_sleep(11, 0x8C0BC500u, 1);
        return;
    case 1: process_call(c, faces_him, 0x8C0BC500u, 2); return;
    case 2:
        AR4 = 0x0014D189;
        process_call(c, changes_on_ground, 0x8C0BC500u, 3);
        return;
    default:
        stands_like(AR4, AR5);
        AR6 = AR4;
        do_script(c, 0x8C31E81Cu);
    }
}

static void ball_there(kr_ctx *c) {                /* where the motion AR1 is: AR0, or zero is set */
    spend(2 * ROUTINE);
    if (!object_from_script(c, 0x000C7B60u)) return;
    OBJECT(AR0)->kind = R0 = BALL;
    object_show_world(c, AR0);
    if (!LEAVE) goes_to(AR0, &MOTION(AR1)->place);
}
PORT(8c0bcea0, 60000) { ball_there(c); }
PORT(8c0bcee0, 60000) { ball_there(c); }
PORT(8c0bcf20, 60000) {
    spend(ROUTINE);
    if (!object_from_script(c, R0)) return;
    OBJECT(AR0)->kind = R0 = BALL;
    object_show_world(c, AR0);
    if (!LEAVE) goes_to(AR0, &MOTION(AR1)->place);
}
static void other_way_round(void) { spend(ROUTINE); OBJECT(AR0)->flags = R0 = OBJECT(AR0)->flags | MIRRORED; }
PORT(8c0bce60, 24) { (void)c; other_way_round(); c->r[0] = R0; }
#define LIGHTNING 0x8C0BC6C0u
static void ball_flickers(ref ball, ref meshes) {  /* a list of meshes for its first motion */
    AR6 = ball;
    motion_with(R0 = 1);
    MOTION(AR1)->script = MOTION(AR1)->next = R0 = meshes;
}
PORT(8c0bc6c0, 300000) {
    enum { AT_1 = 4, AT_2 = 5, BALL_1 = 6, BALL_2 = 7, BALL_3 = 8, BALL_4 = 3 };       /* of the process's own words */
    spend(ROUTINE);
    uint32_t step = step_now();
    struct process *self = SELF;
    if (!step) {
        keep_two();
        AR6 = self->local[SECOND];
        if (!places(c)) return;
        motion_with(R0 = HAND_1);
        self->local[AT_1] = AR1;
        motion_with(R0 = HAND_2);
        self->local[AT_2] = AR1;
        ball_there(c);
        if (LEAVE) return;
        if (FLAGS & ZERO) goto none;
        self->local[BALL_1] = AR0;
        ball_there(c);
        if (LEAVE) return;
        if (FLAGS & ZERO) goto none;
        self->local[BALL_2] = AR0;
        AR1 = self->local[AT_1];
        ball_there(c);
        if (LEAVE) return;
        if (FLAGS & ZERO) goto none;
        other_way_round();
        self->local[BALL_3] = AR0;
        ball_there(c);
        if (LEAVE) return;
        if (FLAGS & ZERO) goto none;
        other_way_round();
        self->local[BALL_4] = AR0;
        process_sleep(5, LIGHTNING, 1);
        return;
    none:
        ends();
        return;
    }
    if (step == 1) {
        AR6 = self->local[BALL_1];
        motion_with(R0 = 1);
        AR2 = AR1;
        ball_flickers(self->local[BALL_3], 0x000C7B69);
        MOTION(AR2)->script = MOTION(AR2)->next = R0 = 0x000C7B6F;
        AR6 = self->local[BALL_2];
        motion_with(R0 = 1);
        AR2 = AR1;
        ball_flickers(self->local[BALL_4], 0x000C7B7F);
        MOTION(AR2)->script = MOTION(AR2)->next = R0 = 0x000C7B85;
        two_again();
        process_start_as_this(0x8C0BCB80u);
        R4 = 4;
    } else {
        if (++R4 > 120) R4 = 120;
        spend(127);
    }
    R5 = R4 >> 2;
    AR1 = self->local[AT_1] + offsetof(struct motion, place) / 4;
    not_busy();
    if (FLAGS & ZERO) {
        glow_add_times(0x80840, R0);
        glow_from(AR6);
        R1 = 0x000C9E69;
        bursts_if_few();
    }
    R1 = 0x000C9E4A;
    bursts_if_few();
    AR1 = self->local[AT_2] + offsetof(struct motion, place) / 4;
    R1 = 0x000C9E69;
    bursts_if_few();
    not_busy();
    if (FLAGS & ZERO) {
        R1 = 0x000C9E4A;
        bursts_if_few();
    }
    process_sleep(3, LIGHTNING, 2);
}
PORT(8c0bcb80, 200000) {                             /* he screams, */
    spend(ROUTINE);
    if (!step_now()) {
        keep_two();
        R0 = 12;
        first_speaks(c);
        if (LEAVE) return;
        process_start_as_this(0x8C0BCC80u);
        R0 = 44;
        scene_sound(c);
        if (!LEAVE) process_sleep(211, 0x8C0BCB80u, 1);
        return;
    }
    R0 = 30;
    scene_sound(c);
    if (!LEAVE) process_sleep(47, 0x8C0BCB80u, 2);
}
PORT(8c0bcc80, 100000) {                             /* and it crackles */
    spend(ROUTINE);
    (void)step_now();
    glow_add_times(0x101020, R0);
    R0 = random_below(3) + 31;
    scene_sound(c);
    if (LEAVE) return;
    AR2 = R0 = random_below(15) + 15;
    process_sleep(AR2, 0x8C0BCC80u, 1);
}
PORT(8c0bcd40, 100000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    R0 = step ? 28 : 21;
    scene_sound(c);
    if (LEAVE) return;
    if (step < 2) process_sleep(15, 0x8C0BCD40u, step + 1);
    else ends();
}

/* He bursts: flashes on his parts by a list, three times over. */
#define FLASHES 0x8C0BD260u
PORT(8c0bd260, 90000) {
    enum { PARTS = 0x000C7B8C };
    spend(ROUTINE);
    if (!step_now()) {
        keep_two();
        process_start_as_this(0x8C0BD4C0u);
        process_start_as_this(0x8C0BCD40u);
        AR6 = AR4;
        glow(0x806000);
        if (!places(c)) return;
        AR4 = 3;
        AR5 = PARTS;
    } else {
        R0 = *VIEW(uint32_t, AR5++);
        spend(130);
    }
    for (;; spend(147)) {
        R0 = *VIEW(uint32_t, AR5);
        if (R0) break;
        if ((int32_t)--AR4 < 0) {
            balls_shown(0);
            ends();
            return;
        }
        AR5 = PARTS;
    }
    ref ar6 = AR6;
    object_from_script(c, 0x000C7B99u);
    if (LEAVE) return;
    AR6 = ar6;
    if (FLAGS & ZERO) {
        ends();
        return;
    }
    object_show(list_7174, AR0);
    R0 = *VIEW(uint32_t, AR5);
    motion_with(R0);
    goes_to(AR0, &MOTION(AR1)->place);
    F0 = full_turn;
    OBJECT(AR0)->angles.z = random_float(F0);
    process_sleep(1, FLASHES, 1);
}

/* What is left of him. Each part on a list becomes an object: its number, the angle it flies at, and how it is turned. */
struct limb { uint32_t number; float angle; uint32_t unused[3]; struct vector angles; uint32_t unused8; };
static void limb_turned(void) {
    spend(ROUTINE);
    ref ar1 = AR1;
    uint32_t r1 = R1;
    struct object *it = OBJECT(AR0);
    it->angles = VIEW(struct object, AR4)->angles;
    it->spin = it->velocity = (struct vector){0.0f, 0.0f, 0.0f};
    AR1 = it->parts;
    struct part *part = PART(AR1);
    part->flags = (part->flags & 0xF0FFFFFFu) | 0x0A000000u;
    part->angles = VIEW(struct limb, AR3)->angles;
    F0 = part->angles.z;
    R1 = r1;
    AR1 = ar1;
}
PORT(8c0be380, 100) { (void)c; limb_turned(); }
static void limb_flies(kr_ctx *c) {                /* AR0, or zero is set */
    spend(ROUTINE);
    ref ar4 = AR4, ar5;
    AR6 = AR4;
    R0 = VIEW(struct limb, AR3)->number;
    part_flies(c);
    if (LEAVE) return;
    if (FLAGS & ZERO) goto none;
    spend(ROUTINE);
    if (object_number_parts(AR0)) object_add_motions(AR0);
    if (FLAGS & ZERO) goto none;
    ar5 = AR5;
    piece_there(c);
    if (LEAVE) return;
    F1 = 0.0f;
    R0 = OBJECT(AR0)->parts;
    if (!R0) goto none;
    uint32_t r2 = R2;
    piece_thrown(c);
    if (LEAVE) return;
    R2 = r2;
    AR4 = ar4;
    AR5 = ar5;
    limb_turned();
    R0 = 1;
    FLAGS &= ~(uint32_t)ZERO;
    return;
none:
    FLAGS |= ZERO;
    AR4 = ar4;
}
PORT(8c0be220, 200000) { limb_flies(c); }
static void tumbles(float to_the_side) {           /* the object AR0, in all directions */
    struct object *it = OBJECT(AR0);
    it->spin.x = random_around(0.1f);
    it->spin.y = random_around(0.1f);
    it->spin.z = random_around(0.1f);
    AR0 += offsetof(struct object, velocity) / 4;
    F2 = to_the_side;
    vector_about();
    AR0 -= offsetof(struct object, velocity) / 4;
}
static void limbs_off(kr_ctx *c) {
    spend(ROUTINE);
    two_again();
    AR3 = 0x000C7BA7;
    for (;; spend(154)) {
        R0 = VIEW(struct limb, AR3)->number;
        if (!R0) return;
        limb_flies(c);
        if (LEAVE || FLAGS & ZERO) return;
        struct object *it = OBJECT(AR0);
        it->kind = R0 = FLESH;
        it->velocity.y = -0.12f;
        it->fall = 0.015f;
        F2 = VIEW(struct limb, AR3)->angle;
        F2 = (OBJECT(AR6)->angles.y + F2) - 4.712389f;
        sine_and_cosine();
        F1 = F1 * 0.16f;
        F0 = F0 * 0.16f;
        R2 = OBJECT(AR6)->flags & MIRRORED;
        if (R2) F1 = -F1;
        it->velocity.x = F1;
        it->velocity.z = F0;
        tumbles(0.03f);
        AR3 += sizeof(struct limb) / 4;
    }
}
static void limbs_fly(kr_ctx *c) { port_keep_fr12(c, limbs_off); }
PORT(8c0bd640, 900000) { limbs_fly(c); }
static void head_flies(kr_ctx *c) {                /* straight up */
    spend(ROUTINE);
    two_again();
    AR3 = 0x000C7C25;
    limb_flies(c);
    if (LEAVE || FLAGS & ZERO) return;
    struct object *it = OBJECT(AR0);
    it->kind = R0 = HEAD_OFF;
    F2 = it->angles.y - 5.7f;
    sine_and_cosine();
    F2 = 0.0089f;
    F1 = F1 * F2;
    F0 = F0 * F2;
    R2 = OBJECT(AR6)->flags & MIRRORED;
    if (R2) F1 = -F1;
    it->velocity.x = F1;
    it->velocity.z = F0;
    it->velocity.y = -0.3f;
    it->fall = 0.008f;
    it->angles.x = 1.9f;
    it->spin.x = 0.0f;
    it->spin.y = 0.02f;
    it->spin.z = F0 = 0.01f;
}
PORT(8c0bd840, 200000) { head_flies(c); }
static void bit_flies(kr_ctx *c) {                 /* the object AR0, from the place of the motion AR4 */
    spend(ROUTINE);
    object_show_world(c, AR0);
    if (LEAVE) return;
    struct object *it = OBJECT(AR0);
    it->kind = R0 = FLESH;
    it->position = MOTION(AR4)->place;
    it->velocity.y = -0.12f;
    it->fall = 0.015f;
    F2 = random_float(full_turn);
    sine_and_cosine();
    F1 = F1 * 0.11f;
    F0 = F0 * 0.11f;
    it->velocity.x = F1;
    it->velocity.z = F0;
    tumbles(0.03f);
}
PORT(8c0bdc40, 90000) { bit_flies(c); }
static void bits_fly(kr_ctx *c) {                  /* 16 of four kinds, fewer if the arcade was busy */
    static const struct { ref model; uint8_t many, few; } bits[] = {
        {0x00162CB1, 2, 1}, {0x00162CB9, 3, 1}, {0x00162CC1, 4, 2}, {0x00162CC9, 3, 1}};
    spend(ROUTINE);
    AR5 = SELF->local[SECOND];
    AR6 = AR5;
    if (!places(c)) return;
    motion_with(R0 = HAND_2);
    AR4 = AR1;
    motion_with(R0 = HAND_1);
    struct vector *between = &MOTION(AR4)->place;  /* half way between the winner's hands */
    const struct vector *hand = &MOTION(AR1)->place;
    between->x = (between->x + hand->x) * 0.5f;
    between->y = (between->y + hand->y) * 0.5f;
    F0 = between->z = (between->z + hand->z) * 0.5f;
    for (unsigned i = 0; i < 4; i++) {
        AR5 = bits[i].many;
        not_busy();
        if (!(FLAGS & ZERO)) AR5 = bits[i].few;
        for (;;) {
            AR1 = bits[i].model;
            port_call(c, 0x8C0685E0u);
            if (LEAVE || FLAGS & ZERO) return;
            bit_flies(c);
            if (LEAVE) return;
            if ((int32_t)--AR5 < 0) break;
            spend(i ? 26 : 29);
        }
    }
}
PORT(8c0bd9c0, 900000) { bits_fly(c); }
#define IN_PIECES 0x8C0BD4C0u
PORT(8c0bd4c0, 900000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        keep_two();
        process_sleep(5, IN_PIECES, 1);
        return;
    case 1:
        limbs_fly(c);
        if (!LEAVE) process_sleep(3, IN_PIECES, 2);
        return;
    case 2:
        /* 8C0BD572 leaves the fighter in AR6 across the yield. The next
         * process can still see the previous value of AR0. */
        AR6 = SELF->local[FIRST];
        OBJECT(AR6)->flags = R0 = OBJECT(AR6)->flags | HIDDEN;
        process_sleep(5, IN_PIECES, 3);
        return;
    case 3:
        bits_fly(c);
        if (!LEAVE) process_sleep(8, IN_PIECES, 4);
        return;
    default:
        bits_fly(c);
        if (LEAVE) return;
        head_flies(c);
        if (!LEAVE) ends();
    }
}

/* Every frame all of it falls, and lies in a pool at last. Outside the arena nothing is left of it. */
static void flesh_falls(kr_ctx *c) {
    spend(ROUTINE);
    struct object *it = OBJECT(AR0);
    F0 = it->velocity.y;
    it->velocity.y = F0 = it->fall + F0;
    F0 = it->position.y;
    if (0.05f > F0) {
        if (-0.5f > F0) drips_now_and_then(c);
        return;
    }
    it->position.y = 0.0f;
    it->velocity = it->spin = it->angles = (struct vector){0.0f, 0.0f, 0.0f};
    it->fall = 0.0f;
    F0 = it->position.x;
    F1 = it->position.z;
    GLOBAL(float, 0x8C2F30D8u) = F0 * F0;
    GLOBAL(float, 0x8C2F30DCu) = F1 * F1;
    if (GLOBAL(float, 0x8C2F30D8u) + F1 * F1 > edge) {
        spend(ROUTINE);
        it->flags = R0 = it->flags | UNSEEN;
        FLAGS &= ~(uint32_t)CARRY;
    } else {
        flat_pool(c);
    }
}
PORT(8c0bdf00, 60000) { flesh_falls(c); }
static void head_falls_down(kr_ctx *c) {
    spend(ROUTINE);
    struct object *it = OBJECT(AR0);
    F0 = it->velocity.y;
    F0 = it->fall + F0;
    if (!(0.19f > F0)) F0 = 0.19f;
    it->velocity.y = F0;
    F0 = it->position.y;
    if (0.0f > F0) {
        if (-0.5f > F0) drips_now_and_then(c);
        return;
    }
    it->position.y = -0.01f;
    F0 = it->velocity.y * -0.6f;
    int still = F0 > -0.07f;
    if (still) {
        F0 = it->velocity.y;
        if (F0 == 0.0f) return;
    } else {
        it->velocity.y = F0;
    }
    R0 = 23;
    scene_sound(c);
    if (LEAVE) return;
    ref ar0 = AR0;
    shake(R4 = 7);
    AR0 = ar0;
    if (still) {
        it->velocity = it->spin = (struct vector){0.0f, 0.0f, 0.0f};
        it->fall = 0.0f;
        F0 = it->position.x;
        F1 = it->position.z;
        flat_pool(c);
        return;
    }
    it->spin.y = -it->spin.y;
    it->spin.x = -it->spin.x;
    it->spin.z = F0 = -it->spin.z;
    if (-0.5f > F0) drips_now_and_then(c);
}
PORT(8c0be020, 60000) { head_falls_down(c); }
static void each_frame(kr_ctx *c);
static void all_fall(kr_ctx *c) {
    spend(ROUTINE);
    AR0 = 0;
    for (;; spend(20)) {
        R0 = HEAD_OFF;
        next_in_world();
        if (FLAGS & ZERO) break;
        head_falls_down(c);
        if (LEAVE) return;
    }
    AR0 = 0;
    for (;; spend(21)) {
        R0 = FLESH;
        next_in_world();
        if (FLAGS & ZERO) break;
        flesh_falls(c);
        if (LEAVE) return;
    }
    each_frame(c);
}
PORT(8c0bde20, 900000) { all_fall(c); }
static void each_frame(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) all_fall(c);
    else process_sleep(1, 0x8C0BDDC0u, 1);
}
PORT(8c0bddc0, 900000) { each_frame(c); }

/* The camera for each of the three times. */
PORT(8c0be4e0, 60000) {
    spend(ROUTINE);
    if (step_now()) {
        ends();
        return;
    }
    keep_two();
    arrow_between(c);
    if (LEAVE) return;
    F1 = 0.0f;
    arrow_goes(0.0f, -1.75f);
    AR5 = 0x000C7C37;
    AR4 = curve_from;
    R4 = 0;
    F7 = 0.01f;
    process_call(c, curve_looking, 0x8C0BE4E0u, 1);
}
PORT(8c0be640, 60000) {
    spend(ROUTINE);
    if (step_now()) {
        ends();
        return;
    }
    keep_two();
    AR5 = 0x000C7C50;
    AR4 = curve_from;
    F6 = 4.0f;
    process_call(c, curve_at_point, 0x8C0BE640u, 1);
}
PORT(8c0be740, 60000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        keep_two();
        AR5 = 0x000C7C69;
        AR4 = curve_from;
        F6 = 4.0f;
        process_call(c, curve_at_point, 0x8C0BE740u, 1);
        return;
    case 1:
        process_sleep(140, 0x8C0BE740u, 2);
        return;
    case 2:
        process_start_as_this(0x8C0BE940u);
        AR5 = 0x000C7C82;
        AR4 = curve_from;
        R4 = 0;
        F7 = 0.06f;
        process_call(c, curve_looking, 0x8C0BE740u, 3);
        return;
    default: ends();
    }
}
PORT(8c0be940, 100) {                              /* what it looks at sinks */
    (void)c;
    spend(ROUTINE);
    if (!step_now()) AR4 = curve_from;
    F1 = 0.005f;
    F0 = OBJECT(AR4)->position.y + F1;
    if (-1.0f > F0) {
        OBJECT(AR4)->position.y = F0;
        process_sleep(1, 0x8C0BE940u, 1);
        return;
    }
    OBJECT(AR4)->position.y = F0 = -1.2f;
    ends();
}
