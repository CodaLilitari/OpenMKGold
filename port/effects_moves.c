/* Effects that belong to one move or character: Reptile's acid, Raiden's lightning, what glows in their hands, blood, and
 * what is thrown into the camera.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "effects.h"

/* ---- acid from Reptile's mouth --------------------------------------------------------------------------------- */

/* His head (part 2) with the mouth closed, open and wide open, in the colours of each costume. Meat's stays as it is, and
 * so does that of Shinnok, who only looks like him. */
static void reptiles_head(ref first, ref second, ref third) {
    spend(ROUTINE);
    ref ar0 = AR0;
    is_meat();
    if (FLAGS & ZERO) {
        test_character(SHINNOK);
        if (!(FLAGS & ZERO)) {
            AR0 = part_with(AR6, R0 = 2);
            if (!(FLAGS & ZERO)) {
                own_costume();
                if (R0 == 0) R0 = first;
                else if (R0 == 2) R0 = third;
                else if (R0 <= 3) R0 = second;
                part_set_mesh(AR0, R0);
            }
        }
    }
    AR0 = ar0;
}
void reptile_hurt(void) { reptiles_head(0x001582E1u, 0x001583F9u, 0x00158511u); }
PORT(8c070dc0, 400) { (void)c; reptile_hurt(); }
PORT(8c070f00, 400) { (void)c; reptiles_head(0x00158351u, 0x00158469u, 0x00158581u); }
PORT(8c071040, 400) { (void)c; reptiles_head(0x00158359u, 0x00158471u, 0x00158589u); }

PORT(8c071180, 8200) {
    (void)c;
    spend(ROUTINE);
    struct pointers kept = pointers_push();
    process_start(0x8C0711C0u, 133);
    pointers_pop(kept);
}
/* One or two drops every other frame, from the mouth of AR4 towards the opponent R4. */
static int acid_drop(kr_ctx *c) {
    if (!object_from_script(c, 0x000C2A6Du)) return 0;
    struct object *drop = OBJECT(AR6);
    drop->kind = 71;
    drop->position = VIEW(struct motion, AR2)->place;
    const struct flat *way = way_from(AR4);
    F1 = way->x;
    F2 = way->z;
    F0 = random_around(0.04f) + 0.16f;
    F1 = F1 * F0;
    F2 = F0 * F2;
    F1 = random_around(0.02f) + F1;
    F2 = random_around(0.02f) + F2;
    drop->velocity.x = F1;
    drop->velocity.z = F2;
    drop->velocity.y = random_float(0.05f) - 0.08f;
    AR0 = drop->parts;
    AR1 = PART(AR0)->motion;
    struct motion *m = MOTION(AR1);
    m->target = R4;
    m->draw = 0x8C071640u;
    m->flags |= SIZED;
    m->size = random_float(0.2f) + 0.22f;
    many(1);
    if (!(FLAGS & ZERO)) {
        struct particle *p = EDIT(struct particle, AR0);
        p->velocity.y = random_float(0.01f) + 0.008f;
        F0 = random_float(0.04f) + 0.06f;
        p->velocity.x = drop->velocity.x * F0;
        p->velocity.z = F1 = F0 * drop->velocity.z;
    }
    show_in_world(c);
    return !LEAVE;
}
static void acid_falls(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        R4 = AR0 = opponent_of(AR6);
        AR4 = AR6;
        not_busy();
        AR5 = 8;
    } else {
        if ((int32_t)--AR5 < 0) {
            process_end();
            return;
        }
        spend(485);
    }
    not_busy();
    AR3 = random_below(2);
    AR6 = AR4;
    motions_start_over();
    if (LEAVE) return;
    motion_with(R0 = 2);
    if (!(FLAGS & ZERO)) {
        MOTION(AR1)->flags |= PLACED;
        AR2 = AR1;
        MOTION(AR2)->point = (struct vector){0.01f, -0.05f, -0.1f};
        parts_find_places(c);
        if (LEAVE) return;
        while (acid_drop(c) && (int32_t)--AR3 >= 0) spend(267);
        if (LEAVE) return;
    }
    process_sleep(2, 0x8C0711C0u, 1);
}
PORT(8c0711c0, 60000) { port_keep_fr12_13(c, acid_falls); }

/* Smoke off the drop AR6. */
static int smoke_off(kr_ctx *c) {
    AR4 = AR6;
    if (!object_from_script(c, 0x000C2A55u)) return 0;
    return 1;
}
static void drop_smokes(kr_ctx *c, int on_ground) {
    uint32_t numbers[7];
    spend(ROUTINE);
    memcpy(numbers, &R1, sizeof numbers);
    if (smoke_off(c)) {
        struct object *puff = OBJECT(AR6);
        if (on_ground) {
            R0 = GLOBAL(uint32_t, 0x8C337B38u) >> 16 & MIRRORED;
            puff->flags |= R0;
            puff->velocity.y = random_float(0.02f) - 0.055f;
        } else {
            puff->velocity.y = -0.03f;
        }
        object_go_to(AR6, AR4);
        show_plain(255);
    }
    if (LEAVE) return;
    spend(ROUTINE);
    memcpy(&R1, numbers, sizeof numbers);
}
#define SPLASHED 0x000C2A73u
/* Is the drop between the head and the hips of the one it is meant for? */
static int drop_hits(ref target) {
    const struct object *drop = VIEW(struct object, AR6);
    ref ar6 = AR6, motion = AR1;
    int hit = 0;
    AR6 = target;
    motion_with(R0 = 2);
    if ((int32_t)AR1 > 0 && !((F0 = MOTION(AR1)->place.y) > drop->position.y)) {
        motion_with(R0 = 15);
        if ((int32_t)AR1 > 0) {
            F0 = MOTION(AR1)->place.y + 0.3f;
            hit = !(drop->position.y > F0);
        }
    }
    AR1 = motion;
    AR6 = ar6;
    return hit;
}
/* It falls, and where it hits him or the ground it stays, and mostly smokes. */
PORT(8c071640, 20000) {
    spend(ROUTINE);
    if (paused_by) return;
    ref ar4 = AR4, ar6 = AR6;
    part_step_particles(AR0);
    AR6 = part_object(AR0);
    struct object *drop = OBJECT(AR6);
    F0 = drop->depth;
    if (!(drop->depth > 1.0f)) motion_set_script(AR1, 0x000C26F5u);
    if (random_chance(750)) {
        AR4 = MOTION(AR1)->target;
        R0 = AR4;
        is_fighter();
        if (FLAGS & ZERO) {
            F0 = OBJECT(AR4)->position.x - drop->position.x;
            if (0.0f > F0) F0 = -F0;
            if (!(F0 > 0.26f)) {
                F0 = OBJECT(AR4)->position.z - drop->position.z;
                if (0.0f > F0) F0 = -F0;
                if (!(F0 > 0.26f) && drop_hits(AR4)) {
                    drop->angles.z = random_float(quarter_turn);
                    drop->velocity.x = drop->velocity.x * 0.2f;
                    drop->velocity.z = drop->velocity.z * 0.2f;
                    drop->velocity.y = drop->velocity.y * 0.1f;
                    MOTION(AR1)->draw = 0;
                    motion_set_script(AR1, SPLASHED);
                    if (random_chance(650)) {
                        ref ar0 = AR0;
                        drop_smokes(c, 0);
                        if (LEAVE) return;
                        AR0 = ar0;
                    }
                    AR6 = ar6;
                    AR4 = ar4;
                    return;
                }
            }
        }
    }
    drop->velocity.y = F1 = drop->velocity.y + 0.004000000189989805f;
    if (!(0.0f > F1)) {
        F0 = drop->position.y + 0.1f;
        if (!(0.0f > F0)) {
            drop->angles.x = 0.7f;
            object_stand_still(AR6);
            drop->position.y = -0.07f;
            MOTION(AR1)->size = MOTION(AR1)->size * 1.4f;
            MOTION(AR1)->draw = 0;
            motion_set_script(AR1, SPLASHED);
            ref ar0 = AR0;
            AR0 = PART(AR0)->particles;
            particles_lie_down();
            F0 = drop->depth;
            if (!(2.0f > drop->depth)) drop_smokes(c, 1);
            if (LEAVE) return;
            AR0 = ar0;
        }
    }
    AR6 = ar6;
    AR4 = ar4;
}

/* ---- an explosion ---------------------------------------------------------------------------------------------- */

/* A light ball that grows between him and the camera, and one that rises through it: for 14 frames it is drawn now before
 * the world, now after it. */
void light_rises(void) {
    spend(ROUTINE);
    ref ar0 = AR0, ar2 = AR2;
    process_start(0x8C071D60u, 132);
    AR2 = ar2;
    AR0 = ar0;
}
PORT(8c071ce0, 8200) { (void)c; light_rises(); }
PORT(8c071d60, 3000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step == 1) {
        AR0 = AR6;
        object_leave_list(AR0);
        AR0 = AR6;
        spend(ROUTINE);
        list_append(world_objects, AR0);
        process_sleep(1, 0x8C071D60u, 2);
        return;
    }
    if (step) {
        AR0 = AR6;
        object_leave_list(AR0);
        if ((int32_t)--AR5 < 0) {
            show_picture();
            process_end();
            return;
        }
        spend(75);
    } else {
        AR3 = the_camera;
        AR4 = AR6;
        F4 = OBJECT(AR3)->position.x;
        F5 = OBJECT(AR3)->position.z;
        towards_place();
        F4 = OBJECT(AR4)->position.x + F4;
        F5 = OBJECT(AR4)->position.z + F5;
        if (!object_from_script_at(c, 0x000C287Cu, 0x8C071E04u)) goto over;
        struct object *it = OBJECT(AR6);
        it->position = (struct vector){F4, -0.3f, F5};
        it->kind = 70;
        AR0 = it->parts;
        AR1 = PART(AR0)->motion;
        struct motion *m = MOTION(AR1);
        m->flags |= SIZED;
        m->size = 0.1f;
        m->shade = 255;
        m->draw = 0x8C072080u;
        show_picture();
        if (!object_from_script_at(c, 0x000C2A3Du, 0x8C071EA2u)) goto over;
        it = OBJECT(AR6);
        it->kind = 70;
        R0 = 192;
        object_plain();
        it->position = (struct vector){F4, 1.5f, F5};
        it->velocity.y = -0.068f;
        sized(1.4f);
        AR5 = 13;
    }
    show_picture();
    process_sleep(1, 0x8C071D60u, 1);
    return;
over:
    if (!LEAVE) process_end();
}
PORT(8c072080, 6100) {
    (void)c;
    spend(ROUTINE);
    part_shade(AR1);
    if (paused_by) return;
    MOTION(AR1)->size = MOTION(AR1)->size + 0.07f;
    R0 = MOTION(AR1)->shade -= 16;
}

/* ---- the whole picture flashes --------------------------------------------------------------------------------- */

/* Something as large as the screen was drawn over everything. The Dreamcast game still sets its colours, but its renderer
 * leaves it out: docs/arcade-effects.md. */
#define screen_colour     GLOBAL(uint32_t, 0x8C309B24u)
#define screen_brightness GLOBAL(uint32_t, 0x8C309B68u)
static void screen_begins(kr_ctx *c) {
    AR1 = 0x000C26D3;
    port_call(c, 0x8C0689E0u);                     /* an object from the model AR1 */
}
static void screen_shows(uint32_t colour) { AR0 = REF(0x8C309B24u); screen_colour = R0 = colour; }
void screen_set(uint32_t brightness) {
    spend(ROUTINE);
    AR0 = REF(0x8C309B68u);
    R0 = brightness << 16;
    R1 = screen_brightness = (screen_brightness & 0xFFFF) | R0;
}
PORT(8c0726c0, 24) { (void)c; screen_set(R0); }

void screen_flashes(void) { spend(ROUTINE); process_start(0x8C072540u, 136); }
PORT(8c072520, 8200) { (void)c; screen_flashes(); }
PORT(8c072540, 20000) {
    spend(ROUTINE);
    if (!step_now()) {
        screen_begins(c);
        if (LEAVE) return;
        if (FLAGS & ZERO) {
            process_end();
            return;
        }
        AR6 = AR0;
        OBJECT(AR6)->flags |= 2;
        OBJECT(AR6)->position.z = F0 = 16.0f;
        object_show_world(c, AR0);
        if (LEAVE) return;
        screen_shows(0xFFFFFF);
        AR4 = 6;
        AR5 = 0x000C2BE2;
    } else {
        if ((int32_t)--AR4 < 0) {
            vanish();
            return;
        }
        spend(48);
    }
    screen_set(*VIEW(uint32_t, AR5++));
    process_sleep(1, 0x8C072540u, 1);
}

/* Raiden's lightning: the light on him comes and goes, and there is a flash in his hand. */
PORT(8c072720, 8200) { (void)c; spend(ROUTINE); process_start(0x8C072740u, 0); }
PORT(8c072740, 100000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    switch (step) {
    case 0:
        AR0 = AR6;
        object_leave_list(AR0);
        screen_begins(c);
        if (LEAVE) return;
        if (!(FLAGS & ZERO)) {
            OBJECT(AR0)->flags |= 2;
            OBJECT(AR0)->position.z = F0 = 16.0f;
            object_show_world(c, AR0);
            if (LEAVE) return;
        }
        show_in_world(c);
        if (LEAVE) return;
        AR4 = 13;
        AR5 = 0x000C2BC2;
        break;
    case 1:
        if ((int32_t)--AR4 >= 0) {
            spend(39);
            break;
        }
        motions_start_over();
        parts_find_places(c);
        if (LEAVE) return;
        motion_with(R0 = 10);
        if (!(FLAGS & ZERO)) {
            AR2 = AR1;
            ref ar6 = AR6;
            if (object_from_script(c, 0x000C2B14u)) {
                OBJECT(AR6)->kind = 154;
                spend(ROUTINE);
                OBJECT(AR6)->position = VIEW(struct motion, AR2)->place;
                sized(1.3f);
                show_in_world(c);
            }
            if (LEAVE) return;
            AR6 = ar6;
            play_from_list(c, SOUNDS_2, R0 = 25);
            if (LEAVE) return;
        }
        AR4 = OBJECT(AR6)->light;
        OBJECT(AR4)->brightness = 0.99f;
        AR0 = OBJECT(AR4)->owner;
        EDIT(struct process, AR0)->number[2] = F0 = -1.0f;
        R4 = 3;
        goto dark;
    case 2:
        screen_shows(0x707070);
        screen_set(*VIEW(uint32_t, AR5));
        OBJECT(AR4)->brightness = F0 = 1.0f;
        process_sleep(2, 0x8C072740u, 3);
        return;
    case 3:
        if ((int32_t)--R4 > 0) {
            spend(91);
            goto dark;
        }
        AR5 = 12;
        goto dark_again;
    case 4:
        OBJECT(AR4)->brightness = F0 = 1.0f;
        process_sleep(3, 0x8C072740u, 5);
        return;
    default:
        if ((int32_t)--AR5 < 0) {
            process_end();
            return;
        }
        spend(142);
    dark_again:
        OBJECT(AR4)->brightness = F0 = 0.0f;
        process_sleep(3, 0x8C072740u, 4);
        return;
    }
    screen_set(*VIEW(uint32_t, AR5++));
    process_sleep(4, 0x8C072740u, 1);
    return;
dark:
    screen_shows(0xFFFFFF);
    screen_set(0xFFFFFF);
    OBJECT(AR4)->brightness = F0 = 0.0f;
    process_sleep(2, 0x8C072740u, 2);
}

/* ---- blood ----------------------------------------------------------------------------------------------------- */

PORT(8c0731a0, 6200) {
    (void)c;
    spend(ROUTINE);
    if (paused_by) return;
    ref ar6 = AR6;
    AR6 = part_object(AR0);
    OBJECT(AR6)->velocity.y = F0 = OBJECT(AR6)->velocity.y + 0.003500000108033418f;
    AR6 = ar6;
    part_step_particles(AR0);
}
PORT(8c073240, 6200) {
    (void)c;
    spend(ROUTINE);
    if (paused_by) return;
    ref ar6 = AR6;
    AR6 = part_object(AR0);
    glow_add_times(128, R0);
    glow_from(AR6);
    AR6 = ar6;
    part_step_particles(AR0);
}

/* A drop that is drawn by drop_draw (hits.c). */
static void drop_goes(void) {
    AR0 = OBJECT(AR6)->parts;
    PART(AR0)->flags &= ~(uint32_t)CLOSE;
    AR1 = PART(AR0)->motion;
    MOTION(AR1)->draw = R0 = DROP_DRAW;
    drop_draw();
}
/* For 16 frames one flies away from the fighter AR4 every frame. */
PORT(8c073a80, 8200) { (void)c; spend(ROUTINE); process_start(0x8C073AA0u, 45); }
PORT(8c073aa0, 18100) {
    spend(ROUTINE);
    if (!step_now()) {
        AR5 = 15;
    } else {
        if ((int32_t)--AR5 < 0) {
            process_end();
            return;
        }
        spend(331);
    }
    F0 = random_float(0.2f) + 0.8f;
    never_busy();
    if (object_from_script_at(c, 0x000C278Bu, 0x8C073B1Eu)) {
        struct object *drop = OBJECT(AR6);
        const struct object *him = VIEW(struct object, AR4);
        drop->kind = BLOOD;
        drop->light = effect_light;
        drop->angles.y = him->angles.y;
        drop->flags |= (him->flags & MIRRORED) | 0x4000;
        object_go_to(AR6, AR4);
        drop->position.y = him->position.y - 0.1f;
        drop->velocity.y = random_around(0.03f) - 0.09f;
        F3 = 0.06f;
        const struct flat *way = way_from(AR4);
        F1 = 0.06f * way->x;
        drop->velocity.x = F1 = random_around(0.01f) + F1;
        F2 = 0.06f * way->z;
        drop->velocity.z = F2 = random_around(0.01f) + F2;
        drop_goes();
        show_in_world(c);
    }
    if (LEAVE) return;
    process_sleep(1, 0x8C073AA0u, 1);
}
/* One from the place at AR1, with the velocity at AR0. AR0 is the drop then, or 0. */
void drop_from(kr_ctx *c) {
    spend(ROUTINE);
    ref ar1 = AR1, ar2 = AR2, ar6 = AR6;
    AR2 = AR0;
    AR0 = 0;
    if (blood_is_on) {
        F0 = random_float(0.2f) + 0.8f;
        never_busy();
        if (object_from_script_at(c, 0x000C278Bu, 0x8C0742D6u)) {
            struct object *drop = OBJECT(AR6);
            drop->kind = BLOOD;
            drop->light = the_camera;
            drop->flags |= 0x4000;
            drop->position = *VIEW(struct vector, AR1);
            drop->velocity = *VIEW(struct vector, AR2);
            F2 = drop->velocity.x;
            F3 = drop->velocity.z;
            F0 = direction_of(F2, F3) - quarter_turn;
            drop->angles.y = angle_wrap_r0(F0);
            drop_goes();
            show_in_world(c);
            if (LEAVE) return;
            AR0 = AR6;
        }
        if (LEAVE) return;
    }
    AR6 = ar6;
    AR2 = ar2;
    AR1 = ar1;
    set_flag(ZERO, !AR0);
}
PORT(8c074240, 12000) { drop_from(c); }

/* Bursts of it at the place AR0. */
static void blood_there(ref script, float most) {
    spend(ROUTINE);
    if (!blood_is_on) return;
    F0 = random_float(0.15f) + most;
    never_busy();
    struct pointers kept = pointers_push();
    AR4 = AR0;
    if (bursts(script)) {
        place_at_ar4();
        process_place_still(AR0);
    }
    pointers_pop(kept);
}
void blood_bursts_there(void) { blood_there(0x000C2827u, 0.83f); }
void blood_drops_there(void)  { blood_there(0x000C283Du, 0.85f); }
PORT(8c0744e0, 8300) { (void)c; blood_bursts_there(); }
PORT(8c074780, 8300) { (void)c; blood_drops_there(); }
/* The particles of one get smaller until they are gone. */
static void own_size(void) {
    spend(ROUTINE);
    AR0 = OBJECT(AR6)->parts;
    AR1 = PART(AR0)->motion;
    F0 = MOTION(AR1)->size;
}
PORT(8c0745e0, 24) { (void)c; own_size(); }
static void dwindles(uint32_t routine, float size, uint32_t frames, float by) {
    spend(ROUTINE);
    if (!step_now()) {
        picture(ALONE, SIZED, size);
        R4 = frames;
    } else {
        if ((int32_t)--R4 <= 0) {
            vanish();
            return;
        }
        spend(59);
    }
    own_size();
    MOTION(AR1)->size = F0 - by;
    R0 = MOTION(AR1)->flags |= SIZED;
    part_step_particles(AR0);
    process_sleep(1, routine, 1);
}
PORT(8c074640, 20000) { (void)c; dwindles(0x8C074640u, 0.35f, 10, 0.03f); }
PORT(8c074880, 20000) { (void)c; dwindles(0x8C074880u, 0.25f, 11, 0.02f); }

/* A pool of it at the place AR0, as large as R0 says: AR0 is that then. Zero is set if there is none. */
void pool_there(kr_ctx *c) {
    spend(ROUTINE);
    if (!blood_is_on) {
        set_flag(ZERO, 1);
        return;
    }
    ref ar1 = AR1, ar6 = AR6;
    AR1 = AR0;
    F2 = F0;
    R0 = 0x000C26F7;
    spend(ROUTINE);
    port_call(c, 0x8C0686E0u);
    if (LEAVE) return;
    if (!(FLAGS & ZERO)) {
        struct object *pool = OBJECT(AR6);
        pool->kind = 164;
        pool->position = *VIEW(struct vector, AR1);
        AR0 = pool->parts;
        AR1 = PART(AR0)->motion;
        MOTION(AR1)->flags |= SIZED;
        MOTION(AR1)->size = F2;
        show_in_world(c);
        if (LEAVE) return;
        AR0 = AR6;
    }
    AR6 = ar6;
    AR1 = ar1;
}
PORT(8c0749c0, 9000) { pool_there(c); }

/* ---- into the camera ------------------------------------------------------------------------------------------- */

/* What turns and flies right into the camera, hits it, and falls to the ground in front of it. For process_call. */
void into_the_camera(kr_ctx *c) {
    spend(ROUTINE);
    struct object *it = OBJECT(AR6);
    uint32_t step = step_now();
    if (!step) {
        it->fall = -it->fall;                      /* how fast it turns */
        AR3 = the_camera;
        float speed = GLOBAL(float, 0x8C309B14u);
        it->velocity.x = speed * (OBJECT(AR3)->position.x - it->position.x);
        it->velocity.z = speed * (OBJECT(AR3)->position.z - it->position.z);
        F0 = speed * (OBJECT(AR3)->position.y - it->position.y);
        it->velocity.y = F0 = F0 - GLOBAL(float, 0x8C309B1Cu);
        AR4 = 30;
        process_sleep(1, 0x8C074B80u, 1);
        return;
    }
    turns_on();
    it->velocity.y = F0 = GLOBAL(float, 0x8C309B18u) + it->velocity.y;
    if (step == 1) {
        if ((int32_t)--AR4 >= 0) {
            spend(44);
            process_sleep(1, 0x8C074B80u, 1);
            return;
        }
        it->velocity.y = -0.5f * F0;
        F0 = it->velocity.x * it->velocity.x;
        F2 = it->velocity.z * it->velocity.z + F0;
        root_of(F2);
        F0 = -F0;
        camera_forward(F0);
        it->velocity.x = F0;
        it->velocity.z = F1;
        AR4 = 29;
    } else {
        if (!(0.0f > F0)) {
            F0 = it->position.y + 0.1f;
            if (F0 > 0.0f) it->velocity.y = F0 = it->velocity.y * -0.7f;
        }
        if ((int32_t)--AR4 < 0) {
            object_stand_still(AR6);
            it->position.y = F0 = -0.1f;
            process_return(c);
            return;
        }
        spend(72);
    }
    process_sleep(1, 0x8C074B80u, 2);
}
PORT(8c074b80, 9000) { into_the_camera(c); }

/* ---- rings on the ground --------------------------------------------------------------------------------------- */

/* Two of them, one after the other, and bursts, where the hand (part 10) of AR6 is. */
PORT(8c074e40, 8200) { (void)c; spend(ROUTINE); process_start(0x8C074E60u, 138); }
PORT(8c074e60, 100000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step > 1) {
        not_busy();
        process_start(0x8C075020u, 138);
        process_end();
        return;
    }
    if (!step) {
        motions_start_over();
        parts_find_places(c);
        if (LEAVE) return;
        motion_with(R0 = 10);
        if (FLAGS & ZERO) {
            process_end();
            return;
        }
        F7 = MOTION(AR1)->place.x;
        F6 = MOTION(AR1)->place.z;
        struct process *self = SELF;
        self->place = (struct vector){F7, -0.1f, F6};
        AR0 = AR7;
        process_place_still(AR0);
        R4 = 153;
        AR1 = 0x000C2B02;
        burst_begin(c, AR1);
        if (LEAVE) return;
    }
    process_start(0x8C075020u, 138);
    process_sleep(12, 0x8C074E60u, step + 1);
}
PORT(8c075020, 84000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (!step) {
        AR1 = 0x001629F9;
        object_from_model_numbered(c);
        if (LEAVE) return;
        if (FLAGS & ZERO) {
            process_end();
            return;
        }
        OBJECT(AR6)->kind = 151;
        OBJECT(AR6)->position = (struct vector){F7, -0.05f, F6};
        sized(0.01f);
        AR4 = AR1;
        show_in_world(c);
        if (LEAVE) return;
        AR5 = 15;
        step = 1;
    } else {
        MOTION(AR4)->size = F0 = MOTION(AR4)->size + 0.05f;
        if (step == 1) {
            if ((int32_t)--AR5 >= 0) spend(35);
            else AR5 = 7, step = 2;
        } else {
            step = 2;
            OBJECT(AR6)->position.y = F0 = OBJECT(AR6)->position.y + 0.03f;     /* into the ground */
            if ((int32_t)--AR5 < 0) {
                object_free_quietly(AR6);
                process_end();
                return;
            }
            spend(56);
        }
    }
    process_sleep(1, 0x8C075020u, step);
}

/* ---- light in the hands ---------------------------------------------------------------------------------------- */

/* A picture that fades where that part of AR6 is: AR0 is it then, and AR1 its motion. */
static void light_at(kr_ctx *c, uint32_t part) {
    spend(ROUTINE);
    ref ar6 = AR6;
    if (part == 10) {
        motions_start_over();
        parts_find_places(c);
        if (LEAVE) return;
    }
    spend(ROUTINE);
    motion_with(R0 = part);
    if (!(FLAGS & ZERO)) {
        AR2 = AR1;
        if (object_from_script(c, 0x000C2A8Du)) {
            OBJECT(AR6)->kind = 152;
            OBJECT(AR6)->position = VIEW(struct motion, AR2)->place;
            glow(0x100020);
            struct motion *m = picture(0, SIZED, 0.65f);
            m->shade = 255;
            m->draw = 0x8C0758C0u;
            show_picture();
        }
        if (LEAVE) return;
    }
    AR6 = ar6;
}
PORT(8c0756e0, 60000) { light_at(c, 10); }
PORT(8c0756a0, 60000) { light_at(c, 9); }
static void lights_at_both(kr_ctx *c) {
    light_at(c, 10);
    if (!LEAVE) light_at(c, 9);
}
PORT(8c0758c0, 6100) {
    (void)c;
    spend(ROUTINE);
    part_shade(AR1);
    if (!paused_by) R0 = MOTION(AR1)->shade -= 22;
}

/* For 35 frames. */
PORT(8c075240, 8200) { (void)c; spend(ROUTINE); process_start(0x8C075260u, 139); }
PORT(8c075260, 60000) {
    spend(ROUTINE);
    if (!step_now()) {
        AR5 = 34;
    } else {
        if ((int32_t)--AR5 < 0) {
            process_end();
            return;
        }
        spend(47);
    }
    F0 = random_float(0.2f) + 0.85f;
    never_busy();
    light_at(c, 10);
    if (LEAVE) return;
    process_sleep(1, 0x8C075260u, 1);
}
/* In both hands, faster and faster. */
PORT(8c075340, 120000) {
    spend(ROUTINE);
    static const struct { int32_t times; uint32_t wait, back; } stages[] = {{0, 3, 35}, {6, 2, 30}, {40, 1, 30}};
    uint32_t step = step_now();
    if (step > 3) step = 3;
    if (!step) {
        AR5 = 5;
        step = 1;
    } else if ((int32_t)--AR5 >= 0) {
        spend(stages[step - 1].back);
    } else {
        if (step == 3) {
            process_end();
            return;
        }
        AR5 = (uint32_t)stages[step].times;
        step++;
    }
    lights_at_both(c);
    if (LEAVE) return;
    process_sleep(stages[step - 1].wait, 0x8C075340u, step);
}
/* Four times one with a hundred sparks. */
PORT(8c0754a0, 120000) {
    spend(ROUTINE);
    if (!step_now()) {
        AR5 = 3;
    } else {
        if ((int32_t)--AR5 < 0) {
            process_end();
            return;
        }
        spend(108);
    }
    light_at(c, 10);
    if (LEAVE) return;
    R0 = AR0;
    if (AR0) {
        MOTION(AR1)->size = 0.3f;
        MOTION(AR1)->draw = 0x8C075620u;
        motion_set_script(AR1, 0x000C2A8Au);
        AR0 = OBJECT(AR0)->parts;
        PART(AR0)->flags |= ALONE;
        many(100);
        if (!(FLAGS & ZERO)) {
            AR1 = 0x000C2815;
            particles_burst(AR0, AR1);
        }
    }
    process_sleep(4, 0x8C0754A0u, 1);
}
PORT(8c075620, 6100) { (void)c; shrinks(-0.009f); }

/* The same in green, and in another colour: where AR6 is, and where his hand is. */
static void light_shown(uint32_t draw) {
    struct motion *m = picture(0, SIZED, 0.7f);
    m->shade = 255;
    m->draw = R0 = draw;
    show_picture_last();
}
static void light_here(kr_ctx *c, ref script, uint32_t kind, uint32_t draw) {
    spend(ROUTINE);
    glow(0x1000);
    F0 = random_float(0.2f) + 0.85f;
    never_busy();
    struct pointers kept = pointers_push();
    AR4 = AR6;
    if (object_from_script(c, script)) {
        OBJECT(AR6)->kind = kind;
        object_go_to(AR6, AR4);
        camera_forward(-0.005f);
        OBJECT(AR6)->velocity.x = F0;
        OBJECT(AR6)->velocity.z = F1;
        light_shown(draw);
    }
    if (LEAVE) return;
    pointers_pop(kept);
}
void green_light(kr_ctx *c) { light_here(c, 0x000C2AA4u, 158, 0x8C0767C0u); }
PORT(8c076480, 9000) { green_light(c); }
void other_light(kr_ctx *c) { light_here(c, 0x000C2CFBu, 170, 0x8C076B60u); }
PORT(8c076820, 9000) { other_light(c); }
static void light_in_hand(kr_ctx *c, ref script, uint32_t kind, uint32_t draw) {
    spend(ROUTINE);
    ref ar6 = AR6;
    motions_start_over();
    parts_find_places(c);
    if (LEAVE) return;
    motion_with(R0 = 10);
    if (!(FLAGS & ZERO)) {
        AR2 = AR1;
        if (object_from_script(c, script)) {
            OBJECT(AR6)->kind = kind;
            OBJECT(AR6)->position = VIEW(struct motion, AR2)->place;
            glow(0x1000);
            light_shown(draw);
        }
        if (LEAVE) return;
    }
    AR6 = ar6;
}
PORT(8c076620, 60000) { light_in_hand(c, 0x000C2AA4u, 158, 0x8C0767C0u); }
PORT(8c0769c0, 60000) { light_in_hand(c, 0x000C2CFBu, 170, 0x8C076B60u); }
static void light_fades(void) {
    spend(ROUTINE);
    part_shade(AR1);
    if (!paused_by) R0 = MOTION(AR1)->shade -= 25;
}
PORT(8c0767c0, 6100) { (void)c; light_fades(); }
PORT(8c076b60, 6100) { (void)c; light_fades(); }

/* The green one for 19 frames, a larger one. */
PORT(8c0761e0, 60000) {
    spend(ROUTINE);
    if (!step_now()) {
        AR5 = 18;
    } else {
        if ((int32_t)--AR5 < 0) {
            process_end();
            return;
        }
        spend(49);
    }
    light_in_hand(c, 0x000C2AA4u, 158, 0x8C0767C0u);
    if (LEAVE) return;
    R0 = AR0;
    if (AR0) MOTION(AR1)->size = F0 = 1.0f;
    process_sleep(1, 0x8C0761E0u, 1);
}
/* And for 21. */
void light_gathers(void) { spend(ROUTINE); process_start(0x8C0763A0u, 140); }
PORT(8c076380, 8200) { (void)c; light_gathers(); }
PORT(8c0763a0, 60000) {
    spend(ROUTINE);
    if (!step_now()) {
        AR5 = 20;
    } else {
        if ((int32_t)--AR5 < 0) {
            process_end();
            return;
        }
        spend(47);
    }
    F0 = random_float(0.2f) + 0.85f;
    never_busy();
    light_in_hand(c, 0x000C2AA4u, 158, 0x8C0767C0u);
    if (LEAVE) return;
    process_sleep(1, 0x8C0763A0u, 1);
}

/* It bursts into 36 streaks, which go off in all directions, each with a trail of six. */
static int streak(kr_ctx *c) {
    spend(ROUTINE);
    if (!object_from_script(c, 0x000C2AB0u)) return 0;
    struct object *it = OBJECT(AR6);
    it->kind = 159;
    it->flags |= 0x4000;
    object_go_to(AR6, AR4);
    AR1 = scratch_a;
    VECTOR(AR1)->x = random_float(full_turn);
    VECTOR(AR1)->y = random_float(full_turn);
    VECTOR(AR1)->z = 0.0f;
    AR0 = scratch_rotation;
    rotation_from_angles(AR0, AR1);
    AR1 = AR0;
    AR0 = AR6 + offsetof(struct object, velocity) / 4;
    AR2 = 0x000C2CE2;
    rotate(AR0, AR1, AR2);
    struct motion *m = picture(0, SIZED, 0.25f);
    m->shade = 128;
    m->draw = 0x8C076FC0u;
    many(6);
    if (FLAGS & ZERO) return 0;
    AR1 = scratch_a;
    F1 = it->velocity.x;
    F2 = it->velocity.y;
    F3 = it->velocity.z;
    F4 = -0.015f;
    for (;; spend(166)) {
        struct vector *v = VECTOR(AR1);
        v->x = F4 * F1;
        v->y = F4 * F2;
        v->z = F0 = F4 * F3;
        particle_throw(AR0, AR1);
        ref particle = AR0;
        F0 = 25.0f;
        AR0 = AR1;
        vector_scale();                            /* R1 and R2 are not the velocity any more, but the original goes on with them */
        AR0 = particle;
        particle_place(AR0, AR1);
        AR0 = *VIEW(ref, AR0);
        F4 = F4 + -0.015f;
        set_flag(ZERO, !AR0);
        if (!AR0) break;
    }
    show_picture();
    set_flag(ZERO, !AR6);
    return AR6 != 0;
}
PORT(8c076c80, 60000) { streak(c); }
void streaks(kr_ctx *c) {
    spend(ROUTINE);
    glow(0x408000);
    struct pointers kept = pointers_push();
    AR4 = AR6;
    AR3 = 35;
    not_busy();
    while (streak(c) && (int32_t)--AR3 >= 0) spend(14);
    if (LEAVE) return;
    pointers_pop(kept);
}
PORT(8c076bc0, 300000) { streaks(c); }
PORT(8c0762c0, 300000) {
    spend(ROUTINE);
    if (!step_now()) {
        light_in_hand(c, 0x000C2AA4u, 158, 0x8C0767C0u);
        if (LEAVE) return;
        AR6 = AR0;
        streaks(c);
        if (LEAVE) return;
        process_sleep(8, 0x8C0762C0u, 1);
        return;
    }
    streaks(c);
    if (LEAVE) return;
    process_end();
}
/* Until it reaches the ground or gets too near to the camera. */
PORT(8c076fc0, 20000) {
    (void)c;
    spend(ROUTINE);
    ref ar6 = AR6;
    if (!paused_by) {
        AR6 = part_object(AR0);
        F0 = OBJECT(AR6)->position.y;
        if (!(F0 > 0.0f)) F0 = OBJECT(AR6)->depth;
        if (OBJECT(AR6)->position.y > 0.0f || !(OBJECT(AR6)->depth > 0.8f)) {
            object_free_quietly(AR6);
            AR0 = 0;
            AR6 = ar6;
            return;
        }
        part_step_particles(AR0);
    }
    part_shade(AR1);
    AR6 = ar6;
}

/* Cage's shadow: a picture of him every fourth frame, as he kicks and as he punches from below. It has two colours, which
 * take turns whenever he does it (specials.c). */
static void shadow(kr_ctx *c, uint32_t script, uint32_t other) {
    spend(ROUTINE);
    R1 = SELF->local[0];
    if (!object_from_script(c, R1 ? other : script)) return;
    struct object *it = OBJECT(AR6);
    R0 = OBJECT(AR4)->flags & MIRRORED;
    it->flags |= R0;
    object_go_to(AR6, AR4);
    it->position.y = F0 = it->position.y + -0.1f;
    AR0 = it->parts;
    AR1 = PART(AR0)->motion;
    MOTION(AR1)->shade = 255;
    MOTION(AR1)->draw = PLAIN;
    show_picture();
}
static void shadows(kr_ctx *c, uint32_t routine, uint32_t times, uint32_t script, uint32_t other) {
    spend(ROUTINE);
    if (!step_now()) {
        AR4 = AR6;
        SELF->local[0] = R0 = shadow_is_other;
        AR5 = times;
    } else {
        if ((int32_t)--AR5 < 0) {
            process_end();
            return;
        }
        spend(50);
    }
    F0 = random_float(0.2f) + 0.85f;
    never_busy();
    shadow(c, script, other);
    if (LEAVE) return;
    process_sleep(4, routine, 1);
}
PORT(8c075aa0, 8200) { (void)c; spend(ROUTINE); process_start(0x8C075C00u, 141); }
PORT(8c075ac0, 9000) { shadow(c, 0x000C2AB3u, 0x000C2AB9u); }
PORT(8c075c00, 12000) { shadows(c, 0x8C075C00u, 5, 0x000C2AB3u, 0x000C2AB9u); }
PORT(8c075d20, 8200) { (void)c; spend(ROUTINE); process_start(0x8C075E80u, 142); }
PORT(8c075d40, 9000) { shadow(c, 0x000C2AB6u, 0x000C2ABCu); }
PORT(8c075e80, 12000) { shadows(c, 0x8C075E80u, 4, 0x000C2AB6u, 0x000C2ABCu); }

/* ---- around a fighter ------------------------------------------------------------------------------------------ */

/* Fujin's whirlwind around AR4, as long as he (local[1]) goes on with it: two pictures, one six frames ahead of the other.
 * They grow, and in the end they fade. */
static void after_him(uint32_t routine, uint32_t id) {
    spend(ROUTINE);
    process_start(routine, id);
    EDIT(struct process, AR0)->local[1] = AR7;
}
void whirlwind(void) { after_him(0x8C077480u, 143); }
PORT(8c0770c0, 8200) { (void)c; whirlwind(); }
void whirled(void) { after_him(0x8C0777A0u, 176); }
PORT(8c077740, 8200) { (void)c; whirled(); }
static void whirl_begins(kr_ctx *c) {
    spend(ROUTINE);
    ref ar4 = AR4;
    AR6 = 0;
    F0 = 0.92f;
    never_busy();
    if (object_from_script(c, 0x000C2B36u)) {
        OBJECT(AR6)->kind = 155;
        AR0 = OBJECT(AR6)->parts;
        AR1 = PART(AR0)->motion;
        struct motion *m = MOTION(AR1);
        m->draw = 0x8C0772C0u;
        m->shade = 0;
        m->flags |= SIZED;
        m->size = 0.01f;
        R0 = --AR2;
        if ((int32_t)AR2 >= 0) {
            for (;; spend(21)) {
                ref ahead = AR2;
                motion_step(c, AR0, AR1);
                AR2 = ahead - 1;
                if ((int32_t)AR2 < 0) break;
            }
        }
        show_picture();
    }
    if (LEAVE) return;
    set_flag(ZERO, !AR6);
    AR4 = ar4;
}
PORT(8c077120, 60000) { whirl_begins(c); }
PORT(8c0772c0, 6100) {
    (void)c;
    spend(ROUTINE);
    if (!paused_by) {
        struct motion *m = MOTION(AR1);
        F0 = m->size + 0.05f;
        if (F0 > 1.0f) F0 = 1.0f;
        m->size = F0;
        int32_t shade = (int32_t)m->shade + 6;
        m->shade = R0 = shade > 192 ? 192 : (uint32_t)shade;
    }
    part_shade(AR1);
}
PORT(8c077360, 6100) {
    (void)c;
    spend(ROUTINE);
    if (!paused_by) {
        struct motion *m = MOTION(AR1);
        F0 = m->size + 0.01f;
        if (F0 > 1.3f) F0 = 1.3f;
        m->size = F0;
        int32_t shade = (int32_t)m->shade - 6;
        m->shade = R0 = shade < 0 ? 0 : (uint32_t)shade;
    }
    part_shade(AR1);
}
static void both_with_him(void) {
    spend(ROUTINE);
    const struct vector *he = &VIEW(struct object, AR4)->position;
    OBJECT(AR5)->position.x = he->x;
    OBJECT(AR5)->position.z = he->z;
    OBJECT(AR6)->position.x = he->x;
    OBJECT(AR6)->position.z = F0 = he->z;
}
PORT(8c077400, 24) { (void)c; both_with_him(); }
static void whirl_fades(void) {
    spend(ROUTINE);
    set_flag(ZERO, !AR0);
    if (!AR0) return;
    AR0 = OBJECT(AR0)->parts;
    AR0 = PART(AR0)->motion;
    MOTION(AR0)->draw = R0 = 0x8C077360u;
}
PORT(8c0775c0, 24) { (void)c; whirl_fades(); }
static void whirl_ends(void) {
    spend(ROUTINE);
    if (!step_now()) {
        AR0 = AR5;
        whirl_fades();
        AR0 = AR6;
        whirl_fades();
        R4 = 30;
    } else {
        if ((int32_t)--R4 <= 0) {
            AR0 = AR5;
            object_free(AR0);
            set_flag(ZERO, !AR6);
            if (AR6) {
                object_free_quietly(AR6);
            }
            process_end();
            return;
        }
        spend(29);
    }
    both_with_him();
    process_sleep(1, 0x8C077620u, 1);
}
PORT(8c077620, 60000) { (void)c; whirl_ends(); }
PORT(8c077480, 60000) {
    spend(ROUTINE);
    if (!step_now()) {
        AR4 = AR6;
        AR2 = 0;
        whirl_begins(c);
        if (LEAVE) return;
        AR5 = AR6;
        if (FLAGS & ZERO) {
            process_end();
            return;
        }
        AR2 = 6;
        whirl_begins(c);
        if (LEAVE) return;
    } else {
        AR0 = SELF->local[1];
        R0 = VIEW(struct process, AR0)->doing;
        if (R0 == 522) {
            spend(46);
        } else if (R0 == 0x1000) {
            spend(49);
        } else {
            whirl_ends();
            return;
        }
    }
    both_with_him();
    process_sleep(1, 0x8C077480u, 1);
}

/* Three pictures every frame rise from the ground where AR6 is, while the whirlwind has him. */
static void riser(kr_ctx *c) {
    spend(ROUTINE);
    F0 = random_float(0.2f) + 0.85f;
    never_busy();
    if (!object_from_script(c, 0x000C2B43u)) return;
    struct object *it = OBJECT(AR6);
    it->kind = 160;
    object_go_to(AR6, AR4);
    F1 = 0.0f;
    it->position.y = 0.0f;
    it->angles.y = random_float(full_turn);
    AR0 = it->parts;
    it->velocity.y = random_around(0.03f) + -0.14f;
    it->spin.y = -0.1f;
    AR1 = PART(AR0)->motion;
    struct motion *m = MOTION(AR1);
    m->draw = PLAIN;
    m->shade = 255;
    m->flags |= SIZED;
    m->size = 1.0f;
    show_picture();
}
PORT(8c0778a0, 9000) { riser(c); }
PORT(8c0777a0, 30000) {
    spend(ROUTINE);
    if (!step_now()) {
        AR4 = AR6;
    } else {
        AR0 = SELF->local[1];
        R0 = VIEW(struct process, AR0)->doing;
        if (R0 != 0x1001) {
            process_end();
            return;
        }
        spend(57);
    }
    for (int i = 0; i < 3 && !LEAVE; i++) riser(c);
    if (LEAVE) return;
    process_sleep(1, 0x8C0777A0u, 1);
}

/* ---- behind missiles, and on the ground ------------------------------------------------------------------------ */

/* A picture of the missile AR6 as it is now stays behind. */
PORT(8c07b2a0, 9000) {
    spend(ROUTINE);
    struct pointers kept = pointers_push();
    AR4 = AR6;
    if (object_from_script(c, 0x000C2E86u)) {
        struct object *it = OBJECT(AR6);
        it->kind = 161;
        it->flags = OBJECT(AR4)->flags;
        object_go_to(AR6, AR4);
        it->angles.z = OBJECT(AR4)->angles.z;
        camera_forward(-0.005f);
        it->velocity.x = F0;
        it->velocity.z = F1;
        struct motion *m = picture(0, SIZED, 0.9f);
        m->shade = 255;
        m->draw = R0 = PLAIN;
        show_picture_last();
    }
    if (LEAVE) return;
    pointers_pop(kept);
}

/* A ring of fifteen flames spreads on the ground from where AR6 is. It stops after 18 frames and fades. */
void ring_of_flames(void) {
    spend(ROUTINE);
    process_start(0x8C07B4A0u, 179);
    struct process *p = EDIT(struct process, AR0);
    p->number[0] = OBJECT(AR6)->position.x;
    p->number[1] = F0 = OBJECT(AR6)->position.z;
}
PORT(8c07b420, 8200) { (void)c; ring_of_flames(); }
PORT(8c07b4a0, 36000) {
    spend(ROUTINE);
    if (!object_from_script(c, 0x000C2E7Bu)) {
        if (!LEAVE) process_end();
        return;
    }
    struct object *ring = OBJECT(AR6);
    ring->kind = 162;
    spend(ROUTINE);
    part_and_motion_with(R0 = 1);
    PART(AR0)->flags |= EACH;
    struct motion *m = MOTION(AR1);
    m->flags |= SIZED | TURNS;
    m->size = 0.3f;
    m->shade = 255;
    m->frames = 18;
    m->draw = 0x8C07B720u;
    m->spin.z = 0.6f;
    ring->position.x = SELF->number[0];
    ring->position.z = SELF->number[1];
    ring->position.y = 0.0f;
    PART(AR0)->angles.x = 0.75f;
    many(R1 = 15);
    if (!(FLAGS & ZERO)) {
        RC = R0 - 1;
        AR1 = scratch_a;
        F2 = random_float(full_turn);
        if ((int32_t)RC >= 0) {
            for (;; spend(68)) {
                F3 = random_float(0.15f) + 0.15f;
                F2 = F2 + 1.0f;
                sine_and_cosine();
                struct vector *v = VECTOR(AR1);
                v->x = F0 = F3 * F0;
                v->z = F1 = F3 * F1;
                v->y = F3 = F3 * -0.02f;
                particle_throw(AR0, AR1);
                AR0 = *VIEW(ref, AR0);
                if ((int32_t)--RC < 0) break;
            }
        }
    }
    show_picture_last();
    process_end();
}
static void slow_particles(ref by) {
    ref ar0 = AR0, ar1 = AR1;
    AR0 = PART(AR0)->particles;
    AR1 = by;
    particles_slow();
    AR1 = ar1;
    AR0 = ar0;
}
PORT(8c07b720, 12000) {
    (void)c;
    spend(ROUTINE);
    part_shade(AR1);
    if (paused_by) return;
    struct motion *m = MOTION(AR1);
    m->spin.z = m->spin.z * 0.9f;
    R0 = m->frames;
    if (R0) {
        m->frames = R0 = R0 - 1;
    } else {
        m->shade -= 12;
        not_busy();
        F0 = m->size + 0.01f;
        if (F0 > 0.45f) F0 = 0.45f;
        m->size = F0;
    }
    part_step_particles(AR0);
    slow_particles(0x000C2E89u);
}

/* ---- a spray that takes the skin off --------------------------------------------------------------------------- */

#define SPRAY 0x0015C19Bu
/* One drop bounces off where the particle hit him, at AR0. */
static void drop_off_him(kr_ctx *c) {
    spend(ROUTINE);
    struct pointers kept = pointers_push();
    AR2 = AR0;
    AR1 = SPRAY;
    object_from_model_numbered(c);
    if (LEAVE) return;
    if (!(FLAGS & ZERO)) {
        struct object *drop = OBJECT(AR6);
        drop->kind = 163;
        drop->light = effect_light;
        drop->flags |= 0x4000;
        drop->position = *VIEW(struct vector, AR2);
        drop->angles.x = 1.2f;
        AR3 = the_camera;
        drop->angles.y = angle_wrap_r0(-OBJECT(AR3)->angles.y);
        drop->velocity.x = random_around(0.1f);
        drop->velocity.z = random_around(0.1f);
        drop->velocity.y = random_float(0.05f) - 0.15f;
        drop->spin.z = random_around(0.6f);
        drop->spin.y = random_around(0.06f);
        drop->spin.x = random_around(0.06f);
        spend(ROUTINE);
        part_and_motion_with(R0 = 1);
        MOTION(AR1)->draw = R0 = 0x8C07C5A0u;
        show_in_world(c);
        if (LEAVE) return;
    }
    pointers_pop(kept);
}
PORT(8c07c360, 9000) { drop_off_him(c); }
/* On the ground it bursts. */
PORT(8c07c5a0, 100000) {
    spend(ROUTINE);
    if (paused_by) return;
    ref ar6 = AR6;
    AR6 = part_object(AR0);
    struct object *drop = OBJECT(AR6);
    drop->velocity.y = drop->velocity.y + 0.0055f;
    F0 = drop->position.y - 0.05f;
    if (!(0.0f > F0)) {
        not_busy();
        drop->velocity.y = -0.04f;
        drop->position.y = F0 = -0.1f;
        AR0 = AR6 + offsetof(struct object, position) / 4;
        AR1 = AR0 + 6;
        drops_there();
        R1 = GLOBAL(uint32_t, 0x8C337B38u) & 1;
        play_from_list(c, SOUNDS_2, R0 = R1 + 19);
        object_free_quietly(AR6);
        AR0 = 0;
    }
    AR6 = ar6;
}

void sprays(void) {
    spend(ROUTINE);
    process_start(0x8C07B900u, 180);
    EDIT(struct process, AR0)->ar4 = AR6;
    AR1 = AR0;
    AR0 = opponent_of(AR6);
    EDIT(struct process, AR1)->ar5 = AR0;
}
PORT(8c07b880, 8300) { (void)c; sprays(); }
/* Fifteen drops in a ring fly at the opponent AR5. */
static int spray_begins(kr_ctx *c) {
    AR1 = SPRAY;
    object_from_model_numbered(c);
    if (LEAVE || FLAGS & ZERO) return 0;
    struct object *it = OBJECT(AR6);
    it->kind = 163;
    it->light = effect_light;
    object_go_to(AR6, AR4);
    it->position.y = -1.4f;
    AR3 = the_camera;
    it->angles.y = angle_wrap_r0(-OBJECT(AR3)->angles.y);
    const struct flat *way = way_from(AR4);
    it->velocity.x = F1 = way->x * 0.175f;
    it->velocity.z = F2 = way->z * 0.175f;
    spend(ROUTINE);
    part_and_motion_with(R0 = 1);
    PART(AR0)->flags |= ALONE;
    MOTION(AR1)->flags |= TURNS;
    MOTION(AR1)->draw = 0x8C151300u;               /* only the particles move */
    PART(AR0)->angles.x = 1.2f;
    MOTION(AR1)->spin.z = 0.7f;
    many(15);
    if (FLAGS & ZERO) {
        object_free_quietly(AR6);
        return 0;
    }
    RC = R0 - 1;
    inverse_of((float)(int32_t)(RC + 1));
    F3 = F0 = full_turn * F0;
    AR1 = scratch_a;
    VECTOR(AR1)->z = F0 = 0.0f;
    F2 = 0.0f;
    if ((int32_t)RC >= 0) {
        for (;; spend(134)) {
            sine_and_cosine();
            VECTOR(AR1)->y = F1 = F1 * 0.014f;
            VECTOR(AR1)->x = F0 = F0 * 0.03f;
            particle_throw(AR0, AR1);
            F2 = F3 + F2;
            AR0 = *VIEW(ref, AR0);
            if ((int32_t)--RC < 0) break;
        }
    }
    show_in_world(c);
    return !LEAVE;
}
/* The box from his head to his hips. False if he has none. */
static int box_of(kr_ctx *c, ref him) {
    ref ar6 = AR6;
    int there = 0;
    AR6 = him;
    motions_start_over();
    if (LEAVE) return 0;
    motion_with(R0 = 2);
    if ((int32_t)AR1 > 0) {
        MOTION(AR1)->flags |= PLACED;
        AR2 = AR1;
        MOTION(AR2)->point = (struct vector){0.01f, -0.05f, -0.1f};
        F0 = -0.1f;
        parts_find_places(c);
        if (LEAVE) return 0;
        AR2 = scratch_b;
        motion_with(R0 = 15);
        if (!(FLAGS & ZERO)) {
            VECTOR(AR2)->y = F0 = MOTION(AR1)->place.y;
            motion_with(R0 = 2);
            there = !(FLAGS & ZERO);
        }
    }
    if (there) {
        F0 = MOTION(AR1)->place.y;
        AR1 = GLOBAL(ref, 0x8C31553Cu);
        VECTOR(AR1)->y = F0;
        const struct vector *at = &OBJECT(AR6)->position;
        VECTOR(AR1)->x = F0 = at->x - 0.3f;
        VECTOR(AR2)->x = F0 = F0 + 0.6f;
        VECTOR(AR1)->z = F0 = at->z - 0.3f;
        VECTOR(AR2)->z = F0 = F0 + 0.6f;
    }
    AR6 = ar6;
    return there;
}
/* Is the particle AR3 in it? Where it is, turned with the spray, goes to AR0. */
static int is_in_box(void) {
    AR0 = scratch_a;
    const struct particle *p = VIEW(struct particle, AR3);
    const struct vector *low = VIEW(struct vector, AR1), *high = VIEW(struct vector, AR2), *at = &OBJECT(AR6)->position;
    struct vector *here = VECTOR(AR0);
    F0 = F4 * p->position.x;
    F0 = at->x + F0;
    if (low->x > F0 || F0 > high->x) return 0;
    here->x = F0;
    F0 = F5 * p->position.z;
    F0 = at->z + F0;
    if (low->z > F0 || F0 > high->z) return 0;
    here->z = F0;
    F0 = p->position.y;
    F0 = at->y + F0;
    if (low->y > F0 || F0 > high->y) return 0;
    here->y = F0;
    return 1;
}
enum { MELTS = 0x2013 };
static void hits_there(kr_ctx *c) {
    F0 = random_float(0.1f) + 0.85f;
    never_busy();
    drop_off_him(c);
    if (LEAVE) return;
    ref ar0 = AR0;
    AR0 = AR5 == fighter_1 ? fighter_1_process : fighter_2_process;
    R0 = VIEW(struct process, AR0)->doing;
    AR0 = ar0;
    if (R0 != MELTS) return;
    F0 = 0.3f;
    pool_there(c);
    if (LEAVE || FLAGS & ZERO) return;
    camera_forward(0.02f);
    OBJECT(AR0)->velocity.x = F0;
    OBJECT(AR0)->velocity.z = F1;
    not_busy();
    if (!random_chance(100)) return;
    ref ar6 = AR6;
    AR6 = AR5;
    R0 = 8;
    bleed(c);
    if (LEAVE) return;
    AR6 = ar6;
}
PORT(8c07b900, 300000) {
    spend(ROUTINE);
    if (!step_now()) {
        if (!spray_begins(c)) {
            if (!LEAVE) process_end();
            return;
        }
        AR4 = 90;
    } else {
        if ((int32_t)--AR4 < 0) goto over;
        spend(832);
    }
    AR0 = OBJECT(AR6)->parts;
    AR3 = PART(AR0)->particles;
    set_flag(ZERO, !AR3);
    if (!AR3) goto over;
    R0 = AR5;
    is_fighter();
    if (FLAGS & ZERO) {
        if (!box_of(c, AR5)) {
            if (LEAVE) return;
            spend(89);
        } else {
            F2 = OBJECT(AR6)->angles.y;
            sine_and_cosine();
            F5 = F0;
            F4 = F1;
            for (;;) {
                if (is_in_box()) {
                    hits_there(c);
                    if (LEAVE) return;
                    ref low = AR1;
                    AR1 = AR3;
                    AR0 = OBJECT(AR6)->parts;
                    AR3 = *VIEW(ref, AR1);
                    part_drop_particle();
                    AR1 = low;
                } else {
                    AR3 = *VIEW(ref, AR3);
                }
                set_flag(ZERO, !AR3);
                if (!AR3) break;
                spend(501);
            }
        }
    }
    F0 = OBJECT(AR6)->position.x;
    F1 = OBJECT(AR6)->position.z;
    F0 = F0 * F0;
    F1 = F1 * F1 + F0;
    F2 = edge + 30.0f;
    if (F1 > F2) goto over;
    process_sleep(1, 0x8C07B900u, 1);
    return;
over:
    object_free_quietly(AR6);
    process_end();
}

/* ---- what burns ------------------------------------------------------------------------------------------------ */

/* Small flames on parts of AR6, now here, now there, until somebody puts them out (8c07b260). */
void burns(void) { spend(ROUTINE); process_start(0x8C07ADC0u, 177); }
PORT(8c07ada0, 8200) { (void)c; burns(); }
PORT(8c07adc0, 100000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        process_call(c, until_he_fights, 0x8C07ADC0u, 1);
        return;
    case 1:
        break;
    default:
        not_busy();
        process_start(0x8C07AF60u, 178);
        if ((int32_t)--AR4 >= 0) {
            spend(58);
            goto next;
        }
        spend(73);
    }
    if (game_phase == 4) {
        spend(ROUTINE);
        play_one_of(c, 0x8C32BFDCu);               /* a scream */
        if (LEAVE) return;
    }
    AR4 = 4;
next:
    R0 = 12;
    spend(ROUTINE);
    R0 = random_below(12) + 1;
    R0 += 6;
    process_sleep(R0, 0x8C07ADC0u, 2);
}
/* What there is to know about each of the ten: its script, how high, how far to either side, how large, on which part. */
static int flame_begins(void) {
    R0 = random_below(10);
    R0 = R0 * 5;
    AR3 = R0 + 0x000C2E49;
    AR1 = *VIEW(ref, AR3);
    AR1 = REF(*VIEW(uint32_t, AR1));
    part_from_mesh(AR1);
    if (FLAGS & ZERO) return 0;
    part_add_motion(AR0);
    if (FLAGS & ZERO) {
        spend(ROUTINE);
        part_free(AR0, part_object(AR0));
        return 0;
    }
    return 1;
}
PORT(8c07af60, 100000) {
    spend(ROUTINE);
    if (!step_now()) {
        if (!flame_begins()) {
            process_end();
            return;
        }
        const uint32_t *w = VIEW(struct { uint32_t is[6]; }, AR3)->is;
        const float *f = VIEW(struct { float is[6]; }, AR3)->is;
        motion_set_script(AR1, w[0]);
        struct part *flame = PART(AR0);
        flame->number = 0;
        flame->position.y = f[1];
        flame->position.x = random_around(f[2]);
        flame->position.z = random_around(f[2]);
        MOTION(AR1)->draw = PLAIN;
        MOTION(AR1)->size = f[3];
        MOTION(AR1)->shade = 255;
        AR5 = AR0;
        AR3 += 5;
        AR0 = part_with(AR6, R0 = w[4]);
        AR1 = AR0;
        AR0 = AR5;
        part_attach();
    } else {
        AR0 = AR5;
        AR1 = PART(AR0)->motion;
        motion_step(c, AR0, AR1);
        if (LEAVE) return;
        R0 = AR0;
        if (!AR0) {
            process_end();
            return;
        }
        spend(46);
    }
    process_sleep(1, 0x8C07AF60u, 1);
}
PORT(8c07b220, 20000) {
    (void)c;
    spend(2 * ROUTINE);
    part_free(AR0, part_object(AR0));
    AR0 = 0;
}
static void puts_out(void) {
    spend(ROUTINE);
    process_kill_own(177);
    process_kill_own(178);
}
PORT(8c07b260, 40000) { (void)c; puts_out(); }
/* The same when nothing at all is to move on him any more (HELD). */
void stops_572(void) { spend(ROUTINE); process_kill_own(572); }
PORT(8c093a20, 40000) { (void)c; stops_572(); }
void stiffens(void) {
    spend(ROUTINE);
    R0 = OBJECT(AR6)->flags |= HELD;
    stops_572();
    puts_out();
}
PORT(8c133f60, 80000) { (void)c; stiffens(); }
void burns_no_more(void) {
    spend(ROUTINE);
    stops_572();
    process_kill_own(177);
}
PORT(8c133fc0, 80000) { (void)c; burns_no_more(); }

/* ---- Scorpion's breath ----------------------------------------------------------------------------------------- */

/* He takes his mask off: a skull (parts -20 and -21) hides his head, and what he had on is in his hand (-22). */
enum { HEAD = 2, HAND = 10, SKULL = -20, JAW = -21, MASK = -22 };
void mask_off(void) {
    spend(ROUTINE);
    object_find_part(AR6, R0 = (uint32_t)SKULL);
    if (!(FLAGS & ZERO)) return;
    AR0 = part_with(AR6, R0 = HEAD);
    AR2 = AR0;
    AR1 = 0x0015C58B;
    parts_from_model();
    if (FLAGS & ZERO) return;
    PART(AR0)->number = (uint32_t)SKULL;
    AR1 = PART(AR0)->children.last;
    PART(AR1)->number = R0 = (uint32_t)JAW;
    PART(AR0)->angles.y = 5.9f;
    R0 = PART(AR2)->flags |= UNSEEN;
    AR1 = AR2;
    spend(ROUTINE);
    list_prepend(AR1, AR0);
    AR0 = part_with(AR6, R0 = HAND);
    AR2 = AR0;
    AR1 = 0x0015C93B;
    own_costume();
    if (R0 < 4) R0 = R0 & 1 ? 0x0015C943u : 0x0015C93Bu;                           /* the original does not use it: AR1 counts */
    parts_from_model();
    if (FLAGS & ZERO) return;
    struct part *mask = PART(AR0);
    mask->number = (uint32_t)MASK;
    mask->position = (struct vector){-0.25f, 0.05f, 0.05f};
    mask->angles = (struct vector){1.2f, 3.9f, 0.3f};
    F0 = 0.3f;
    AR1 = AR2;
    spend(ROUTINE);
    list_prepend(AR1, AR0);
}
PORT(8c07ce60, 60000) { (void)c; mask_off(); }
/* And puts it on again. */
void mask_on(void) {
    spend(ROUTINE);
    AR0 = part_with(AR6, R0 = HEAD);
    if (!AR0) return;
    PART(AR0)->flags &= ~(uint32_t)UNSEEN;
    object_find_part(AR6, R0 = (uint32_t)SKULL);
    if (!(FLAGS & ZERO)) part_free(AR0, AR6);
    object_find_part(AR6, R0 = (uint32_t)MASK);
    if (!(FLAGS & ZERO)) part_free(AR0, AR6);
}
PORT(8c07d060, 40000) { (void)c; mask_on(); }
static void mouth(float head, float jaw) {
    spend(ROUTINE);
    object_find_part(AR6, R0 = (uint32_t)SKULL);
    if (!(FLAGS & ZERO)) PART(AR0)->angles.x = F0 = head;
    object_find_part(AR6, R0 = (uint32_t)JAW);
    if (!(FLAGS & ZERO)) PART(AR0)->angles.x = F0 = jaw;
}
PORT(8c07d120, 20000) { (void)c; mouth(0.5f, -1.4f); }
void mouth_closed(void) { mouth(0.0f, 0.0f); }
PORT(8c07d1e0, 20000) { (void)c; mouth_closed(); }

/* Puffs of particles around the middle of the part, in all directions, some way out. */
static void puff(uint32_t wanted, float out, unsigned turn) {
    many(wanted);
    if (FLAGS & ZERO) return;
    AR1 = scratch_a;
    for (;; spend(turn)) {
        struct vector *v = VECTOR(AR1);
        v->x = random_around(0.017f);
        v->y = random_around(0.017f);
        v->z = random_around(0.017f);
        particle_throw(AR0, AR1);
        ref particle = AR0;
        AR0 = AR1;
        F0 = out;
        vector_scale();
        AR0 = particle;
        particle_place(AR0, AR1);
        AR0 = *VIEW(ref, AR0);
        set_flag(ZERO, !AR0);
        if (!AR0) return;
    }
}
/* For 31 frames fire comes out of the mouth of AR6 towards the opponent. */
void breathes_fire(void) {
    spend(ROUTINE);
    process_start(0x8C07C760u, 181);
    EDIT(struct process, AR0)->ar6 = AR6;
}
PORT(8c07c700, 8200) { (void)c; breathes_fire(); }
static void breathes(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        AR4 = AR6;
        AR0 = opponent_of(AR6);
        SELF->local[0] = AR0;
        AR5 = 30;
    } else {
        if ((int32_t)--AR5 < 0) {
            process_end();
            return;
        }
        spend(519);
    }
    F0 = random_float(0.15f) + 0.9f;
    never_busy();
    if (object_from_script(c, 0x000C2DEEu)) {
        ref fire = AR6;
        struct object *it = OBJECT(fire);
        it->kind = 165;
        AR6 = AR4;
        motions_start_over();
        if (LEAVE) return;
        motion_with(R0 = HEAD);
        MOTION(AR1)->flags |= PLACED;
        MOTION(AR1)->point = (struct vector){0.0f, -0.05f, -0.1f};
        parts_find_places(c);
        if (LEAVE) return;
        AR6 = fire;
        it->position = MOTION(AR1)->place;
        AR2 = AR6 + offsetof(struct object, position) / 4;
        AR1 = SELF->local[0] + offsetof(struct object, position) / 4;
        AR0 = scratch_a;
        vector_subtract(VECTOR(AR0), VECTOR(AR1), VECTOR(AR2));
        VECTOR(AR0)->y = 0.3f;
        F1 = 0.75f;
        F2 = 1.25f;
        vector_vary();
        vector_normalize();
        F0 = 0.11f;
        AR1 = AR0;
        AR0 = AR6 + offsetof(struct object, velocity) / 4;
        vector_scale();
        spend(ROUTINE);
        part_and_motion_with(R0 = 1);
        struct motion *m = MOTION(AR1);
        m->flags |= SIZED;
        m->size = 0.155f;
        m->shade = 224;
        m->draw = 0x8C07CC40u;
        F0 = 0.9f;
        never_busy();
        puff(R1 = 6, 1.6f, 90);
        show_in_world(c);
    }
    if (LEAVE) return;
    AR6 = AR4;
    process_sleep(1, 0x8C07C760u, 1);
}
PORT(8c07c760, 60000) { port_keep_fr12(c, breathes); }
PORT(8c07cc40, 12000) {
    (void)c;
    spend(ROUTINE);
    ref ar6 = AR6;
    if (!paused_by) {
        ref ar0 = AR0, ar1 = AR1;
        AR0 = PART(AR0)->particles;
        set_flag(ZERO, !AR0);
        if (AR0) {
            AR1 = 0x000C2E8C;
            particles_slow();
        }
        AR1 = ar1;
        AR0 = ar0;
        AR6 = part_object(AR0);
        glow(0x201000);
        struct object *it = OBJECT(AR6);
        it->velocity.x = it->velocity.x * 0.965f;
        it->velocity.y = it->velocity.y * 0.965f;
        it->velocity.z = it->velocity.z * 0.965f;
        MOTION(AR1)->size = F0 = MOTION(AR1)->size + 0.01f;
        part_step_particles(AR0);
    }
    part_shade(AR1);
    AR6 = ar6;
}
/* Two steps in the scripts of such pictures (struct motion, script). */
PORT(8c07cde0, 24) { (void)c; spend(ROUTINE); MOTION(AR1)->shade -= 45; }
PORT(8c07ce20, 24) { spend(ROUTINE); PART(AR0)->angles.z = F0 = 3.0f; c->r[0] = 0x00FFFFFF; }

/* Smoke rises from AR6: sixteen puffs. */
void smoke_rises(void) { spend(ROUTINE); process_start(0x8C07D2E0u, 182); EDIT(struct process, AR0)->ar6 = AR6; }
PORT(8c07d280, 8200) { (void)c; smoke_rises(); }
PORT(8c07d2e0, 60000) {
    spend(ROUTINE);
    if (!step_now()) {
        AR4 = AR6;
        AR5 = 15;
    } else {
        if ((int32_t)--AR5 < 0) {
            process_end();
            return;
        }
        spend(341);
    }
    F0 = random_float(0.19f) + 0.8f;
    never_busy();
    if (object_from_script(c, 0x000C2E06u)) {
        struct object *it = OBJECT(AR6);
        it->kind = 166;
        object_go_to(AR6, AR4);
        it->velocity.y = -0.07f;
        it->angles.z = random_around(1.5f) + 4.5f;
        spend(ROUTINE);
        part_and_motion_with(R0 = 1);
        struct motion *m = MOTION(AR1);
        m->flags |= SIZED;
        m->size = 0.35f;
        m->shade = 128;
        m->draw = 0x8C07D600u;
        puff(4, 5.0f, 92);
        show_in_world(c);
    }
    if (LEAVE) return;
    AR6 = AR4;
    process_sleep(2, 0x8C07D2E0u, 1);
}
PORT(8c07d600, 6100) {
    (void)c;
    spend(ROUTINE);
    if (!paused_by) {
        MOTION(AR1)->shade -= 5;
        MOTION(AR1)->size = F0 = MOTION(AR1)->size + 0.015f;
        part_step_particles(AR0);
    }
    part_shade(AR1);
}
