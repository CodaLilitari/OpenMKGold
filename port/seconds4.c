/* The second fatalities of Jax and Quan Chi: they tear off a limb and beat him with it. What they share with the others is
 * in second_fatalities.c and scenes.c, and seconds1.c says how a scene is made.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "effects.h"
#include "scenes.h"

enum { HEAD = 2, NECK = 3, LEFT_LEG = 12 };        /* parts */
enum { IN_HAND = 7 };                              /* of the process's own words: the limb */

/* ---- a limb as an object of its own ----------------------------------------------------------------------------------- */

/* It is made of copies of his parts. A joint is a part without a mesh. AR3 is the object, and AR2 the part a copy was made
 * from. Wherever something is missing, zero is set, and that is all there is. */
#define NO_MESH 0x000CA01E

static void limb_begun(kr_ctx *c) {
    spend(ROUTINE);
    ref ar0 = AR0;
    AR1 = NO_MESH;
    port_call(c, 0x8C0685E0u);                     /* an object from a model */
    if (LEAVE) return;
    AR3 = AR0;
    AR0 = ar0;
}
PORT(8c0cbd00, 60000) { limb_begun(c); }
static void limb_flags(uint32_t flags) {           /* of the part AR0 */
    spend(2 * ROUTINE);
    PART(AR0)->flags = R0 = (PART(AR0)->flags & 0xF0FFFFFFu) | flags;
}
PORT(8c0cbc80, 24) {
    (void)c;
    uint32_t r2 = stack_pop();
    spend(ROUTINE);
    PART(AR0)->flags = R0 = (PART(AR0)->flags & 0xF0FFFFFFu) | R2;
    R2 = r2;
}
enum { FIRST_PART = 0x09000000 | ANIMATED, SECOND_PART = 0x0A000000 | ANIMATED, THIRD_PART = 0x0B000000 | ANIMATED };
PORT(8c0cbbc0, 48) { (void)c; limb_flags(FIRST_PART); }
PORT(8c0cbc00, 48) { (void)c; limb_flags(SECOND_PART); }
PORT(8c0cbc40, 48) { (void)c; limb_flags(THIRD_PART); }
static void at_origin(void) {
    PART(AR0)->position = (struct vector){0.0f, 0.0f, 0.0f};
    PART(AR0)->number = R0 = 0;
    set_flag(ZERO, 0);
}
static void part_copied(void) {                    /* number R0 of AR6 */
    spend(ROUTINE);
    ref ar1 = AR1;
    AR0 = part_with(AR6, R0);
    AR2 = AR0;
    AR1 = VIEW(struct part, AR0)->mesh;
    part_from_mesh(AR1);
    if (!(FLAGS & ZERO)) at_origin();
    AR1 = ar1;
}
PORT(8c0cbd80, 2000) { (void)c; part_copied(); }
static void opposite(void) {                       /* the part AR0 goes as far as AR4 does, the other way */
    spend(ROUTINE);
    ref ar1 = AR1;
    AR1 = AR4;
    place_as(-1.0f);
    AR1 = ar1;
}
PORT(8c0cbea0, 48) { (void)c; opposite(); }
static void onto_limb(void) {                      /* AR0 hangs from AR1 */
    spend(ROUTINE);
    ref ar6 = AR6;
    AR6 = AR3;
    part_attach();
    AR6 = ar6;
}
PORT(8c0cbf00, 12000) { (void)c; onto_limb(); }
static void stump_made(void) {                     /* what can be seen where it was. Some have nothing there */
    spend(ROUTINE);
    ref ar1 = AR1;
    first_on_list(0x000CA0AB);
    if (FLAGS & ZERO) {
        part_create();
    } else {
        AR1 = 0x00162CD9;
        part_from_mesh(AR1);
    }
    if (!(FLAGS & ZERO)) at_origin();
    AR1 = ar1;
}
PORT(8c0cbf60, 2000) { (void)c; stump_made(); }

struct limb { uint8_t outer, half_way, inner, outer_as, joint_as, stump; };
static void limb_made(kr_ctx *c, const struct limb *of) {
    spend(ROUTINE);
    limb_begun(c);
    if (LEAVE || FLAGS & ZERO) return;
    AR0 = OBJECT(AR3)->parts;
    PART(AR0)->number = 1;
    limb_flags(FIRST_PART);
    R0 = of->outer;
    part_copied();
    if (FLAGS & ZERO) return;
    PART(AR0)->number = of->outer_as;
    limb_flags(SECOND_PART);
    AR1 = OBJECT(AR3)->parts;
    onto_limb();

    AR1 = OBJECT(AR3)->parts;
    R0 = of->half_way;
    AR4 = AR2;
    part_copied();
    if (FLAGS & ZERO) return;
    opposite();
    onto_limb();
    AR1 = AR0;
    part_create();
    if (FLAGS & ZERO) return;
    PART(AR0)->number = of->joint_as;
    limb_flags(THIRD_PART);
    onto_limb();
    AR1 = AR0;
    R0 = of->inner;
    AR4 = AR2;
    part_copied();
    if (FLAGS & ZERO) return;
    opposite();
    onto_limb();
    if (of->stump) {
        AR1 = AR0;
        stump_made();
        if (FLAGS & ZERO) return;
        PART(AR0)->number = of->stump;
        PART(AR0)->angles.x = F0 = HALF_TURN;
        onto_limb();
    }
    AR0 = AR3;
    AR6 = AR0;
    spend(ROUTINE);
    if (object_number_parts(AR0)) object_add_motions(AR0);
}
static const struct limb left_arm = {9, 7, 5, 2, 3, 4}, right_arm = {10, 8, 6, 2, 3, 4}, left_leg = {16, 14, 12, 3, 2, 0};
PORT(8c0c8b80, 200000) { limb_made(c, &left_arm); }
PORT(8c0c8dc0, 200000) { limb_made(c, &right_arm); }
PORT(8c0cb9e0, 200000) { limb_made(c, &left_leg); }

/* It lies in the winner's hand: AR6 is the limb. */
static void into_his_hand(kr_ctx *c, uint32_t bleeds, uint32_t then) {
    const struct object *winner = OBJECT(AR5);
    OBJECT(AR6)->position = winner->position;
    F0 = winner->position.z;
    stack_push(AR4);
    AR4 = AR6;
    turned_like(AR4, AR5);
    AR4 = stack_pop();
    object_show_world(c, AR0);
    if (LEAVE) return;
    two_again();
    process_start_as_this(bleeds);
    do_script(c, then);
}
static void slowly_from(kr_ctx *c, uint32_t part, uint32_t towards_part, void (*drop)(kr_ctx *c)) {
    R0 = part;
    R3 = towards_part;
    drop(c);
}
/* A part of him that has withdrawn is out of sight: the drops come from ten metres below it instead. */
static void from_shoulder(kr_ctx *c, uint32_t part, uint32_t towards_part, void (*drop)(kr_ctx *c)) {
    spend(ROUTINE);
    AR6 = AR4;
    motions_start_over();
    motion_with(R0 = part);
    MOTION(AR1)->flags = R0 = MOTION(AR1)->flags | PLACED;
    MOTION(AR1)->point.y = F0 = 10.0f;
    parts_find_places(c);
    if (!LEAVE) slowly_from(c, part, towards_part, drop);
}

/* ---- Jax: both arms ------------------------------------------------------------------------------------------------------ */

PORT(8c0c9000, 60000) {                            /* the camera */
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        keep_two();
        process_start_as_this(0x8C0C91E0u);
        process_sleep(1, 0x8C0C9000u, 1);
        return;
    case 1: camera_along(c, 0x000C7FBA, 0.032f, 0x8C0C9000u, 2); return;
    case 2: process_sleep(1, 0x8C0C9000u, 3); return;
    case 3: camera_along(c, 0x000C7FD3, 0.014f, 0x8C0C9000u, 4); return;
    default: ends();
    }
}
PORT(8c0c91e0, 60000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        keep_two();
        arrow_between(c);
        if (LEAVE) return;
        arrow_goes(-0.6f, -1.05f);
        F2 = 0.9f;
        place_on_line_too();
        F6 = F1;
        F7 = F2;
        AR6 = AR0;
        process_sleep(187, 0x8C0C91E0u, 1);
        return;
    case 1:
        AR1 = AR7 + offsetof(struct process, local[3]) / 4;
        *VECTOR(AR1) = (struct vector){F6, F0 = -0.75f, F7};
        F2 = 0.0f;
        F1 = 0.01f;
        thrown_to();
        R1 = (uint32_t)(int32_t)F1;
        process_sleep(R1, 0x8C0C91E0u, 2);
        return;
    default:
        OBJECT(AR6)->velocity = (struct vector){0.0f, 0.0f, 0.0f};
        F0 = 0.0f;
        ends();
    }
}
static void comes_and_changes(kr_ctx *c, uint32_t routine, uint32_t step, uint32_t camera, uint32_t other) {
    if (step) return;
    process_start_as_this(camera);
    process_start_as_this(other);
    hangings_rise(c);
    if (LEAVE) return;
    F6 = 1.1f;
    AR6 = AR5;
    comes_near();
    process_sleep(16, routine, 1);
}
PORT(8c0c7880, 100000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    switch (step) {
    case 0: comes_and_changes(c, 0x8C0C7880u, step, 0x8C0C9000u, 0x8C0C7B40u); return;
    case 1:
        R0 = 48;
        scene_sound(c);
        if (LEAVE) return;
        hangings_back(c);
        if (LEAVE) return;
        AR4 = 0x0014D16E;
        process_call(c, changes_to, 0x8C0C7880u, 2);
        return;
    default:
        AR6 = AR5;
        do_script(c, 0x8C31F9DCu);
    }
}
PORT(8c0c7a40, 90000) {
    spend(ROUTINE);
    if (step_now()) {
        do_script(c, 0x8C31F9ECu);
        return;
    }
    AR4 = 0x0014D21F;
    F6 = 0.05f;
    process_call(c, changes_on_ground_by, 0x8C0C7A40u, 1);
}

/* The one who loses them. */
PORT(8c0c7b40, 90000) {
    if (!gets_ready(c, 0x8C0C7B40u, 0x0014CFF7)) return;
    first_on_list(0x000CA09E);
    if (FLAGS & ZERO) {
        do_script_held(c, 0x8C31F9FCu);
        if (LEAVE) return;
    }
    do_script(c, 0x8C31FA0Cu);
}
PORT(8c0c7d40, 90000) { sound_then(c, 50, 41, 0, 0x8C31FA1Cu); }
PORT(8c0c7da0, 200000) {
    spend(ROUTINE);
    process_start_as_this(0x8C0C8080u);
    process_start_as_this(0x8C10A720u);
    R0 = 0;
    scene_sound(c);
    if (LEAVE) return;
    controller_shakes(c, 2);
    if (LEAVE) return;
    R0 = 8;
    first_speaks(c);
    if (LEAVE) return;
    OBJECT(AR6)->frame = (int32_t)(R0 = 79);
    do_script(c, 0x8C31FA28u);
}
#define SECOND_ARM 0x8C0C7E40u
PORT(8c0c7e40, 200000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        process_start_as_this(0x8C0C86A0u);
        R0 = 0;
        scene_sound(c);
        if (LEAVE) return;
        controller_shakes(c, 2);
        if (LEAVE) return;
        R0 = 12;
        first_speaks(c);
        if (LEAVE) return;
        OBJECT(AR6)->frame = (int32_t)(R0 = 129);
        R5 = 305;
        process_call(c, play_until, SECOND_ARM, 1);
        return;
    case 1:
        OBJECT(AR6)->frame = (int32_t)(R0 = 306);
        R0 = 18;
        scene_sound(c);
        if (LEAVE) return;
        controller_shakes(c, 1);
        if (LEAVE) return;
        shake(R4 = 5);
        R5 = 375;
        process_call(c, play_until, SECOND_ARM, 2);
        return;
    default:
        OBJECT(AR6)->frame = (int32_t)(R0 = 376);
        sound_1_or_2(c);
        if (!LEAVE) falls_down(c, 2, 5, 0x8C31FA34u);
    }
}

/* The arms themselves. */
static void arm_comes_off(kr_ctx *c, uint32_t part, const struct limb *of, uint32_t bleeds, uint32_t then) {
    spend(ROUTINE);
    keep_two();
    AR6 = SELF->local[FIRST];
    part_hides_with(part);
    AR1 = part_with(AR6, R0 = part);
    stump_made();
    part_attach();
    limb_made(c, of);
    if (!LEAVE) into_his_hand(c, bleeds, then);
}
PORT(8c0c8080, 300000) { arm_comes_off(c, 5, &left_arm, 0x8C0C82E0u, 0x8C31FA40u); }
PORT(8c0c86a0, 300000) { arm_comes_off(c, 6, &right_arm, 0x8C0C8840u, 0x8C31FA5Cu); }
PORT(8c0c8200, 100000) {
    spend(ROUTINE);
    OBJECT(AR6)->frame = (int32_t)(R0 = 146);
    R0 = 23;
    scene_sound(c);
    if (LEAVE) return;
    shake(R4 = 7);
    do_script(c, 0x8C31FA50u);
}
PORT(8c0c8280, 100000) {
    spend(ROUTINE);
    R0 = 23;
    scene_sound(c);
    if (LEAVE) return;
    shake(R4 = 7);
    ends();
}
PORT(8c0c8820, 60000) {
    (void)c;
    spend(ROUTINE);
    ends();
}

/* His shoulders bleed, and the arms if those are the kind that does. */
static void left_shoulder(kr_ctx *c) { from_shoulder(c, 7, 5, drop_slowly_between); }
static void right_shoulder(kr_ctx *c) { from_shoulder(c, 8, 6, small_drop_slowly_between); }
PORT(8c0c8560, 100000) { left_shoulder(c); }
PORT(8c0c8ac0, 100000) { right_shoulder(c); }
static void arm_drips(kr_ctx *c) {
    spend(ROUTINE);
    AR6 = SELF->local[IN_HAND];
    if (places(c)) slowly_from(c, 3, 4, drop_slowly_between);
}
PORT(8c0c8620, 100000) { arm_drips(c); }
struct shoulder { uint32_t routine, times; void (*bleeds)(kr_ctx *c); uint8_t upper, part; };
static void shoulder_bleeds(kr_ctx *c, const struct shoulder *of) {
    spend(ROUTINE);
    uint32_t step = step_now();
    switch (step) {
    case 0:
        keep_two();
        SELF->local[IN_HAND] = AR6;
        AR5 = of->times;
        break;
    case 1:
        stack_push(AR5);
        first_on_list(0x000CA0B1);
        if (!(FLAGS & ZERO)) {
            arm_drips(c);
            if (LEAVE) return;
        }
        AR5 = stack_pop();
        process_sleep(2, of->routine, 2);
        return;
    case 2:
        if ((int32_t)--AR5 >= 0) {
            spend(86);
            step = 0;
            break;
        }
        first_on_list(0x000CA0B1);
        if (!(FLAGS & ZERO)) {
            AR6 = SELF->local[IN_HAND];
            motion_with(R0 = 4);
            pool_under(c);
            if (LEAVE) return;
        }
        AR5 = 41;
        break;
    default:
        if ((int32_t)--AR5 >= 0) {
            spend(44);
            break;
        }
        AR6 = SELF->local[FIRST];
        part_withdraws_with(of->upper);
        motion_with(R0 = of->part);
        pool_under(c);
        if (!LEAVE) ends();
        return;
    }
    stack_push(AR5);
    of->bleeds(c);
    if (LEAVE) return;
    AR5 = stack_pop();
    if (step) process_sleep(3, of->routine, 3);
    else process_sleep(1, of->routine, 1);
}
PORT(8c0c82e0, 200000) {
    static const struct shoulder left = {0x8C0C82E0u, 58, left_shoulder, 7, 5};
    shoulder_bleeds(c, &left);
}
PORT(8c0c8840, 200000) {
    static const struct shoulder right = {0x8C0C8840u, 41, right_shoulder, 8, 6};
    shoulder_bleeds(c, &right);
}

/* ---- Quan Chi: a leg ------------------------------------------------------------------------------------------------------ */

PORT(8c0cb300, 60000) {                            /* the camera */
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        process_start_as_this(0x8C0CB500u);
        process_sleep(1, 0x8C0CB300u, 1);
        return;
    case 1:
        keep_two();
        camera_along(c, 0x000C801D, 0.05f, 0x8C0CB300u, 2);
        return;
    case 2: process_sleep(45, 0x8C0CB300u, 3); return;
    case 3: camera_along(c, 0x000C8033, 0.05f, 0x8C0CB300u, 4); return;
    default: ends();
    }
}
PORT(8c0cb500, 90000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        keep_two();
        arrow_between(c);
        if (LEAVE) return;
        arrow_goes(0.0f, -1.25f);
        process_sleep(205, 0x8C0CB500u, 1);
        return;
    case 1:
        AR6 = AR4;
        if (!places(c)) return;
        motion_with(R0 = HEAD);
        F4 = MOTION(AR1)->place.x;
        F1 = -1.0f;
        F2 = MOTION(AR1)->place.z;
        R3 = 60;
        AR6 = look_at;
        process_call(c, gets_there, 0x8C0CB500u, 2);
        return;
    default: ends();
    }
}
PORT(8c0ca700, 90000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    switch (step) {
    case 0: comes_and_changes(c, 0x8C0CA700u, step, 0x8C0CAAC0u, 0x8C0CB300u); return;
    case 1:
        hangings_back(c);
        if (LEAVE) return;
        AR4 = 0x0014D1DA;
        process_call(c, changes_to, 0x8C0CA700u, 2);
        return;
    default:
        AR6 = AR5;
        do_script(c, 0x8C31FB1Cu);
    }
}
PORT(8c0ca8a0, 100000) {
    spend(ROUTINE);
    R0 = 5;
    first_speaks(c);
    if (!LEAVE) do_script(c, 0x8C31FB2Cu);
}
PORT(8c0ca8e0, 90000) {
    spend(ROUTINE);
    process_start_as_this(0x8C0CAC80u);
    do_script(c, 0x8C31FB38u);
}
static void hits_him(kr_ctx *c, uint32_t shakes, uint32_t how, uint32_t then) {
    spend(ROUTINE);
    sound_1_or_2(c);
    if (LEAVE) return;
    controller_shakes(c, shakes);
    if (LEAVE) return;
    shake(R4 = how);
    R0 = 3;
    first_speaks(c);
    if (!LEAVE) do_script(c, then);
}
PORT(8c0ca920, 200000) { hits_him(c, 1, 5, 0x8C31FB44u); }
PORT(8c0ca9a0, 200000) { hits_him(c, 2, 7, 0x8C31FB50u); }
PORT(8c0caa20, 90000) { script(c, 0x8C31FB5Cu); }
PORT(8c0caa40, 200000) { hits_him(c, 1, 7, 0x8C31FB6Cu); }
PORT(8c0caac0, 90000) {
    if (gets_ready(c, 0x8C0CAAC0u, 0x0014D1E6)) do_script(c, 0x8C31FB78u);
}
PORT(8c0cac80, 300000) {
    spend(ROUTINE);
    keep_two();
    R0 = 0;
    scene_sound(c);
    if (LEAVE) return;
    controller_shakes(c, 3);
    if (LEAVE) return;
    R0 = 8;
    first_speaks(c);
    if (LEAVE) return;
    AR6 = AR4;
    part_hides_with(LEFT_LEG);
    limb_made(c, &left_leg);
    if (!LEAVE) into_his_hand(c, 0x8C0CAE00u, 0x8C31FB90u);
}
static void leg_drips(kr_ctx *c) {
    spend(ROUTINE);
    AR6 = SELF->local[IN_HAND];
    motions_start_over();
    part_and_motion_with(R0 = 2);
    AR0 = VIEW(struct part, AR0)->children.last;
    MOTION(AR1)->flags = R0 = MOTION(AR1)->flags | PLACED;
    MOTION(AR1)->point = VIEW(struct part, AR0)->position;
    F0 = VIEW(struct part, AR0)->position.z;
    parts_find_places(c);
    if (!LEAVE) slowly_from(c, 3, 2, small_drop_slowly_between);
}
PORT(8c0caf80, 100000) { leg_drips(c); }
static void hip_drips(kr_ctx *c) {                 /* unless it is on the ground */
    spend(ROUTINE);
    AR6 = SELF->local[FIRST];
    if (!places(c)) return;
    motion_with(R0 = LEFT_LEG);
    F0 = MOTION(AR1)->place.y;
    if (!(F0 > -0.19f)) slowly_from(c, 3, LEFT_LEG, drop_slowly_between);
}
PORT(8c0cb080, 100000) { hip_drips(c); }
PORT(8c0cae00, 200000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step == 1) {
        not_busy();
        if (FLAGS & ZERO) {
            leg_drips(c);
            if (LEAVE) return;
        }
        process_sleep(1, 0x8C0CAE00u, 2);
        return;
    }
    if (!step) {
        keep_two();
        SELF->local[IN_HAND] = AR6;
        process_start_as_this(0x8C10A720u);
        process_start_as_this(0x8C0CB140u);
    }
    not_busy();
    if (FLAGS & ZERO || random_chance(R0 = 300)) {
        leg_drips(c);
        if (LEAVE) return;
        hip_drips(c);
        if (LEAVE) return;
    }
    process_sleep(1, 0x8C0CAE00u, 1);
}
PORT(8c0cb140, 200000) {                           /* and there is a pool where he lies */
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        keep_two();
        SELF->local[IN_HAND] = AR6;
        process_sleep(10, 0x8C0CB140u, 1);
        return;
    case 1:
        AR6 = SELF->local[FIRST];
        if (!places(c)) return;
        slowly_from(c, 3, LEFT_LEG, pool_drop_between);
        if (!LEAVE) process_sleep(138, 0x8C0CB140u, 2);
        return;
    default:
        AR6 = SELF->local[FIRST];
        motions_start_over();
        motion_with(R0 = LEFT_LEG);
        MOTION(AR1)->flags = R0 = MOTION(AR1)->flags | PLACED;
        MOTION(AR1)->point.y = F0 = 0.25f;
        parts_find_places(c);
        if (LEAVE) return;
        motion_with(R0 = LEFT_LEG);
        pool_under(c);
        if (!LEAVE) ends();
    }
}
