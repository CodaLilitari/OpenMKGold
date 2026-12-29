/* The second fatalities of Jarek, Cage and Kai. What they share with the others is in second_fatalities.c and scenes.c, and
 * seconds1.c says how a scene is made.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "effects.h"
#include "scenes.h"

enum { HEAD = 2, NECK = 3, CHEST = 4, RIGHT_HAND = 10 };

/* ---- Jarek: a saw ------------------------------------------------------------------------------------------------------- */

#define JAREKS 0x8C0C5B20u
PORT(8c0c5b20, 60000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        process_start_as_this(0x8C0C5D80u);
        process_sleep(1, JAREKS, 1);
        return;
    case 1:
        keep_two();
        camera_along(c, 0x000C7F40, 0.04f, JAREKS, 2);
        return;
    case 2: camera_along(c, 0x000C7F56, 0.04f, JAREKS, 3); return;
    case 3:
        AR0 = look_at;
        camera_along(c, 0x000C7F6C, 0.02f, JAREKS, 4);
        return;
    default: ends();
    }
}
PORT(8c0c5d80, 60000) {                            /* what it looks at: later that is the winner's head */
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        keep_two();
        arrow_between(c);
        if (LEAVE) return;
        arrow_goes(0.7f, -1.25f);
        process_sleep(154, 0x8C0C5D80u, 1);
        return;
    case 1: process_sleep(90, 0x8C0C5D80u, 2); return;
    case 2:
        AR5 = SELF->local[SECOND];
        AR6 = look_at;
        AR1 = AR7 + offsetof(struct process, local[3]) / 4;
        *VECTOR(AR1) = (struct vector){OBJECT(AR5)->position.x, -1.6f, OBJECT(AR5)->position.z};
        F0 = OBJECT(AR5)->position.z;
        F2 = 0.0f;
        F1 = 0.01f;
        thrown_to();
        R1 = (uint32_t)(int32_t)F1;
        process_sleep(R1, 0x8C0C5D80u, 3);
        return;
    default:
        OBJECT(AR6)->velocity = (struct vector){0.0f, 0.0f, 0.0f};
        F0 = 0.0f;
        ends();
    }
}

#define SAWS 0x8C0C4A00u
PORT(8c0c4a00, 200000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        process_start_as_this(JAREKS);
        process_start_as_this(0x8C0C4EE0u);
        hangings_rise(c);
        if (LEAVE) return;
        F6 = 1.0f;
        AR6 = AR5;
        comes_near();
        process_sleep(16, SAWS, 1);
        return;
    case 1:
        R0 = 47;
        scene_sound(c);
        if (LEAVE) return;
        hangings_back(c);
        if (LEAVE) return;
        AR4 = SELF->local[FIRST];
        first_on_list(0x000CA0A6);                 /* is he one of the small ones? */
        if (!(FLAGS & ZERO)) break;
        AR4 = 0x0014D1A7;
        process_call(c, changes_to, SAWS, 2);
        return;
    case 2: process_sleep(15, SAWS, 3); return;
    case 3:
        AR6 = AR5;
        do_script_held(c, 0x8C31F8A8u);
        if (LEAVE) return;
        break;
    case 4: process_sleep(15, SAWS, 5); return;
    default:
        AR6 = AR5;
        do_script(c, 0x8C31F8B8u);
        return;
    }
    AR4 = 0x0014D1A4;
    process_call(c, changes_to, SAWS, 4);
}
#define saw_waits GLOBAL(int32_t, 0x8C320608u)
static void saw_in_hand(void) {                    /* zero is set if it failed */
    spend(ROUTINE);
    saw_waits = (int32_t)(R0 = 5);
    AR1 = 0x0015B691;
    parts_from_model();
    if (FLAGS & ZERO) return;
    part_add_motion(AR0);
    if (FLAGS & ZERO) return;
    PART(AR0)->number = 0;
    motion_set_script(AR1, R0 = 0x000C7F38);
    ref saw = AR0;
    AR1 = part_with(AR6, R0 = RIGHT_HAND);
    AR0 = saw;
    PART(AR0)->angles.y = quarter_turn;
    PART(AR0)->position = (struct vector){-0.06f, -0.06f, 0.03f};
    part_attach();
    AR2 = OBJECT(AR6)->numbered;
    PART(AR0)->number = R0 = *VIEW(uint32_t, AR2) + 1;
    AR0 = AR6;
    object_number_parts(AR0);
}
PORT(8c0c4d20, 60000) { (void)c; saw_in_hand(); }
PORT(8c0c4ce0, 90000) {
    spend(ROUTINE);
    saw_in_hand();
    do_script(c, 0x8C31F8CCu);
}
PORT(8c0c4ea0, 100000) {                             /* it can be heard five pictures later */
    spend(ROUTINE);
    R0 = (uint32_t)--saw_waits;
    if ((int32_t)R0 > 0) return;
    R0 = 40;
    scene_sound(c);
}

/* The one it is done to. */
#define SAWN 0x8C0C4EE0u
PORT(8c0c4ee0, 330000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        keep_two();
        process_sleep(11, SAWN, 1);
        return;
    case 1:
        AR6 = AR4;
        process_call(c, faces_him, SAWN, 2);
        return;
    case 2:
        AR4 = 0x0014D1AA;
        process_call(c, changes_on_ground, SAWN, 3);
        return;
    case 3:
        stands_like(AR4, AR5);
        process_sleep(15, SAWN, 4);
        return;
    default:
        AR6 = AR4;
        do_script(c, 0x8C31F8E4u);
    }
}
PORT(8c0c50c0, 200000) {
    spend(ROUTINE);
    OBJECT(AR6)->frame = (int32_t)(R0 = 44);
    two_again();
    controller_shakes(c, 4);
    if (LEAVE) return;
    process_start_as_this(0x8C0C52C0u);
    R0 = 35;
    scene_sound(c);
    if (LEAVE) return;
    R0 = 22;
    scene_sound(c);
    if (LEAVE) return;
    R0 = 12;
    first_speaks(c);
    if (!LEAVE) do_script(c, 0x8C31F8F4u);
}
PORT(8c0c51a0, 100000) {
    spend(ROUTINE);
    R0 = 18;
    scene_sound(c);
    if (LEAVE) return;
    controller_shakes(c, 2);
    if (LEAVE) return;
    shake(R4 = 5);
    OBJECT(AR6)->frame = (int32_t)(R0 = 148);
    do_script(c, 0x8C31F900u);
}
PORT(8c0c5240, 100000) {
    spend(ROUTINE);
    sound_1_or_2(c);
    if (!LEAVE) falls_down(c, 1, 5, 0x8C31F90Cu);
}

PORT(8c0c52a0, 24) { (void)c; spend(ROUTINE); }     /* nothing at all, and nobody calls it */

/* Drops from where the saw is. */
static void place_and_way(kr_ctx *c) {
    spend(ROUTINE);
    AR6 = AR4;
    motion_with(R0 = 5);                           /* the velocities of two parts serve as vectors to work with */
    AR1 += 12;
    AR3 = AR1;
    motion_with(R0 = 6);
    AR1 += 12;
    AR4 = AR1;
    motion_with(R0 = NECK);
    stack_push(AR1);
    struct motion *neck = MOTION(AR1);
    neck->flags = R0 = neck->flags | PLACED;
    neck->point.x = 0.0f;
    neck->point.y = F0 = -0.2f;
    stack_push(AR4);
    AR4 = SELF->local[FIRST];
    stack_push(AR1);
    first_on_list(0x000CA0A9);
    AR1 = stack_pop();
    if (FLAGS & ZERO) neck->point.y = F0 = -0.1f;
    AR4 = stack_pop();
    neck->point.z = F0 = 0.0f;
    c->fr[12] = 0;
    parts_find_places(c);
    if (LEAVE) return;
    AR1 = *VIEW(uint32_t, SP);
    *VECTOR(AR3) = MOTION(AR1)->place;
    MOTION(AR1)->point = (struct vector){kr_bits_f(c->fr[12]), 0.6f, F0 = 1.0f};       /* meant to be 0, but the matrix code
                                                                                          has left something there */
    parts_find_places(c);
    if (LEAVE) return;
    parts_find_places(c);
    if (LEAVE) return;
    AR1 = stack_pop();
    *VECTOR(AR4) = MOTION(AR1)->place;
    F0 = VECTOR(AR4)->z;
    AR0 = scratch_a;
    AR2 = AR4;
    AR1 = AR3;
    vector_subtract(VECTOR(AR0), VECTOR(AR1), VECTOR(AR2));
    AR5 = AR3;
    AR2 = AR0;
}
static void from_cut(kr_ctx *c) { port_keep_fr12(c, place_and_way); }      /* AR5 is the place, and AR2 the direction */
PORT(8c0c5880, 90000) { from_cut(c); }
static void cut_bleeds(kr_ctx *c, void (*drop)(kr_ctx *c)) {
    spend(ROUTINE);
    ref ar1 = AR1, ar2 = AR2, ar3 = AR3, ar4 = AR4, ar6 = AR6;
    from_cut(c);
    if (LEAVE) return;
    drop(c);
    if (LEAVE) return;
    AR6 = ar6;
    AR4 = ar4;
    AR3 = ar3;
    AR2 = ar2;
    AR1 = ar1;
}
static void cut_drops(kr_ctx *c) { cut_bleeds(c, loud_drop_flies); }
PORT(8c0c5680, 100000) { cut_drops(c); }
PORT(8c0c5780, 100000) { cut_bleeds(c, drop_flies_slowly); }
#define BLEEDS 0x8C0C52C0u
PORT(8c0c52c0, 300000) {                           /* AR6 counts */
    enum { TWICE, ONCE, SELDOM, NOW_AND_THEN, LAST, LIES } what;
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        keep_two();
        process_start_as_this(0x8C10A720u);
        AR6 = 6;
        what = TWICE;
        break;
    case 1:
        what = TWICE;
        if ((int32_t)--AR6 >= 0) {
            spend(35);
            break;
        }
        AR6 = 24;
        what = ONCE;
        break;
    case 2:
        what = ONCE;
        if ((int32_t)--AR6 >= 0) {
            spend(30);
            break;
        }
        AR6 = 7;
        what = SELDOM;
        break;
    case 3:
        what = SELDOM;
        if ((int32_t)--AR6 >= 0) {
            spend(30);
            break;
        }
        R0 = 0;
        scene_sound(c);
        if (LEAVE) return;
        AR6 = 40;
        what = NOW_AND_THEN;
        break;
    case 4:
        what = NOW_AND_THEN;
        if ((int32_t)--AR6 >= 0) {
            spend(68);
            break;
        }
        AR6 = 17;
        what = LAST;
        break;
    case 5:
        what = LAST;
        if ((int32_t)--AR6 >= 0) {
            spend(30);
            break;
        }
        cut_bleeds(c, drop_flies_slowly);
        if (LEAVE) return;
        R0 = kr_f_bits(VECTOR(AR5)->x);
        R1 = kr_f_bits(VECTOR(AR5)->z);
        pool_at(c);
        if (LEAVE) return;
        process_start_as_this(0x8C10AC80u);
        what = LIES;
        break;
    default: what = LIES;
    }
    switch (what) {
    case TWICE:
        cut_drops(c);
        if (LEAVE) return;
        /* fall through */
    case ONCE:
        cut_drops(c);
        if (!LEAVE) process_sleep(1, BLEEDS, what == TWICE ? 1 : 2);
        return;
    case SELDOM:
        cut_drops(c);
        if (!LEAVE) process_sleep(5, BLEEDS, 3);
        return;
    case NOW_AND_THEN:
        not_busy();
        if (FLAGS & ZERO || random_chance(R0 = 300)) {
            cut_drops(c);
            if (LEAVE) return;
            cut_drops(c);
            if (LEAVE) return;
        }
        process_sleep(1, BLEEDS, 4);
        return;
    case LAST:
        cut_drops(c);
        if (!LEAVE) process_sleep(2, BLEEDS, 5);
        return;
    default:
        AR6 = SELF->local[SECOND];                 /* and the saw drips */
        if (!places(c)) return;
        AR0 = OBJECT(AR6)->numbered;
        motion_with(R0 = *VIEW(uint32_t, AR0));
        AR5 = AR1 + offsetof(struct motion, place) / 4;
        drop_falls(c);
        if (LEAVE) return;
        R0 = 22;
        spend(ROUTINE);
        R0 = random_below(R0) + 1;
        AR2 = R0;
        R0 = 22;
        spend(ROUTINE);
        R0 = random_below(R0) + 1;
        AR2 = R0 + AR2 + 2;
        process_sleep(AR2, BLEEDS, 6);
    }
}

/* ---- Cage: blows until the upper half of him is gone -------------------------------------------------------------------- */

PORT(8c0c76c0, 60000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0: camera_along(c, 0x000C7F8B, 0.05f, 0x8C0C76C0u, 1); return;
    case 1: camera_along(c, 0x000C7FA1, 0.015f, 0x8C0C76C0u, 2); return;
    default: ends();
    }
}
PORT(8c0c75a0, 1000) { goes_to_point(c); }
#define CAGES 0x8C0C7300u
PORT(8c0c7300, 60000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        keep_two();
        process_start_as_this(0x8C0C76C0u);
        arrow_between(c);
        if (LEAVE) return;
        arrow_goes(0.7f, -1.25f);
        F2 = 0.1f;
        place_on_line_too();
        F6 = F1;
        F7 = F2;
        AR6 = AR0;
        process_sleep(200, CAGES, 1);
        return;
    case 1:
        F1 = -1.3f;
        process_call(c, goes_to_point, CAGES, 2);
        return;
    case 2: process_sleep(40, CAGES, 3); return;
    case 3:
        F2 = -1.1f;
        AR5 = SELF->local[SECOND];
        place_on_line_too();
        F6 = F1;
        F7 = F2;
        F1 = -1.15f;
        process_call(c, goes_to_point, CAGES, 4);
        return;
    default: ends();
    }
}

#define BEATS 0x8C0C5F80u
PORT(8c0c5f80, 100000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    switch (step) {
    case 0:
        process_start_as_this(CAGES);
        process_start_as_this(0x8C0C6420u);
        hangings_rise(c);
        if (LEAVE) return;
        F6 = 0.95f;
        AR6 = AR5;
        comes_near();
        process_sleep(16, BEATS, 1);
        return;
    case 1:
        R0 = 48;
        scene_sound(c);
        if (LEAVE) return;
        hangings_back(c);
        if (LEAVE) return;
        first_on_list(0x000CA0B3);
        if (FLAGS & ZERO) {
            AR4 = 0x0014D1B3;
            process_call(c, changes_to, BEATS, 3);
        } else {
            AR4 = 0x0014D1B0;
            process_call(c, changes_to, BEATS, 2);
        }
        return;
    case 2:
    case 3:
        OBJECT(AR6)->animation = step == 2 ? 0x0014D1B0 : 0x0014D1B3;
        OBJECT(AR6)->frame = 0;
        R0 = 0;
        R5 = 283;
        process_call(c, play_until, BEATS, 4);
        return;
    case 4: process_sleep(1, BEATS, 5); return;
    case 5:
        R5 = 334;
        process_call(c, play_faster_until, BEATS, 6);
        return;
    default: do_script(c, 0x8C31F918u);
    }
}
PORT(8c0c6320, 90000) {
    spend(ROUTINE);
    if (step_now()) {
        do_script(c, 0x8C31F924u);
        return;
    }
    AR4 = 0x0014D21F;
    F6 = 0.05f;
    process_call(c, changes_on_ground_by, 0x8C0C6320u, 1);
}

/* The one who is beaten: for small ones another animation. */
#define BEATEN 0x8C0C6420u
static void small_one_beaten(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        AR4 = 0x0014D1BF;
        process_call(c, changes_on_ground, 0x8C0C6660u, 1);
        return;
    }
    stands_like(AR4, AR5);
    AR6 = AR4;
    do_script(c, 0x8C31F944u);
}
PORT(8c0c6660, 90000) { small_one_beaten(c); }
PORT(8c0c6420, 90000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        keep_two();
        process_sleep(11, BEATEN, 1);
        return;
    case 1:
        AR6 = AR4;
        process_call(c, faces_him, BEATEN, 2);
        return;
    case 2:
        AR4 = SELF->local[FIRST];
        first_on_list(0x000CA0B3);
        if (FLAGS & ZERO) {
            small_one_beaten(c);
            return;
        }
        AR4 = 0x0014D1BC;
        process_call(c, changes_on_ground, BEATEN, 3);
        return;
    default:
        stands_like(AR4, AR5);
        AR6 = AR4;
        do_script(c, 0x8C31F934u);
    }
}
PORT(8c0c6780, 90000) { sound_then(c, 59, 28, 2, 0x8C31F954u); }
PORT(8c0c6800, 90000) { sound_then(c, 131, 41, 0, 0x8C31F960u); }
PORT(8c0c6860, 90000) { sound_then(c, 148, 27, 0, 0x8C31F96Cu); }
PORT(8c0c68c0, 90000) { sound_then(c, 166, 42, 2, 0x8C31F978u); }
PORT(8c0c6940, 90000) { sound_then(c, 185, 27, 0, 0x8C31F984u); }
PORT(8c0c69a0, 90000) { sound_then(c, 206, 43, 0, 0x8C31F990u); }
#define LOSES_IT 0x8C0C6A00u
PORT(8c0c6a00, 100000) {                            /* his upper half: it stays here without a mesh, */
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        OBJECT(AR6)->frame = (int32_t)(R0 = 225);
        part_withdraws_with(3);
        two_again();
        process_start_as_this(0x8C0C6C40u);
        R5 = 277;
        process_call(c, play_until, LOSES_IT, 1);
        return;
    case 1:
        OBJECT(AR6)->frame = (int32_t)(R0 = 278);
        R0 = 18;
        scene_sound(c);
        if (LEAVE) return;
        controller_shakes(c, 1);
        if (LEAVE) return;
        shake(R4 = 5);
        R5 = 307;
        process_call(c, play_until, LOSES_IT, 2);
        return;
    default:
        sound_1_or_2(c);
        if (!LEAVE) falls_down(c, 2, 5, 0x8C31F99Cu);
    }
}
/* and becomes an object of its own: AR6, or 0 if there was no place for it. */
static int upper_half(kr_ctx *c, uint32_t sound) {
    spend(ROUTINE);
    keep_two();
    R0 = 12;
    first_speaks(c);
    if (LEAVE) return 0;
    R0 = sound;
    scene_sound(c);
    if (LEAVE) return 0;
    controller_shakes(c, 4);
    if (LEAVE) return 0;
    AR6 = AR4;
    double_of(c);
    if (LEAVE) return 0;
    if (FLAGS & ZERO) {
        ends();
        return 0;
    }
    OBJECT(AR0)->position.y = OBJECT(AR6)->position.y;
    OBJECT(AR0)->light = OBJECT(AR6)->light;
    OBJECT(AR0)->kind = R0 = 126;
    object_show_world(c, AR0);
    if (LEAVE) return 0;
    AR6 = AR0;
    return 1;
}
static void no_legs(void) {
    part_hides_with(11);
    part_hides_with(12);
    part_alone_hides_with(CHEST);
}
PORT(8c0c6c40, 200000) {
    if (!upper_half(c, 22)) return;
    two_again();
    process_start_as_this(0x8C10A720u);
    process_start_as_this(0x8C0C6FC0u);
    no_legs();
    do_script(c, 0x8C31F9A8u);
}
PORT(8c0c6dc0, 90000) {
    spend(ROUTINE);
    if (step_now()) {
        do_script(c, 0x8C31F9B8u);
        return;
    }
    R5 = 109;
    process_call(c, play_faster_until, 0x8C0C6DC0u, 1);
}
static void half_lands(kr_ctx *c, uint32_t shakes, uint32_t then) {
    R0 = 23;
    scene_sound(c);
    if (!LEAVE) falls_down(c, shakes, 9, then);
}
PORT(8c0c6ea0, 100000) {
    spend(ROUTINE);
    OBJECT(AR6)->frame = (int32_t)(R0 = 123);
    half_lands(c, 2, 0x8C31F9C4u);
}
PORT(8c0c6f40, 100000) {
    spend(ROUTINE);
    half_lands(c, 1, 0x8C31F9D0u);
}

/* Both halves bleed: the one that flies, and what still stands there. */
enum { FLYING = 7 };                               /* of the process's own words */
static void half_pool(kr_ctx *c) {
    spend(ROUTINE);
    motion_with(R0 = NECK);
    pool_under(c);
}
PORT(8c0c7160, 60000) { half_pool(c); }
static void half_drips(kr_ctx *c) {
    spend(ROUTINE);
    AR6 = SELF->local[FLYING];
    if (!places(c)) return;
    R0 = HEAD;
    R3 = CHEST;
    drop_between(c);
}
PORT(8c0c71a0, 100000) { half_drips(c); }
static void legs_drip(kr_ctx *c) {
    spend(ROUTINE);
    AR6 = SELF->local[FIRST];
    motions_start_over();
    motion_with(R0 = HEAD);
    MOTION(AR1)->flags = R0 = MOTION(AR1)->flags | PLACED;
    MOTION(AR1)->point.y = F0 = 10.0f;
    parts_find_places(c);
    if (LEAVE) return;
    R0 = HEAD;
    R3 = CHEST;
    drop_between(c);
}
PORT(8c0c7220, 100000) { legs_drip(c); }
#define BOTH_DRIP 0x8C0C6FC0u
PORT(8c0c6fc0, 300000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    switch (step) {
    case 0:
        keep_two();
        SELF->local[FLYING] = AR6;
        AR4 = 100;
        break;
    case 1:
        if ((int32_t)--AR4 >= 0) {
            spend(54);
            step = 0;
            break;
        }
        half_pool(c);
        if (LEAVE) return;
        AR4 = 95;
        break;
    default:
        if ((int32_t)--AR4 < 0) {
            half_pool(c);
            if (!LEAVE) ends();
            return;
        }
        spend(39);
    }
    stack_push(AR4);
    half_drips(c);
    if (LEAVE) return;
    if (!step) {
        legs_drip(c);
        if (LEAVE) return;
    }
    AR4 = stack_pop();
    process_sleep(1, BOTH_DRIP, step ? 2 : 1);
}

/* ---- Kai: he turns him over and tears him in two ------------------------------------------------------------------------ */

PORT(8c0ca440, 60000) {                            /* the camera sinks */
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        keep_two();
        arrow_between(c);
        if (LEAVE) return;
        arrow_goes(0.0f, -1.5f);
        process_sleep(280, 0x8C0CA440u, 1);
        return;
    case 1:
        AR6 = curve_from;
        AR4 = 35;
        break;
    default:
        if ((int32_t)--AR4 < 0) {
            ends();
            return;
        }
        spend(47);
    }
    F1 = 0.0075f;
    OBJECT(AR6)->position.y = F0 = OBJECT(AR6)->position.y + 0.0075f;
    process_sleep(1, 0x8C0CA440u, 2);
}
PORT(8c0ca5c0, 60000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0: process_sleep(30, 0x8C0CA5C0u, 1); return;
    case 1: camera_along(c, 0x000C7FE9, 0.03f, 0x8C0CA5C0u, 2); return;
    default: ends();
    }
}
PORT(8c0c93e0, 90000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        process_start_as_this(0x8C0C9880u);
        process_start_as_this(0x8C0CA440u);
        hangings_rise(c);
        if (LEAVE) return;
        process_start(0x8C0CA5C0u, 146);
        AR6 = AR5;
        F6 = 1.15f;
        comes_near();
        process_sleep(16, 0x8C0C93E0u, 1);
        return;
    case 1:
        hangings_back(c);
        if (LEAVE) return;
        AR4 = 0x0014D216;
        process_call(c, changes_to, 0x8C0C93E0u, 2);
        return;
    default: do_script(c, 0x8C31FA6Cu);
    }
}
PORT(8c0c95a0, 100000) {
    spend(ROUTINE);
    R0 = 2;
    first_speaks(c);
    if (LEAVE) return;
    R0 = 49;
    scene_sound(c);
    if (LEAVE) return;
    R0 = 47;
    scene_sound(c);
    if (LEAVE) return;
    OBJECT(AR6)->frame = (int32_t)(R0 = (uint32_t)OBJECT(AR6)->frame + 1);
    do_script(c, 0x8C31FA7Cu);
}
PORT(8c0c9640, 90000) { script(c, 0x8C31FA88u); }
static void woman_higher(ref which) {              /* a tenth, if the first one is */
    first_body();
    if (!R0) OBJECT(which)->position.y = F0 = OBJECT(which)->position.y - 0.1f;
}
#define TURNS_HIM 0x8C0C9660u
PORT(8c0c9660, 100000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        OBJECT(AR6)->animation = 0x0014D216;
        OBJECT(AR6)->frame = (int32_t)(R0 = 124);
        R5 = 364;
        process_call(c, play_until, TURNS_HIM, 1);
        return;
    case 1:
        controller_shakes(c, 2);
        if (LEAVE) return;
        sound_1_or_2(c);
        if (LEAVE) return;
        shake(R4 = 5);
        woman_higher(AR4);
        OBJECT(AR6)->frame = (int32_t)(R0 = 365);
        R5 = 393;
        process_call(c, play_until, TURNS_HIM, 2);
        return;
    default:
        sound_1_or_2(c);
        if (!LEAVE) falls_down(c, 1, 7, 0x8C31FAA0u);
    }
}

/* The one who is torn. */
PORT(8c0c9880, 90000) {
    if (gets_ready(c, 0x8C0C9880u, 0x0014D219)) do_script(c, 0x8C31FAB4u);
}
PORT(8c0c9a40, 90000) {
    spend(ROUTINE);
    OBJECT(AR6)->frame = (int32_t)(R0 = 71);
    do_script(c, 0x8C31FAC4u);
}
PORT(8c0c9aa0, 90000) { sound_then(c, 0, 41, 0, 0x8C31FAD8u); }
PORT(8c0c9ae0, 100000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        R0 = 42;
        scene_sound(c);
        if (LEAVE) return;
        OBJECT(AR6)->animation = 0x0014D219;
        OBJECT(AR6)->frame = (int32_t)(R0 = 124);
        R5 = 145;
        process_call(c, play_until, 0x8C0C9AE0u, 1);
        return;
    case 1:
        OBJECT(AR6)->frame = (int32_t)(R0 = 145);
        R0 = 43;
        scene_sound(c);
        if (LEAVE) return;
        R5 = 161;
        process_call(c, play_until, 0x8C0C9AE0u, 2);
        return;
    default:
        part_withdraws_with(3);
        two_again();
        process_start_as_this(0x8C0C9D00u);
        do_script(c, 0x8C31FAE8u);
    }
}
PORT(8c0c9d00, 200000) {
    if (!upper_half(c, 0)) return;
    process_start_as_this(0x8C0C9F20u);            /* it bleeds as in one of the first fatalities (fatalities.c) */
    no_legs();
    do_script(c, 0x8C31FAF4u);
}
PORT(8c0c9e60, 90000) {
    spend(ROUTINE);
    woman_higher(AR6);
    OBJECT(AR6)->frame = (int32_t)(R0 = 203);
    do_script(c, 0x8C31FB04u);
}
PORT(8c0c9ee0, 90000) { sound_then(c, 0, 18, 0, 0x8C31FB10u); }
