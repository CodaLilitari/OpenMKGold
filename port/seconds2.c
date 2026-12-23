/* The second fatalities of Scorpion, Sub-Zero and Sektor. What they share with the others is in second_fatalities.c and
 * scenes.c, and seconds1.c says how a scene is made.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "effects.h"
#include "scenes.h"

enum { HEAD = 2, NECK = 3, RIGHT_HAND = 10 };

static void over(kr_ctx *c) {
    (void)c;
    spend(ROUTINE);
    ends();
}

/* ---- Scorpion takes his face off and breathes fire, and Sektor's comes from his chest --------------------------------- */

PORT(8c0c0500, 60000) {                            /* the camera */
    spend(ROUTINE);
    if (step_now()) {
        ends();
        return;
    }
    keep_two();
    arrow_between(c);
    if (LEAVE) return;
    arrow_goes(1.55f, -1.25f);
    AR4 = curve_from;
    F4 = 0.0f;
    F7 = 0.02f;
    AR5 = 0x000C7D31;
    process_call(c, curve_looking, 0x8C0C0500u, 1);
}
static void fire_begins(kr_ctx *c, uint32_t routine, uint32_t then) {
    spend(ROUTINE);
    if (!step_now()) {
        process_start_as_this(0x8C0C0500u);
        process_start_as_this(0x8C0BF2C0u);
        hangings_rise(c);
        if (LEAVE) return;
        AR6 = AR5;
        AR4 = 0x0014D180;
        process_call(c, changes_to, routine, 1);
        return;
    }
    hangings_back(c);
    if (!LEAVE) do_script(c, then);
}
PORT(8c0bea00, 90000) { fire_begins(c, 0x8C0BEA00u, 0x8C31E834u); }
PORT(8c0c2fa0, 90000) { fire_begins(c, 0x8C0C2FA0u, 0x8C31F868u); }        /* Sektor's */

/* His head: the words of the process that say what it was like, and the one he gets for it. */
enum { OLD_HEAD = 0, ITS_MOTION = 2, ITS_PLACE = 3, ITS_FLAGS = 6, NEW_HEAD = 11, HANGS_FROM = 18 };

static void head_noted(void) {
    spend(ROUTINE);
    AR0 = part_with(AR6, R0 = HEAD);
    const struct part *head = VIEW(struct part, AR0);
    struct process *self = SELF;
    self->local[OLD_HEAD] = AR0;
    self->local[HANGS_FROM] = head->siblings.list;
    self->local[ITS_MOTION] = head->motion;
    self->number[ITS_PLACE] = head->position.x;
    self->number[ITS_PLACE + 1] = head->position.y;
    self->number[ITS_PLACE + 2] = head->position.z;
    self->local[ITS_FLAGS] = R0 = head->flags;
}
PORT(8c0c1de0, 72) { (void)c; head_noted(); }
static void own_head_noted(void) {
    spend(ROUTINE);
    AR6 = AR5;
    head_noted();
}
PORT(8c0c1900, 100) { (void)c; own_head_noted(); }
static void head_goes(void) {
    spend(ROUTINE);
    AR6 = AR5;
    AR0 = SELF->local[OLD_HEAD];
    part_free(AR0, AR6);
}
PORT(8c0c1940, 20000) { (void)c; head_goes(); }
static void mask_made(void) {
    spend(ROUTINE);
    AR1 = 0x0015C93B;
    parts_from_model();
    if (!(FLAGS & ZERO)) SELF->local[NEW_HEAD] = AR0;
}
PORT(8c0c19a0, 20000) { (void)c; mask_made(); }
static void mask_plain(void) {
    spend(ROUTINE);
    AR0 = SELF->local[NEW_HEAD];
    struct part *mask = PART(AR0);
    mask->number = 0;
    mask->position = mask->angles = (struct vector){0, 0, 0};
    F0 = 0.0f;
}
PORT(8c0c1a20, 24) { (void)c; mask_plain(); }
static void mask_in_hand(void) {
    spend(ROUTINE);
    AR6 = AR5;
    AR1 = part_with(AR6, R0 = RIGHT_HAND);
    AR0 = SELF->local[NEW_HEAD];
    part_attach();
}
PORT(8c0c1aa0, 12100) { (void)c; mask_in_hand(); }
static void skull_made(void) {
    spend(ROUTINE);
    AR1 = 0x0015C58B;
    parts_from_model();
    if (FLAGS & ZERO) return;
    SELF->local[NEW_HEAD] = AR0;
    part_add_motion(AR0);
}
PORT(8c0c1b20, 20000) { (void)c; skull_made(); }
static void no_numbers(kr_ctx *c) {                /* for the part AR0 and all that hangs from it */
    spend(ROUTINE);
    PART(AR0)->number = 0;
    if ((R0 = (uint32_t)PART(AR0)->children.count)) {
        R0 = 0x8C0C1C60u;
        list_each(c, AR0, R0);
        if (LEAVE) return;
    }
    set_flag(CARRY, 0);
}
PORT(8c0c1c60, 60000) { no_numbers(c); }
static void skull_like_head(kr_ctx *c) {
    spend(ROUTINE);
    const struct process *self = SELF;
    AR0 = self->local[NEW_HEAD];
    struct part *skull = PART(AR0);
    skull->position = (struct vector){self->number[ITS_PLACE], self->number[ITS_PLACE + 1], self->number[ITS_PLACE + 2]};
    skull->flags = R0 = self->local[ITS_FLAGS];
    no_numbers(c);
    if (LEAVE) return;
    AR0 = SELF->local[NEW_HEAD];
    PART(AR0)->number = R0 = HEAD;
}
PORT(8c0c1ba0, 60000) { skull_like_head(c); }
static void skull_on(void) {
    spend(ROUTINE);
    AR6 = AR5;
    AR1 = SELF->local[HANGS_FROM];
    AR0 = SELF->local[NEW_HEAD];
    part_attach();
}
PORT(8c0c1ce0, 12100) { (void)c; skull_on(); }
static void numbered_again(void) {
    spend(ROUTINE);
    AR6 = AR5;
    AR0 = AR6;
    if (object_number_parts(AR0)) object_draw_solid();
}
PORT(8c0c1d40, 20000) { (void)c; numbered_again(); }

PORT(8c0bf040, 60000) { over(c); }
PORT(8c0beb40, 100000) {
    spend(ROUTINE);
    R0 = 14;
    scene_sound(c);
    if (LEAVE) return;
    R0 = 46;
    scene_sound(c);
    if (LEAVE) return;
    own_head_noted();
    head_goes();
    mask_made();
    if (!(FLAGS & ZERO)) {
        mask_plain();
        mask_in_hand();
        skull_made();
    }
    if (FLAGS & ZERO) {
        over(c);
        return;
    }
    skull_like_head(c);
    if (LEAVE) return;
    skull_on();
    numbered_again();
    process_start_as_this(0x8C0BF060u);
    do_script(c, 0x8C31E844u);
}

PORT(8c0bec80, 100000) {
    spend(ROUTINE);
    R0 = 15;
    scene_sound(c);
    if (LEAVE) return;
    process_start_as_this(0x8C0BFAC0u);
    do_script(c, 0x8C31E850u);
}
static void leans(kr_ctx *c, uint32_t routine, float by, float faster, uint32_t then) {
    spend(ROUTINE);
    if (step_now()) {
        do_script(c, then);
        return;
    }
    AR4 = 0x0014D180;
    R5 = 105;
    F6 = by;
    F7 = faster;
    AR5 = 0;
    process_call(c, blend_into, routine, 1);
}
PORT(8c0bece0, 90000) { leans(c, 0x8C0BECE0u, 0.099f, 0.1f, 0x8C31E85Cu); }
PORT(8c0bee00, 90000) { leans(c, 0x8C0BEE00u, 0.07499f, 0.075f, 0x8C31E86Cu); }
PORT(8c0bef20, 90000) {
    spend(ROUTINE);
    if (step_now()) {
        do_script(c, 0x8C31E880u);
        return;
    }
    AR4 = 0x0014CEEC;
    process_call(c, changes_to, 0x8C0BEF20u, 1);
}
PORT(8c0bf020, 60000) { over(c); }

#define JAW 0x8C0BF060u
PORT(8c0bf060, 60000) {                            /* it opens before the fire, and closes again: R6 is the angle */
    (void)c;
    spend(ROUTINE);
    uint32_t step = step_now();
    switch (step) {
    case 0: process_sleep(80, JAW, 1); return;
    case 1:
        AR6 = AR5;
        AR0 = part_with(AR6, R0 = HEAD);
        AR4 = VIEW(struct part, AR0)->children.last;
        F6 = 6.27f;
        AR5 = 20;
        break;
    case 2:
        F6 = F6 + -0.026f;
        if ((int32_t)--AR5 >= 0) {
            spend(45);
            break;
        }
        process_sleep(65, JAW, 3);
        return;
    case 3:
        AR5 = 20;
        break;
    case 4:
        F6 = F6 + 0.026f;
        if ((int32_t)--AR5 >= 0) {
            spend(40);
            break;
        }
        PART(AR4)->angles.x = F0 = 0.0f;
        ends();
        return;
    default:
        F0 = PART(AR4)->angles.x + 0.01f;
        if (!(FULL_TURN > F0)) F0 = 0.0f;
        PART(AR4)->angles.x = F0;
        process_sleep(1, JAW, 5);
        return;
    }
    PART(AR4)->angles.x = F6;
    process_sleep(1, JAW, step < 3 ? 2 : 4);
}

/* The one who burns. */
static void flames_on_him(kr_ctx *c);
PORT(8c0bf2c0, 200000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        keep_two();
        AR6 = SELF->local[FIRST];
        process_sleep(125, 0x8C0BF2C0u, 1);
        return;
    case 1:
        process_start_as_this(0x8C0BFA20u);
        process_start_as_this(0x8C0BF720u);
        controller_shakes(c, 4);
        if (LEAVE) return;
        flames_on_him(c);
        if (LEAVE) return;
        AR4 = 0x0014D183;
        process_call(c, changes_to, 0x8C0BF2C0u, 2);
        return;
    default: do_script(c, 0x8C31E8ACu);
    }
}
PORT(8c0bf440, 100000) {
    spend(ROUTINE);
    R0 = 16;
    scene_sound(c);
    if (!LEAVE) do_script(c, 0x8C31E8BCu);
}
PORT(8c0bf480, 100000) {
    spend(ROUTINE);
    R0 = 12;
    first_speaks(c);
    if (!LEAVE) do_script(c, 0x8C31E8C8u);
}
PORT(8c0bf4c0, 90000) {
    spend(ROUTINE);
    if (step_now()) {
        do_script(c, 0x8C31E8DCu);
        return;
    }
    AR4 = 0x0014CFFD;
    process_call(c, changes_on_ground, 0x8C0BF4C0u, 1);
}
PORT(8c0bf5c0, 100000) {
    spend(ROUTINE);
    R0 = 18;
    scene_sound(c);
    if (LEAVE) return;
    controller_shakes(c, 1);
    if (LEAVE) return;
    shake(R4 = 5);
    first_is_no_fighter();
    do_script(c, 0x8C31E8ECu);
}
PORT(8c0bf640, 100000) {
    spend(ROUTINE);
    sound_1_or_2(c);
    if (LEAVE) return;
    controller_shakes(c, 2);
    if (LEAVE) return;
    shake(R4 = 5);
    do_script(c, 0x8C31E8F8u);
}
PORT(8c0bf6a0, 100000) {
    spend(ROUTINE);
    if (random_chance(R0 = 400)) {
        play_from_list(c, SOUNDS_4, R0 = 64);
        if (LEAVE) return;
    }
    ends();
}
PORT(8c0bfa20, 100000) {                            /* the fire roars */
    spend(ROUTINE);
    if (!step_now()) {
        process_sleep(67, 0x8C0BFA20u, 1);
        return;
    }
    R0 = 17;
    scene_sound(c);
    if (!LEAVE) process_sleep(326, 0x8C0BFA20u, 2);
}

/* Smoke and sparks rise from him. */
static void rises_from_him(void) {
    spend(ROUTINE);
    random_chance(R0 = 512);
    if (!(FLAGS & CARRY)) OBJECT(AR0)->flags = R0 = OBJECT(AR0)->flags | MIRRORED;
    const struct vector *his = &OBJECT(AR4)->position;
    OBJECT(AR0)->position = (struct vector){his->x, F0 = -0.4f, his->z};
    AR0 += 21;                                     /* the place */
    F2 = 0.2f;
    vector_about();
    AR0 -= 21;
    OBJECT(AR0)->velocity = (struct vector){0.0f, F0 = -0.06f, 0.0f};
    AR0 += 27;                                     /* the velocity */
    F2 = 0.008f;
    vector_about();
    AR0 -= 27;
}
PORT(8c0bf8c0, 1000) { (void)c; rises_from_him(); }
PORT(8c0bf720, 60000) {
    spend(ROUTINE);
    if (!step_now()) {
        keep_two();
        AR5 = 50;
    } else {
        glow(0x200800);
        if ((int32_t)--AR5 < 0) {
            ends();
            return;
        }
        spend(106);
    }
    for (int i = 0; i < 2; i++) {
        if (!object_from_script(c, i ? 0x000C7CA4 : 0x000C7DFC)) {
            if (!LEAVE) ends();
            return;
        }
        object_show(list_7174, AR0);
        rises_from_him();
    }
    OBJECT(AR0)->position.y = OBJECT(AR0)->velocity.y = F0 = 0.0f;
    process_sleep(4, 0x8C0BF720u, 1);
}
/* The fire: 45 or 51 frames of flames. A glow is where they hit. Scorpion's sweep up and down. */
#define sweep    GLOBAL(float, 0x8C31F8A0u)
#define hit_glow GLOBAL(ref, 0x8C31F8A4u)
static void flame_from(kr_ctx *c, uint32_t part, float height);
static void flame_from_mouth(kr_ctx *c) {
    spend(ROUTINE);
    flame_from(c, HEAD, -0.04f);
}
PORT(8c0bfde0, 100000) { flame_from_mouth(c); }
static void flame_from_chest(kr_ctx *c) {
    spend(ROUTINE);
    R0 = 15;
    scene_sound(c);
    if (!LEAVE) flame_from(c, NECK, -0.4f);
}
PORT(8c0c30e0, 100000) { flame_from_chest(c); }
static void fire(kr_ctx *c, int mouth) {
    spend(ROUTINE);
    if (!step_now()) {
        keep_two();
        sweep = F0 = mouth ? 0.27f : -0.4f;
        if (mouth) process_start_as_this(0x8C0BFCC0u);
        hit_glow = R0 = 0;
        if (object_from_script(c, 0x000C7CD2)) {
            hit_glow = AR0;
            R0 = OBJECT(AR5)->flags & MIRRORED;
            OBJECT(AR0)->flags = R0 = OBJECT(AR0)->flags | R0;
            ref light = AR0;
            AR0 = OBJECT(AR0)->parts;
            many(2);
            AR0 = light;
            object_show(list_7174, AR0);
        } else if (LEAVE) {
            return;
        }
        AR6 = AR5;
        AR4 = mouth ? 44 : 50;
    } else {
        AR6 = SELF->local[SECOND];
        if ((int32_t)--AR4 < 0) {
            ends();
            return;
        }
        spend(mouth ? 60 : 48);
    }
    stack_push(AR4);
    if (mouth) flame_from_mouth(c);
    else flame_from_chest(c);
    if (LEAVE) return;
    AR4 = stack_pop();
    process_sleep(1, mouth ? 0x8C0BFAC0u : 0x8C0C3520u, 1);
}
PORT(8c0bfac0, 200000) { fire(c, 1); }
PORT(8c0c3520, 200000) { fire(c, 0); }
#define SWEEPS 0x8C0BFCC0u
PORT(8c0bfcc0, 60000) {
    (void)c;
    spend(ROUTINE);
    uint32_t step = step_now();
    int up = 0;
    switch (step) {
    case 0:
        F7 = 0.04f;
        AR5 = 8;
        AR4 = 10;
        break;
    case 1:
        if ((int32_t)--AR4 >= 0) {
            spend(28);
            break;
        }
        AR4 = 10;
        up = 1;
        break;
    default:
        if ((int32_t)--AR4 >= 0) {
            spend(31);
            up = 1;
            break;
        }
        if ((int32_t)--AR5 < 0) {
            ends();
            return;
        }
        spend(69);
        AR4 = 10;
    }
    F0 = up ? F7 + sweep : sweep - F7;
    sweep = F0;
    process_sleep(1, SWEEPS, up ? 2 : 1);
}
static void part_place(ref scratch) {              /* where the motion AR1 is, to the vector there */
    *VECTOR(scratch) = MOTION(AR1)->place;
    F0 = VECTOR(scratch)->z;
}
static void flame_from(kr_ctx *c, uint32_t part, float height) {
    motion_with(R0 = 5);                           /* the velocities of two parts serve as vectors to work with */
    AR1 += 12;
    AR3 = AR1;
    motion_with(R0 = 6);
    AR1 += 12;
    AR4 = AR1;
    motion_with(R0 = part);
    ref from = AR1;
    stack_push(AR1);
    struct motion *m = MOTION(AR1);
    m->flags = R0 = m->flags | PLACED;
    m->point = (struct vector){0.0f, height, -0.1f};
    F0 = -0.1f;
    parts_find_places(c);
    if (LEAVE) return;
    AR1 = from;
    part_place(AR3);
    MOTION(AR1)->point = (struct vector){-0.2f, sweep, -1.0f};
    parts_find_places(c);
    if (LEAVE) return;
    AR1 = stack_pop();
    part_place(AR4);

    AR0 = scratch_a;
    AR1 = AR4;
    AR2 = AR3;
    vector_subtract(VECTOR(AR0), VECTOR(AR1), VECTOR(AR2));
    AR5 = AR3;
    AR2 = AR0;
    AR0 = hit_glow;
    const struct vector *way = VECTOR(AR2);
    if (AR0) {
        OBJECT(AR0)->position = *VECTOR(AR5);
        F0 = way->z * way->z;
        F2 = way->x * way->x + F0;
        F2 = root_of(F2);
        F3 = -way->y;
        OBJECT(AR0)->angles.z = direction_of(F2, F3);
    }
    ref ar6 = AR6;
    if (!object_from_script(c, 0x000C7DD0)) {
        if (!LEAVE) AR6 = ar6;
        return;
    }
    AR6 = ar6;
    object_show(list_7174, AR0);
    ref flame = AR0;
    AR0 = OBJECT(AR0)->parts;
    AR1 = PART(AR0)->motion;
    MOTION(AR1)->flags = R0 = MOTION(AR1)->flags | SIZED;
    MOTION(AR1)->size = F0 = random_around(0.05f) + 1.0f;
    many(1);
    AR0 = flame;
    struct object *it = OBJECT(AR0);
    it->velocity = *way;
    AR0 += 27;                                     /* the velocity */
    F2 = 0.06f;
    vector_long();
    AR0 -= 27;
    const struct vector *mouth = VECTOR(AR5);      /* it starts three frames ahead */
    it->position.x = it->velocity.x + (it->velocity.x + (it->velocity.x + mouth->x));
    it->position.y = it->velocity.y + (it->velocity.y + (it->velocity.y + mouth->y));
    it->position.z = F0 = it->velocity.z + (it->velocity.z + (it->velocity.z + mouth->z));
}
PORT(8c0c0220, 18000) {
    (void)c;
    spend(ROUTINE);
    hit_glow = R0 = 0;
    ref part = AR0;
    spend(2 * ROUTINE);
    object_free(part_object(part));
    AR0 = part;
}

/* Smoke or a spark from the flame AR6, with a third of its velocity, a bit to all sides. */
static void comes_off_flame(kr_ctx *c, ref which) {      /* AR0 and R2 are on the stack */
    spend(ROUTINE);
    ref ar6 = AR6;
    R0 = which;
    if (object_from_script(c, R0)) {
        AR6 = ar6;
        object_show(list_7174, AR0);
        const struct object *flame = OBJECT(AR6);
        struct object *it = OBJECT(AR0);
        it->position = flame->position;
        it->velocity = (struct vector){flame->velocity.x * 0.3f, F0 = -0.04f, flame->velocity.z * 0.3f};
        F2 = 0.01f;
        AR0 += 27;                                 /* the velocity */
        vector_about();
    } else if (LEAVE) {
        return;
    }
    AR6 = ar6;
    R2 = stack_pop();
    AR0 = stack_pop();
}
PORT(8c0c03c0, 60000) { comes_off_flame(c, R0); }
static void one_comes_off(kr_ctx *c) {
    spend(ROUTINE);
    stack_push(AR0);
    stack_push(R2);
    comes_off_flame(c, 0x000C7D29);
}
PORT(8c0c0260, 60000) { one_comes_off(c); }
static void some_come_off(kr_ctx *c) {
    spend(ROUTINE);
    stack_push(AR0);
    stack_push(R2);
    ref which = 0x000C7D1E;
    if (random_chance(R0 = 100))
        which = random_chance(R0 = 350) ? 0x000C7CF7 : random_chance(R0 = 512) ? 0x000C7D05 : 0x000C7D12;
    comes_off_flame(c, which);
}
PORT(8c0c02c0, 60000) { some_come_off(c); }

/* The routines the flames are drawn with. When they have flown for a while they get faster or slower, no two of them
 * alike, and stay above the ground. */
static void faster_or_slower(float times) {        /* F1 */
    spend(ROUTINE);
    F1 = F1 * times;
    F0 = random_around(0.06f) + 1.0f;
    F1 = F0 * F1;
}
PORT(8c0c2a00, 100) { (void)c; faster_or_slower(1.2f); }
PORT(8c0c2e20, 100) { (void)c; faster_or_slower(0.4f); }
static void flame_flies(kr_ctx *c, float times, void (*comes_off)(kr_ctx *c)) {
    spend(ROUTINE);
    ref ar6 = AR6;
    AR6 = part_object(AR0);
    if (random_chance(R0 = 300)) {
        comes_off(c);
        if (LEAVE) return;
    }
    struct object *flame = OBJECT(AR6);
    F1 = flame->velocity.x;
    faster_or_slower(times);
    flame->velocity.x = F1;
    F1 = flame->velocity.y;
    faster_or_slower(times);
    flame->velocity.y = F1;
    F1 = flame->velocity.z;
    faster_or_slower(times);
    flame->velocity.z = F1;
    F0 = flame->position.y;
    if (!(-0.15f > F0)) {
        flame->position.y = -0.15f;
        flame->velocity.y = F0 = 0.0f;
    }
    AR6 = ar6;
}
static void drawn_as(ref what) {
    MOTION(AR1)->draw = 0;
    MOTION(AR1)->shade = R0 = what;
}
PORT(8c0bf9e0, 24) {
    (void)c;
    spend(ROUTINE);
    drawn_as(0x000C7DBB);
}
PORT(8c0c2a60, 90000) {
    flame_flies(c, 1.2f, some_come_off);
    if (!LEAVE) drawn_as(0x000C7DBB);
}
static void flame_slows(kr_ctx *c) { flame_flies(c, 0.4f, one_comes_off); }
PORT(8c0c2e80, 90000) { flame_slows(c); }
static void next_flame(kr_ctx *c) {
    spend(ROUTINE);
    flame_slows(c);
    if (!LEAVE) MOTION(AR1)->draw = 0;
}
PORT(8c0c2ba0, 90000) { next_flame(c); }
static void next_flame_as(kr_ctx *c, ref what) {
    spend(ROUTINE);
    next_flame(c);
    if (!LEAVE) MOTION(AR1)->shade = R0 = what;
}
PORT(8c0c2be0, 90000) { next_flame_as(c, 0x000C7DBE); }
PORT(8c0c2c40, 90000) { next_flame_as(c, 0x000C7DC1); }
PORT(8c0c2ca0, 90000) { next_flame_as(c, 0x000C7DC4); }
PORT(8c0c2d00, 90000) { next_flame_as(c, 0x000C7DC7); }
PORT(8c0c2d60, 90000) { next_flame_as(c, 0x000C7DCA); }
PORT(8c0c2dc0, 90000) { next_flame_as(c, 0x000C7DCD); }

PORT(8c0c3700, 100000) {                            /* Sektor's chest opens */
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        R0 = 46;
        scene_sound(c);
        if (!LEAVE) process_sleep(20, 0x8C0C3700u, 1);
        return;
    case 1:
        process_start_as_this(0x8C0C3520u);
        process_sleep(80, 0x8C0C3700u, 2);
        return;
    default: script(c, 0x8C3272E8u);
    }
}

/* Flames on him: one hangs from each part that a list names, and grows and shrinks. */
enum { FLAME_FLAGS = 0x0A001000, NO_FLAGS = 0x0F000000 };
static void flame_begins(kr_ctx *c) {              /* the part AR0, if its number is one of theirs, and all below it */
    spend(ROUTINE);
    struct part *flame = PART(AR0);
    R0 = flame->number;
    if ((int32_t)R0 >= (int32_t)R3) {
        AR1 = flame->motion;
        struct motion *m = MOTION(AR1);
        m->velocity.z = kr_bits_f(R0 = kr_f_bits(flame->angles.x));        /* the part it burns on */
        F0 = flame->angles.y;
        if (F0 != 0.0f) {
            m->size = F0 = 0.1f * F0;
            m->flags = R0 = m->flags | SIZED;
        }
        m->velocity.x = F0 = random_around(1.0f);
        m->velocity.y = F0 = random_float(0.05f) + 0.05f;
        flame->angles = (struct vector){0, 0, 0};
        F0 = 0.0f;
        motion_set_script(AR1, R0 = 0x000CA0EE);
        m->draw = 0;
        m->shade = R0 = 0x000CA03C;
    }
    if ((R0 = (uint32_t)flame->children.count)) {
        R0 = 0x8C1094A0u;
        list_each(c, AR0, R0);
        if (LEAVE) return;
    }
    set_flag(CARRY, 0);
}
PORT(8c1094a0, 60000) { flame_begins(c); }
static void flames_begin(kr_ctx *c) {
    spend(ROUTINE);
    R0 = OBJECT(AR6)->parts;
    if (!R0) {
        set_flag(CARRY, 0);
        return;
    }
    AR0 = R0;
    flame_begins(c);
}
PORT(8c109440, 60000) { flames_begin(c); }
static void flames_on_him(kr_ctx *c) {
    spend(ROUTINE);
    process_start_as_this(0x8C1098A0u);
    process_start_as_this(0x8C109A00u);
    AR2 = OBJECT(AR6)->numbered;
    R2 = *VIEW(uint32_t, AR2) + 1;                 /* they get the numbers after his own */
    AR2 = 0x000CA0B6;                              /* on which part, and how big */
    R3 = R2;
    while ((R0 = *VIEW(uint32_t, AR2))) {
        AR0 = part_with(AR6, R0);
        AR3 = AR0;
        AR1 = 0x0015BA69;
        parts_from_model();
        if (FLAGS & ZERO) return;
        struct part *flame = PART(AR0);
        const struct part *his = VIEW(struct part, AR3);
        flame->angles.x = kr_bits_f(*VIEW(uint32_t, AR2++));
        flame->angles.y = *VIEW(float, AR2++);
        flame->position = (struct vector){his->position.x * 0.5f, his->position.y * 0.5f, his->position.z * 0.5f};
        flame->flags = R0 = (flame->flags & ~(uint32_t)NO_FLAGS) | FLAME_FLAGS;
        AR1 = his->siblings.list;
        part_attach();
        PART(AR0)->number = R2;
        R2++;
        spend(121);
    }
    AR0 = AR6;
    if (!object_number_parts(AR0)) return;
    if (!object_add_motions(AR0)) return;
    flames_begin(c);
}
PORT(8c109220, 200000) { flames_on_him(c); }

/* The routine a flame is drawn with: it goes from nothing to its whole size and back, each time at another speed. */
static void flame_flickers(void) {
    spend(ROUTINE);
    uint32_t r1 = R1, ar3 = AR3, ar6 = AR6;
    struct motion *m = MOTION(AR1);
    F0 = m->velocity.x;
    int turns = 0.0f > F0;
    if (turns) {
        F1 = F0 + m->velocity.y;
        turns = !(0.0f > F1);
    } else {
        F1 = m->velocity.y + F0;
        turns = F1 > 1.0f;
    }
    if (turns) {
        F1 = -F0;
        m->velocity.y = F0 = random_float(0.05f) + 0.05f;
    }
    m->velocity.x = F1;
    AR6 = part_object(AR0);
    R0 = kr_f_bits(m->velocity.z);
    AR3 = part_with(AR6, R0);
    if (0.0f > F1) F1 = -F1;
    const struct vector *his = &VIEW(struct part, AR3)->position;
    PART(AR0)->position = (struct vector){F1 * his->x, F1 * his->y, F1 * his->z};
    F0 = F1 * his->z;
    AR6 = ar6;
    AR3 = ar3;
    R1 = r1;
}
PORT(8c109680, 1000) { (void)c; flame_flickers(); }
PORT(8c109620, 1000) {
    (void)c;
    spend(ROUTINE);
    MOTION(AR1)->size = F0 = MOTION(AR1)->size * 1.246906f;
    flame_flickers();
}
PORT(8c109860, 24) {
    (void)c;
    spend(ROUTINE);
    MOTION(AR1)->script = 0x000CA126;
    MOTION(AR1)->next = R0 = 0;
}

/* Sparks come off his parts, and smoke. */
static void he_again(void) {
    spend(ROUTINE);
    AR6 = SELF->local[SECOND];
}
PORT(8c109e60, 24) { (void)c; he_again(); }
static void comes_off(kr_ctx *c, ref which) {      /* the part number AR4 */
    spend(ROUTINE);
    R0 = which;
    if (object_from_script(c, R0)) {
        object_show(list_7174, AR0);
        R0 = AR4;
        AR6 = SELF->local[SECOND];
        motion_with(R0);
        struct object *it = OBJECT(AR0);
        it->position = MOTION(AR1)->place;
        it->velocity.y = F0 = -0.045f;
        it->velocity.x = F0 = random_around(0.021f);
        it->velocity.z = F0 = random_around(0.021f);
    } else if (LEAVE) {
        return;
    }
    he_again();
}
PORT(8c109d20, 60000) { comes_off(c, R0); }
static void smokes(kr_ctx *c) {
    spend(ROUTINE);
    not_busy();
    if (!(FLAGS & ZERO)) {
        he_again();
        return;
    }
    if (places(c)) comes_off(c, 0x000CA05F);
}
PORT(8c109ca0, 90000) { smokes(c); }
#define SMOKES 0x8C1098A0u
PORT(8c1098a0, 90000) {
    static const uint8_t parts[] = {3, 5, 6, 7, 8, 2};
    spend(ROUTINE);
    uint32_t step = step_now();
    if (!step) SELF->local[SECOND] = AR6;
    if (step > 5) step = 0;
    AR4 = parts[step];
    smokes(c);
    if (!LEAVE) process_sleep(3, SMOKES, step + 1);
}
static void sparks(kr_ctx *c) {
    spend(ROUTINE);
    not_busy();
    random_chance(R0 = FLAGS & ZERO ? 350 : 10);
    if (!(FLAGS & CARRY)) return;
    ref which = 0x000CA03F;
    if (!random_chance(R0 = 100)) which = random_chance(R0 = 512) ? 0x000CA056 : 0x000CA04B;
    comes_off(c, which);
}
PORT(8c109ba0, 60000) { sparks(c); }
PORT(8c109a00, 300000) {
    static const uint8_t parts[] = {8, 14, 11, 16, 7, 3, 6, 9, 2, 10, 12, 15, 5, 13};
    spend(ROUTINE);
    if (!step_now()) {
        SELF->local[SECOND] = AR6;
    } else {
        glow_add_times(0x100000, R0);
        glow_from(AR6);
        spend(123);
    }
    if (!places(c)) return;
    for (unsigned i = 0; i < sizeof parts; i++) {
        AR4 = parts[i];
        sparks(c);
        if (LEAVE) return;
    }
    process_sleep(1, 0x8C109A00u, 1);
}

/* ---- Sub-Zero: he tears the head off with the spine on it ------------------------------------------------------------ */

static void sees_him(kr_ctx *c, uint32_t routine) {        /* the camera comes close */
    keep_two();
    arrow_between(c);
    if (LEAVE) return;
    arrow_goes(0.9f, -1.25f);
    AR4 = curve_from;
    F4 = 0.0f;
    F7 = 0.05f;
    AR5 = 0x000C7D59;
    process_call(c, curve_looking, routine, 1);
}
PORT(8c0c1100, 60000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0: sees_him(c, 0x8C0C1100u); return;
    case 1: process_sleep(50, 0x8C0C1100u, 2); return;
    case 2:
        two_again();
        process_start_as_this(0x8C0C1540u);
        AR4 = curve_from;
        F4 = 0.0f;
        F7 = 0.017f;
        AR5 = 0x000C7D6F;
        process_call(c, curve_looking, 0x8C0C1100u, 3);
        return;
    default: ends();
    }
}
PORT(8c0c1380, 60000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0: sees_him(c, 0x8C0C1380u); return;
    case 1: process_sleep(50, 0x8C0C1380u, 2); return;
    default:
        R0 = 5;
        after_finish(0x8C0A59C0u);
        ends();
    }
}
PORT(8c0c1540, 90000) {                            /* what the camera looks at goes to his neck */
    spend(ROUTINE);
    if (step_now()) {
        ends();
        return;
    }
    keep_two();
    AR6 = SELF->local[SECOND];
    if (!places(c)) return;
    motion_with(R0 = NECK);
    const struct vector *neck = &MOTION(AR1)->place;
    F4 = neck->x;
    F1 = neck->y - 0.25f;
    F2 = neck->z;
    R3 = 80;
    AR6 = curve_from;
    process_call(c, gets_there, 0x8C0C1540u, 1);
}

PORT(8c0c0660, 90000) {
    spend(ROUTINE);
    process_start_as_this(0x8C0C1100u);
    hangings_rise(c);
    if (LEAVE) return;
    F6 = 1.45f;
    comes_near();
    AR6 = AR5;
    do_script(c, 0x8C31E904u);
}
PORT(8c0c06e0, 100000) {
    spend(ROUTINE);
    if (!step_now()) {
        AR4 = 0x0014D171;
        process_call(c, changes_to, 0x8C0C06E0u, 1);
        return;
    }
    hangings_back(c);
    if (LEAVE) return;
    R0 = 48;
    scene_sound(c);
    if (!LEAVE) do_script(c, 0x8C31E910u);
}
PORT(8c0c0800, 90000) {
    spend(ROUTINE);
    process_start_as_this(0x8C0C0A00u);
    do_script(c, 0x8C31E920u);
}
PORT(8c0c0840, 200000) {
    spend(ROUTINE);
    R0 = 27;
    scene_sound(c);
    if (LEAVE) return;
    controller_shakes(c, 1);
    if (LEAVE) return;
    R0 = 41;
    scene_sound(c);
    if (!LEAVE) do_script(c, 0x8C31E930u);
}
PORT(8c0c08a0, 90000) { sound_then(c, 0, 43, 0, 0x8C31E93Cu); }
PORT(8c0c08e0, 90000) { sound_then(c, 0, 42, 0, 0x8C31E94Cu); }
PORT(8c0c0920, 100000) {
    spend(ROUTINE);
    R0 = 27;
    scene_sound(c);
    if (LEAVE) return;
    controller_shakes(c, 1);
    if (!LEAVE) do_script(c, 0x8C31E958u);
}
PORT(8c0c0980, 200000) {
    spend(ROUTINE);
    process_start_as_this(0x8C0C0F00u);
    R0 = 28;
    scene_sound(c);
    if (LEAVE) return;
    R0 = 0;
    scene_sound(c);
    if (LEAVE) return;
    controller_shakes(c, 4);
    if (LEAVE) return;
    R0 = 1;
    first_speaks(c);
    if (!LEAVE) do_script(c, 0x8C31E964u);
}

/* The one it is done to. */
PORT(8c0c0a00, 90000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        keep_two();
        AR6 = SELF->local[FIRST];
        process_call(c, faces_him, 0x8C0C0A00u, 1);
        return;
    case 1:
        AR4 = 0x0014D177;
        process_call(c, changes_on_ground, 0x8C0C0A00u, 2);
        return;
    default:
        first_body();
        if (R0 != 1) OBJECT(AR4)->position.y = F1 = OBJECT(AR4)->position.y - 0.1f;
        stands_like(AR4, AR5);
        do_script(c, 0x8C31E978u);
    }
}
PORT(8c0c0bc0, 90000) {                            /* he sinks down */
    spend(ROUTINE);
    uint32_t step = step_now();
    switch (step) {
    case 0:
        AR4 = 0x0014D177;
        AR5 = 0;
        R5 = 46;
        F6 = F7 = 0.025f;
        break;
    case 1:
        OBJECT(AR6)->frame = (int32_t)(R0 = 46);
        R5 = 49;
        F6 = F7 = 0.0166f;
        break;
    case 2:
        OBJECT(AR6)->frame = (int32_t)(R0 = 49);
        R5 = 50;
        F6 = 0.0166f;
        F7 = 0.0333f;
        break;
    default:
        OBJECT(AR6)->frame = (int32_t)(R0 = 50);
        do_script(c, 0x8C31E9A4u);
        return;
    }
    process_call(c, blend_into, 0x8C0C0BC0u, step + 1);
}
PORT(8c0c0e00, 100000) {
    spend(ROUTINE);
    R0 = 24;
    scene_sound(c);
    if (LEAVE) return;
    controller_shakes(c, 2);
    if (LEAVE) return;
    shake(R4 = 5);
    do_script(c, 0x8C31E9B0u);
}
PORT(8c0c0e80, 90000) {
    spend(ROUTINE);
    if (!places(c)) return;
    motion_with(R0 = HEAD);
    pool_under(c);
    if (!LEAVE) ends();
}

/* The head and what hangs from it become an object of their own. His head stays where it is, without a number, and a
 * part without a mesh takes its place on him; another one is what the new object begins with. */
enum { TROPHY = 7, ITS_FIRST = 12, NO_MESH = 0x000CA01E };

static void first_head_noted(void) {
    spend(ROUTINE);
    AR6 = AR4;
    head_noted();
}
PORT(8c0c1da0, 100) { (void)c; first_head_noted(); }
static void head_comes_off(void) {
    spend(ROUTINE);
    AR6 = AR4;
    AR0 = SELF->local[OLD_HEAD];
    part_detach(AR0, AR6);
}
PORT(8c0c1e80, 3200) { (void)c; head_comes_off(); }
static void empty_part(unsigned word) {            /* zero is set if there is none left */
    spend(ROUTINE);
    AR1 = NO_MESH;
    part_from_mesh(AR1);
    if (!(FLAGS & ZERO)) SELF->local[word] = AR0;
}
PORT(8c0c1ee0, 1000) { (void)c; empty_part(NEW_HEAD); }
PORT(8c0c23a0, 1000) { (void)c; empty_part(ITS_FIRST); }
static struct part *new_head(void) {
    spend(ROUTINE);
    AR0 = SELF->local[NEW_HEAD];
    return PART(AR0);
}
static void new_head_there(void) {
    struct part *head = new_head();
    const float *place = &SELF->number[ITS_PLACE];
    head->position = (struct vector){place[0], place[1], place[2]};
    F0 = place[2];
}
PORT(8c0c1f60, 24) { (void)c; new_head_there(); }
static void new_head_moves(void) { new_head()->motion = R0 = SELF->local[ITS_MOTION]; }
PORT(8c0c1fc0, 24) { (void)c; new_head_moves(); }
static void new_head_animated(void) {
    struct part *head = new_head();
    head->flags = R0 = head->flags | ANIMATED;
}
PORT(8c0c2000, 24) { (void)c; new_head_animated(); }
static void new_head_numbered(void) { new_head()->number = R0 = HEAD; }
PORT(8c0c2060, 24) { (void)c; new_head_numbered(); }
static void new_head_on(void) {
    spend(ROUTINE);
    AR0 = SELF->local[NEW_HEAD];
    AR1 = SELF->local[HANGS_FROM];
    AR6 = AR4;
    part_attach();
}
PORT(8c0c20a0, 12000) { (void)c; new_head_on(); }
static void trophy_made(void) {
    spend(ROUTINE);
    object_create();
    if (!(FLAGS & ZERO)) SELF->local[TROPHY] = AR0;
}
PORT(8c0c2100, 1000) { (void)c; trophy_made(); }
static struct object *trophy(void) {
    spend(ROUTINE);
    AR0 = SELF->local[TROPHY];
    return OBJECT(AR0);
}
static void trophy_lit(void) { trophy()->light = R0 = OBJECT(AR5)->light; }
PORT(8c0c2160, 24) { (void)c; trophy_lit(); }
static void trophy_there(void) {
    struct object *it = trophy();
    const struct object *his = OBJECT(AR5);
    it->position = (struct vector){his->position.x, his->position.y - 0.05f, his->position.z};
    F0 = his->position.z;
}
PORT(8c0c21c0, 24) { (void)c; trophy_there(); }
static void trophy_turned(void) {
    struct object *it = trophy();
    it->angles = OBJECT(AR5)->angles;
    R0 = OBJECT(AR4)->flags & MIRRORED;
    it->flags = R1 = (it->flags & ~(uint32_t)MIRRORED) | R0;
}
PORT(8c0c2240, 24) { (void)c; trophy_turned(); }
static struct part *old_head(void) {
    spend(ROUTINE);
    AR0 = SELF->local[OLD_HEAD];
    return PART(AR0);
}
static void old_head_still(void) { old_head()->motion = R0 = 0; }
PORT(8c0c22e0, 24) { (void)c; old_head_still(); }
static void old_head_there(void) {
    struct part *head = old_head();
    head->position = (struct vector){0.0f, 0.169f, 0.0f};
    head->angles = (struct vector){0.12f, 0.0f, 0.0f};
    F0 = 0.169f;
}
PORT(8c0c2320, 24) { (void)c; old_head_there(); }
static void first_part_made(void) {
    spend(ROUTINE);
    AR0 = SELF->local[ITS_FIRST];
    struct part *first = PART(AR0);
    first->number = 1;
    first->flags = first->flags | ANIMATED;
    first->position.z = F0 = 0.077f;
}
PORT(8c0c2480, 24) { (void)c; first_part_made(); }
static void first_part_on(void) {
    spend(ROUTINE);
    AR0 = SELF->local[ITS_FIRST];
    AR1 = SELF->local[TROPHY];
    OBJECT(AR1)->parts = AR0;
    PART(AR0)->siblings.next = AR1;
}
PORT(8c0c2420, 24) { (void)c; first_part_on(); }
static void old_head_unnumbered(void) {
    struct part *head = old_head();
    head->number = 0;
    head->flags = R0 = head->flags & ~(uint32_t)ANIMATED;
}
PORT(8c0c24e0, 24) { (void)c; old_head_unnumbered(); }
static void spine_on(void) {                       /* a head of his own costume, and the neck. Zero is set if it failed */
    static const ref costumes[] = {0x00156EE9, 0x00157021, 0x00157179, 0x00157021};
    spend(ROUTINE);
    AR0 = SELF->local[OLD_HEAD];
    AR1 = SELF->local[ITS_FIRST];
    AR6 = SELF->local[TROPHY];
    part_attach();
    stack_push(AR6);
    AR6 = AR5;
    own_costume();
    if (R0 < 4) AR1 = costumes[R0];
    AR6 = stack_pop();
    parts_from_model();
    if (FLAGS & ZERO) return;
    AR1 = SELF->local[OLD_HEAD];
    spend(ROUTINE);
    list_prepend(AR1, AR0);
    neck_of();
    set_flag(ZERO, !AR0);
}
PORT(8c0c2540, 200000) { (void)c; spine_on(); }
static void trophy_done(void) {
    trophy();
    if (!object_number_parts(AR0)) return;
    object_add_motions(AR0);
    object_draw_solid();
    R0 = OBJECT(AR0)->numbered;
    if (!R0) return;
    AR0 = R0;
    R0 = *VIEW(uint32_t, AR0 + HEAD);
    if (!R0) return;
    AR0 = R0;
    PART(AR0)->flags = R0 = (PART(AR0)->flags & 0xF0FFFFFFu) | 0x0B000000u;
    set_flag(ZERO, 0);
}
PORT(8c0c26e0, 60000) { (void)c; trophy_done(); }
static void trophy_shown(kr_ctx *c) {
    trophy();
    object_show_world(c, AR0);
}
PORT(8c0c27c0, 12000) { trophy_shown(c); }
PORT(8c0c0f00, 300000) {
    spend(ROUTINE);
    first_head_noted();
    head_comes_off();
    empty_part(NEW_HEAD);
    if (!(FLAGS & ZERO)) {
        new_head_there();
        new_head_moves();
        new_head_animated();
        new_head_numbered();
        new_head_on();
        trophy_made();
    }
    if (!(FLAGS & ZERO)) {
        trophy_lit();
        trophy_there();
        trophy_turned();
        old_head_still();
        old_head_there();
        empty_part(ITS_FIRST);
    }
    if (!(FLAGS & ZERO)) {
        first_part_made();
        first_part_on();
        old_head_unnumbered();
        spine_on();
    }
    if (!(FLAGS & ZERO)) {
        trophy_done();
        trophy_shown(c);
        if (LEAVE) return;
        process_start_as_this(0x8C0C16C0u);
        AR6 = SELF->local[TROPHY];
        do_script_held(c, 0x8C31E9BCu);
        if (LEAVE) return;
    }
    ends();
}

/* And it drips: often at first. */
static void neck_drips(kr_ctx *c) {
    spend(ROUTINE);
    if (!places(c)) return;
    R0 = NECK;
    R3 = HEAD;
    drop_between(c);
}
PORT(8c0c18a0, 90000) { neck_drips(c); }
#define DRIPS 0x8C0C16C0u
PORT(8c0c16c0, 200000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    switch (step) {
    case 0:
        process_start_as_this(0x8C10A720u);
        AR6 = AR4;
        AR4 = 10;
        break;
    case 1:
        if ((int32_t)--AR4 >= 0) {
            spend(28);
            step = 0;
        } else {
            AR4 = 10;
        }
        break;
    case 2:
        if ((int32_t)--AR4 >= 0) {
            spend(14);
            step = 1;
        } else {
            AR4 = 12;
        }
        break;
    case 3: break;
    case 4:
        if ((int32_t)--AR4 >= 0) {
            spend(46);
            step = 2;
        } else {
            AR4 = 70;
        }
        break;
    default:
        if ((int32_t)--AR4 < 0) {
            ends();
            return;
        }
        spend(30);
        step = 4;
    }
    if (!step) {
        neck_drips(c);
        if (LEAVE) return;
    }
    neck_drips(c);
    if (!LEAVE) process_sleep(step == 2 || step == 4 ? 2 : 1, DRIPS, step + 1);
}
