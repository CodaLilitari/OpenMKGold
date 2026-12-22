/* What flies off a fighter who is hit: drops and splashes of blood, and flashes.
 *
 * Up is negative, and the ground is at 0.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

enum { BLOOD = 194, FLASH = 114 };                 /* kinds of objects */
#define blood_is_on GLOBAL(int8_t, 0x8C3369A5u)    /* a player can turn it off */
#define GRAVITY     0.0035000001080334187f

/* ---- drops ---------------------------------------------------------------------------------------------- */

/* About the length of (x, y). Such a sum takes the longer side times 0.96 and the shorter times 0.4, but the original
 * never looks which one is longer. */
static float about_length(float x, float y) {
    spend(ROUTINE);
    if (0.0f > x) x = -x;
    if (0.0f > y) y = -y;
    return 0.9603999853134155f * y + 0.3977999985218048f * x;
}

/* A drop falls a little faster and turns the way it falls. */
static void drop_fall(ref drop) {
    struct object *o = OBJECT(drop);
    F3 = o->velocity.y + GRAVITY;
    o->velocity.y = F3;
    F2 = about_length(o->velocity.x, o->velocity.z);
    o->angles.x = angle_wrap_r0(quarter_turn + direction_of(F2, F3));
}

/* On the ground it stops, and becomes a spot. */
#define SPOT 0x000C2790u
static void drop_land(ref drop) {
    object_stand_still(drop);
    OBJECT(drop)->position.y = OBJECT(drop)->angles.x = 0.0f;
}

/* A drop with a process of its own. */
PORT(8c073760, 900) {
    (void)c;
    spend(ROUTINE);
    struct object *o = OBJECT(AR6);
    if (!step_now()) {
        o->angles.y = random_float(full_turn);
        o->angles.x = random_float(0.35f) + 0.15f;
        AR2 = AR7 + offsetof(struct process, velocity) / 4;
        struct vector *v = VECTOR(AR2);
        v->x = v->z = 0.0f;
        v->y = random_float(0.03f) - 0.1f;
        AR1 = scratch_rotation;
        AR0 = AR6 + offsetof(struct object, velocity) / 4;
        rotation_from_angles(AR1, AR6 + offsetof(struct object, angles) / 4);
        rotate(AR0, AR1, AR2);
        AR1 += 7;
    } else if (0.0f > o->position.y) {
        spend(88);
    } else {
        drop_land(AR6);
        AR1 = PART(o->parts)->motion;
        motion_set_script(AR1, SPOT);
        process_end();
        return;
    }
    drop_fall(AR6);
    AR0 = o->parts;
    part_step_particles(AR0);
    process_sleep(1, 0x8C073760u, 1);
}

/* A drop that moves as it is drawn: AR0 is its part and AR1 the motion. It goes when it gets too near to the camera. */
static void drop_draw(void) {
    spend(ROUTINE);
    if (paused_by) return;
    uint32_t ar6 = AR6, r3 = R3;
    AR6 = part_object(AR0);
    struct object *o = OBJECT(AR6);
    if (!(o->depth > 0.8f)) {
        object_free_quietly(AR6);
        AR0 = 0;
    } else {
        drop_fall(AR6);
        F0 = o->position.y;
        if (!(0.0f > o->position.y)) {
            drop_land(AR6);
            motion_set_script(AR1, SPOT);
            MOTION(AR1)->draw = 0;
        }
    }
    R3 = r3;
    AR6 = ar6;
}
PORT(8c073da0, 3000) { (void)c; drop_draw(); }

/* Drops from object AR4 towards the camera. */
PORT(8c073f60, 60000) {
    spend(ROUTINE);
    if (!blood_is_on) return;
    uint32_t kept[7];
    spend(ROUTINE);
    memcpy(kept, VIEW(uint32_t, REF(0x8C2F3134u)), sizeof kept);
    AR5 = 4;
    never_busy();
    AR3 = the_camera;
    for (;;) {
        if (!object_from_script(c, 0x000C278Bu)) break;
        struct object *o = OBJECT(AR6);
        o->kind = BLOOD;
        o->light = the_camera;                     /* which is no light: it is drawn as it is */
        o->flags |= 0x4000;
        object_go_to(AR6, AR4);
        o->position.y = OBJECT(AR4)->position.y - 0.1f;
        o->velocity.y = random_float(0.02f) - 0.1f;
        F4 = OBJECT(AR3)->position.x + random_around(0.4f);
        F5 = OBJECT(AR3)->position.z + random_around(0.4f);
        towards_place();
        float speed = random_float(0.1f) + 0.08f;
        F4 = F4 * speed;
        F5 = speed * F5;
        o->velocity.x = F2 = F4;
        o->velocity.z = F3 = F5;
        o->angles.y = angle_wrap_r0(direction_of(F2, F3) - quarter_turn);
        AR0 = o->parts;
        PART(AR0)->flags &= ~0x600u;
        AR1 = PART(AR0)->motion;
        MOTION(AR1)->draw = R0 = 0x8C073DA0u;
        drop_draw();
        spend(ROUTINE);
        uint32_t ar0 = AR0;
        object_show_world(c, AR6);
        if (LEAVE) return;
        AR0 = ar0;
        if ((int32_t)--AR5 < 0) break;
        spend(216);
    }
    if (LEAVE) return;
    spend(ROUTINE);
    memcpy(&GLOBAL(uint32_t, 0x8C2F3134u), kept, sizeof kept);
}

/* A drop that hangs in the air and rises slowly. */
PORT(8c073a00, 96) {
    (void)c;
    spend(ROUTINE);
    object_sized();
    MOTION(AR1)->size = 0.5f;
    MOTION(AR1)->draw = 0x8C151300u;               /* only its particles move */
    OBJECT(AR6)->velocity.y = F0 = -0.004999999888241291f;
    process_end();
}

/* ---- splashes ------------------------------------------------------------------------------------------- */

struct splash {                                    /* one after the other flies off in about the same direction */
    ref script;
    uint32_t draw;
    float size;
    uint32_t wait;                                 /* frames between two */
    uint32_t count;
    uint32_t particles;
    float box;                                     /* the particles begin in it */
    float height;                                  /* added to that of the fighter */
    float spread;
    struct vector velocity;
};

/* A splash off object AR6, away from the other fighter: a process with the numbers at R0. */
static void splash_begin(void) {
    spend(ROUTINE);
    AR5 = R0;
    process_start(0x8C072DE0u, 47);
    AR7 = AR0;
    AR0 = opponent_of(AR6);
    F2 = OBJECT(AR0)->angles.y;
    AR2 = scratch_rotation;
    F2 = angle_wrap(F2);
    rotation_upright_of(AR2);
    int mirrored = OBJECT(AR0)->flags & MIRRORED;
    AR0 = AR2;
    if (mirrored) vector_negate(AR0);
    AR0 = AR7 + offsetof(struct process, local) / 4;
    AR1 = AR2;
    AR2 = AR5 + offsetof(struct splash, velocity) / 4;
    rotate(AR0, AR1, AR2);
    AR1 += 7;
}
PORT(8c072cc0, 8100) { (void)c; splash_begin(); }

static void splash_with(uint32_t numbers) {
    spend(ROUTINE);
    R0 = HALVED(numbers);
    splash_begin();
}
PORT(8c06b8a0, 8124) { (void)c; splash_with(0x8C30B034u); }
PORT(8c06b920, 8124) { (void)c; splash_with(0x8C30B0F4u); }

/* One piece of it, from the fighter AR4. False if there was no room. */
static int splash_piece(kr_ctx *c, const struct splash *s) {
    F0 = random_float(0.15f) + 0.88f;
    never_busy();
    if (!object_from_script(c, s->script)) return 0;
    struct object *o = OBJECT(AR6);
    const struct vector *velocity = (const struct vector *)SELF->local;
    o->kind = BLOOD;
    object_go_to(AR6, AR4);
    o->position.y = s->height + o->position.y;
    o->velocity.x = velocity->x + random_around(s->spread);
    o->velocity.y = velocity->y + random_around(s->spread);
    o->velocity.z = velocity->z + random_around(s->spread);
    AR0 = o->parts;
    AR1 = PART(AR0)->motion;
    struct motion *m = MOTION(AR1);
    m->flags |= SIZED;
    m->size = s->size;
    m->draw = s->draw;
    if (s->particles) {
        spend(ROUTINE);
        part_add_particles(AR0, s->particles);
        if (AR0) AR1 = scratch_a;
        while (AR0) {
            struct vector *v = VECTOR(AR1);
            v->x = random_around(s->box);
            v->y = random_around(s->box);
            v->z = random_around(s->box);
            particle_throw(AR0, AR1);
            particle_place(AR0, AR1);
            R0 = *VIEW(ref, AR0);
            AR0 = R0;
            if (AR0) spend(151);
        }
    }
    object_show_last(AR6);
    return 1;
}

PORT(8c072de0, 60000) {
    spend(ROUTINE);
    const struct splash *s = VIEW(struct splash, AR5);
    if (step_now()) goto next;
    R4 = s->count;
    for (;;) {
        if (!splash_piece(c, s)) break;
        AR2 = s->wait;
        set_flag(ZERO, !AR2);
        if (AR2) {
            process_sleep(AR2, 0x8C072DE0u, 1);
            return;
        }
    next:
        if ((int32_t)--R4 <= 0) break;
        spend(406);
    }
    if (!LEAVE) process_end();
}

/* ---- flashes --------------------------------------------------------------------------------------------- */

/* A flash on the fighter AR4, two pictures of it upside down to each other. It goes off away from the other fighter.
 * Zero is set if there was no room. */
static void flash_begin(kr_ctx *c) {
    spend(ROUTINE);
    if (!object_from_script(c, 0x000C274Fu)) return;
    AR6 = AR0;
    AR1 = 0x00163B71u;
    part_from_mesh(AR1);
    if (AR0) {
        PART(AR0)->flags |= 0x600;
        if (!part_add_motion(AR0)) {
            object_free(AR0);                      /* a slip of the original: that is a part */
            return;
        }
        MOTION(AR1)->flags |= SIZED;
        MOTION(AR1)->size = 0.7f;
        AR1 = OBJECT(AR6)->parts;
        spend(ROUTINE);
        list_prepend(AR1, AR0);
        PART(AR0)->angles.z = half_turn;
    }
    object_sized();
    MOTION(AR1)->size = 0.7f;
    struct object *o = OBJECT(AR6);
    o->kind = FLASH;
    o->flags |= GLOBAL(uint32_t, 0x8C337B38u) >> 16 & MIRRORED;
    object_go_to(AR6, AR4);
    o->position.y = OBJECT(AR4)->position.y - 0.6f;
    const struct flat *back = &towards[AR4 == fighter_2];
    o->velocity.x = F1 = back->x * -0.05f;
    o->velocity.z = F2 = back->z * -0.05f;
    object_show_last(AR6);
}
PORT(8c073400, 1200) { flash_begin(c); }

static void flash_nudge(float steps) {
    camera_forward(steps);
    struct object *o = OBJECT(AR6);
    o->velocity.x = F0 = o->velocity.x + F0;
    o->velocity.z = F1 = o->velocity.z + F1;
}

/* A large flash that comes towards the camera, and a small one that goes away from it. */
PORT(8c0732c0, 3000) {
    spend(ROUTINE);
    flash_begin(c);
    if (LEAVE || FLAGS & ZERO) return;
    flash_nudge(-0.04f);
    flash_begin(c);
    if (LEAVE || FLAGS & ZERO) return;
    AR0 = OBJECT(AR6)->parts;
    AR1 = PART(AR0)->motion;
    MOTION(AR1)->size = 0.25f;
    AR0 = PART(AR0)->children.last;
    AR1 = PART(AR0)->motion;
    MOTION(AR1)->size = 0.25f;
    flash_nudge(0.04f);
}

/* Bursts of particles from object AR6, by the script AR5. */
static void bursts_from_object(void) {
    spend(ROUTINE);
    R4 = BLOOD;
    process_start(0x8C151E40u, 192);
    if (FLAGS & CARRY) return;
    struct process *p = EDIT(struct process, AR0);
    p->place = OBJECT(AR6)->position;
    p->place.y = OBJECT(AR6)->position.y - 0.4f;
    process_place_still(AR0);
}
PORT(8c0736c0, 8100) { (void)c; bursts_from_object(); }
PORT(8c073680, 8124) { (void)c; spend(ROUTINE); AR5 = 0x000C27DCu; bursts_from_object(); }

/* One of the ways to bleed, by number: a list of routines, which get the fighter in AR4. */
void bleed(kr_ctx *c) {
    spend(ROUTINE);
    if (!blood_is_on) return;
    struct pointers kept = pointers_push();
    AR4 = AR6;
    AR0 = R0 + 0x000C26DCu;
    R0 = *VIEW(uint32_t, AR0);
    port_call(c, R0);
    if (!LEAVE) pointers_pop(kept);
}
PORT(8c06c0e0, 200000) { bleed(c); }
