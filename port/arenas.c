/* An arena is prepared for a match, and what moves in it by itself: thunder and lightning, leaves, sails and lamps.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

enum {                                             /* processes */
    ARENA_IS_READY = 0x8C099420u, LIGHT_FLASHES = 0x8C0996C0u, LIGHTNING = 0x8C099780u, LEAVES_BLOW = 0x8C099A00u,
    LEAVES_LAND = 0x8C099FA0u, HOWLS = 0x8C09A300u, LAMP_FLICKERS = 0x8C09A4E0u, LIGHT_FOLLOWS = 0x8C09A5E0u,
    TURNS_FASTER = 0x8C09AC40u, SWARM = 0x8C09B220u, SWARMS_COME = 0x8C09B500u,
};
enum { STAGE = 11, FOLLOWER = 69, LEAF = 196, LEAF_ON_GROUND, BOLT = 2817, WINDMILL = 2819 };          /* kinds of objects */
enum { MODEL = 0x8C0685E0u, SHOWN = 0x8C067780u };         /* an object from the model AR1, and AR0 into the world: enhancements */

struct arena {
    ref models[2];                                 /* 00: they are read before */
    uint32_t begins;                               /* 08: a routine to call at the end, or 0 */
    ref model;                                     /* 0C */
    ref angles, scripts;                           /* 10: how its parts stand, and what meshes they show in turn; or 0 */
    uint32_t plain;                                /* 18 */
    float unknown[4];                              /* 1C */
    struct vector lamp;                            /* 2C: where the light comes from, */
    float brightness;                              /* 38 */
    uint32_t process;                              /* 3C: a process for each of the two, or 0 */
};
_Static_assert(sizeof(struct arena) == 16 * 4, "an arena is 16 words");

/* ---- before the match --------------------------------------------------------------------------------------------------- */

static void light_numbers(float a, float b, float c, float d) {
    GLOBAL(float, 0x8C337B54u) = a;
    GLOBAL(float, 0x8C337B58u) = b;
    GLOBAL(float, 0x8C337B4Cu) = c;
    GLOBAL(float, 0x8C337B50u) = F0 = d;
}
PORT(8c09ada0, 24) { (void)c; spend(ROUTINE); light_numbers(2.0f, 2.0f, 1.0f, 1.0f); }
/* Arena R0: AR6 is the object. */
static void arena_begins(kr_ctx *c) {
    spend(ROUTINE);
    struct pointers kept = pointers_push();
    arena_words();
    const struct arena *arena = VIEW(struct arena, AR5);
    AR2 = arena->process;
    if (AR2) {
        for (R4 = 1;; R4 = 2) {
            R2 = 16;
            spend(ROUTINE);
            process_create(AR2);
            if (R4 == 2) break;
        }
    }
    R0 = arena->plain;
    scene_is_plain();
    light_numbers(arena->unknown[0], arena->unknown[1], arena->unknown[2], arena->unknown[3]);
    spend(ROUTINE);
    AR0 = effect_light;
    OBJECT(AR0)->flags |= 8;
    struct object *lamp = OBJECT(AR0);
    lamp->position = arena->lamp;
    lamp->brightness = F0 = arena->brightness;
    AR1 = arena->model;
    object_from_model_numbered(c);
    if (LEAVE) return;
    if (FLAGS & ZERO) game_error();
    GLOBAL(ref, 0x8C309A64u) = AR6;
    struct object *stage = OBJECT(AR6);
    stage->kind = STAGE;
    stage->light = effect_light;
    R0 = arena->scripts;
    if (R0) {
        AR1 = R0;
        object_set_scripts();
    }
    R0 = arena->angles;
    if (R0) {
        AR1 = R0;
        AR1 = HALVED(*VIEW(uint32_t, AR1));
        AR0 = stage->parts;
        part_unpack_angles();
    }
    AR0 = AR6;
    spend(ROUTINE);
    list_prepend(list_7170, AR0);
    R0 = arena->begins;
    if (R0) {
        port_call(c, R0);
        if (LEAVE) return;
    }
    R0 = AR6;
    pointers_pop(kept);
    AR6 = R0;
}
PORT(8c0990a0, 400000) { arena_begins(c); }
PORT(8c099420, 400000) {                           /* number R4, as soon as it has been read */
    spend(ROUTINE);
    step_now();
    R0 = GLOBAL(uint32_t, 0x8C31BF40u);
    if (!R0) {
        process_sleep(1, ARENA_IS_READY, 1);
        return;
    }
    R0 = R4;
    arena_begins(c);
    if (!LEAVE) process_return(c);
}
PORT(8c099500, 4000000) {
    spend(ROUTINE);
    AR2 = 0x000C6FCF;
    spend(ROUTINE);
    model_read(c);
    if (LEAVE) return;
    AR0 = AR1;
    AR2 = 0x000C6FD0;
    spend(ROUTINE);
    model_read(c);
}

/* What some arenas begin with: part 1 turns all the time. */
static void turns(float speed) {
    spend(ROUTINE);
    part_and_motion_with(1);
    struct motion *motion = MOTION(AR1);
    motion->spin.y = speed;
    motion->flags = R0 = motion->flags | TURNS;
}
#define dark_from GLOBAL(uint32_t, 0x8C2F71CCu)    /* (guess) */
PORT(8c09b0a0, 100) { (void)c; R0 = 1; turns(-0.050000000745058059692f); }
PORT(8c09b1a0, 100) { (void)c; R0 = 1; turns(-0.00034999998752027750015f); }
PORT(8c09b120, 100) { (void)c; R0 = 1; turns(-0.00034999998752027750015f); dark_from = R0 = 0x60000000; }
PORT(8c099580, 100) { (void)c; R0 = 1; turns(-0.00034999998752027750015f); dark_from = R0 = 0x60000000; }
PORT(8c09b080, 24) { (void)c; spend(ROUTINE); }

/* ---- a storm ---------------------------------------------------------------------------------------------------------------- */

/* The light goes by a list: how bright, and for how many frames, up to a 0. */
PORT(8c0996c0, 300) {
    (void)c;
    spend(ROUTINE);
    if (!step_now()) AR6 = effect_light;
    OBJECT(AR6)->brightness = F0 = *VIEW(float, AR5++);
    R0 = *VIEW(uint32_t, AR5++);
    if (!R0) {
        process_end();
        return;
    }
    process_sleep(R0, LIGHT_FLASHES, 1);
}
PORT(8c099780, 200000) {                           /* now and then there is lightning in the sky, until somebody has won the round */
    spend(ROUTINE);
    if (step_now()) {
        R0 = round_winner;
        if (R0) {
            process_end();
            return;
        }
        spend(ROUTINE);
        never_busy();
        if (!(FLAGS & ZERO)) {
            spend(63);
        } else {
            random_below(R0 = 11);
            R1 = R0 + R0;
            AR3 = R1 + 0x000C6F54;                 /* which picture, and how it lights everything */
            AR1 = R0 + 0x000C6F6A;                 /* and its thunder */
            R0 = *VIEW(uint32_t, AR1);
            ref ar0 = AR0;
            play_from_list(c, SOUNDS_2, R0);
            if (LEAVE) return;
            AR0 = ar0;
            R0 = *VIEW(uint32_t, AR3++);
            port_call(c, 0x8C0686E0u);
            if (LEAVE) return;
            if (!(FLAGS & ZERO)) {
                struct object *bolt = OBJECT(AR6);
                bolt->kind = BOLT;
                F0 = 220.0f;
                bolt->position.x = random_around(F0);
                F0 = 85.0f;
                random_float(F0);
                F0 = -F0 - 30.0f;
                bolt->position.y = F0;
                R0 = R0 >> 16 & MIRRORED;
                bolt->flags = R0 = bolt->flags | R0;
                AR0 = AR6;
                show_flat(list_7180, AR0, 0xC2);
                AR5 = *VIEW(uint32_t, AR3++);
                process_start(LIGHT_FLASHES, 130);
            }
            spend(214);
        }
    }
    R0 = 120;
    spend(ROUTINE);
    random_below(R0);
    R0 = R0 + 1;
    R0 = R0 + 35;
    process_sleep(R0, LIGHTNING, 1);
}

/* ---- leaves -------------------------------------------------------------------------------------------------------------------- */

static int object_from(kr_ctx *c, ref model) {     /* AR0 */
    AR1 = model;
    port_call(c, MODEL);
    return !LEAVE && !(FLAGS & ZERO);
}
#define other_leaves GLOBAL(uint32_t, 0x8C31BBA8u)

/* A swarm of ten comes from where the camera looks, with the wind: F7 is how strong it is, and F6 how strong it gets. */
static int leaf_comes(kr_ctx *c) {
    if (!object_from(c, other_leaves ? 0x0016125B : 0x00161233)) return 0;
    AR6 = AR0;
    struct object *it = OBJECT(AR6);
    it->kind = R0 = LEAF;
    port_call(c, SHOWN);
    if (LEAVE) return 0;
    AR1 = it->parts;
    AR2 = the_camera;
    struct part *part = PART(AR1);
    const struct object *camera = VIEW(struct object, AR2);
    F0 = 0.25f;
    random_around(F0);
    it->angles.y = F0 = F0 - camera->angles.y;
    IR0 = 2 * SELF->local[1] + 14;                 /* two numbers of its own say how far away: from, and how much more */
    F0 = VIEW(float, AR7)[IR0];
    random_float(F0);
    IR0++;
    F0 = VIEW(float, AR7)[IR0] + F0;
    part->position.z = F0;
    F0 = F0 * -0.30000001192092895508f - 1.0f;
    it->position.y = F0;
    F3 = F0 * 6.0f;
    F2 = -camera->angles.y;
    cosine_of(F2);
    it->velocity.x = F0 = F7 * F0;
    F0 = F3 * F0;
    it->position.x = F0 = camera->position.x + F0;
    sine_of(F2);
    it->velocity.z = F0 = F7 * F0;
    F0 = F3 * F0;
    it->position.z = F0 = camera->position.z + F0;
    it->velocity.y = F2 = 0.10000000149011611938f;
    F3 = F7;
    direction_of(F2, F3);
    part->angles.z = F0;
    F3 = part->position.z * 1.2999999523162841797f;
    AR0 = AR1;
    part->flags = R0 = part->flags | 0x4000;
    spend(ROUTINE);
    part_add_particles(AR0, R0 = 10);
    if (FLAGS & ZERO) return 0;
    AR1 = 0x000C6F75;                              /* where each is among the others */
    for (;; spend(65)) {
        struct particle *leaf = EDIT(struct particle, AR0);
        const float *at = VIEW(float, AR1);
        leaf->position = (struct vector){F3 * at[0], F3 * at[1], F3 * at[2]};
        F0 = leaf->position.z;
        AR1 += 3;
        AR0 = leaf->next;
        set_flag(ZERO, !AR0);
        if (!AR0) return 1;
    }
}
PORT(8c099a00, 120000) {
    spend(ROUTINE);
    struct process *self = SELF;
    if (!step_now()) {
        self->number[2] = 1.0f, self->number[3] = 3.0f;
        self->number[4] = 1.0f, self->number[5] = 4.0f;
        self->number[6] = 7.0f, self->number[7] = 5.0f;
        F6 = 0.025000000372529029846f;
        self->number[0] = F7 = F6;
        self->local[1] = R0 = 0;
    } else {
        if (finishing_move) {
            spend(21);
            process_sleep(1, LEAVES_BLOW, 1);
            return;
        }
        spend(589);
    }
    AR0 = 0x000C6F93;
    AR0 = self->local[1] + 0x000C6F93;
    R0 = *VIEW(uint32_t, AR0);
    never_busy();
    if (leaf_comes(c)) {
        R0 = self->local[1] + 1;
        if (R0 == 3) R0 = 0;
        self->local[1] = R0;
    }
    if (LEAVE) return;
    random_chance(R0 = 2);
    if (FLAGS & CARRY) {
        F0 = 0.11999999731779098511f;
        random_around(F0);
        self->number[0] = F0 = self->number[0] + F0;
    }
    F0 = self->number[0];
    F1 = (F6 - F0) * 0.0099999997764825820923f;
    self->number[0] = F0 = F1 + F0;
    F0 = (F0 - F7) * 0.019999999552965164185f;
    F7 = F0 + F7;
    process_sleep(1, LEAVES_BLOW, 1);
}

/* For each object of the world: a leaf that has come down stays on the ground a while, if it isn't too close. */
enum { FALLEN = 0x8C09A040u };
PORT(8c09a040, 120000) {
    spend(ROUTINE);
    struct object *it = OBJECT(AR0);
    R0 = it->kind;
    if (it->kind == LEAF) {
        F0 = it->position.y;
        if (!(0.0f > F0)) {
            AR6 = AR0;
            it->kind = R0 = LEAF_ON_GROUND;
            AR0 = it->parts;
            F0 = PART(AR0)->position.z;
            int stays = !(7.0f > F0);
            if (stays) {
                part_add_motion(AR0);
                stays = !(FLAGS & ZERO);
            }
            if (stays) {
                R1 = other_leaves;
                motion_set_script(AR1, R0 = R1 ? 0x000C6EF1 : 0x000C6EEB);
                struct part *part = PART(AR0);
                part->angles.x = 5.782999992370605f;
                part->angles.z = F0 = 0.0f;
                AR0 = part->particles;
                particles_lie_down();
                object_stand_still(AR6);
                it->position.y = F0 = 0.0f;
            } else {
                object_free_quietly(AR6);
            }
        }
    } else if (it->kind == LEAF_ON_GROUND) {
        AR0 = it->parts;
        AR1 = PART(AR0)->motion;
        motion_step(c, AR0, AR1);
        if (LEAVE) return;
    }
    set_flag(CARRY, 0);
}
PORT(8c099fa0, 300000) {
    spend(ROUTINE);
    if (step_now()) {
        AR0 = world_objects;
        R0 = FALLEN;
        list_each(c, AR0, R0);
        if (LEAVE) return;
        spend(24);
    }
    process_sleep(1, LEAVES_LAND, 1);
}

/* Up to four swarms of twenty, each for as long as it has been told; the fourth is the longest. */
#define swarms GLOBAL(int8_t, 0x8C31BF44u)
enum { IN_A_SWARM = 20 };
PORT(8c09b220, 700000) {
    spend(ROUTINE);
    struct process *self = SELF;
    if (!step_now()) {
        int32_t frames = swarms * 200;
        float higher = (float)swarms * 4.0f;
        for (int i = 0; i < IN_A_SWARM; i++) {
            object_from(c, 0x0015D9FF);
            if (LEAVE) return;
            struct object *it = OBJECT(AR0);
            it->kind = R0 = LEAF;
            self->local[i] = AR0;
            if (FLAGS & ZERO) break;
            AR1 = it->parts;
            PART(AR1)->flags = R0 = (PART(AR1)->flags | 0x400) & ~0x80u;
            port_call(c, SHOWN);
            it->position.x = random_around(F0 = 7.0f);
            it->position.z = random_around(F0 = 7.0f);
            it->position.y = random_float(F0 = 4.0f) - higher;
            it->velocity.y = random_float(F0 = 0.10000000149011611938f) + 0.019999999552965164185f;
            it->velocity.x = random_float(F0 = 0.0099999997764825820923f) + 0.0099999997764825820923f;
            it->velocity.z = random_float(F0 = 0.0030000000260770320892f) + 0.0010000000474974513054f;
            if (i < IN_A_SWARM - 1) spend(130);
        }
        R5 = (uint32_t)frames;
    } else {
        for (int i = 0; i < IN_A_SWARM; i++) {
            AR0 = self->local[i];
            if (AR0 && VIEW(struct object, AR0)->position.y > 0.0f) {
                object_free(AR0);
                self->local[i] = 0;
            }
            if (i < IN_A_SWARM - 1) spend(32);
        }
        if ((int32_t)--R5 <= 0) {
            swarms = (int8_t)(swarms - 1);
            for (int i = 0; i < IN_A_SWARM; i++) {
                AR0 = self->local[i];
                object_free(AR0);
                if (i < IN_A_SWARM - 1) spend(14);
            }
            process_end();
            return;
        }
        spend(113);
    }
    process_sleep(1, SWARM, 1);
}
PORT(8c09b500, 8200) {
    (void)c;
    spend(ROUTINE);
    if (!step_now()) {
        swarms = 0;
    } else {
        if (finishing_move) {
            process_end();
            return;
        }
        if (swarms > 3) {
            spend(19);
        } else {
            process_start(SWARM, LEAF);
            swarms = (int8_t)(swarms + 1);
            spend(28);
        }
    }
    process_sleep(1, SWARMS_COME, 1);
}

/* ---- other things ----------------------------------------------------------------------------------------------------------------- */

PORT(8c09a200, 60000) {                            /* it stands in the distance, and there is a sound now and then */
    spend(ROUTINE);
    if (object_from(c, 0x00160633)) {
        struct object *it = OBJECT(AR0);
        it->spin.y = 0.00069999997504055500031f;
        it->kind = R0 = WINDMILL;
        spend(ROUTINE);
        list_prepend(list_7170, AR0);
        AR0 = it->parts;
        AR1 = 0x001620F2;
        AR1 = HALVED(*VIEW(uint32_t, AR1));
        part_unpack_angles();
    }
    if (!LEAVE) process_start(HOWLS, 0);
}
enum { HOWL = 104 };
PORT(8c09a300, 100000) {
    spend(ROUTINE);
    if (step_now()) {
        random_chance(R0 = 400);
        if (FLAGS & CARRY) {
            spend(38);
        } else {
            play_from_list(c, SOUNDS_2, R0 = HOWL);
            if (LEAVE) return;
            spend(45);
        }
    }
    random_word();
    TESTED = R0 = (R0 & 127) + 540;
    process_sleep(R0, HOWLS, 1);
}
PORT(8c09a3e0, 100000) {
    spend(ROUTINE);
    if (paused_by) return;
    R0 = PART(AR0)->flags;
    TESTED = R0 & 0x2000;
    if (TESTED) return;
    struct pointers kept = pointers_push();
    uint32_t registers[7];
    spend(ROUTINE);
    for (unsigned i = 0; i < 7; i++) registers[i] = (&R1)[i];
    play_from_list(c, SOUNDS_2, R0 = HOWL);
    if (LEAVE) return;
    spend(ROUTINE);
    for (unsigned i = 0; i < 7; i++) (&R1)[i] = registers[i];
    pointers_pop(kept);
}
/* The light of the object AR6 flickers by a list with a 0 at its end. */
#define FLICKER 0x000C6F96
PORT(8c09a4a0, 8000) { (void)c; spend(ROUTINE); AR6 = OBJECT(AR6)->light; process_start(LAMP_FLICKERS, 43); }
PORT(8c09a4e0, 100) {
    (void)c;
    spend(ROUTINE);
    if (!step_now()) AR4 = FLICKER;
    while ((F0 = *VIEW(float, AR4++)) == 0.0f) {
        AR4 = FLICKER;
        spend(19);
    }
    OBJECT(AR6)->brightness = F0;
    process_sleep(1, LAMP_FLICKERS, 1);
}
PORT(8c09ac40, 100) {                              /* part 1 begins to turn after a second, and gets faster for twelve */
    (void)c;
    spend(ROUTINE);
    uint32_t step = step_now();
    if (!step) {
        part_and_motion_with(R0 = 1);
        MOTION(AR1)->flags = R0 = MOTION(AR1)->flags | TURNS;
        AR4 = AR0;
        AR5 = AR1;
        process_sleep(60, TURNS_FASTER, 1);
        return;
    }
    if (step == 1) {
        R4 = 120;
    } else {
        if ((int32_t)--R4 <= 0) {
            process_end();
            return;
        }
        spend(36);
    }
    MOTION(AR5)->spin.z = F0 = MOTION(AR5)->spin.z + 0.0010000000474974513054f;
    process_sleep(6, TURNS_FASTER, 2);
}

/* The object with its velocity at AR2 goes after the point AR3, or rather after one beside it: the first three numbers of
 * the process say where that is. */
void goes_after(ref object, float pull, float most) {
    AR1 = GLOBAL(ref, 0x8C315538u);
    AR2 = AR7 + offsetof(struct process, local) / 4;
    AR0 = scratch_a;
    rotate_and_add(VECTOR(AR0), VIEW(struct rotation, AR1), VIEW(struct vector, AR2), VIEW(struct vector, AR3));
    AR1 = AR0;
    AR2 = object + offsetof(struct object, position) / 4;
    vector_subtract(VECTOR(AR0), VIEW(struct vector, AR1), VIEW(struct vector, AR2));
    AR1 = AR0;
    F0 = pull;
    vector_scale();
    AR1 = AR0;
    AR2 = object + offsetof(struct object, velocity) / 4;
    vector_subtract(VECTOR(AR0), VIEW(struct vector, AR1), VIEW(struct vector, AR2));
    AR1 = AR0;
    F0 = most;
    spend(ROUTINE);
    vector_limit(VECTOR(AR0), VIEW(struct vector, AR1), F0);
    AR1 = AR0;
    AR2 = object + offsetof(struct object, velocity) / 4;
    AR0 = AR2;
    vector_add(VECTOR(AR0), VIEW(struct vector, AR1), VIEW(struct vector, AR2));
}
/* A lantern for the fighter that R4 says: it is his light and floats beside him. */
#define fighters_lights (&GLOBAL(ref, 0x8C21FD64u))
PORT(8c09a5e0, 90000) {
    spend(ROUTINE);
    struct process *self = SELF;
    if (!step_now()) {
        self->number[1] = -2.0999999046325683594f;
        self->number[2] = F0 = -0.25f;
        AR1 = 0x00161BC3;
        object_from_model_numbered(c);
        if (LEAVE) return;
        if (FLAGS & ZERO) {
            process_end();
            return;
        }
        struct object *it = OBJECT(AR6);
        it->kind = FOLLOWER;
        it->flags = R0 = it->flags | 0x80;
        it->spin.y = F0 = 0.0099999997764825820923f;
        part_and_motion_with(R0 = 2);
        PART(AR0)->flags = R0 = PART(AR0)->flags | 0x1400;
        AR5 = AR0;
        MOTION(AR1)->shade = R0 = 128;
        MOTION(AR1)->draw = R0 = 0x8C167BA0u;
        AR0 = AR6;
        spend(ROUTINE);
        list_prepend(list_7174, AR0);
        int second = R4 == 2;
        self->number[0] = second ? 1.2000000476837158203f : -1.2000000476837158203f;
        PART(AR5)->angles.z = second ? 5.5329999923706054688f : 0.64999997615814208984f;
        self->local[3] = R0 = second ? 0x000C58BE : 0x000C58BD;
        port_edit(0x8C21FD64u, 8);
        fighters_lights[second] = AR6;
    }
    AR4 = self->local[3];
    AR4 = *VIEW(ref, AR4);
    if (AR4) {
        OBJECT(AR4)->light = AR6;
        OBJECT(AR6)->brightness = F0 = 0.5f;
        AR3 = AR4 + offsetof(struct object, position) / 4;
        goes_after(AR6, 0.10000000149011611938f, 0.019999999552965164185f);
    }
    process_sleep(1, LIGHT_FOLLOWS, 1);
}
