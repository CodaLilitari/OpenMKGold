/* He is blown to pieces: his arms, legs and the rest fly off, bounce and disappear, and the head flies into the camera.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "effects.h"

struct flight {                                    /* how a part of him flies off */
    struct vector direction;                       /* as he stands, a tenth of it a frame */
    struct vector spin;
    struct vector angles, position;                /* of the part in the object that it becomes */
};
#define PIECE_DRAW 0x8C0807C0u

/* AR4 is an object with the part AR3 of AR6, whose motion is AR1. */
static void becomes(ref numbers) {
    struct object *piece = OBJECT(AR4);
    const struct flight *f = VIEW(struct flight, numbers);
    struct motion *m = MOTION(AR1);
    struct part *part = PART(AR3);
    m->flags |= SIZED;
    m->size = 1.0f;
    m->draw = PIECE_DRAW;
    piece->position = m->place;
    piece->spin = f->spin;
    part->angles = f->angles;
    part->position = f->position;
    AR0 = scratch_a;
    *VECTOR(AR0) = (struct vector){F4 * f->direction.x, f->direction.y, f->direction.z};
    AR2 = AR0;
    AR1 = GLOBAL(ref, 0x8C315534u);
    rotate(AR0, AR1, AR2);
    AR1 = AR0;
    F0 = 0.1f;
    AR0 = AR4 + offsetof(struct object, velocity) / 4;
    vector_scale();
}
/* 1 and -1 by the way AR6 stands, in F4. What is left in R0 are the flags for the new object. */
static void same_side_as_he(void) {
    F4 = 1.0f;
    R0 = OBJECT(AR6)->flags & MIRRORED;
    if (R0) F4 = -1.0f;
}
/* His part R2 flies off by the numbers at AR2. AR4 is the object then, and R0 as well, and AR1 the part's motion. Zero is
 * set if there was none left. */
static void flies_off(kr_ctx *c) {
    spend(ROUTINE);
    object_create();
    AR4 = AR0;
    if (!(FLAGS & ZERO)) {
        same_side_as_he();
        OBJECT(AR4)->flags = R0 | 0x4000;
        OBJECT(AR4)->light = effect_light;
        part_and_motion_with(R0 = R2);
        AR3 = AR0;
        becomes(AR2);
        AR0 = AR3;
        part_detach(AR0, AR6);
        OBJECT(AR4)->parts = AR0;
        PART(AR0)->siblings.next = AR4;
        object_show_world(c, AR4);
        if (LEAVE) return;
        AR0 = OBJECT(AR4)->parts;
        AR1 = PART(AR0)->motion;
    }
    R0 = AR4;
}
PORT(8c080520, 60000) { flies_off(c); }
/* It falls and bounces. Now and then it is gone when it reaches the ground. */
PORT(8c0807c0, 20000) {
    (void)c;
    spend(ROUTINE);
    if (paused_by) return;
    ref ar6 = AR6;
    AR6 = part_object(AR0);
    struct object *it = OBJECT(AR6);
    it->velocity.y = F0 = GLOBAL(float, 0x8C30BB1Cu) + it->velocity.y;
    if (!(0.0f > F0)) {
        F0 = it->position.y + 0.1f;
        if (F0 > 0.0f) {
            if (!random_chance(650)) {
                object_free_quietly(AR6);
                AR0 = 0;
                AR6 = ar6;
                return;
            }
            it->velocity.y = F0 = it->velocity.y * -0.7f;
        }
    }
    it->spin.x = it->spin.x * 0.99f;
    it->spin.y = it->spin.y * 0.99f;
    it->spin.z = F0 = it->spin.z * 0.99f;
    AR6 = ar6;
}

/* A drop of blood from him, three steps ahead. */
void drop_ahead(kr_ctx *c) {
    spend(ROUTINE);
    port_call(c, 0x8C167280u);                     /* how he is turned */
    AR1 = AR0;
    AR0 = scratch_a;
    AR2 = 0x000C2ECC;
    rotate(AR0, AR1, AR2);
    F1 = 0.8f;
    F2 = 1.2f;
    vector_vary();
    AR1 = AR6 + offsetof(struct object, position) / 4;
    drop_from(c);
    if (LEAVE || FLAGS & ZERO) return;
    AR1 = AR0 + offsetof(struct object, velocity) / 4;
    AR0 = AR1 - 6;
    AR2 = AR0;
    for (int i = 0; i < 3; i++) vector_add(VECTOR(AR0), VECTOR(AR1), VECTOR(AR2));
}
PORT(8c080920, 30000) { drop_ahead(c); }

static void head_flies(kr_ctx *c) {
    spend(ROUTINE);
    R2 = 2;
    AR2 = 0x000C2ECF;
    flies_off(c);
    if (LEAVE || FLAGS & ZERO) return;
    MOTION(AR1)->size = F0 = 1.3f;
}
PORT(8c080a20, 60000) { head_flies(c); }

/* Two small routines for places. */
void place_as(float sign) {
    spend(ROUTINE);
    const struct vector *from = &VIEW(struct part, AR1)->position;
    struct vector *to = &PART(AR0)->position;
    to->x = sign * from->x;
    to->y = sign * from->y;
    to->z = F0 = sign * from->z;
}
PORT(8c080420, 24) { (void)c; place_as(-1.0f); }
PORT(8c080480, 24) { (void)c; place_as(1.0f); }
PORT(8c0804e0, 24) { (void)c; spend(ROUTINE); PART(AR0)->angles = (struct vector){0, 0, 0}; F0 = 0.0f; }

/* The head flies into the camera, bounces off and falls to the ground, bleeding all the way. A stump is left (part -1). */
#define HEAD_COMES 0x8C080AA0u
static int head_comes_off(kr_ctx *c) {
    enum { HEAD = 2 };
    object_create();
    if (FLAGS & ZERO) return 0;
    AR4 = AR0;
    struct object *head = OBJECT(AR4);
    head->kind = 128;
    head->light = effect_light;
    same_side_as_he();
    head->flags |= R0;
    head->spin.z = 0.08f;
    motions_start_over();
    parts_find_places(c);
    if (LEAVE) return 0;
    part_and_motion_with(R0 = HEAD);
    head->position = MOTION(AR1)->place;
    AR2 = AR0;
    AR1 = 0x00162CD9;
    part_from_mesh(AR1);
    if (!(FLAGS & ZERO)) {
        PART(AR0)->number = R0 = 0xFFFFFFFFu;
        AR1 = AR2;
        place_as(1.0f);
        part_add_beside(AR0, AR1);
    }
    AR0 = AR2;
    part_detach(AR0, AR6);
    PART(AR0)->position = (struct vector){0, 0, 0};
    head->parts = AR0;
    PART(AR0)->siblings.next = AR4;
    PART(AR0)->number = 1;
    F3 = OBJECT(AR6)->depth;
    float speed = GLOBAL(float, 0x8C30BB24u);
    F3 = speed * F3;
    AR6 = PART(AR0)->siblings.next;
    AR3 = the_camera;
    F4 = OBJECT(AR3)->position.x;
    F5 = OBJECT(AR3)->position.z;
    towards_place();
    F4 = F4 * F3;
    F5 = F3 * F5;
    head->velocity.x = F4;
    head->velocity.z = F5;
    F0 = OBJECT(AR3)->position.y - head->position.y;
    F0 = speed * F0;
    head->velocity.y = F0 = F0 - GLOBAL(float, 0x8C30BB2Cu);
    show_in_world(c);
    return !LEAVE;
}
PORT(8c080aa0, 90000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (!step) {
        if (!head_comes_off(c)) {
            if (!LEAVE) process_end();
            return;
        }
        R5 = 0;
        process_sleep(1, HEAD_COMES, 1);
        return;
    }
    struct object *head = OBJECT(AR6);
    if (step == 1) {
        head->velocity.y = GLOBAL(float, 0x8C30BB28u) + head->velocity.y;
        head->spin.z = F0 = head->spin.z * 0.98f;
        if (++R5 == 4) {
            R5 = 0;
            drop_ahead(c);
            if (LEAVE) return;
        }
        F0 = head->depth;
        if (F0 > 0.8f) {
            spend(63);
            process_sleep(1, HEAD_COMES, 1);
            return;
        }
        AR3 = the_camera;
        head->position.y = F0 = (head->position.y + OBJECT(AR3)->position.y) * 0.5f;
        ring_there(c);
        if (LEAVE) return;
        head->velocity.y = head->velocity.y * -0.5f;
        F0 = head->velocity.x * head->velocity.x;
        F2 = head->velocity.z * head->velocity.z + F0;
        root_of(F2);
        F0 = -F0;
        camera_forward(F0);
        head->velocity.x = F0;
        head->velocity.z = F1;
    } else {
        head->spin.z = F0 = head->spin.z * 0.99f;
        if (++R5 == 3) {
            R5 = 0;
            drop_ahead(c);
            if (LEAVE) return;
        }
        head->velocity.y = F0 = GLOBAL(float, 0x8C30BB28u) + head->velocity.y;
        if (0.0f > F0) {
            spend(118);
        } else {
            F0 = head->position.y + 0.15f;
            if (F0 > 0.0f) {
                head->spin.x = 0.1f;
                head->velocity.x = head->velocity.x * 0.7f;
                head->velocity.z = head->velocity.z * 0.7f;
                head->velocity.y = F0 = head->velocity.y * -0.7f;
                if (!(-0.04f > F0)) {
                    object_free_quietly(AR6);
                    process_end();
                    return;
                }
            }
            spend(152);
        }
    }
    process_sleep(1, HEAD_COMES, 2);
}

/* ---- his limbs --------------------------------------------------------------------------------------------------- */

/* One with bursts of blood where it was. */
static void limb(kr_ctx *c, uint32_t kind, float size) {
    spend(ROUTINE);
    flies_off(c);
    if (LEAVE || FLAGS & ZERO) return;
    OBJECT(AR4)->kind = kind;
    MOTION(AR1)->size = F0 = size;
    AR0 = AR4 + offsetof(struct object, position) / 4;
    blood_drops_there();
}
PORT(8c081120, 80000) { limb(c, 129, 1.3f); }
PORT(8c081260, 80000) { limb(c, 130, 1.1f); }
PORT(8c0813a0, 80000) { limb(c, 131, 1.1f); }
PORT(8c0815a0, 80000) { limb(c, 136, 1.2f); }
PORT(8c0816e0, 80000) { limb(c, 135, 1.1f); }
PORT(8c081820, 80000) { limb(c, 134, 1.1f); }
/* Two of a kind: the part with the number, and the one before it. */
static void limbs(kr_ctx *c, uint32_t part, ref flight, uint32_t kind, float size) {
    spend(ROUTINE);
    motions_start_over();
    parts_find_places(c);
    if (LEAVE) return;
    R2 = part;
    AR2 = flight;
    limb(c, kind, size);
    if (LEAVE) return;
    R2 = part - 1;
    AR2 = flight - 12;
    limb(c, kind, size);
}
static void hands_fly(kr_ctx *c)     { limbs(c, 10, 0x000C2EE7u, 129, 1.3f); }
static void forearms_fly(kr_ctx *c)  { limbs(c, 8, 0x000C2EFFu, 130, 1.1f); }
static void arms_fly(kr_ctx *c)      { limbs(c, 6, 0x000C2F17u, 131, 1.1f); }
static void feet_fly(kr_ctx *c)      { limbs(c, 16, 0x000C2F3Bu, 136, 1.2f); }
static void shins_fly(kr_ctx *c)     { limbs(c, 14, 0x000C2F53u, 135, 1.1f); }
static void thighs_fly(kr_ctx *c)    { limbs(c, 12, 0x000C2F6Bu, 134, 1.1f); }
PORT(8c081080, 200000) { hands_fly(c); }
PORT(8c0811c0, 200000) { forearms_fly(c); }
PORT(8c081300, 200000) { arms_fly(c); }
PORT(8c081500, 200000) { feet_fly(c); }
PORT(8c081640, 200000) { shins_fly(c); }
PORT(8c081780, 200000) { thighs_fly(c); }
static void chest_flies(kr_ctx *c) {
    spend(ROUTINE);
    motions_start_over();
    parts_find_places(c);
    if (LEAVE) return;
    R2 = 3;
    AR2 = 0x000C2F23;
    flies_off(c);
    if (LEAVE || FLAGS & ZERO) return;
    MOTION(AR1)->size = F0 = 1.1f;
    AR0 = AR4 + offsetof(struct object, position) / 4;
    blood_bursts_there();
}
PORT(8c081440, 80000) { chest_flies(c); }
/* And what the head stood on. */
static void rest_flies(kr_ctx *c) {
    spend(ROUTINE);
    AR0 = AR6;
    object_stop(AR0);
    object_hide(AR0);
    object_find_part(AR6, R0 = 0xFFFFFFFFu);
    if (FLAGS & ZERO) return;
    AR3 = AR0;
    part_add_motion(AR0);
    if (FLAGS & ZERO) return;
    object_create();
    if (FLAGS & ZERO) return;
    AR4 = AR0;
    struct object *piece = OBJECT(AR4);
    piece->kind = 133;
    piece->light = effect_light;
    same_side_as_he();
    piece->flags = R0 | 0x4000;
    struct motion *m = MOTION(AR1);
    m->flags |= SIZED;
    m->size = 1.1f;
    m->draw = PIECE_DRAW;
    piece->position = OBJECT(AR6)->position;
    piece->velocity = (struct vector){0.025f, -0.11f, 0.05f};
    piece->spin.y = 0.2f;
    piece->spin.z = F0 = -0.02f;
    AR0 = AR3;
    part_detach(AR0, AR6);
    piece->parts = AR0;
    PART(AR0)->siblings.next = AR4;
    object_show_world(c, AR4);
}
PORT(8c0818c0, 80000) { rest_flies(c); }

/* All of it, a pair of limbs every frame. */
PORT(8c081ae0, 300000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    switch (step) {
    case 0:
        stiffens();
        large_flash(c);
        if (LEAVE) return;
        port_call_at(c, 0x8C073640u, 0x8C081B7Eu);
        break;
    case 1: process_start(HEAD_COMES, 135); break;
    case 2: hands_fly(c); break;
    case 3:
        screen_flashes();
        feet_fly(c);
        break;
    case 4: forearms_fly(c); break;
    case 5:
        R0 = 8;
        bleed(c);
        if (LEAVE) return;
        shins_fly(c);
        break;
    case 6: arms_fly(c); break;
    case 7: thighs_fly(c); break;
    case 8: chest_flies(c); break;
    default:
        R0 = 8;
        bleed(c);
        if (LEAVE) return;
        rest_flies(c);
        if (LEAVE) return;
        process_end();
        return;
    }
    if (LEAVE) return;
    process_sleep(1, 0x8C081AE0u, step + 1);
}
/* Or at once, after three shocks. For process_call. */
void bursts_to_pieces(kr_ctx *c) {
    spend(ROUTINE);
    uint32_t step = step_now();
    switch (step) {
    case 0: {
        controller_shakes(c, 4);
        struct process *self = SELF;
        AR0 = self->stack;
        *EDIT(ref, AR0) = AR6;
        self->stack = ++AR0;
        AR6 = self->opponent;
        R0 = 0;
        bleed(c);
        if (LEAVE) return;
        large_flash(c);
        if (LEAVE) return;
        screen_flashes();
        splinters_fly(c);
        if (LEAVE) return;
        process_sleep(3, 0x8C082BE0u, 1);
        return;
    }
    case 1:
        splinters_fly(c);
        if (LEAVE) return;
        process_sleep(3, 0x8C082BE0u, 2);
        return;
    case 2:
        splinters_fly(c);
        if (LEAVE) return;
        R0 = 8;
        bleed(c);
        if (LEAVE) return;
        process_sleep(1, 0x8C082BE0u, 3);
        return;
    default:
        break;
    }
    screen_flashes();
    void (*const all[])(kr_ctx *c) = {head_flies, hands_fly, feet_fly, forearms_fly, shins_fly, arms_fly, thighs_fly, chest_flies, rest_flies};
    for (uint32_t i = 0; i < sizeof all / sizeof all[0]; i++) {
        all[i](c);
        if (LEAVE) return;
    }
    AR0 = SELF->stack - 1;
    AR6 = *VIEW(ref, AR0);
    SELF->stack = AR0;
    process_return(c);
}
PORT(8c082be0, 400000) { bursts_to_pieces(c); }
