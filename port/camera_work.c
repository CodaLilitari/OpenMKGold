/* Where the camera goes on its own: how it follows the two of a match, how it flies to a place, the views before a match
 * and in a finishing move, and the curves it runs along in a scene. camera.c has what these are made of.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "camera.h"
#include "effects.h"
#include "scenes.h"

enum { ARROW = 0x000CA01E };                       /* a model that is never shown: an object to look at */

/* ---- a flight ------------------------------------------------------------------------------------------------------- */

/* For process_call: from where it is to the goal of the running process, in its frames. It gathers speed and slows down
 * again as lists of numbers say: how many there are, how much they count for together, and then each. */
#define FLIES 0x8C0A6520u
static void flight_speeds(uint32_t speeds, uint32_t turns) {
    AR0 = AR6 + offsetof(struct object, velocity) / 4;
    AR1 = AR7 + offsetof(struct process, goal_velocity) / 4;
    R0 = *VIEW(uint32_t, AR4++);
    vector_scale();
    AR0 = AR6 + offsetof(struct object, spin) / 4;
    AR1 = AR7 + offsetof(struct process, goal_spin) / 4;
    R0 = *VIEW(uint32_t, AR5++);
    vector_scale();
    process_sleep(1, speeds, turns);
}
void camera_flies(kr_ctx *c) {
    (void)c;
    spend(ROUTINE);
    struct process *self = SELF;
    uint32_t step = step_now();
    switch (step) {
    case 0: {
        int32_t frames = (int32_t)(R0 = self->frames - 1);
        ref faster, slower;
        if (frames > 59) faster = 0x000C736D, slower = 0x000C7382;
        else if (frames > 24) faster = 0x000C7397, slower = 0x000C73A2;
        else if (frames > 9) faster = 0x000C73AD, slower = 0x000C73B3;
        else faster = slower = 0x000C73B9;
        self->starts = self->starts_turning = faster;
        self->stops = self->stops_turning = slower;
        AR0 = scratch_a;
        AR1 = AR7 + offsetof(struct process, goal) / 4;
        AR2 = AR6 + offsetof(struct object, position) / 4;
        vector_subtract(VECTOR(AR0), VECTOR(AR1), VECTOR(AR2));
        AR1 = AR0;
        AR0 = AR7 + offsetof(struct process, goal_velocity) / 4;
        AR2 = self->starts;
        AR3 = self->stops;
        R0 = self->frames - 1;
        speeds_between();
        AR0 = AR7 + offsetof(struct process, goal_angles) / 4;
        angles_wrap();
        AR1 = AR0;
        AR0 = scratch_a;
        AR2 = AR6 + offsetof(struct object, angles) / 4;
        spend(ROUTINE);
        angles_between(VECTOR(AR0), VECTOR(AR1), VECTOR(AR2));
        AR1 = AR0;
        AR0 = AR7 + offsetof(struct process, goal_spin) / 4;
        AR2 = self->starts_turning;
        AR3 = self->stops_turning;
        R0 = self->frames - 1;
        speeds_between();
        R5 = self->frames - 1;
        AR4 = self->starts;
        AR5 = self->starts_turning;
        R4 = *VIEW(uint32_t, AR4);
        R5 = R5 - *VIEW(uint32_t, AR4);
        AR4 += 2;
        AR5 += 2;
        break;
    }
    case 1:
        if ((int32_t)--R4 > 0) {
            spend(80);
            break;
        }
        OBJECT(AR6)->velocity = self->goal_velocity;
        OBJECT(AR6)->spin = self->goal_spin;
        F0 = self->goal_spin.z;
        AR4 = self->stops;
        AR5 = self->stops_turning;
        R4 = *VIEW(uint32_t, AR4);
        AR2 = R5 - R4;
        process_sleep(AR2, FLIES, 2);
        return;
    case 2:
        AR4 += 2;
        AR5 += 2;
        break;
    case 3:
        if ((int32_t)--R4 > 0) {
            spend(78);
            break;
        }
        process_sleep(1, FLIES, 4);
        return;
    default:
        camera_arrive(AR6);
        process_return(c);
        return;
    }
    flight_speeds(FLIES, step < 2 ? 1 : 3);
}
PORT(8c0a6520, 3000) { camera_flies(c); }

/* ---- a match: it keeps both in the picture ------------------------------------------------------------------------------- */

static void follows(kr_ctx *c);
static void slows(kr_ctx *c) {
    spend(ROUTINE);
    struct object *o = OBJECT(AR6);
    F0 = 0.85f;
    F1 = o->velocity.x * F0;
    F2 = o->velocity.z * F0;
    F3 = o->spin.y * 0.6f;
    o->velocity.x = F1;
    o->velocity.z = F2;
    o->spin.y = F3;
    follows(c);
}
PORT(8c0a3920, 6000) { slows(c); }
static void backs_off(kr_ctx *c) {
    spend(ROUTINE);
    camera_drift();
    follows(c);
}
PORT(8c0a3aa0, 6000) { backs_off(c); }
PORT(8c0a3ae0, 6000) { backs_off(c); }
static void too_near(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        camera_drift();
        process_sleep(1, 0x8C0A39C0u, 1);
        return;
    }
    far_from_middle(AR6);
    if (!(48.0f > F4)) {
        OBJECT(AR6)->velocity.x = F0 = 0.0f;
        OBJECT(AR6)->velocity.z = 0.0f;
    }
    follows(c);
}
PORT(8c0a39c0, 6000) { too_near(c); }
/* The object AR0 is R3 off the middle of the picture, and R2 is how far it may be. */
static void one_leaves(kr_ctx *c) {
    spend(ROUTINE);
    F2 = F2 - 0.04f;
    if (F3 > F2) {
        backs_off(c);
        return;
    }
    camera_catch_up();
    follows(c);
}
PORT(8c0a3be0, 6000) { one_leaves(c); }
/* The fighter AR0 does not count at present (bit 40 of his state): only the other one matters. */
static void without_him(kr_ctx *c) {
    spend(ROUTINE);
    R0 = VIEW(struct object, AR0)->state;
    TESTED = R0 & 0x40;
    if (!(R0 & 0x40)) return;
    AR1 = AR0;
    AR0 = AR1 == fighter_1 ? fighter_2 : fighter_1;
    off_centre(AR0);
    F3 = F1;
    F2 = 0.3f;
    if (F0 > F2) one_leaves(c);
    else slows(c);
}
PORT(8c0a3b20, 6000) { without_him(c); }

static void from_anywhere(kr_ctx *c);
/* It has got too far round: it catches up with the two until the angle is steady for ten frames, and then flies there. */
#define COMES_ROUND 0x8C0A41A0u
static void comes_round(kr_ctx *c) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step > 1) {
        from_anywhere(c);
        return;
    }
    if (!step) {
        R5 = 10;
        camera_off_aim();
    } else {
        uint32_t left = R5;
        both_off_centre();
        AR0 = fighter_1;
        if (F0 > F2) camera_catch_up();
        both_off_centre();
        AR0 = fighter_2;
        if (F1 > F2) camera_catch_up();
        R5 = left;
        camera_height();
        camera_off_aim();
        F1 = F3 - F7;
        if (0.0f > F1) F1 = -F1;
        F2 = 0.003f;
        if (F1 > F2) R5 = 10;
        if (!--R5) {
            camera_aim();
            struct process *self = SELF;
            self->goal_angles.y = F0;
            self->goal.x = F4;
            self->goal.z = F5;
            self->goal.y = F4 = -1.5f;
            self->goal_angles.x = self->goal_angles.z = 0.0f;
            self->frames = R0 = 40;
            process_call(c, camera_flies, COMES_ROUND, 2);
            return;
        }
        spend(114);
    }
    F7 = F3;
    process_sleep(1, COMES_ROUND, 1);
}
PORT(8c0a41a0, 6000) { comes_round(c); }

#define FOLLOWS 0x8C0A3740u
static void follows(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        process_sleep(1, FOLLOWS, 1);
        return;
    }
    camera_height();
    AR0 = fighter_1;
    without_him(c);
    if (LEAVE) {
        spend(18);
        return;
    }
    AR0 = fighter_2;
    without_him(c);
    if (LEAVE) return;
    both_off_centre();
    camera_off_aim();
    if (F3 > 0.04f) {
        comes_round(c);
        return;
    }
    far_from_middle(AR6);
    if (48.0f > F4) {
        too_near(c);
        return;
    }
    if (!(55.0f > F4)) {                           /* far enough away to come nearer (guess), if both are well inside */
        F3 = F2 - 0.1f;
        if (F3 > F0 || F3 > F1) {
            backs_off(c);
            return;
        }
    }
    if (F2 > F0) {
        if (F2 > F1) {
            slows(c);
            return;
        }
        if (F0 > F2) {
            backs_off(c);
            return;
        }
        AR0 = fighter_2;
        F3 = F0;
        one_leaves(c);
        return;
    }
    if (F1 > F2) {
        backs_off(c);
        return;
    }
    F3 = F1;
    one_leaves(c);
}
PORT(8c0a3740, 6000) { follows(c); }

static void film_begins(kr_ctx *c) {
    spend(ROUTINE);
    film_over = 0;
    port_go_on(c, 0x8C131600u);
}
PORT(8c0a36a0, 20000) { film_begins(c); }
static void from_anywhere(kr_ctx *c) {
    spend(ROUTINE);
    R0 = game_phase;
    if (R0 == 2) {
        film_begins(c);
        return;
    }
    AR6 = the_camera;
    camera_aim();
    SELF->number[13] = F0;
    follows(c);
}
PORT(8c0a36c0, 20000) { from_anywhere(c); }

/* ---- before a match -------------------------------------------------------------------------------------------------------- */

static void camera_halts(void) {
    spend(ROUTINE);
    OBJECT(AR6)->spin = OBJECT(AR6)->velocity = (struct vector){0, 0, 0};
    R0 = 0;
}
PORT(8c0a5520, 24) { (void)c; camera_halts(); }
static void camera_to(uint32_t place) {            /* three words at that address */
    spend(ROUTINE);
    AR6 = the_camera;
    AR0 = HALVED(place);
    OBJECT(AR6)->position = *VIEW(struct vector, AR0);
    AR0 += 3;
    F0 = OBJECT(AR6)->position.z;
}
PORT(8c0a55c0, 24) { camera_to(c->r[4]); }
static void camera_turned(uint32_t angles) {
    spend(ROUTINE);
    AR6 = the_camera;
    AR0 = HALVED(angles);
    OBJECT(AR6)->angles = *VIEW(struct vector, AR0);
    AR0 += 3;
    F0 = OBJECT(AR6)->angles.z;
}
PORT(8c0a5640, 24) { camera_turned(c->r[4]); }

PORT(8c0a4500, 20000) {                            /* the match begins */
    spend(ROUTINE);
    GLOBAL(uint32_t, 0x8C31D838u) = R0 = 1;
    AR6 = the_camera;
    OBJECT(AR6)->angles.y = F0 = 0.0f;
    from_anywhere(c);
}
static void at_the_front(kr_ctx *c) {
    spend(ROUTINE);
    camera_to(0x8C31CC1Cu);
    from_anywhere(c);
}
PORT(8c0a4620, 20000) { at_the_front(c); }
/* The arena's own view first. Where the camera goes on after it is on top of the arcade's stack. */
static void arena_first(kr_ctx *c) {
    spend(ROUTINE);
    plays_in_pairs();
    if (FLAGS & CARRY) {
        TESTED = stack_pop();
        at_the_front(c);
        return;
    }
    AR2 = stack_pop();
    AR0 = SELF->stack;
    *EDIT(uint32_t, AR0) = AR2;
    SELF->stack = ++AR0;
    port_go_on(c, AR1);
}
PORT(8c0a4560, 60000) { arena_first(c); }
PORT(8c0a4440, 60000) {
    spend(ROUTINE);
    SELF->id = R0 = 18;
    camera_reset();
    eye_height();
    R0 = (uint32_t)the_arena;
    AR1 = R0 + 0x000C7340;
    AR1 = *VIEW(uint32_t, AR1);
    stack_push(0x8C0A4500u);
    arena_first(c);
}

/* Along a curve. */
static void curve_from_afar(kr_ctx *c);
PORT(8c0a4660, 60000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (!step) {
        AR1 = 0x000C7367;
        port_call(c, 0x8C0685E0u);
        if (LEAVE) return;
        object_show_world(c, AR0);
        if (LEAVE) return;
        struct object *o = OBJECT(AR0);
        o->kind = R0 = 91;
        SELF->local[11] = AR0;
        o->angles.x = 0.0f;
        o->angles.z = 0.0f;
        o->position.x = 0.0f;
        o->position.z = 0.0f;
        o->angles.y = 4.712389f;
        o->position.y = F0 = -1.5f;
        AR4 = SELF->local[11];
        AR5 = 0x000C734E;
        look_at = AR4;
        camera_to(0x8C31CC28u);
        camera_turned(0x8C31CC34u);
        process_sleep(16, 0x8C0A4660u, 1);
        return;
    }
    if (step == 1) {
        R4 = 0;
        F7 = 0.085f;
        process_call(c, curve_from_afar, 0x8C0A4660u, 2);
        return;
    }
    object_free(AR0 = SELF->local[11]);
    from_anywhere(c);
}
PORT(8c0a48a0, 60000) {                            /* it draws back */
    spend(ROUTINE);
    uint32_t step = step_now();
    if (!step) {
        AR6 = the_camera;
        camera_to(0x8C31CC9Cu);
        process_sleep(8, 0x8C0A48A0u, 1);
        return;
    }
    if (step > 1) {
        process_return(c);
        return;
    }
    AR6 = the_camera;
    struct process *self = SELF;
    self->goal_angles = (struct vector){0, 0, 0};
    F4 = 0.0f;
    F5 = -7.05f;
    self->goal.x = F4;
    self->goal.z = F5;
    self->goal.y = F0 = -1.5f;
    self->frames = R0 = 100;
    process_call(c, camera_flies, 0x8C0A48A0u, 2);
}
/* It was to look at the first fighter. What comes of it is thrown away. */
static void looks_ahead(void) {
    spend(ROUTINE);
    AR5 = fighter_1;
    AR6 = the_camera;
    struct object *eye = OBJECT(AR6);
    const struct object *he = VIEW(struct object, AR5);
    F2 = he->position.z - eye->position.z;
    F3 = he->position.y - eye->position.y;
    direction_of(F2, F3);
    F2 = he->position.z - eye->position.z;
    F3 = he->position.x - eye->position.x;
    direction_of(F2, F3);
    F4 = 0.0f;
    eye->angles = (struct vector){0, 0, 0};
}
PORT(8c0a4a40, 100) { (void)c; looks_ahead(); }
#define RUSHES_IN 0x8C0A4B60u
PORT(8c0a4b60, 3000) {                             /* faster and faster towards the first fighter, and then slower */
    spend(ROUTINE);
    float d;
    switch (step_now()) {
    case 0:
        camera_to(0x8C31CCA8u);
        looks_ahead();
        F7 = OBJECT(AR6)->velocity.z;
        break;
    case 1:
        if (1.0f > F7) {
            spend(27);
            break;
        }
        OBJECT(AR6)->velocity.z = F7 = 1.0f;
        AR5 = fighter_1;
        process_sleep(1, RUSHES_IN, 2);
        return;
    case 2:
        F0 = VIEW(struct object, AR5)->position.z;
        d = OBJECT(AR6)->position.z - F0;
        F1 = 0.0f > d ? -d : d;
        if (F1 > 18.0f) {
            spend(43);
            process_sleep(1, RUSHES_IN, 2);
            return;
        }
        F6 = 0.052f;
        F7 = 0.08f;
        process_sleep(1, RUSHES_IN, 3);
        return;
    case 3:
        F0 = OBJECT(AR6)->velocity.z;
        OBJECT(AR6)->velocity.z = F1 = F0 - F6;
        if (F1 > F7) {
            spend(33);
            process_sleep(1, RUSHES_IN, 3);
            return;
        }
        OBJECT(AR6)->velocity.z = F7;
        process_sleep(1, RUSHES_IN, 4);
        return;
    default:
        F0 = VIEW(struct object, AR5)->position.z;
        d = OBJECT(AR6)->position.z - F0;
        F1 = 0.0f > d ? -d : d;
        if (F1 > 7.0f) {
            spend(53);
            process_sleep(1, RUSHES_IN, 4);
            return;
        }
        OBJECT(AR6)->velocity.z = F0 = 0.0f;
        process_return(c);
        return;
    }
    OBJECT(AR6)->velocity.z = F7 = F7 + 0.03f;
    process_sleep(1, RUSHES_IN, 1);
}
#define GOES_ROUND 0x8C0A4DC0u
PORT(8c0a4dc0, 3000) {                             /* a quarter of the way round, from the side */
    spend(ROUTINE);
    uint32_t step = step_now();
    switch (step) {
    case 0:
        F7 = QUARTER_TURN;
        camera_circle();
        process_sleep(22, GOES_ROUND, 1);
        return;
    case 1:
        F6 = 0.01f;
        step = 2;
        break;
    case 2:
        F6 = F6 * 1.08f;
        if (F6 > 0.06f) F6 = 0.06f;
        if (F7 > 0.78571397f) spend(44);
        else step = 3;
        break;
    default:
        step = 3;
        F6 = F6 * 0.92f;
        if (0.009f > F6) F6 = 0.009f;
        if (F7 > 0.0f) {
            spend(47);
            break;
        }
        process_return(c);
        return;
    }
    F7 = F7 - F6;
    camera_circle();
    process_sleep(1, GOES_ROUND, step);
}

/* ---- in a finishing move ------------------------------------------------------------------------------------------------------ */

/* One of the views in the list at 0x8C31D6E0, by the number R5: for R7 see view_choose. */
static void view_by_number(void) {
    AR0 = R5 + 0x000C75B8;
    AR0 = *VIEW(ref, AR0);
    view_choose();
}
void view_numbered(void) { spend(ROUTINE); view_by_number(); }
PORT(8c0a58a0, 500) { (void)c; view_numbered(); }
static void view_of(void) {                        /* of the fighter AR4 */
    camera_halts();
    F7 = 1.0f;
    R0 = VIEW(struct object, AR4)->flags;
    TESTED = R0 & MIRRORED;
    if (R0 & MIRRORED) F7 = -1.0f;
    view_by_number();
}
PORT(8c0a5900, 700) {                              /* at once, and for good */
    (void)c;
    spend(ROUTINE);
    view_of();
    camera_arrive(AR6);
    wait_forever();
}
#define SHOWS 0x8C0A59C0u
PORT(8c0a59c0, 20000) {                            /* there and back again */
    spend(ROUTINE);
    struct process *self = SELF;
    switch (step_now()) {
    case 0:
        view_of();
        process_call(c, camera_flies, SHOWS, 1);
        return;
    case 1:
        AR2 = self->local[18];
        process_sleep(AR2, SHOWS, 2);
        return;
    case 2:
        AR6 = the_camera;
        self->goal_angles.x = 0.0f;
        self->goal_angles.z = 0.0f;
        camera_aim();
        self->goal_angles.y = F0;
        self->goal.x = F4;
        self->goal.z = F5;
        self->goal.y = -1.5f;
        self->frames = R0 = 40;
        process_call(c, camera_flies, SHOWS, 3);
        return;
    default:
        from_anywhere(c);
    }
}
PORT(8c0a5580, 100) { (void)c; spend(ROUTINE); camera_halts(); wait_forever(); }

PORT(8c0a6080, 24) {                               /* the direction to the opponent as seen in the picture; nothing asks for it */
    (void)c;
    spend(ROUTINE);
    F4 = towards[0].x;
    F5 = towards[0].z;
    AR0 = fighter_1;
    AR1 = fighter_2;
    F0 = VIEW(struct object, AR0)->position.x;
    F1 = VIEW(struct object, AR1)->position.x;
    R2 = sides_swapped;
    if (R2) {
        F2 = F0;
        F0 = F1;
        F1 = F2;
    }
    if (F0 > F1) {
        F4 = towards[1].x;
        F5 = towards[1].z;
    }
}
static void angle_place(void) {                    /* of the angle R7 */
    spend(ROUTINE);
    F2 = F7 + QUARTER_TURN;
    sine_of(F2);
    F1 = F0;
    cosine_of(F2);
}
PORT(8c0a6140, 100) { (void)c; angle_place(); }
static void round_object(void) {                   /* AR4, R3 away */
    spend(ROUTINE);
    angle_place();
    F0 = F0 * F3;
    F1 = F3 * F1;
    F2 = VIEW(struct object, AR4)->position.x + F0;
    OBJECT(AR6)->position.x = F2;
    F2 = VIEW(struct object, AR4)->position.z;
    F2 = F1 + F2;
    OBJECT(AR6)->position.z = F2;
    OBJECT(AR6)->angles.y = F0 = HALF_TURN - F7;
}
PORT(8c0a61a0, 200) { (void)c; round_object(); }
static void circles(kr_ctx *c) {                   /* once round the object AR4, rising */
    (void)c;
    spend(ROUTINE);
    if (!step_now()) {
        F7 = HALF_TURN;
    } else {
        F0 = -0.01f;
        F1 = OBJECT(AR6)->position.y;
        if (-2.5f > F1) F0 = 0.0f;
        OBJECT(AR6)->velocity.y = F0;
        F7 = F7 - 0.02f;
        if (!(F7 > -HALF_TURN)) {
            wait_forever();
            return;
        }
        spend(62);
    }
    F3 = 7.05f;
    round_object();
    process_sleep(1, 0x8C0A6300u, 1);
}
PORT(8c0a6300, 300) { circles(c); }
PORT(8c0a5ee0, 300) { spend(ROUTINE); circles(c); }

/* ---- along a curve --------------------------------------------------------------------------------------------------------------- */

/* A scene has a list for each of its cameras: how many places there are, as a float, and then x, z and y for each, as seen
 * from an object that looks along the scene. The camera runs along a cubic spline through between them. Three more places
 * come before the first: there the camera starts, or where it is at that moment. */
#define FROM 0x000CB1B0                            /* three words for that */
#define sum_x GLOBAL(float, 0x8C32C6CCu)
#define sum_y GLOBAL(float, 0x8C32C6D0u)
#define sum_z GLOBAL(float, 0x8C32C6D4u)

PORT(8c087dc0, 400) {                               /* the C library's cosine and sine of R2 */
    spend(ROUTINE);
    c->fr[4] = R2;
    port_call(c, 0x8C175418u);
    R0 = c->fr[0];
}
PORT(8c087d80, 400) {
    spend(ROUTINE);
    c->fr[4] = R2;
    port_call(c, 0x8C1757BCu);
    R0 = c->fr[0];
}

/* (R3, R4) turned by the angle R2, or mirrored as well. */
static void turned_by(kr_ctx *c, int turn) {
    spend(ROUTINE);
    uint32_t r1 = R1, r5 = R5, r6 = R6, r7 = R7;
    ref ar0 = AR0, ar1 = AR1;
    float x = F3, z = F4;
    float steps = F2 * GLOBAL(float, 0x8C316420u);
    F2 = (float)((uint32_t)(int32_t)steps & 0xFFFF);
    F2 = GLOBAL(float, 0x8C316424u) * F2;
    uint32_t angle = R2;
    port_call(c, 0x8C087DC0u);
    if (LEAVE) return;
    R2 = angle;
    float cosine = F0;
    port_call(c, 0x8C087D80u);
    if (LEAVE) return;
    float sine = F0;
    F3 = turn ? x * cosine + z * sine : x * cosine - z * sine;
    F4 = z * cosine - x * sine;
    R1 = r1;
    R5 = r5;
    R6 = r6;
    R7 = r7;
    AR0 = ar0;
    AR1 = ar1;
}
PORT(8c132440, 1000) { turned_by(c, (int)c->r[4]); }
void turned_left(kr_ctx *c) { spend(ROUTINE); turned_by(c, 1); }
void turned_right(kr_ctx *c) { spend(ROUTINE); turned_by(c, 0); }
PORT(8c132640, 1000) { turned_left(c); }
PORT(8c132660, 1000) { turned_right(c); }

/* The place (R3, R4) as seen from the object AR0, in the world. */
void place_from(kr_ctx *c) {
    spend(ROUTINE);
    if (!AR0) return;
    uint32_t r2 = R2;
    const struct object *o = VIEW(struct object, AR0);
    F2 = o->angles.y - 4.712389f;
    R0 = o->flags & MIRRORED;
    if (R0) {
        F3 = -F3;
        turned_left(c);
    } else {
        turned_right(c);
    }
    if (LEAVE) return;
    F3 = VIEW(struct object, AR0)->position.x + F3;
    F4 = VIEW(struct object, AR0)->position.z + F4;
    R2 = r2;
}
PORT(8c132320, 1000) { place_from(c); }

/* Place R2 of the list AR1: x and z in R3 and R4, and the height in R6. */
static void curve_place(kr_ctx *c) {
    spend(ROUTINE);
    if ((int32_t)R2 <= 2) {
        F3 = VIEW(struct vector, AR3)->x;
        F4 = VIEW(struct vector, AR3)->z;
        return;
    }
    ref ar1 = AR1;
    AR1 = AR1 + 3 * R2 - 8;
    F3 = *VIEW(float, AR1);
    AR1++;
    F4 = *VIEW(float, AR1);
    place_from(c);
    if (LEAVE) return;
    AR1 = ar1;
}
PORT(8c1321a0, 1000) { curve_place(c); }
static void curve_height(void) {
    spend(ROUTINE);
    F6 = (int32_t)R2 > 2 ? *VIEW(float, AR1 + 3 * R2 - 6) : VIEW(struct vector, AR3)->y;
}
PORT(8c132280, 24) { (void)c; curve_height(); }

/* How much place R5 counts for at the point R7 of the curve, times R6. */
static void curve_share(void) {
    spend(ROUTINE);
    float t = F7 - (float)(int32_t)R5;
    if (0.0f > t) t = -t;
    float square = t * t, cube = square * t;
    F0 = F6 * 0.5f * ((0.25f * cube - 0.75f * square) + 1.0f);
}
PORT(8c1320c0, 24) { (void)c; curve_share(); }
static void place_five(kr_ctx *c) {
    spend(ROUTINE);
    R2 = R5;
    curve_place(c);
    if (LEAVE) return;
    F6 = F3;
}
PORT(8c131fa0, 1000) { place_five(c); }
static void add_x(void) {
    spend(ROUTINE);
    curve_share();
    sum_x = F3 = F0 + sum_x;
}
static void add_z(void) {
    spend(ROUTINE);
    curve_share();
    sum_z = F3 = F0 + sum_z;
}
static void height_five(void) {
    spend(ROUTINE);
    R2 = R5;
    curve_height();
    curve_share();
}
PORT(8c132000, 48) { (void)c; add_x(); }
PORT(8c132040, 48) { (void)c; add_z(); }
PORT(8c132080, 72) { (void)c; height_five(); }

/* The point R1 of the curve: x, the height and z in R6, R0 and R7. */
static void curve_point(kr_ctx *c) {
    spend(ROUTINE);
    uint32_t kept[5] = {R1, R2, R3, R4, R5}, z[4];
    F7 = F1;
    R5 = (uint32_t)((int32_t)F1 - 1);
    for (int i = 0; i < 4; i++) {
        place_five(c);
        if (LEAVE) return;
        z[i] = R4;
        if (i) {
            add_x();
        } else {
            curve_share();
            sum_x = F0;
        }
        if (i < 3) R5++;
    }
    for (int i = 3; i >= 0; i--) {
        R6 = z[i];
        if (i < 3) {
            add_z();
        } else {
            curve_share();
            sum_z = F0;
        }
        if (i) R5--;
    }
    for (int i = 0; i < 4; i++) {
        height_five();
        if (i) F0 = i < 3 ? F0 + sum_y : sum_y + F0;
        if (i < 3) {
            sum_y = F0;
            R5++;
        }
    }
    F6 = sum_x;
    F7 = sum_z;
    R1 = kept[0];
    R2 = kept[1];
    R3 = kept[2];
    R4 = kept[3];
    R5 = kept[4];
}
PORT(8c131d00, 5000) { curve_point(c); }

/* What a curve is run along for is in a routine of its own, in R5. Asked with 0 in R0, it says in AR3 where the words for
 * the place are at which the camera starts; with 1, it turns the camera when it is at a new place. */
static void ask(kr_ctx *c, uint32_t what) {
    R0 = what;
    port_call(c, R5);
}
/* The camera AR6 to the point R6 of the curve AR5. */
static void camera_to_point(kr_ctx *c) {
    F1 = F6;
    uint32_t r6 = R6, r7 = R7;
    AR0 = AR4;
    AR1 = AR5;
    ask(c, 0);
    if (LEAVE) return;
    curve_point(c);
    if (LEAVE) return;
    struct object *o = OBJECT(AR6);
    o->position.y = F0;
    o->position.x = F6;
    o->position.z = F7;
    R7 = r7;
    R6 = r6;
    ask(c, 1);
}
PORT(8c131ac0, 9000) { spend(ROUTINE); camera_to_point(c); }
static void along(void) { spend(ROUTINE); F6 = F7 + F6; }
PORT(8c131c20, 24) { (void)c; along(); }

/* For process_call: from the point R6 to the end, by R7 every frame. */
#define RUNS 0x8C1318E0u
static void camera_runs(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        ask(c, 0);
        if (LEAVE) return;
        *VECTOR(AR3) = OBJECT(AR6)->position;
    } else {
        if (film_over) {
            /* That goes for the last place of a film only (guess): these four lists are the ends of some. */
            ref list = AR5 & 0x3FFFFF;
            if (list == REF(0x8C32C1F4u) || list == REF(0x8C32C2DCu) || list == REF(0x8C32C3C4u) || list == REF(0x8C32C4ACu)) {
                process_end();
                return;
            }
            film_over = 0;
        }
        ask(c, 0);
        if (LEAVE) return;
        along();
        F0 = *VIEW(float, AR5) + 3.0f;
        if (!(F0 > F6)) {
            F6 = F0;
            spend(ROUTINE);
            camera_to_point(c);
            if (!LEAVE) process_return(c);
            return;
        }
        spend(99);
    }
    spend(ROUTINE);
    camera_to_point(c);
    if (!LEAVE) process_sleep(1, RUNS, 1);
}
PORT(8c1318e0, 20000) { camera_runs(c); }
void curve_as_it_is(kr_ctx *c) {                   /* from the first point */
    spend(ROUTINE);
    F6 = 1.0f;
    camera_runs(c);
}
PORT(8c1315e0, 20000) { curve_as_it_is(c); }

static void camera_stops(void) {
    spend(ROUTINE);
    OBJECT(AR6)->spin = OBJECT(AR6)->velocity = (struct vector){0, 0, 0};
    R0 = 0;
}
PORT(8c130d40, 24) { (void)c; camera_stops(); }

/* The camera turns to the object it is to look at: at once, or bit by bit until point 3 of the curve. */
static void looks_there(kr_ctx *c) {
    spend(ROUTINE);
    if (3.0f > F6) {
        uint32_t r6 = R6;
        F6 = (F6 - 1.0f) * 0.5f;
        AR1 = look_at;
        turns_towards(c);
        if (LEAVE) return;
        R6 = r6;
        return;
    }
    AR0 = AR6 + offsetof(struct object, angles) / 4;
    AR1 = look_at + offsetof(struct object, position) / 4;
    AR2 = AR0 - 3;
    angles_towards(c);
}
PORT(8c131480, 1000) { looks_there(c); }
#define LOOKS_FILM  0x8C1312A0u
#define LOOKS_SLOW  0x8C131340u
#define LOOKS_NEVER 0x8C1313E0u
#define LOOKS       0x8C131420u
#define LOOKS_ONCE  0x8C1315C0u
#define LOOKS_SAME  0x8C131BE0u
PORT(8c1312a0, 1000) {                             /* at least a sixth of the way from the start */
    spend(ROUTINE);
    if (!R0) {
        AR3 = FROM;
        return;
    }
    uint32_t r6 = R6;
    F2 = 1.3f;
    if (F6 > F2) F6 = F2;
    looks_there(c);
    if (LEAVE) return;
    R6 = r6;
}
PORT(8c131340, 1000) {
    spend(ROUTINE);
    if (!R0) {
        AR3 = FROM;
        return;
    }
    uint32_t r6 = R6;
    F6 = (F6 - 1.0f) * 0.25f + 1.0f;
    looks_there(c);
    if (LEAVE) return;
    R6 = r6;
}
PORT(8c1313e0, 24) { (void)c; spend(ROUTINE); if (!R0) AR3 = FROM; }
PORT(8c131420, 1000) {
    spend(ROUTINE);
    if (R0) looks_there(c);
    else AR3 = FROM;
}
PORT(8c1315c0, 24) { (void)c; spend(ROUTINE); }
PORT(8c131be0, 24) { (void)c; spend(ROUTINE); if (!R0) AR3 = 0x000CB1AD; }

/* For process_call: the curve AR5, as seen from the object AR4, by R7 every frame. */
static void curve_with(kr_ctx *c, uint32_t routine, uint32_t looks) {
    spend(ROUTINE);
    if (step_now()) {
        process_return(c);
        return;
    }
    AR6 = the_camera;
    camera_stops();
    R5 = looks;
    process_call(c, curve_as_it_is, routine, 1);
}
static void curve_film(kr_ctx *c) { curve_with(c, 0x8C130DA0u, LOOKS_FILM); }
void curve_slow(kr_ctx *c) { curve_with(c, 0x8C130EA0u, LOOKS_SLOW); }
static void curve_from_afar(kr_ctx *c) { curve_with(c, 0x8C1310A0u, LOOKS); }
void curve_looking(kr_ctx *c) { curve_from_afar(c); }
PORT(8c130da0, 20000) { curve_film(c); }
PORT(8c130ea0, 20000) { curve_slow(c); }
PORT(8c130fa0, 20000) { curve_with(c, 0x8C130FA0u, LOOKS_NEVER); }
PORT(8c1310a0, 20000) { curve_looking(c); }
void curve_from_point(kr_ctx *c) {                 /* from the point R6 on */
    spend(ROUTINE);
    if (step_now()) {
        process_return(c);
        return;
    }
    AR6 = the_camera;
    camera_stops();
    R5 = LOOKS;
    process_call(c, camera_runs, 0x8C1311A0u, 1);
}
PORT(8c1311a0, 20000) { curve_from_point(c); }
void curve_at_point(kr_ctx *c) {                   /* and this is at the point R6 at once */
    spend(ROUTINE);
    AR6 = the_camera;
    AR3 = AR6 + offsetof(struct object, position) / 4;
    R5 = LOOKS_ONCE;
    spend(ROUTINE);
    camera_to_point(c);
    if (LEAVE) return;
    looks_there(c);
    if (!LEAVE) process_return(c);
}
PORT(8c131540, 20000) { curve_at_point(c); }

/* Between two matches: one of the arena's curves, past the middle of the two. */
#define FILM 0x8C131600u
static void film(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        AR1 = ARROW;
        port_call(c, 0x8C0685E0u);
        if (LEAVE) return;
        if (!(FLAGS & ZERO)) {
            look_at = AR0;
            struct object *o = OBJECT(look_at);
            o->angles.y = 4.712389f;
            curve_from = look_at;
            o->position.x = 0.0f;
            o->position.z = 0.0f;
            o->position.y = F0 = -1.7f;
            process_start_as_this(0x8C131820u);
            AR5 = (uint32_t)the_arena + 0x000CB06A;
            R0 = *VIEW(uint32_t, AR5);
            random_below(R0);
            AR5 = R0 + 0x000CB078;
            AR5 = *VIEW(ref, AR5);
            R0 = (uint32_t)the_arena;
            if (R0 == 3) AR5 = 0x000CB12B;
            AR4 = curve_from;
            R4 = 0;
            random_float(0.003f);
            F7 = 0.006f;
            F7 = F0 + F7;
            process_call(c, curve_film, FILM, 1);
            return;
        }
    }
    spend(ROUTINE);
    process_end_self();
}
PORT(8c131600, 20000) { film(c); }
PORT(8c131820, 24) {                               /* what it looks at stays in the middle of the two */
    (void)c;
    spend(ROUTINE);
    (void)step_now();
    AR5 = look_at;
    struct object *o = OBJECT(AR5);
    F0 = o->position.x * 0.8f;
    F1 = middle.x * 0.2f + F0;
    o->position.x = F1;
    F0 = o->position.z * 0.8f;
    F1 = middle.z * 0.2f + F0;
    o->position.z = F1;
    process_sleep(1, 0x8C131820u, 1);
}

/* The arrow stands where the fighter AR4 does, and looks the way AR5 does. */
void arrow_there(kr_ctx *c) {
    spend(ROUTINE);
    AR1 = ARROW;
    port_call(c, 0x8C0685E0u);
    if (LEAVE) return;
    if (FLAGS & ZERO) {
        AR0 = AR4;
        spend(42);
    } else {
        object_show_world(c, AR0);
        if (LEAVE) return;
    }
    look_at = curve_from = AR0;
    struct object *o = OBJECT(AR0);
    R0 = VIEW(struct object, AR5)->flags & MIRRORED;
    o->flags = R1 = (o->flags & ~1u) | R0;
    o->angles.y = F0 = VIEW(struct object, AR5)->angles.y;
}
PORT(8c1307c0, 10000) { arrow_there(c); }
