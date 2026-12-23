/* What the fatalities do, piece by piece: how one begins, heads that roll, a hail of knives, bodies that fall apart.
 *
 * A fatality is a script (moves.c). Its commands play the animations, and start the routines below as processes of their
 * own or call them for one of the two. By then both stand still, nothing burns, and the screen shows only the scene.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "effects.h"
#include "scenes.h"

enum { HEAD = 2, NECK = 3 };
enum { A_HEAD = 128, A_KNIFE = 163, UPPER_BODY = 126 };    /* kinds of objects */

static void attach(ref to) {                       /* the part AR0 */
    AR1 = to;
    spend(ROUTINE);
    list_prepend(AR1, AR0);
}
static void same_side(ref object) {                /* the object is mirrored if AR6 is */
    R0 = OBJECT(AR6)->flags & MIRRORED;
    OBJECT(object)->flags |= R0;
}

/* ---- how one begins --------------------------------------------------------------------------------------------- */

static void finish_begins(kr_ctx *c) {
    spend(ROUTINE);
    drop_weapon(c);
    if (LEAVE) return;
    opponent_calls(c, 0x8C13D8E0u);                /* he drops his */
    if (LEAVE) return;
    spend(ROUTINE);
    R0 = game_phase;
    if (R0 != 2) R0 = game_phase = 11;
    places_for_two();
    place_find();
    finish_music(c);
    if (LEAVE) return;
    AR0 = 0x8C139240u;                             /* he stands still */
    for_opponent(c, AR0);
    if (LEAVE) return;
    AR4 = SELF->opponent;
    fighter_ready();
    fighter_stop(AR6);
    burns_no_more();
    AR5 = AR6;
    AR6 = AR4;
    burns_no_more();
    processes_stop(R0 = 128);
    AR6 = AR5;
    bars_away();
}
PORT(8c081ea0, 400000) { finish_begins(c); }
void finish_here(kr_ctx *c) {
    spend(ROUTINE);
    finish_begins(c);
    if (!LEAVE) process_return(c);
}
PORT(8c081d60, 400000) { finish_here(c); }
void finish_in_middle(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        process_return(c);
        return;
    }
    finish_begins(c);
    if (!LEAVE) process_call(c, to_the_middle, 0x8C081DA0u, 1);
}
PORT(8c081da0, 400000) { finish_in_middle(c); }

/* And how one ends for a body: it lies there. */
void stays(void) {
    spend(ROUTINE);
    process_sleep(60, 0x8C086940u, 1);
}
PORT(8c086940, 24) { (void)c; stays(); }
static void lies_in_blood(kr_ctx *c, uint32_t part) {
    motion_with(R0 = part);
    pool_under(c);
}
static void headless_stays(kr_ctx *c) {
    spend(ROUTINE);
    motions_start_over();
    parts_find_places(c);
    if (LEAVE) return;
    lies_in_blood(c, HEAD);
    if (!LEAVE) stays();
}
PORT(8c0823c0, 80000) { headless_stays(c); }
PORT(8c085860, 80000) { headless_stays(c); }
PORT(8c0f3760, 80000) { headless_stays(c); }

/* ---- a head comes off ------------------------------------------------------------------------------------------- */

#define HEAD_ROLLS 0x8C082440u
static void head_is_off(kr_ctx *c) {               /* what else hung from it goes with it */
    spend(ROUTINE);
    AR0 = part_with(AR6, R0 = HEAD);
    R0 = HALVED(0x8C58B384u);
    part_set_mesh(AR0, R0);
    AR5 = AR0;
    while ((R0 = PART(AR5)->children.last)) {
        AR0 = R0;
        part_detach(AR0, AR6);
        attach(AR3);
        spend(29);
    }
    process_start(HEAD_ROLLS, 0);
    process_return(c);
}
PORT(8c0821e0, 60000) { head_is_off(c); }
void head_falls(kr_ctx *c) {                       /* for process_call */
    spend(ROUTINE);
    R0 = 0;
    bleed(c);
    if (LEAVE) return;
    R0 = 8;
    bleed(c);
    if (LEAVE) return;
    AR0 = part_with(AR6, R0 = HEAD);
    AR1 = PART(AR0)->mesh;
    port_call(c, 0x8C0689E0u);                     /* an object from the model AR1 */
    if (LEAVE) return;
    if (!(FLAGS & ZERO)) {
        struct object *head = OBJECT(AR0);
        head->kind = A_HEAD;
        head->light = effect_light;
        F4 = OBJECT(AR6)->flags & MIRRORED ? -1.0f : 1.0f;
        same_side(AR0);
        head->spin.z = F0 = 0.08f;
        AR4 = AR0;
        motions_start_over();
        parts_find_places(c);
        if (LEAVE) return;
        part_and_motion_with(R0 = HEAD);
        head->position = MOTION(AR1)->place;
        AR3 = head->parts;
        PART(AR3)->position = (struct vector){0.0f, 0.0f, 0.0f};
        F0 = 0.0f;
        AR1 = *VIEW(ref, HALVED(0x8C31EB04u) + SELF->character);        /* what is under it */
        parts_from_model();
        if (!(FLAGS & ZERO)) attach(AR3);
    }
    head_is_off(c);
}
PORT(8c081fe0, 200000) { head_falls(c); }
PORT(8c0822c0, 200000) {
    spend(ROUTINE);
    if (!step_now()) {
        process_call(c, head_falls, 0x8C0822C0u, 1);
        return;
    }
    OBJECT(AR6)->angles.y = F0 = -0.5f;
    do_script(c, 0x8C30BDDCu);
}
/* It bounces towards the middle of the two until it lies still. */
PORT(8c082440, 60000) {
    spend(ROUTINE);
    if (!step_now()) {
        AR6 = AR4;
        show_in_world(c);
        if (LEAVE) return;
        F3 = 0.005f;
        F4 = middle.x;
        F5 = middle.z;
        towards_place();
        F4 = F4 * F3;
        F5 = F3 * F5;
        OBJECT(AR6)->velocity = (struct vector){F4, -0.03f, F5};
        F0 = -0.03f;
        R5 = 1;
    } else {
        struct object *head = OBJECT(AR6);
        drop_ahead(c);
        if (LEAVE) return;
        head->spin.z = head->spin.z * 0.99f;
        head->velocity.y = F0 = 0.002f + head->velocity.y;
        if (0.0f > F0) {
            spend(57);
        } else if (F0 = head->position.y + 0.15f, !(F0 > 0.0f)) {
            spend(64);
        } else {
            if (R5) {
                F0 = head->position.x;
                F1 = head->position.z;
                pool_at(c);
                if (LEAVE) return;
                R5 = 0;
            }
            head->angles.y = 0.3f + head->angles.y;
            head->velocity.x = head->velocity.x * 0.7f;
            head->velocity.z = head->velocity.z * 0.7f;
            head->velocity.y = F0 = head->velocity.y * -0.45f;
            if (!(-0.01f > F0)) {
                object_stand_still(AR6);
                object_stop_turning(AR6);
                process_end();
                return;
            }
            spend(117);
        }
    }
    process_sleep(1, HEAD_ROLLS, 1);
}

/* ---- Sub-Zero's and Noob Saibot's ------------------------------------------------------------------------------- */

PORT(8c0828c0, 400000) {
    spend(ROUTINE);
    if (!step_now()) process_call(c, finish_in_middle, 0x8C0828C0u, 1);
    else do_script(c, 0x8C30BDFCu);
}
/* The camera flies to where both can be seen. */
PORT(8c082680, 9000) {
    spend(ROUTINE);
    if (step_now()) {
        stays();
        return;
    }
    AR6 = the_camera;
    AR1 = fighter_1 + offsetof(struct object, position) / 4;
    AR2 = fighter_2 + offsetof(struct object, position) / 4;
    AR0 = scratch_a;
    vector_middle();
    AR2 = AR0;
    AR1 = AR6 + offsetof(struct object, position) / 4;
    AR0 = AR7 + offsetof(struct process, goal) / 4;
    vector_subtract(VECTOR(AR0), VECTOR(AR1), VECTOR(AR2));
    VECTOR(AR0)->y = F0 = 0.0f;
    vector_normalize();
    AR1 = AR0;
    F0 = 4.5f;
    vector_scale();
    VECTOR(AR0)->y = F0 = 0.0f;
    AR1 = AR0;
    AR2 = AR4 + offsetof(struct object, position) / 4;
    vector_add(VECTOR(AR0), VECTOR(AR1), VECTOR(AR2));
    VECTOR(AR0)->y = VECTOR(AR0)->y + -2.5f;
    AR1 = scratch_a;
    AR2 = AR0;
    AR0 = AR7 + offsetof(struct process, goal_angles) / 4;
    angles_towards(c);
    F0 = 0.0f;
    SELF->goal_angles.z = 0.0f;
    SELF->goal.y = SELF->goal.y + 0.5f;
    SELF->frames = R0 = 240;
    process_call(c, camera_flies, 0x8C082680u, 1);
}
PORT(8c082980, 60000) { spend(ROUTINE); do_script(c, 0x8C30BE64u); }
static void stops_there(kr_ctx *c) {
    spend(ROUTINE);
    fighter_stop(AR6);
    do_script(c, 0x8C30BE88u);
}
PORT(8c082ae0, 60000) { stops_there(c); }
PORT(8c0829a0, 60000) {                            /* he slides over the ground, as far as it is to the other */
    spend(ROUTINE);
    uint32_t step = step_now();
    if (!step) {
        R5 = 8;
        process_call(c, play_from_first_until, 0x8C0829A0u, 1);
        return;
    }
    if (step == 1) {
        frame_go_next(c);
        if (LEAVE) return;
        F0 = apart - 0.8f;
        if (!(0.0f > F0)) {
            F0 = 6.6f * F0;
            process_sleep((uint32_t)(int32_t)F0, 0x8C0829A0u, 2);
            return;
        }
    }
    stops_there(c);
}
PORT(8c082b20, 400000) {                           /* the other one bursts */
    spend(ROUTINE);
    if (!step_now()) process_call(c, bursts_to_pieces, 0x8C082B20u, 1);
    else do_script(c, 0x8C30BEB0u);
}
static void trembles_once(kr_ctx *c) { spend(ROUTINE); do_script(c, 0x8C30BED0u); }
PORT(8c082f60, 60000) { trembles_once(c); }
PORT(8c082f80, 24) { (void)c; spend(ROUTINE); }
PORT(8c082e80, 60000) {                            /* twenty times, and once more with the controller */
    spend(ROUTINE);
    if (!step_now()) {
        AR4 = 20;
        R4 = 0;
    } else {
        if ((int32_t)--AR4 < 0) {
            R4 = 1;
            trembles_once(c);
            controller_shakes(c, 2);
            process_end();
            return;
        }
        spend(31);
    }
    trembles_once(c);
    process_sleep(2, 0x8C082E80u, 1);
}
/* The ice that he shoots. With AR5 the other one is frozen for good. */
PORT(8c082fa0, 300000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step > 1) {
        AR6 = SELF->opponent;
        port_call(c, 0x8C133DA0u);                 /* he gets his own colours back */
        if (!LEAVE) process_end();
        return;
    }
    if (!step) {
        AR5 = R4;
        aims();
        missile_begins();
        missile_from(c, 0x8C30BEE8u);
        if (LEAVE) return;
        if (FLAGS & ZERO) {
            process_end();
            return;
        }
        struct object *ice = OBJECT(AR0);
        ref it = AR0;
        AR1 = PART(ice->parts)->motion;
        MOTION(AR1)->script = R0 = HALVED(0x8C32FBD4u);
        AR1 = SELF->toward_x;
        F6 = *VIEW(float, AR1);
        AR1 = SELF->toward_z;
        F7 = *VIEW(float, AR1);
        F6 = F6 * 0.2f;
        F7 = F7 * 0.2f;
        ice->velocity.x = F6;
        ice->velocity.z = F7;
        AR6 = it;
        F0 = apart * 5.0f;
        process_sleep((uint32_t)(int32_t)F0, 0x8C082FA0u, 1);
        return;
    }
    ref ice = AR6;
    AR6 = SELF->opponent;
    port_call(c, 0x8C133C80u);                     /* he turns to ice */
    if (LEAVE) return;
    AR6 = ice;
    AR1 = 0x8C086940u;
    opponent_does(c);
    if (LEAVE) return;
    play_from_list(c, SOUNDS_2, R0 = 14);
    if (LEAVE) return;
    object_free_quietly(AR6);
    set_flag(ZERO, !AR5);
    if (AR5) process_end();
    else process_sleep(1, 0x8C082FA0u, 2);
}

/* The cold gathers in both his hands, more and more of it. */
#define COLD_DRAW 0x8C083680u
static void cold_in_hand(kr_ctx *c) {              /* his part AR5 */
    spend(ROUTINE);
    struct pointers kept = pointers_push();
    motions_start_over();
    parts_find_places(c);
    if (LEAVE) return;
    motion_with(R0 = AR5);
    AR3 = AR1;
    AR4 = AR6;
    if (object_from_script(c, HALVED(0x8C30BEF8u))) {
        struct object *cloud = OBJECT(AR6);
        cloud->spin.z = F7;
        cloud->kind = 90;
        cloud->position = MOTION(AR3)->place;
        struct motion *m = picture(ALONE, 0, F6);
        m->shade = 80;
        m->flags |= SIZED;
        m->target = AR3;
        m->draw = COLD_DRAW;
        show_in_world(c);
        if (LEAVE) return;
        many(25);
        if (!(FLAGS & ZERO)) {
            F7 = GLOBAL(float, 0x8C30BB14u);
            AR1 = scratch_a;
            for (;; spend(140)) {
                struct vector *v = VECTOR(AR1);
                random_around(9.0f);
                F3 = F1 * F0;
                F4 = F2 * F0;
                random_around(6.0f);
                F5 = F2 * F0;
                F3 = F3 + F5;
                F5 = F1 * F0;
                F4 = F5 + F4;
                v->x = F3;
                v->z = F4;
                v->y = random_around(4.5f) - 3.0f;
                particle_place(AR0, AR1);
                v->x = F7 * v->x;
                v->y = F7 * v->y;
                v->z = F0 = F7 * v->z;
                particle_throw(AR0, AR1);
                AR0 = *VIEW(ref, AR0);
                set_flag(ZERO, !AR0);
                if (!AR0) break;
            }
        }
    }
    if (LEAVE) return;
    pointers_pop(kept);
}
PORT(8c083360, 90000) { cold_in_hand(c); }
PORT(8c083680, 7000) {
    (void)c;
    spend(ROUTINE);
    ref ar0 = AR0, ar1 = AR1, ar2 = AR2, ar6 = AR6;
    if (!paused_by) {
        MOTION(AR1)->size = 0.0035f + MOTION(AR1)->size;
        int32_t shade = (int32_t)MOTION(AR1)->shade + 5;
        MOTION(AR1)->shade = R0 = shade > 255 ? 255 : (uint32_t)shade;
    }
    part_shade(AR1);
    if (!paused_by) {
        part_step_particles(AR0);
        AR6 = part_object(AR0);
        OBJECT(AR6)->spin.z = OBJECT(AR6)->spin.z * 1.1f;
        AR0 = scratch_a;
        AR1 = MOTION(AR1)->target + offsetof(struct motion, place) / 4;
        AR2 = AR6 + offsetof(struct object, position) / 4;
        vector_subtract(VECTOR(AR0), VECTOR(AR1), VECTOR(AR2));
        F0 = 0.15f;
        AR1 = AR0;
        vector_scale();
        AR1 = AR0;
        AR2 = AR6 + offsetof(struct object, velocity) / 4;
        vector_subtract(VECTOR(AR0), VECTOR(AR1), VECTOR(AR2));
        F0 = 0.01f;
        AR1 = AR0;
        spend(ROUTINE);
        vector_limit(VECTOR(AR0), VECTOR(AR1), F0);
        AR1 = AR0;
        AR2 = AR6 + offsetof(struct object, velocity) / 4;
        AR0 = AR2;
        vector_add(VECTOR(AR0), VECTOR(AR1), VECTOR(AR2));
    }
    AR6 = ar6;
    AR2 = ar2;
    AR1 = ar1;
    AR0 = ar0;
}
PORT(8c083220, 90000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step == 1) {
        AR5 = 10;
        F7 = 0.012f;
        cold_in_hand(c);
        if (!LEAVE) process_sleep(1, 0x8C083220u, 2);
        return;
    }
    if (!step) {
        AR4 = 45;
        F6 = 0.02f;
    } else {
        F0 = 0.002f;
        F6 = F6 + 0.002f;
        if ((int32_t)--AR4 < 0) {
            process_end();
            return;
        }
        spend(71);
    }
    AR5 = 9;
    F7 = -0.012f;
    cold_in_hand(c);
    if (!LEAVE) process_sleep(1, 0x8C083220u, 1);
}

/* ---- a hail of knives ---------------------------------------------------------------------------------------------- */

/* Reiko throws them, and Mileena does, with her hands and with her mouth. A list has eight words for each: the part it
 * is for, whether it stays in it, where it is to stick, and how it is turned. A number below 0 between them is a wait. */
struct knife { uint32_t part, stays; struct vector point; float y, x, z; };
#define KNIFE_TURN GLOBAL(float, 0x8C30BB10u)

/* The routines are there three times. */
struct hail {
    uint32_t hits;                                 /* 0 until the first one hits, and -1 after the last */
    uint32_t begins, script;                       /* what the other one does: he waits for the first, and goes on */
    uint32_t moves, aims, flies;                   /* the knives */
    uint32_t pushed, jumps, cries, sounds, bleeds; /* and what else goes on while they hit */
    uint32_t thrower, list;
    uint32_t reader, model;                        /* a routine that makes an object, and from what */
    int hands;                                     /* with both in turn, or else with the mouth */
    float spin;
    unsigned back;
};
static const struct hail
    reikos = {0x8C30CF60u, 0x8C0839A0u, 0x8C30BF50u, 0x8C084280u, 0x8C084340u, 0x8C084400u,
              0x8C083B00u, 0x8C083CA0u, 0x8C084080u, 0x8C083FE0u, 0x8C083F20u,
              0x8C084940u, 0x8C30BF9Cu, 0x8C0689E0u, 0x8C57066Cu, 1, 0.7f, 251},
    from_mouth = {0x8C326230u, 0x8C0F3E00u, 0x8C325198u, 0x8C0F46E0u, 0x8C0F47A0u, 0x8C0F4860u,
              0x8C0F3F60u, 0x8C0F4100u, 0x8C0F44E0u, 0x8C0F4440u, 0x8C0F4380u,
              0x8C0F4DA0u, 0x8C3251E4u, 0x8C0685E0u, 0x0015B591u << 2, 0, 0.0f, 219},
    from_hands = {0x8C326234u, 0x8C0F5140u, 0x8C3259D4u, 0x8C0F5A20u, 0x8C0F5AE0u, 0x8C0F5BA0u,
              0x8C0F52A0u, 0x8C0F5440u, 0x8C0F5820u, 0x8C0F5780u, 0x8C0F56C0u,
              0x8C0F60E0u, 0x8C325A20u, 0x8C0685E0u, 0x8C570B2Cu, 1, 1.0f, 251};
#define hits_of(hail) GLOBAL(int32_t, (hail)->hits)

static void hail_begins(kr_ctx *c, const struct hail *of, uint32_t routine) {
    R0 = 0;
    hits_of(of) = 0;
    process_call(c, finish_in_middle, routine, 1);
}
static void hail_stand(kr_ctx *c, const struct hail *of, uint32_t script) {
    AR1 = of->begins;
    opponent_does(c);
    if (LEAVE) return;
    sway();
    do_script(c, script);
}
PORT(8c0838a0, 400000) {
    spend(ROUTINE);
    if (!step_now()) hail_begins(c, &reikos, 0x8C0838A0u);
    else hail_stand(c, &reikos, 0x8C30BF04u);
}
PORT(8c0f5040, 400000) {
    spend(ROUTINE);
    if (!step_now()) hail_begins(c, &from_hands, 0x8C0F5040u);
    else hail_stand(c, &from_hands, 0x8C325988u);
}
PORT(8c0f3cc0, 4000000) {
    spend(ROUTINE);
    if (!step_now()) {
        hail_begins(c, &from_mouth, 0x8C0F3CC0u);
        return;
    }
    place_find();
    R1 = R0;
    AR0 = 0x0015B447;
    model_read_into(c);
    if (!LEAVE) hail_stand(c, &from_mouth, 0x8C325140u);
}
static void waits_for_first(kr_ctx *c, const struct hail *of) {
    spend(ROUTINE);
    if (!step_now()) {
        face_opponent();
        process_start(of->moves, 0);
    } else {
        R0 = (uint32_t)hits_of(of);
        if (R0) {
            do_script(c, of->script);
            return;
        }
        spend(24);
    }
    process_sleep(1, of->begins, 1);
}
PORT(8c0839a0, 60000) { waits_for_first(c, &reikos); }
PORT(8c0f3e00, 60000) { waits_for_first(c, &from_mouth); }
PORT(8c0f5140, 60000) { waits_for_first(c, &from_hands); }
static void hail_over(kr_ctx *c, uint32_t script) {
    spend(ROUTINE);
    lies_in_blood(c, 4);
    if (!LEAVE) do_script(c, script);
}
PORT(8c083a60, 60000) { hail_over(c, 0x8C30BF80u); }
PORT(8c0f3ec0, 60000) { hail_over(c, 0x8C3251C8u); }
PORT(8c0f5200, 60000) { hail_over(c, 0x8C325A04u); }
static void head_stays(kr_ctx *c) {
    spend(ROUTINE);
    lies_in_blood(c, HEAD);
    if (!LEAVE) stays();
}
PORT(8c083ac0, 60000) { head_stays(c); }
PORT(8c0f3f20, 60000) { head_stays(c); }
PORT(8c0f5260, 60000) { head_stays(c); }

static void step_back(void) {
    OBJECT(AR6)->position.x = F6 + OBJECT(AR6)->position.x;
    OBJECT(AR6)->position.z = F0 = F7 + OBJECT(AR6)->position.z;
}
static void pushed_back(const struct hail *of) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step > 1) {
        R0 = (uint32_t)hits_of(of);
        if (hits_of(of) < 0) {
            step_back();
            process_end();
            return;
        }
        spend(31);
    } else if (!step) {
        aims();
        F6 = SELF->number[14] * -0.15f;
        F7 = SELF->number[15] * -0.15f;
        AR5 = 19;
    } else if ((int32_t)--AR5 >= 0) {
        spend(44);
    } else {
        step = 2;
    }
    if (step > 1) {
        process_sleep(1, of->pushed, 2);
        return;
    }
    step_back();
    process_sleep(5, of->pushed, 1);
}
PORT(8c083b00, 1000) { (void)c; pushed_back(&reikos); }
PORT(8c0f3f60, 1000) { (void)c; pushed_back(&from_mouth); }
PORT(8c0f52a0, 1000) { (void)c; pushed_back(&from_hands); }
static void jumps(const struct hail *of) {         /* every hit throws him up at once, and he is down in four frames */
    spend(ROUTINE);
    static const float by[] = {-0.1f, 0.01f, 0.02f, 0.03f, 0.04f};
    uint32_t step = step_now(), next = step + 1;
    float *height = &OBJECT(AR6)->position.y;
    if (step > 8) {
        *height = *height + 0.04f;
        process_end();
        return;
    }
    if (step < 5) {
        if (!step) AR5 = 24;
        *height = *height + by[step];
        if (step == 4 && (int32_t)--AR5 >= 0) {
            spend(95);
            *height = *height + by[0];
            next = 1;
        }
    } else if (step == 5) {
        R0 = (uint32_t)hits_of(of);
        if (hits_of(of) >= 0) spend(19), next = 5;
        else *height = *height + by[0];
    } else {
        *height = *height + by[step - 5];
    }
    process_sleep(1, of->jumps, next);
}
PORT(8c083ca0, 200) { (void)c; jumps(&reikos); }
PORT(8c0f4100, 200) { (void)c; jumps(&from_mouth); }
PORT(8c0f5440, 200) { (void)c; jumps(&from_hands); }
static void drips(kr_ctx *c, const struct hail *of) {
    spend(ROUTINE);
    if (!step_now()) {
        AR5 = 5;
    } else {
        if ((int32_t)--AR5 < 0) {
            process_end();
            return;
        }
        spend(32);
    }
    lies_in_blood(c, HEAD);
    if (!LEAVE) process_sleep(18, of->bleeds, 1);
}
PORT(8c083f20, 60000) { drips(c, &reikos); }
PORT(8c0f4380, 60000) { drips(c, &from_mouth); }
PORT(8c0f56c0, 60000) { drips(c, &from_hands); }
static void hits_sound(kr_ctx *c, const struct hail *of) {
    spend(ROUTINE);
    if (!step_now()) {
        AR5 = 9;
    } else {
        if ((int32_t)--AR5 < 0) {
            process_end();
            return;
        }
        spend(33);
    }
    play_some(c, 0x8C32C0F4u);
    if (!LEAVE) process_sleep(10, of->sounds, 1);
}
PORT(8c083fe0, 100000) { hits_sound(c, &reikos); }
PORT(8c0f4440, 100000) { hits_sound(c, &from_mouth); }
PORT(8c0f5780, 100000) { hits_sound(c, &from_hands); }
static void cries_out(kr_ctx *c, const struct hail *of) {
    spend(ROUTINE);
    static const uint8_t cries[] = {3, 2, 9, 3, 1, 0, 8}, waits[] = {20, 15, 15, 35, 1};
    uint32_t step = step_now();
    if (step > 6) step = 6;
    if (step == 5) {
        R0 = (uint32_t)hits_of(of);
        if (hits_of(of) < 0) {
            process_sleep(5, of->cries, 6);
            return;
        }
        spend(29);
        process_sleep(1, of->cries, 5);
        return;
    }
    if (!step) {
        AR0 = AR6 == fighter_1 ? fighter_1_process : fighter_2_process;
        SELF->character = R0 = VIEW(struct process, AR0)->character;
    }
    R0 = cries[step];
    play_voice(c);
    if (LEAVE) return;
    if (step == 6) process_end();
    else process_sleep(waits[step], of->cries, step + 1);
}
PORT(8c084080, 100000) { cries_out(c, &reikos); }
PORT(8c0f44e0, 100000) { cries_out(c, &from_mouth); }
PORT(8c0f5820, 100000) { cries_out(c, &from_hands); }

/* What the knives do: for each the place it is meant for, and then whether it is there. */
static void knives_move(kr_ctx *c, const struct hail *of) {
    spend(ROUTINE);
    AR0 = world_objects;
    R0 = of->aims;
    list_each(c, AR0, R0);
    if (LEAVE) return;
    parts_find_places(c);
    if (LEAVE) return;
    AR0 = world_objects;
    R0 = of->flies;
    list_each(c, AR0, R0);
    if (!LEAVE) process_sleep(1, of->moves, 1);
}
PORT(8c084280, 200000) { knives_move(c, &reikos); }
PORT(8c0f46e0, 200000) { knives_move(c, &from_mouth); }
PORT(8c0f5a20, 200000) { knives_move(c, &from_hands); }
static void knife_aims(void) {
    spend(ROUTINE);
    R0 = OBJECT(AR0)->kind;
    if (R0 == A_KNIFE) {
        AR2 = OBJECT(AR0)->state;
        const struct knife *knife = VIEW(struct knife, AR2);
        motion_with(R0 = knife->part);
        MOTION(AR1)->flags |= PLACED | 32;
        MOTION(AR1)->point = knife->point;
        R0 = kr_f_bits(knife->point.z);
    }
    FLAGS &= ~(uint32_t)CARRY;
}
PORT(8c084340, 200) { (void)c; knife_aims(); }
PORT(8c0f47a0, 200) { (void)c; knife_aims(); }
PORT(8c0f5ae0, 200) { (void)c; knife_aims(); }
static int reached(void) {
    const struct vector *way = VIEW(struct vector, AR0);
    F1 = 0.2f;
    F0 = way->x < 0.0f ? -way->x : way->x;
    if (F0 > F1) return 0;
    F0 = way->y < 0.0f ? -way->y : way->y;
    if (F0 > F1) return 0;
    F0 = way->z < 0.0f ? -way->z : way->z;
    return !(F0 > F1);
}
static void knife_goes_on(kr_ctx *c, const struct hail *of) {
    spend(ROUTINE);
    R0 = OBJECT(AR0)->kind;
    if (R0 != A_KNIFE) return;
    struct object *it = OBJECT(AR0);
    AR4 = AR0;
    AR3 = it->state;
    motion_with(R0 = VIEW(struct knife, AR3)->part);
    AR1 += offsetof(struct motion, place) / 4;
    AR2 = AR4 + offsetof(struct object, position) / 4;
    AR0 = scratch_a;
    vector_subtract(VECTOR(AR0), VECTOR(AR1), VECTOR(AR2));
    if (!reached()) {
        vector_normalize();
        F0 = 0.15f;
        AR1 = AR0;
        AR0 = AR4 + offsetof(struct object, velocity) / 4;
        vector_scale();
        return;
    }
    R0 = (uint32_t)hits_of(of);
    if (!R0) {
        hits_of(of) = (int32_t)(R0 = 1);
        process_start(of->pushed, 0);
        process_start(of->jumps, 0);
        process_start(of->cries, 0);
        process_start(of->sounds, 0);
        process_start(of->bleeds, 0);
    }
    AR0 = AR4 + offsetof(struct object, position) / 4;
    F0 = 0.3f;
    pool_there(c);
    if (LEAVE) return;
    if (!(FLAGS & ZERO)) {
        camera_forward(F0 = 0.02f);
        OBJECT(AR0)->velocity.x = F0;
        OBJECT(AR0)->velocity.z = F1;
        controller_shakes(c, 0);
    }
    AR0 = scratch_a;
    AR1 = AR4 + offsetof(struct object, velocity) / 4;
    F0 = -0.3f;
    vector_scale();
    AR1 = AR4 + offsetof(struct object, position) / 4;
    drop_from(c);
    if (LEAVE) return;
    const struct knife *knife = VIEW(struct knife, AR3);
    R0 = knife->stays;
    if (!R0) {
        object_free(AR0 = AR4);
        return;
    }
    R0 = knife->part;
    int deep = R0 == HEAD;
    if (deep) {                                    /* the last one */
        ref ar3 = AR3;
        hits_of(of) = -1;
        R0 = 0xFFFFFFFFu;
        play_some(c, 0x8C32C0F4u);
        if (LEAVE) return;
        AR3 = ar3;
        controller_shakes(c, 3);
    } else {
        random_chance(R0 = 200);
        deep = !!(FLAGS & CARRY);
    }
    if (deep) {
        ref ar6 = AR6;
        AR6 = AR4;
        it->position.y = it->position.y + 0.1f;
        R0 = 8;
        bleed(c);
        if (LEAVE) return;
        it->position.y = it->position.y + -0.1f;
        AR6 = ar6;
    }
    AR0 = part_with(AR6, R0 = knife->part);
    AR1 = AR0;
    AR0 = it->parts;
    struct part *p = PART(AR0);
    p->position = knife->point;
    p->angles.x = angle_wrap_r0(F0 = knife->x * KNIFE_TURN);
    p->angles.y = angle_wrap_r0(F0 = KNIFE_TURN * knife->y);
    p->angles.z = angle_wrap_r0(F0 = KNIFE_TURN * knife->z);
    spend(ROUTINE);
    part_detach(AR0, part_object(AR0));
    spend(ROUTINE);
    list_prepend(AR1, AR0);
    object_free(AR0 = AR4);
}
static void knife_flies(kr_ctx *c, const struct hail *of) {        /* for list_each: it goes on to the next one */
    knife_goes_on(c, of);
    if (!LEAVE) FLAGS &= ~(uint32_t)CARRY;
}
PORT(8c084400, 90000) { knife_flies(c, &reikos); }
PORT(8c0f4860, 90000) { knife_flies(c, &from_mouth); }
PORT(8c0f5ba0, 90000) { knife_flies(c, &from_hands); }
static void throws(kr_ctx *c, const struct hail *of) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step == 1) {
        AR5++;
        spend(37);
    } else {
        if (!step) {
            AR4 = AR6;
            AR5 = HALVED(of->list);
        }
        SELF->local[0] = R0 = !step || step == 2;
        if (step > 2) spend(of->back);
    }
    R0 = *VIEW(uint32_t, AR5);
    if (!R0) {
        process_end();
        return;
    }
    if ((int32_t)R0 < 0) {
        process_sleep(-R0, of->thrower, 1);
        return;
    }
    AR1 = HALVED(of->model);
    port_call(c, of->reader);
    if (LEAVE) return;
    if (!(FLAGS & ZERO)) {
        struct object *knife = OBJECT(AR0);
        ref it = AR0;
        knife->kind = A_KNIFE;
        knife->light = effect_light;
        knife->state = AR5;
        AR6 = AR4;
        motions_start_over();
        parts_find_places(c);
        if (LEAVE) return;
        R0 = HEAD;
        if (of->hands) {
            R1 = SELF->local[0];
            R0 = R1 ? 9 : 10;
        }
        motion_with(R0);
        AR6 = it;
        knife->position = MOTION(AR1)->place;
        R0 = OBJECT(AR4)->flags & MIRRORED;
        knife->flags = R0 = knife->flags | R0;
        F0 = quarter_turn + OBJECT(AR4)->angles.y;
        knife->angles.y = angle_wrap_r0(F0);
        if (of->spin != 0.0f) knife->spin.z = F0 = of->spin;
        object_show_last(AR6);
    }
    AR5 += sizeof(struct knife) / 4;
    R0 = SELF->local[0];
    if (R0) process_sleep(1, of->thrower, 3);
    else process_sleep(2, of->thrower, 2);
}
PORT(8c084940, 60000) { throws(c, &reikos); }
PORT(8c0f4da0, 60000) { throws(c, &from_mouth); }
PORT(8c0f60e0, 60000) { throws(c, &from_hands); }

/* ---- Jarek's: he tears the heart out, and others ------------------------------------------------------------------ */

PORT(8c085660, 400000) {
    spend(ROUTINE);
    if (!step_now()) process_call(c, finish_in_middle, 0x8C085660u, 1);
    else do_script(c, 0x8C30CDC0u);
}
void blood_runs(void) { spend(ROUTINE); process_start(0x8C084EC0u, 0); }
PORT(8c084c40, 8200) { (void)c; blood_runs(); }
PORT(8c084ec0, 200000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (!step) {
        R0 = 0;
        bleed(c);
        if (LEAVE) return;
        R0 = 8;
        bleed(c);
        if (!LEAVE) process_sleep(1, 0x8C084EC0u, 1);
        return;
    }
    if (step == 1) {
        AR4 = AR6;
        if (!bursts(HALVED(0x8C30C930u))) {
            process_end();
            return;
        }
        process_place_at(AR0, AR4);
        process_place_still(AR0);
        process_sleep(10, 0x8C084EC0u, 2);
        return;
    }
    R0 = 0;
    bleed(c);
    if (LEAVE) return;
    if (step == 2) process_sleep(10, 0x8C084EC0u, 3);
    else process_end();
}
/* A model of his bones in place of him: AR0, or zero is set. */
static void bones_of(kr_ctx *c) {
    spend(ROUTINE);
    ref ar1 = AR1, ar4 = AR4, ar6 = AR6;
    AR4 = AR6;
    AR1 = HALVED(0x8C58B3A4u);
    object_from_model_numbered(c);
    if (LEAVE) return;
    if (!(FLAGS & ZERO)) {
        struct object *bones = OBJECT(AR0);
        const struct object *he = VIEW(struct object, AR4);
        R0 = he->flags & MIRRORED;
        bones->flags |= R0;
        object_draw_solid();
        object_clear_80();
        height_from_part();
        OBJECT(AR6)->ground = F0 = OBJECT(AR6)->position.y;
        AR6 = AR0;
        bones->light = he->light;
        bones->flags |= 0x180000;
        object_go_to(AR6, AR4);
        bones->angles.y = he->angles.y;
        bones->animation = he->animation;
        bones->frame = (int32_t)(R0 = 0);
        object_show_world(c, AR0);
        if (LEAVE) return;
        set_flag(ZERO, !AR0);
    }
    AR6 = ar6;
    AR4 = ar4;
    AR1 = ar1;
}
PORT(8c084c60, 60000) { bones_of(c); }
PORT(8c084e40, 60000) {
    spend(ROUTINE);
    bones_of(c);
    if (LEAVE || FLAGS & ZERO) return;
    OBJECT(AR6)->flags = R0 = OBJECT(AR6)->flags | HIDDEN;
    AR6 = AR0;
    set_flag(ZERO, !AR6);
}
/* A picture that turns one way or the other, any size. */
static void picture_any(float size, float least, float spin) {
    AR0 = OBJECT(AR6)->parts;
    PART(AR0)->flags |= ALONE;
    AR1 = PART(AR0)->motion;
    MOTION(AR1)->flags |= SIZED | TURNS;
    PART(AR0)->angles.x = random_float(full_turn);
    PART(AR0)->angles.y = random_float(full_turn);
    PART(AR0)->angles.z = random_float(full_turn);
    MOTION(AR1)->size = random_float(size) + least;
    MOTION(AR1)->spin.z = random_around(spin);
    MOTION(AR1)->draw = R0 = 0x8C151300u;          /* its particles go on */
    process_end();
}
PORT(8c0802a0, 1000) {
    (void)c;
    spend(ROUTINE);
    AR0 = AR6;
    object_leave_list(AR0);
    object_show(list_7174, AR0);
    picture_any(0.4f, 0.6f, 0.4f);
}
PORT(8c085060, 1000) { (void)c; spend(ROUTINE); picture_any(0.5f, 0.7f, 0.4f); }
PORT(8c0851c0, 20000) {                            /* for 30 frames */
    (void)c;
    spend(ROUTINE);
    if (!step_now()) {
        picture(ALONE, SIZED, 0.35f);
        F0 = 0.35f;
        R4 = 30;
    } else {
        if ((int32_t)--R4 <= 0) {
            vanish();
            return;
        }
        spend(27);
    }
    object_sized();
    part_step_particles(AR0);
    process_sleep(1, 0x8C0851C0u, 1);
}

/* Things stick in AR6, by a list: the part, a mesh, where it is and how it is turned. */
struct stuck { uint32_t part, mesh; float x, minus_y, z, minus_turn_y, turn_x, turn_z; };
static void things_stick(void) {
    spend(ROUTINE);
    for (;; spend(182)) {
        const struct stuck *it = VIEW(struct stuck, AR3);
        R0 = it->part;
        AR3++;
        if (!R0) break;
        object_find_part(AR6, R0);
        if (FLAGS & ZERO) break;
        AR2 = AR0;
        AR1 = it->mesh;
        AR3++;
        part_from_mesh(AR1);
        if (FLAGS & ZERO) break;
        struct part *p = PART(AR0);
        p->position = (struct vector){it->x, -it->minus_y, it->z};
        AR3 += 4;
        p->angles.y = angle_wrap_r0(F0 = KNIFE_TURN * -it->minus_turn_y);
        AR3++;
        p->angles.x = angle_wrap_r0(F0 = KNIFE_TURN * it->turn_x);
        AR3++;
        p->angles.z = angle_wrap_r0(F0 = KNIFE_TURN * it->turn_z);
        attach(AR2);
    }
    spend(ROUTINE);
    for (int i = 7; i >= 0; i--) (&POINTERS)->ar[i] = stack_pop();
}
static void these_stick(ref list) {
    spend(2 * ROUTINE);
    for (int i = 0; i < 8; i++) stack_push(POINTERS.ar[i]);
    AR3 = list;
    things_stick();
}
PORT(8c085380, 60000) { (void)c; things_stick(); }
PORT(8c0852c0, 60000) { (void)c; these_stick(HALVED(0x8C30C974u)); }
PORT(8c085300, 60000) { (void)c; these_stick(HALVED(0x8C30CBD8u)); }
PORT(8c085340, 60000) { (void)c; these_stick(HALVED(0x8C30CCDCu)); }

PORT(8c085560, 100000) {                            /* an axe in his head */
    spend(ROUTINE);
    play_from_list(c, SOUNDS_2, R0 = 11);
    if (LEAVE) return;
    AR0 = part_with(AR6, R0 = HEAD);
    AR2 = AR0;
    AR1 = HALVED(0x8C570C4Cu);
    parts_from_model();
    if (FLAGS & ZERO) return;
    attach(AR2);
    AR0 = PART(AR0)->children.last;
    PART(AR0)->angles.y = angle_wrap_r0(F0 = -0.025f);
    AR0 = PART(AR0)->siblings.previous;
    PART(AR0)->angles.y = F0 = 0.025f;
}
PORT(8c085720, 60000) {
    spend(ROUTINE);
    AR1 = 0x8C085760u;
    opponent_does(c);
    if (!LEAVE) do_script(c, 0x8C30CDECu);
}
PORT(8c085760, 200000) {
    spend(ROUTINE);
    if (step_now()) {
        do_script(c, 0x8C30CE1Cu);
        return;
    }
    play_from_list(c, SOUNDS_3, R0 = 18);
    if (LEAVE) return;
    controller_shakes(c, 2);
    process_call(c, head_falls, 0x8C085760u, 1);
}

/* His upper half is a model of its own from now on: its legs are not seen, and of him nothing else is. */
static void no_legs(void) {
    part_hides_with(11);
    part_hides_with(12);
}
static void half_falls(kr_ctx *c, uint32_t routine) {      /* it falls, bounces, and lies there */
    spend(ROUTINE);
    if (!step_now()) {
        play_from_list(c, SOUNDS_3, R0 = 18);
        if (LEAVE) return;
        play_from_list(c, SOUNDS_2, R0 = 11);
        if (LEAVE) return;
        controller_shakes(c, 1);
        R0 = 8;
        bleed(c);
        if (LEAVE) return;
        R0 = 4;
        bleed(c);
        if (LEAVE) return;
        R0 = 3;
        bleed(c);
        if (LEAVE) return;
        AR5 = AR0 = opponent_of(AR6);
        double_of(c);
        if (LEAVE) return;
        if (FLAGS & ZERO) {
            process_end();
            return;
        }
        ref half = AR0;
        part_withdraws_with(NECK);
        AR0 = half;
        AR4 = AR6;
        AR6 = AR0;
        OBJECT(AR6)->kind = UPPER_BODY;
        object_show_world(c, AR0);
        if (LEAVE) return;
        no_legs();
        part_hides_with(HEAD);
        part_alone_hides_with(4);
        R2 = 619;
        AR2 = 0x8C0C9F20u;                         /* drops fly between the two halves */
        spend(ROUTINE);
        process_create(AR2);
        OBJECT(AR6)->velocity.y = -0.14f;
        OBJECT(AR6)->fall = F0 = 0.008f;
        OBJECT(AR6)->animation = HALVED(0x8C533EE0u);
        OBJECT(AR6)->frame = (int32_t)(R0 = 0);
    } else {
        struct object *half = OBJECT(AR6);
        half->velocity.y = F0 = half->velocity.y + 0.008f;
        if (0.0f > F0) {
            spend(58);
        } else if (F0 = half->position.y + 0.15f, !(F0 > 0.0f)) {
            spend(65);
        } else {
            half->velocity.y = F0 = half->velocity.y * -0.7f;
            if (!(-0.07f > F0)) {
                fighter_stop(AR6);
                motions_start_over();
                parts_find_places(c);
                if (LEAVE) return;
                lies_in_blood(c, HEAD);
                if (LEAVE) return;
                lies_in_blood(c, 4);
                if (!LEAVE) process_end();
                return;
            }
            spend(84);
            fighter_lands(c);
            if (LEAVE) return;
            controller_shakes(c, 2);
        }
    }
    frame_show(c);
    if (LEAVE) return;
    spend(ROUTINE);
    object_step(1);
    process_sleep(1, routine, 1);
}
PORT(8c0858e0, 200000) { half_falls(c, 0x8C0858E0u); }
PORT(8c0f37e0, 200000) { half_falls(c, 0x8C0F37E0u); }

/* ---- Reptile's: acid for two seconds ------------------------------------------------------------------------------ */

static void acid_pours(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        R4 = AR0 = opponent_of(AR6);
        AR4 = AR6;
        AR5 = 120;
    } else {
        if ((int32_t)--AR5 < 0) {
            process_end();
            return;
        }
        spend(457);
    }
    AR3 = 1;
    AR6 = AR4;
    motions_start_over();
    motion_with(R0 = HEAD);
    if (!(FLAGS & ZERO)) {
        MOTION(AR1)->flags |= PLACED;
        AR2 = AR1;
        MOTION(AR2)->point = (struct vector){0.01f, -0.05f, -0.1f};
        parts_find_places(c);
        if (LEAVE) return;
        for (;; spend(356)) {
            if (!object_from_script(c, HALVED(0x8C30A9B4u))) break;
            struct object *drop = OBJECT(AR6);
            drop->kind = 71;
            drop->flags |= 0x4000;
            spend(ROUTINE);
            drop->position = MOTION(AR2)->place;
            const struct flat *way = &towards[AR4 == fighter_2];
            F1 = way->x;
            F2 = way->z;
            F0 = random_around(0.04f) + 0.16f;
            F1 = F1 * F0;
            F2 = F0 * F2;
            F1 = random_around(0.02f) + F1;
            F2 = random_around(0.02f) + F2;
            drop->velocity.x = F1;
            drop->velocity.z = F2;
            drop->velocity.y = random_float(0.06f) + 0.06f;
            struct motion *m = picture(0, SIZED, 0.0f);
            m->target = R4;
            m->draw = 0x8C071640u;
            m->size = random_float(0.2f) + 0.22f;
            many(1);
            if (!(FLAGS & ZERO)) {
                struct particle *p = EDIT(struct particle, AR0);
                p->velocity.y = random_float(0.01f) + 0.008f;
                F0 = random_float(0.04f) + 0.06f;
                p->velocity.x = F1 = drop->velocity.x * F0;
                p->velocity.z = F1 = F0 * drop->velocity.z;
            }
            show_in_world(c);
            if (LEAVE) return;
            if ((int32_t)--AR3 < 0) break;
        }
        if (LEAVE) return;
    }
    process_sleep(1, 0x8C085C40u, 1);
}
PORT(8c085c40, 60000) { port_keep_fr12_13(c, acid_pours); }

/* ---- Scorpion's: he takes the mask off ----------------------------------------------------------------------------- */

PORT(8c086080, 4000000) {
    spend(ROUTINE);
    if (!step_now()) {
        process_call(c, finish_in_middle, 0x8C086080u, 1);
        return;
    }
    place_find();
    R1 = R0;
    AR0 = HALVED(0x8C56D110u);
    model_read_into(c);
    if (LEAVE) return;
    AR5 = AR6;
    opponent_calls(c, 0x8C139600u);                /* the other one faces him */
    if (!LEAVE) do_script(c, 0x8C30CE5Cu);
}
PORT(8c0861a0, 84000) {                            /* another model in his place */
    spend(ROUTINE);
    AR0 = HALVED(0x8C21FD64u);
    AR1 = HALVED(0x8C21FD68u);
    if (AR6 != fighter_1) AR0 = AR1;
    *EDIT(uint32_t, AR0) = R0 = 0;
    spend(ROUTINE);
    R0 = OBJECT(AR6)->flags |= HIDDEN;
    AR5 = AR6;
    AR1 = HALVED(0x8C56D384u);
    object_from_model_numbered(c);
    if (LEAVE) return;
    if (FLAGS & ZERO) {
        stays();
        return;
    }
    AR6 = AR0;
    struct object *it = OBJECT(AR6);
    it->position.y = -0.9f;
    F0 = OBJECT(AR5)->position.x;
    F1 = OBJECT(AR5)->position.z;
    it->position.x = F0;
    it->position.z = F1;
    it->light = effect_light;
    object_draw_solid();
    face_opponent();
    AR0 = AR6;
    object_clear_80();
    object_show_world(c, AR0);
    if (LEAVE) return;
    it->angles.y = F0 = OBJECT(AR5)->angles.y;
    do_script(c, 0x8C30CE88u);
}
PORT(8c086340, 100000) {
    spend(ROUTINE);
    play_some(c, 0x8C32C0F4u);
    if (LEAVE) return;
    controller_shakes(c, 3);
    finish_timer = R0 = 1000;
    AR0 = 0x8C138E60u;
    for_opponent(c, AR0);
    if (LEAVE) return;
    opponent_to_him();
    AR1 = 0x8C086400u;
    opponent_does(c);
    if (LEAVE) return;
    opponent_to_him();
    do_script(c, 0x8C30CEACu);
}
PORT(8c086400, 60000) {
    spend(ROUTINE);
    OBJECT(AR6)->position.y = F0 = OBJECT(AR6)->position.y + -0.3f;
    do_script(c, 0x8C30CEF4u);
}
PORT(8c086460, 200000) {
    spend(ROUTINE);
    controller_shakes(c, 4);
    struct object *it = OBJECT(AR6);
    F5 = it->position.x;
    F6 = it->position.y;
    F7 = it->position.z;
    uint32_t numbers[7];
    spend(ROUTINE);
    memcpy(numbers, &R1, sizeof numbers);
    object_settle(AR6);
    static const uint8_t wounds[] = {4, 8, 8, 8};
    for (unsigned i = 0; i < sizeof wounds; i++) {
        R0 = wounds[i];
        bleed(c);
        if (LEAVE) return;
    }
    spend(ROUTINE);
    memcpy(&R1, numbers, sizeof numbers);
    it->position = (struct vector){F5, F6, F7};
    do_script(c, 0x8C30CF0Cu);
}
PORT(8c086580, 60000) {                            /* only the upper half is left of him */
    spend(ROUTINE);
    double_of(c);
    if (LEAVE) return;
    if (!(FLAGS & ZERO)) {
        ref half = AR0;
        part_withdraws_with(NECK);
        AR0 = half;
        AR4 = AR6;
        AR6 = AR0;
        F0 = OBJECT(AR6)->angles.y;
        OBJECT(AR6)->kind = UPPER_BODY;
        object_show_world(c, AR0);
        if (LEAVE) return;
        no_legs();
        part_alone_hides_with(4);
        AR5 = GLOBAL(ref, 0x8C326220u);
        R2 = 619;
        AR2 = 0x8C0C9F20u;
        spend(ROUTINE);
        process_create(AR2);
        do_script(c, 0x8C30CF3Cu);
        if (LEAVE) return;
    }
    process_end();
}
PORT(8c0866e0, 100) { (void)c; spend(ROUTINE); process_end(); }

/* ---- Fujin's: a wind towards the other one for four seconds --------------------------------------------------------- */

PORT(8c086700, 60000) {
    spend(ROUTINE);
    if (!step_now()) {
        AR4 = AR6;
        AR5 = 230;
        process_sleep(1, 0x8C086700u, 1);
        return;
    }
    for (AR3 = 2;; spend(148)) {
        if (!object_from_script(c, HALVED(0x8C30CF54u))) break;
        struct object *gust = OBJECT(AR6);
        object_go_to(AR6, AR4);
        F0 = random_float(1.1f) - 0.5f;
        gust->position.y = gust->position.y - F0;
        F3 = 0.4f;
        F3 = random_around(0.08f) + F3;
        const struct flat *way = &towards[AR4 == fighter_2];
        F1 = F3 * way->x;
        gust->velocity.x = F1;
        F2 = F3 * way->z;
        F2 = F0 + F2;
        gust->velocity.z = F2;
        F1 = F1 + F1;
        F2 = F2 + F2;
        gust->position.x = gust->position.x + F1;
        gust->position.z = gust->position.z + F2;
        show_plain(128);
        if ((int32_t)--AR3 < 0) break;
    }
    if (LEAVE) return;
    if ((int32_t)--AR5 < 0) {
        process_end();
        return;
    }
    spend(178);
    process_sleep(1, 0x8C086700u, 1);
}

PORT(8c0869a0, 97000) {                            /* something in the hand of AR6 */
    (void)c;
    spend(ROUTINE);
    AR1 = 0x0015DCC1;
    parts_from_model();
    if (FLAGS & ZERO) return;
    ref thing = AR0;
    PART(AR0)->angles = (struct vector){5.9f, -1.5707964f, 0.3f};
    PART(AR0)->position.x = F0 = -0.082f;
    AR0 = part_with(AR6, R0 = 10);
    AR1 = AR0;
    AR0 = thing;
    part_attach();
}
