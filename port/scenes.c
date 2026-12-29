/* What the fatalities are made of: who speaks, parts that come and go, how one is turned to another, what is thrown and
 * where it lands, and bursts and smoke by script.
 *
 * The second fatality of most characters is a scene with a process of its own, the director. It keeps the two who are in
 * it in its own words 13 and 14, and in AR4 and AR5 while it runs.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "effects.h"
#include "scenes.h"

#define first_in_world GLOBAL(ref, 0x8C309A7Cu)     /* the first object on each of these lists */
#define first_in_7174  GLOBAL(ref, 0x8C309A9Cu)
#define first_in_7178  GLOBAL(ref, 0x8C309A8Cu)
#define first_in_717c  GLOBAL(ref, 0x8C309A3Cu)

static inline ref after(ref object) { return *VIEW(ref, object); }

/* ---- bursts, and smoke by script ------------------------------------------------------------------------------- */

/* Bursts by the script R1 at the place AR1. */
void bursts_at(uint32_t routine) {
    uint32_t r4 = R4;
    ref ar0 = AR0, ar4 = AR4, ar5 = AR5;
    AR4 = AR6;
    AR5 = R1;
    R4 = 193;
    process_start(routine, 192);
    if (!(FLAGS & CARRY)) {
        struct process *p = EDIT(struct process, AR0);
        p->place = *VIEW(struct vector, AR1);
        p->velocity = (struct vector){0.0f, 0.0f, 0.0f};
        F0 = 0.0f;
    }
    AR0 = ar0;
    AR4 = ar4;
    AR5 = ar5;
    R4 = r4;
}
PORT(8c1066c0, 8200) { (void)c; spend(ROUTINE); bursts_at(BURSTS); }
void bursts_if_few(void) {
    spend(ROUTINE);
    if (live_count > 56) return;
    bursts_at(0x8C152120u);
}
PORT(8c106800, 8200) { (void)c; bursts_if_few(); }

/* The picture is to have a process of its own: for process_call. */
static void picture_ready(kr_ctx *c) {
    spend(ROUTINE);
    AR0 = OBJECT(AR6)->parts;
    PART(AR0)->number = R0 = 1;
    AR0 = AR6;
    object_number_parts(AR0);
    if (!(FLAGS & ZERO)) object_add_motions(AR0);
    if (FLAGS & ZERO) {
        vanish();
        return;
    }
    shade_from_process();
    process_return(c);
}
PORT(8c106980, 60000) { picture_ready(c); }
/* How fast it turns (R1), and how large it is (R2). */
static void picture_turns(void) {
    spend(ROUTINE);
    struct motion *m = picture(CLOSE, SIZED | TURNS, F2);
    m->spin.z = F1;
    R0 = m->flags;
}
PORT(8c106a40, 24) { (void)c; picture_turns(); }

/* It goes on until its script is over, and fades. */
static void picture_goes_on(void);
static void picture_gone(void) {
    spend(ROUTINE);
    R0 = OBJECT(AR6)->parts;
    if (R0) picture_goes_on();
    else vanish();
}
static void picture_goes_on(void) {
    spend(ROUTINE);
    if (step_now()) {
        AR0 = OBJECT(AR6)->parts;
        if (!AR0) {
            vanish();
            return;
        }
        AR1 = PART(AR0)->motion;
        R0 = MOTION(AR1)->flags;
        if (R0 & SCRIPT_OVER) fades(51);
        picture_gone();
        return;
    }
    step_particles();
    process_sleep(1, 0x8C106BA0u, 1);
}
PORT(8c106ba0, 20000) { (void)c; picture_goes_on(); }
PORT(8c106cc0, 20000) { (void)c; picture_gone(); }

/* Its particles fall faster and faster. What becomes of those that reach the ground, and of the picture, differs. */
struct falling {
    uint32_t routine, step;                        /* where it goes on */
    float faster;
    int lands;                                     /* those on the ground are gone */
    int alone, fades;
    unsigned turn, again;
};
static void particles_fall(const struct falling *how) {
    R0 = PART(AR0)->particles;
    if (!R0) return;
    for (;; spend(how->turn)) {
        AR1 = R0;
        struct particle *p = EDIT(struct particle, AR1);
        p->velocity.y = F1 = p->velocity.y + how->faster;
        F0 = OBJECT(AR6)->position.y + p->position.y;
        if (how->lands) {
            ref ar2 = AR2;
            AR2 = p->next;
            if (!(0.0f > F0)) part_drop_particle();
            R0 = AR2;
            AR2 = ar2;
        } else {
            R0 = p->next;
        }
        if (!R0) return;
    }
}
static void picture_falls(const struct falling *how, uint32_t step) {
    if (step) {
        AR0 = OBJECT(AR6)->parts;
        set_flag(ZERO, !AR0);
        if (AR0) {
            if (how->alone) R0 = PART(AR0)->flags |= ALONE;
            particles_fall(how);
            if (how->fades) {
                AR0 = OBJECT(AR6)->parts;
                AR1 = PART(AR0)->motion;
                R0 = MOTION(AR1)->flags;
                if (R0 & SCRIPT_OVER) fades(51);
            }
            R0 = OBJECT(AR6)->parts;
        }
        if (!AR0 || !R0) {
            vanish();
            return;
        }
        spend(how->again);
    }
    step_particles();
    process_sleep(1, how->routine, how->step);
}
static const struct falling
    fading = {.routine = 0x8C106E00u, .step = 1, .faster = 0.01f, .fades = 1, .turn = 32, .again = 154},
    splashing = {.routine = 0x8C107320u, .step = 2, .faster = 0.01f, .lands = 1, .turn = 65, .again = 147},
    dripping = {.routine = 0x8C1075C0u, .step = 2, .faster = 0.005f, .lands = 1, .turn = 65, .again = 147},
    falling = {.routine = 0x8C107A60u, .step = 1, .faster = 0.007f, .alone = 1, .fades = 1, .turn = 32, .again = 158};
static void picture_fades(void) { spend(ROUTINE); picture_falls(&fading, step_now()); }
static void picture_sinks(void) { spend(ROUTINE); picture_falls(&falling, step_now()); }
PORT(8c106e00, 60000) { (void)c; picture_fades(); }
PORT(8c107a60, 60000) { (void)c; picture_sinks(); }
static void picture_splashes(kr_ctx *c, const struct falling *how) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (!step) {
        process_call(c, picture_ready, how->routine, 1);
        return;
    }
    if (step == 1) {
        F1 = 1.0f;
        F2 = 0.7f;
        picture_turns();
        AR0 = OBJECT(AR6)->parts;
        PART(AR0)->flags = R0 = PART(AR0)->flags | ALONE;
        AR1 = PART(AR0)->motion;
        MOTION(AR1)->spin.z = F1;
        step = 0;
    }
    picture_falls(how, step);
}
PORT(8c107320, 60000) { picture_splashes(c, &splashing); }
PORT(8c1075c0, 60000) { picture_splashes(c, &dripping); }
/* Those that begin with a turn and a size, and go on in one of the above. */
static int picture_begins(kr_ctx *c, uint32_t routine, float spin, float size) {
    spend(ROUTINE);
    if (!step_now()) {
        process_call(c, picture_ready, routine, 1);
        return 0;
    }
    F1 = spin;
    F2 = size;
    picture_turns();
    return 1;
}
PORT(8c106ac0, 60000) { if (picture_begins(c, 0x8C106AC0u, 0.0f, 1.0f)) picture_goes_on(); }
PORT(8c106d20, 60000) { if (picture_begins(c, 0x8C106D20u, 1.0f, 1.0f)) picture_fades(); }
PORT(8c107860, 60000) { if (picture_begins(c, 0x8C107860u, 1.0f, 0.6f)) picture_sinks(); }
PORT(8c107960, 60000) { if (picture_begins(c, 0x8C107960u, 0.0f, 0.15f)) picture_sinks(); }
PORT(8c107c40, 60000) { if (picture_begins(c, 0x8C107C40u, 0.1f, 0.6f)) picture_sinks(); }

/* The arcade had three of each, for when it was busy. */
void fan_spatters(void) {
    spend(ROUTINE);
    uint32_t r4 = R4;
    ref ar0 = AR0, ar5 = AR5;
    AR4 = AR6;
    AR5 = 0x000C9E88;
    F0 = 0.75f;
    never_busy();
    R4 = 193;
    process_start(BURSTS, 192);
    if (!(FLAGS & CARRY)) {
        struct process *p = EDIT(struct process, AR0);
        p->place.x = random_around(0.76f) + 0.0f;
        p->place.y = random_around(0.86f) + -2.0f;
        p->place.z = F1 = random_around(0.36f) + 12.25f;
        p->velocity = (struct vector){0.0f, 0.0f, 0.0f};
        F0 = 0.0f;
    }
    AR0 = ar0;
    AR5 = ar5;
    R4 = r4;
}
PORT(8c106fe0, 8200) { (void)c; fan_spatters(); }
void fountain(void) {
    spend(ROUTINE);
    uint32_t r4 = R4;
    ref ar5 = AR5;
    AR4 = AR6;
    AR5 = 0x000C9EC4;
    F0 = 0.75f;
    never_busy();
    R4 = 193;
    process_start(BURSTS, 192);
    AR5 = ar5;
    R4 = r4;
}
PORT(8c107200, 8200) { (void)c; fountain(); }

/* ---- sounds ---------------------------------------------------------------------------------------------------- */

/* The director speaks for one of the two: in the voice of the character that is, or of nobody. */
static void speaks_for(unsigned which) {
    spend(ROUTINE);
    ref he = SELF->local[which];
    uint32_t kind = OBJECT(he)->kind;
    SELF->character = kind == 1 ? character_1 : kind == 2 ? character_2 : he;
}
PORT(8c10ae60, 24) { (void)c; speaks_for(FIRST); }
PORT(8c10af20, 24) { (void)c; speaks_for(SECOND); }
void first_speaks(kr_ctx *c) { spend(ROUTINE); speaks_for(FIRST); play_voice(c); }
void second_speaks(kr_ctx *c) { spend(ROUTINE); speaks_for(SECOND); play_voice(c); }
PORT(8c1086a0, 100000) { first_speaks(c); }
PORT(8c108660, 100000) { second_speaks(c); }

/* A sound from the scenes' own list. Some of them are not played twice in a row. */
#define sound_time GLOBAL(uint32_t, 0x8C337AF8u)
#define sound_last GLOBAL(uint32_t, 0x8C337AFCu)
void scene_sound(kr_ctx *c) {
    spend(ROUTINE);
    if ((R0 == 25 || R0 == 23 || R0 - 5 <= 4) && R0 == sound_last) {
        if ((int32_t)sound_time <= (int32_t)(frames_passed + 1)) return;
    } else {
        sound_time = frames_passed;
        sound_last = R0;
    }
    int32_t at = (int32_t)(2 * R0);
    if ((int32_t)R0 < 0) return;
    int32_t number = *(const int16_t *)port_view(0x8C327F88u + (uint32_t)at);
    play_sound(c, number);
}
PORT(8c12fde0, 100000) { scene_sound(c); }
void sound_1_or_2(kr_ctx *c) {
    spend(ROUTINE);
    R0 = random_below(2) + 1;
    scene_sound(c);
}
PORT(8c1086e0, 100000) { sound_1_or_2(c); }
void sound_66_to_69(kr_ctx *c) {
    spend(ROUTINE);
    R0 = random_below(4) + 66;
    scene_sound(c);
}
PORT(8c108720, 100000) { sound_66_to_69(c); }
#define landed_at    GLOBAL(uint32_t, 0x8C337AF0u)
#define landed_count GLOBAL(int32_t, 0x8C337AF4u)
static void lands_loudly(kr_ctx *c) {              /* once a frame */
    spend(ROUTINE);
    if (landed_at == frames_passed) {
        if (++landed_count > 0) return;
    } else {
        landed_at = frames_passed;
        landed_count = 0;
    }
    R0 = random_below(4) + 5;
    scene_sound(c);
}
PORT(8c108760, 100000) { lands_loudly(c); }
static void end_by_itself(void) { spend(ROUTINE); process_end_self(); }
PORT(8c108800, 100000) {                              /* one, and then others, seventeen in all */
    spend(ROUTINE);
    uint32_t step = step_now();
    if (!step) {
        R0 = 21;
        scene_sound(c);
        process_sleep(17, 0x8C108800u, 1);
        return;
    }
    if (step == 1) {
        AR4 = 15;
    } else {
        if ((int32_t)--AR4 < 0) {
            end_by_itself();
            return;
        }
        spend(36);
    }
    R0 = random_below(3) + 11;
    scene_sound(c);
    process_sleep(6, 0x8C108800u, 2);
}
PORT(8c108920, 100000) {                              /* one again and again, with waits from a list */
    spend(ROUTINE);
    if (step_now()) {
        R0 = 10;
        scene_sound(c);
        spend(51);
    } else {
        AR4 = 0x000C9FBE;
    }
    R0 = *VIEW(uint32_t, AR4++);
    if (R0) process_sleep(R0, 0x8C108920u, 1);
    else end_by_itself();
}

/* Whose scene it is, and who else is in it. */
void director_begins(void) { spend(ROUTINE); SELF->local[FIRST] = AR4; SELF->local[SECOND] = AR5; }
PORT(8c0d3120, 24) { (void)c; director_begins(); }
void director_again(void) { spend(ROUTINE); AR4 = SELF->local[FIRST]; AR5 = SELF->local[SECOND]; }
PORT(8c0d3160, 24) { (void)c; director_again(); }
PORT(8c0d37e0, 48) {                               /* F0: how far the line through the two fighters passes from the middle of
                                                      the arena, squared. Nobody calls it */
    (void)c;
    spend(ROUTINE);
    float f1 = F1, f2 = F2, f3 = F3;
    const struct vector *one = &OBJECT(fighter_1)->position, *other = &OBJECT(fighter_2)->position;
    float x = one->x - other->x, z = other->z - one->z;
    F0 = other->z * x + other->x * z;
    divide_of(F0 * F0, z * z + x * x);
    F1 = f1;
    F2 = f2;
    F3 = f3;
}

/* ---- the two --------------------------------------------------------------------------------------------------- */

/* The vector AR0 keeps its direction and becomes as long as R2 says. */
void vector_long(void) {
    spend(ROUTINE);
    float as_long = F2;
    vector_normalize();
    F2 = as_long;
    struct vector *v = VECTOR(AR0);
    v->x = v->x * F2;
    v->y = v->y * F2;
    v->z = F1 = v->z * F2;
}
PORT(8c10cf20, 200) { (void)c; vector_long(); }
void vector_about(void) {
    spend(ROUTINE);
    struct vector *v = VECTOR(AR0);
    v->x = v->x + random_around(F2);
    v->y = v->y + random_around(F2);
    F0 = random_around(F2);
    v->z = F0 = v->z + F0;
}
PORT(8c10cfc0, 200) { (void)c; vector_about(); }

/* If one of them stands too far out, both glide towards the middle of the arena in 20 frames, and the camera with them.
 * For process_call. */
void to_the_middle(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        F0 = 0.0f;
        OBJECT(AR4)->velocity = OBJECT(AR5)->velocity = (struct vector){0.0f, 0.0f, 0.0f};
        AR0 = the_camera;
        OBJECT(AR0)->velocity = (struct vector){0.0f, 0.0f, 0.0f};
        process_return(c);
        return;
    }
    R0 = fighter_1;
    R1 = AR5 == R0 ? character_1 : character_2;
    if (R1 > 14) R1 = 14;
    AR1 = 0x000CA024 + R1;                         /* how much room each needs */
    struct object *one = OBJECT(AR5), *other = OBJECT(AR4);
    F1 = one->position.x * one->position.x;
    F0 = one->position.z * one->position.z;
    F1 = F0 + F1;
    F2 = other->position.x * other->position.x;
    F0 = other->position.z * other->position.z;
    F2 = F0 + F2;
    if (F1 > F2) F2 = F1;
    root_of(F2);
    F2 = F0;
    F1 = arena_radius;
    R0 = (uint32_t)the_arena;
    if (R0 == 7) F1 = F1 - 2.5f;
    F1 = F1 - *VIEW(float, AR1);
    if (!(F1 > F2)) {
        one->velocity = (struct vector){-one->position.x, 0.0f, -one->position.z};
        F2 = (F2 - F1) * 0.05f;
        AR0 = AR5 + offsetof(struct object, velocity) / 4;
        vector_long();
        other->velocity = one->velocity;
        AR0 = the_camera;
        OBJECT(AR0)->velocity = one->velocity;
        F0 = one->velocity.z;
    }
    process_sleep(20, 0x8C108A00u, 1);
}
PORT(8c108a00, 600) { to_the_middle(c); }

/* The process of the second one goes on with a list: a routine, and what AR3 is to be for it. */
void second_goes_on(uint32_t list) {
    spend(ROUTINE);
    AR3 = SELF->local[SECOND];
    process_find_id(R0 = OBJECT(AR3)->kind);
    AR3 = HALVED(list);
    AR1 = *VIEW(uint32_t, AR3++);
    spend(ROUTINE);
    process_restart();
}
PORT(8c108ca0, 8200) { second_goes_on(c->r[4]); }
void first_in_dust(kr_ctx *c) {
    spend(ROUTINE);
    float f3 = F3, f4 = F4;
    ref ar1 = AR1, ar6 = AR6;
    AR6 = SELF->local[FIRST];
    motions_start_over();
    parts_find_places(c);
    if (LEAVE) return;
    motion_with(R0 = 3);
    F3 = MOTION(AR1)->place.x;
    F4 = MOTION(AR1)->place.z;
    dust_at();
    AR6 = ar6;
    AR1 = ar1;
    F4 = f4;
    F3 = f3;
}
PORT(8c108d40, 60000) { first_in_dust(c); }
static void let_go_of_kind(void) {
    spend(ROUTINE);
    AR0 = AR0 + 0x000C58BC;
    *EDIT(uint32_t, AR0) = R0 = 0;
}
PORT(8c108f80, 24) { (void)c; let_go_of_kind(); }
void first_let_go(void) { spend(ROUTINE); AR0 = OBJECT(AR4)->kind; let_go_of_kind(); }
PORT(8c108f40, 48) { (void)c; first_let_go(); }
void is_gone(ref fighter) {
    spend(ROUTINE);
    AR0 = OBJECT(fighter)->kind;
    let_go_of_kind();
    object_free(AR0 = fighter);
}
PORT(8c108e80, 20000) { (void)c; is_gone(AR4); }
PORT(8c108ee0, 20000) { (void)c; is_gone(AR5); }
PORT(8c108fe0, 200) {                              /* a bright light for three frames */
    (void)c;
    spend(ROUTINE);
    if (step_now()) {
        end_by_itself();
        return;
    }
    glow_add(0x808080);
    process_sleep(3, 0x8C108FE0u, 1);
}
void processes_stop(uint32_t id) {          /* R1 stays */
    spend(ROUTINE);
    uint32_t r1 = R1;
    process_kill_id(id);
    R1 = r1;
}
PORT(8c109080, 36100) { (void)c; processes_stop(R0); }

void gets_there(kr_ctx *c) {
    spend(ROUTINE);
    struct object *it = OBJECT(AR6);
    if (step_now()) {
        F0 = 0.0f;
        it->velocity = (struct vector){0.0f, 0.0f, 0.0f};
        process_return(c);
        return;
    }
    F5 = F4 - it->position.x;
    F6 = F1 - it->position.y;
    F7 = F2 - it->position.z;
    F0 = (float)(int32_t)R3;
    inverse_of(F0);
    F5 = F5 * F0;
    F6 = F6 * F0;
    F7 = F0 * F7;
    it->velocity = (struct vector){F5, F6, F7};
    process_sleep(R3, 0x8C1090E0u, 1);
}
PORT(8c1090e0, 200) { gets_there(c); }

/* Which kind of body the character has: 0 a woman's, 2 Raiden's, 1 the others'. Zero is set for the first. */
static void body_of(ref first) {
    spend(ROUTINE);
    R1 = character_1;
    R0 = fighter_1;
    REGISTER(0x8C2F312Cu) = R0 == first;
}
static void body_kind(uint32_t r1) {
    spend(ROUTINE);
    if (!REGISTER(0x8C2F312Cu)) R1 = character_2;
    int woman = R1 == SONYA || R1 == TANYA || R1 == KITANA || R1 == MILEENA;
    R0 = woman ? 0 : R1 == RAIDEN ? 2 : 1;
    set_flag(ZERO, woman);
    R1 = r1;
}
void first_body(void) { uint32_t r1 = R1; body_of(AR4); body_kind(r1); }
PORT(8c10afe0, 48) { (void)c; first_body(); }
void second_body(void) { uint32_t r1 = R1; body_of(AR5); body_kind(r1); }
PORT(8c10b040, 48) { (void)c; second_body(); }
PORT(8c10b0a0, 24) { (void)c; uint32_t r1 = stack_pop(); body_kind(r1); }

/* Is the first one's character on a list? Zero is set if so. */
static void character_of_first(void) {
    spend(ROUTINE);
    R0 = fighter_1;
    R1 = AR4 == R0 ? character_1 : character_2;
}
PORT(8c10b3a0, 24) { (void)c; character_of_first(); }
static void on_list(void) {                        /* R1 on the list AR1, which ends with -1 */
    spend(ROUTINE);
    for (ref at = AR1;; spend(24)) {
        TESTED = *VIEW(uint32_t, at++);
        if (TESTED == R1) {
            set_flag(ZERO, 1);
            return;
        }
        if (*VIEW(int32_t, at) < 0) break;
    }
    set_flag(ZERO, 0);
}
PORT(8c10b2e0, 800) { (void)c; on_list(); }
void first_on_list(ref list) {
    spend(ROUTINE);
    character_of_first();
    AR1 = list;
    on_list();
}
PORT(8c10b160, 800) { (void)c; first_on_list(0x000CA09E); }
PORT(8c10b1a0, 800) { (void)c; first_on_list(0x000CA0A6); }
PORT(8c10b1e0, 800) { (void)c; first_on_list(0x000CA0A9); }
PORT(8c10b220, 800) { (void)c; first_on_list(0x000CA0AB); }
PORT(8c10b260, 800) { (void)c; first_on_list(0x000CA0B1); }
PORT(8c10b2a0, 800) { (void)c; first_on_list(0x000CA0B3); }

/* ---- animations of the two ------------------------------------------------------------------------------------- */

/* The object R4 is turned like R5, and stands where that stands. */
void turned_like(ref object, ref other) {
    spend(ROUTINE);
    struct object *o = OBJECT(object);
    const struct object *as = VIEW(struct object, other);
    R1 = as->flags & MIRRORED;
    o->flags = (o->flags & ~(uint32_t)MIRRORED) | R1;
    o->angles = as->angles;
    F0 = o->angles.z;
}
PORT(8c10bc60, 24) { turned_like(AR4, AR5); c->r[0] = R1; }
void stands_like(ref object, ref other) {
    spend(ROUTINE);
    OBJECT(object)->position.x = OBJECT(other)->position.x;
    OBJECT(object)->position.z = F0 = OBJECT(other)->position.z;
}
PORT(8c10bce0, 24) { (void)c; stands_like(AR4, AR5); }
void turns_towards(kr_ctx *c) {
    spend(ROUTINE);
    ref ar0 = AR0, ar1 = AR1, ar2 = AR2;
    uint32_t r1 = R1;
    int part = 1.0f > F6;
    AR1 = AR1 + offsetof(struct object, position) / 4;
    if (part) {
        AR0 = 0x000CA179;
        AR2 = AR6 + offsetof(struct object, position) / 4;
    } else {
        AR0 = AR6 + offsetof(struct object, angles) / 4;
        AR2 = AR0 - 3;
    }
    angles_towards(c);
    if (LEAVE) return;
    if (part) {
        struct vector *way = VECTOR(AR0);
        way->z = F0 = 0.0f;
        AR1 = AR0;
        AR2 = AR6 + offsetof(struct object, angles) / 4;
        vector_subtract(way, way, VECTOR(AR2));
        angles_half(AR0);
        way->x = way->x * F6;
        way->y = F6 * way->y;
        way->z = F6 * way->z;
        vector_add(VECTOR(AR2), VECTOR(AR2), way);
        angles_whole(AR2);
        R1 = r1;
    }
    AR2 = ar2;
    AR1 = ar1;
    AR0 = ar0;
}
PORT(8c10d260, 1000) { turns_towards(c); }

/* AR6 changes to the first picture of the animation AR4, by itself or as those do that move at the same time. The
 * director gets his two back after it. */
static void blend_on(kr_ctx *c) { port_go_on(c, 0x8C097020u); }
static void is_first_picture(kr_ctx *c) {
    OBJECT(AR6)->animation = AR4;
    OBJECT(AR6)->frame = (int32_t)(R0 = 0);
    AR4 = SELF->local[FIRST];
    AR5 = SELF->local[SECOND];
    process_return(c);
}
void changes_to(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        is_first_picture(c);
        return;
    }
    R5 = 0;
    F6 = 0.199f;
    F7 = 0.2f;
    AR5 = 0;
    process_call(c, blend_into, 0x8C10B4E0u, 1);
}
PORT(8c10b4e0, 60000) { changes_to(c); }
static void changes_with(kr_ctx *c) {              /* AR5 is called every frame */
    spend(ROUTINE);
    if (step_now()) {
        is_first_picture(c);
        return;
    }
    F6 = 0.199f;
    F7 = 0.2f;
    R5 = 0;
    process_call(c, blend_on, 0x8C10B680u, 1);
}
#define ON_GROUND 0x8C10BA40u
PORT(8c10ba40, 24) { (void)c; spend(ROUTINE); OBJECT(AR6)->position.y = F0 = OBJECT(AR6)->ground; }
PORT(8c10b680, 60000) { changes_with(c); }
PORT(8c10b620, 60000) { spend(ROUTINE); AR5 = 0; changes_with(c); }
void changes_on_ground(kr_ctx *c) { spend(ROUTINE); AR5 = ON_GROUND; changes_with(c); }
PORT(8c10b640, 60000) { changes_on_ground(c); }
void changes_by(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        is_first_picture(c);
        return;
    }
    R5 = 0;
    R7 = R6;
    AR5 = 0;
    process_call(c, blend_into, 0x8C10B7C0u, 1);
}
PORT(8c10b7c0, 60000) { changes_by(c); }
void changes_on_ground_by(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        is_first_picture(c);
        return;
    }
    AR5 = ON_GROUND;
    R7 = R6;
    R5 = 0;
    process_call(c, blend_on, 0x8C10B900u, 1);
}
PORT(8c10b900, 60000) { changes_on_ground_by(c); }
void faces_him(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        AR6 = AR4;
        AR4 = 0x0014D17D;
        process_call(c, changes_to, 0x8C10B3E0u, 1);
        return;
    }
    AR6 = AR4;
    turned_like(AR4, AR5);
    process_return(c);
}
PORT(8c10b3e0, 330000) { faces_him(c); }

/* The process of the first one lets him glide to where the other stands before him, as near as R6 says, in ten frames. */
void comes_near(void) {
    spend(ROUTINE);
    process_find_id(R0 = OBJECT(AR4)->kind);
    EDIT(struct process, AR0)->r6 = R6;
    AR1 = 0x8C10BB00u;
    spend(2 * ROUTINE);
    process_restart();
}
PORT(8c10ba80, 10000) { (void)c; comes_near(); }
PORT(8c10bb00, 1000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step == 1 && --R5) {
        spend(47);
    } else if (step) {
        process_sleep(40, 0x8C10BB00u, 2);
        return;
    } else {
        AR0 = SELF->opponent;
        AR2 = AR0 + offsetof(struct object, position) / 4;
        R2 = AR6 + offsetof(struct object, position) / 4;
        distance_on_ground();
        F7 = F6 - F0;
        F6 = F0;
        F7 = F7 * 0.1f;
        R5 = 10;
    }
    F6 = F7 + F6;
    F0 = F6;
    F1 = 0.0f;
    before_opponent(c);
    if (LEAVE) return;
    process_sleep(1, 0x8C10BB00u, 1);
}

/* ---- things in the scene --------------------------------------------------------------------------------------- */

/* A pool on the ground at (R0, R1): of blood where the motion AR1 is, or another. AR0 is it. */
static void lies_flat(kr_ctx *c, ref script) {
    spend(ROUTINE);
    ref ar6 = AR6;
    float x = F0, z = F1;
    if (object_from_script(c, script)) {
        ref ar1 = AR1;
        struct object *pool = OBJECT(AR6);
        pool->light = kr_f_bits((float)(int32_t)effect_light);     /* the translation took the pointer for a number */
        pool->kind = 127;
        object_show_world(c, AR0);
        if (LEAVE) return;
        AR1 = pool->parts;
        PART(AR1)->flags = R0 = PART(AR1)->flags & ~(uint32_t)CLOSE;
        if (script == 0x00165774) AR1 = ar1;
        pool->angles.x = 1.5707964f;
        pool->angles.y = random_float(full_turn);
        pool->position = (struct vector){x, -0.02f, z};
        F0 = x;
    } else {
        if (LEAVE) return;
        F1 = z;
        F0 = x;
    }
    AR6 = ar6;
}
void pool_at(kr_ctx *c) { lies_flat(c, 0x00165774); }
PORT(8c10bda0, 60000) { pool_at(c); }
void flat_pool(kr_ctx *c) { lies_flat(c, 0x000CA159); }
PORT(8c10bf80, 60000) { flat_pool(c); }
void pool_under(kr_ctx *c) {
    spend(ROUTINE);
    F0 = MOTION(AR1)->place.x;
    F1 = MOTION(AR1)->place.z;
    pool_at(c);
}
PORT(8c10bd40, 60000) { pool_under(c); }
void blood_picture(kr_ctx *c) {
    spend(ROUTINE);
    ref ar0 = AR0;
    float x = F0, y = F1;
    if (object_from_script(c, 0x000CA16Du)) {
        struct object *it = OBJECT(AR0);
        OBJECT(AR6)->light = kr_f_bits((float)(int32_t)effect_light);
        it->kind = 167;
        object_show_world(c, AR0);
        if (LEAVE) return;
        it->flags = R0 = it->flags | 1024;
        it->position = (struct vector){x, y, F2};
        it->angles.z = random_float(6.2831855f);
        F1 = y;
    } else {
        if (LEAVE) return;
        F1 = y;
        F0 = x;
    }
    AR0 = ar0;
}
PORT(8c10c140, 60000) { blood_picture(c); }

/* What the screen shows of a fight, bars and names, flies off its upper edge: whatever is of a kind on this list. */
#define FLIES_OFF 0x000CA146u
static void kind_on_list(void) {                   /* R0 on the list AR1, which ends with 0. Zero is set if so */
    spend(ROUTINE);
    for (;; spend(23)) {
        ref ar2 = *VIEW(uint32_t, AR1++);
        set_flag(ZERO, ar2 == R0);
        if (ar2 == R0 || !*VIEW(uint32_t, AR1)) return;
    }
}
PORT(8c10ce80, 1000) { (void)c; kind_on_list(); }
static void fly_off(ref first) {
    F1 = -1.0f;
    AR0 = first;
    for (;;) {
        set_flag(ZERO, !AR0);
        if (!AR0) return;
        R0 = OBJECT(AR0)->kind;
        AR1 = FLIES_OFF;
        kind_on_list();
        if (FLAGS & ZERO) {
            OBJECT(AR0)->velocity.y = F1;
            spend(55);
        } else {
            spend(46);
        }
        AR0 = after(AR0);
    }
}
static void bars_go(ref first) {
    spend(ROUTINE);
    if (!step_now()) {
        processes_stop(R0 = 603);
        fly_off(first);
        process_sleep(60, 0x8C10C300u, 1);
        return;
    }
    fly_off(first_in_7178);
    all_unseen(list_7178);
    end_by_itself();
}
PORT(8c10c300, 60000) { (void)c; bars_go(first_in_7178); }
PORT(8c10c520, 60000) { (void)c; bars_go(first_in_717c); }
void bars_away(void) { spend(ROUTINE); process_start(0x8C10C300u, 146); process_start(0x8C10C520u, 146); }
PORT(8c10c2c0, 16000) { (void)c; bars_away(); }

PORT(8c10c740, 20000) {                            /* for list_each: it goes if it is of the kind R1 */
    (void)c;
    spend(ROUTINE);
    if (R1 == OBJECT(AR0)->kind) object_free(AR0);
    FLAGS &= ~(uint32_t)CARRY;
}
/* The next one of the kind R0 after AR0, or the first. Zero is set if there is none. */
static void next_of_kind(ref first) {
    spend(ROUTINE);
    AR0 = AR0 ? after(AR0) : first;
    while (AR0 && OBJECT(AR0)->kind != R0) {
        spend(21);
        AR0 = after(AR0);
    }
    set_flag(ZERO, !AR0);
}
void next_in_7174(void) { next_of_kind(first_in_7174); }
PORT(8c10c7a0, 6000) { (void)c; next_in_7174(); }
void next_in_world(void) { next_of_kind(first_in_world); }
PORT(8c10c840, 6000) { (void)c; next_in_world(); }
void kind_goes(kr_ctx *c) {
    spend(ROUTINE);
    ref ar0 = AR0;
    uint32_t kind = R0;
    for (;; spend(37)) {
        find_kind(c);
        if (LEAVE) return;
        set_flag(ZERO, !AR0);
        if (!AR0) break;
        object_free(AR0);
        R0 = kind;
    }
    R0 = kind;
    AR0 = ar0;
}
PORT(8c10cda0, 100000) { kind_goes(c); }

/* The place AR2 as the camera sees it. What the game takes for the depth are the bits of that number read as a whole one:
 * it is good for comparing it with 0 only. */
void depth_of_place(void) {
    spend(ROUTINE);
    ref ar0 = AR0, ar1 = AR1, ar2 = AR2;
    uint32_t r2 = R2, r3 = R3;
    AR0 = the_camera;
    const struct vector *eye = &OBJECT(AR0)->position, *at = VIEW(struct vector, AR2);
    GLOBAL(struct vector, 0x8C3285F0u) = (struct vector){eye->x - at->x, eye->y - at->y, eye->z - at->z};
    AR2 = REF(0x8C3285F0u);
    AR1 = GLOBAL(ref, 0x8C315534u);
    AR0 = REF(0x8C3285E4u);
    rotate(AR0, AR1, AR2);
    F0 = (float)GLOBAL(int32_t, 0x8C3285ECu);
    R3 = r3;
    R2 = r2;
    AR2 = ar2;
    AR1 = ar1;
    AR0 = ar0;
}
PORT(8c10cc20, 600) { (void)c; depth_of_place(); }

/* ---- parts ------------------------------------------------------------------------------------------------------ */

/* These do something with part number R0 of AR6, or with the part AR0, and with all that hangs from it. */
static void parts_below(uint32_t routine, void (*visit)(void)) {
    spend(ROUTINE);
    R0 = (uint32_t)PART(AR0)->children.count;
    if (R0) list_visit(AR0, R0 = routine, visit);
    FLAGS &= ~(uint32_t)CARRY;
}
void part_hides(void) {
    spend(ROUTINE);
    PART(AR0)->flags = R0 = PART(AR0)->flags | UNSEEN;
    parts_below(0x8C10D500u, part_hides);
}
void part_hides_with(uint32_t number) { spend(ROUTINE); AR0 = part_with(AR6, R0 = number); part_hides(); }
PORT(8c10d4c0, 9000) { (void)c; part_hides_with(R0); }
PORT(8c10d500, 9000) { (void)c; part_hides(); }
PORT(8c10d540, 9000) { (void)c; parts_below(0x8C10D500u, part_hides); }

static void part_hides_unless_numbered(void) {     /* but not one that has a number itself */
    spend(ROUTINE);
    R0 = PART(AR0)->number;
    if ((int32_t)R0 > 0) {
        FLAGS &= ~(uint32_t)CARRY;
        return;
    }
    PART(AR0)->flags = R0 = PART(AR0)->flags | UNSEEN;
    parts_below(0x8C10D620u, part_hides_unless_numbered);
}
void part_alone_hides_with(uint32_t number) {
    spend(ROUTINE);
    AR0 = part_with(AR6, R0 = number);
    PART(AR0)->flags = R0 = PART(AR0)->flags | UNSEEN;
    parts_below(0x8C10D620u, part_hides_unless_numbered);
}
PORT(8c10d5c0, 9000) { (void)c; part_alone_hides_with(R0); }
PORT(8c10d620, 9000) { (void)c; part_hides_unless_numbered(); }
PORT(8c10d6a0, 9000) { (void)c; parts_below(0x8C10D620u, part_hides_unless_numbered); }

static void part_withdraws(void) {                 /* hidden, and where the part it hangs from is */
    spend(ROUTINE);
    PART(AR0)->flags |= UNSEEN;
    PART(AR0)->position = (struct vector){0.0f, 0.0f, 0.0f};
    F0 = 0.0f;
    R0 = (uint32_t)PART(AR0)->children.count;
    if (R0) list_visit(AR0, R0 = 0x8C10D760u, part_withdraws);
    FLAGS &= ~(uint32_t)CARRY;
}
void part_withdraws_with(uint32_t number) { spend(ROUTINE); AR0 = part_with(AR6, R0 = number); part_withdraws(); }
PORT(8c10d720, 9000) { (void)c; part_withdraws_with(R0); }
PORT(8c10d760, 9000) { (void)c; part_withdraws(); }

void part_shows(void) {
    spend(ROUTINE);
    PART(AR0)->flags = R0 = PART(AR0)->flags & ~(uint32_t)UNSEEN;
    parts_below(0x8C10D820u, part_shows);
}
void part_shows_with(uint32_t number) { spend(ROUTINE); AR0 = part_with(AR6, R0 = number); part_shows(); }
PORT(8c10d7e0, 9000) { (void)c; part_shows_with(R0); }
PORT(8c10d820, 9000) { (void)c; part_shows(); }
PORT(8c10d860, 9000) { (void)c; parts_below(0x8C10D820u, part_shows); }

static void part_grows(void) {                     /* as large as R1 says */
    spend(ROUTINE);
    ref ar1 = AR1;
    R0 = PART(AR0)->motion;
    if (R0) {
        AR1 = R0;
        MOTION(AR1)->flags |= SIZED;
        MOTION(AR1)->size = F1;
    }
    R0 = (uint32_t)PART(AR0)->children.count;
    if (R0) list_visit(AR0, R0 = 0x8C10D8E0u, part_grows);
    AR1 = ar1;
    FLAGS &= ~(uint32_t)CARRY;
}
PORT(8c10d8e0, 9000) { (void)c; part_grows(); }

/* The object AR0 takes on how AR6 stands: every part that both have by number. */
void takes_pose(void) {
    spend(ROUTINE);
    struct object *it = OBJECT(AR0);
    const struct object *he = VIEW(struct object, AR6);
    R1 = he->flags & MIRRORED;
    it->flags = (it->flags & ~(uint32_t)MIRRORED) | R1;
    ref his = he->numbered, its = it->numbered;
    his++;
    R4 = *VIEW(uint32_t, its++);
    for (;; spend(51)) {
        R1 = *VIEW(ref, his++);
        R0 = *VIEW(ref, its++);
        if (R1 && R0) {
            ref from = R1, to = R0;
            PART(to)->angles = PART(from)->angles;
            F0 = PART(to)->angles.z;
        }
        if (!--R4) break;
    }
}
PORT(8c10ca80, 5000) { takes_pose(); c->r[0] = 0x8C000000u; }
/* A model of its own of what part 4 of AR6 shows, in the same pose and at the same place: AR0, or zero is set. */
void double_of(kr_ctx *c) {
    spend(ROUTINE);
    ref ar1 = AR1, ar2 = AR2, ar6 = AR6;
    AR1 = PART(*VIEW(ref, OBJECT(AR6)->numbered + 4))->mesh;
    object_from_model_numbered(c);
    if (LEAVE) return;
    if (!(FLAGS & ZERO)) {
        height_from_part();
        OBJECT(AR6)->ground = F0 = OBJECT(AR6)->position.y;
        object_draw_solid();
        AR6 = ar6;
        takes_pose();
        struct object *it = OBJECT(AR0);
        it->angles = OBJECT(AR6)->angles;
        it->position.x = OBJECT(AR6)->position.x;
        it->position.z = OBJECT(AR6)->position.z;
        R0 = 1;
        FLAGS &= ~(uint32_t)ZERO;
    }
    AR2 = ar2;
    AR1 = ar1;
}
PORT(8c10c8e0, 60000) { double_of(c); }

/* ---- what is thrown --------------------------------------------------------------------------------------------- */

/* The angles AR0 for something that looks along the direction AR1: how far up, and to which side. */
static void look_along(void) {
    spend(ROUTINE);
    const struct vector *way = VIEW(struct vector, AR1);
    float x = -way->x, z = way->z;
    F3 = x;
    F2 = z;
    VECTOR(AR0)->y = direction_of(F2, F3);
    F2 = z * z;
    F3 = x * x;
    F2 = F3 + F2;
    F3 = root_of(F2);
    F2 = -way->y;
    VECTOR(AR0)->x = direction_of(F2, F3);
}
PORT(8c10d180, 200) { (void)c; look_along(); }
PORT(8c10d080, 300) {                              /* AR6 looks along AR1 */
    (void)c;
    spend(ROUTINE);
    ref ar0 = AR0;
    AR0 = AR6 + offsetof(struct object, angles) / 4;
    look_along();
    AR0 = ar0;
}
PORT(8c10d100, 300) {                              /* the object AR0 looks where it flies */
    (void)c;
    spend(ROUTINE);
    ref ar1 = AR1;
    AR1 = AR0 + offsetof(struct object, velocity) / 4;
    AR0 = AR1 - 3;
    look_along();
    AR0 = AR0 - offsetof(struct object, angles) / 4;
    AR1 = ar1;
}

/* AR6 is thrown to the place AR1, R1 far every frame on the ground, and falls faster by R2: so high that it lands there. */
static void time_to_land(void) {
    spend(ROUTINE);
    float f3 = F3;
    float times = divide_of(F0, F1);
    F1 = times;
    F0 = F3;
    F3 = divide_of(F0, F1);
    F0 = -(F2 * times) * 0.5f + F3;
    F1 = times;
    F3 = f3;
}
PORT(8c10dbe0, 200) { (void)c; time_to_land(); }
void thrown_to(void) {
    spend(ROUTINE);
    ref ar0 = AR0;
    float f2 = F2, f3 = F3;
    struct object *it = OBJECT(AR6);
    const struct vector *goal = VIEW(struct vector, AR1);
    it->fall = F2;
    it->velocity.x = goal->x - it->position.x;
    F3 = it->velocity.x * it->velocity.x;
    it->velocity.z = goal->z - it->position.z;
    F3 = it->velocity.z * it->velocity.z + F3;
    it->velocity.y = 0.0f;
    AR0 = AR6 + offsetof(struct object, velocity) / 4;
    float speed = F2 = F1;
    vector_long();
    it->position.x = F1 = it->position.x + it->velocity.x;
    it->position.z = it->position.z + it->velocity.z;
    F2 = F3;
    root_of(F2);
    F3 = goal->y - it->position.y;
    F1 = speed;
    F2 = it->fall;
    time_to_land();
    it->velocity.y = F0;
    F3 = f3;
    F2 = f2;
    AR0 = ar0;
}
PORT(8c10d9c0, 600) { (void)c; thrown_to(); }

void first_is_no_fighter(void) {
    spend(ROUTINE);
    ref he = SELF->local[FIRST];
    if (fighter_1 == he) fighter_1 = 0;
    else if (fighter_2 == he) fighter_2 = 0;
}
PORT(8c10dcc0, 24) { (void)c; first_is_no_fighter(); }

/* Drops from one part to another: AR5 is where the part R3 is, and AR2 the direction there from the part R0. */
static void from_part_to_part(void) {
    spend(ROUTINE);
    motion_with(R0);
    AR2 = AR1;
    motion_with(R0 = R3);
    AR2 += offsetof(struct motion, place) / 4;
    AR1 += offsetof(struct motion, place) / 4;
    AR5 = AR1;
    AR0 = scratch_a;
    vector_subtract(VECTOR(AR0), VECTOR(AR1), VECTOR(AR2));
    AR2 = AR0;
}
PORT(8c10a020, 300) { (void)c; from_part_to_part(); }
enum { SMALL_DROP = 123, POOL_DROP = 124, LOUD_DROP = 125, SPARK = 150 };
/* One of a kind (AR0) from AR5 in the direction AR2. Zero is set if there was none left. */
static void drop_flies(kr_ctx *c) {
    spend(ROUTINE);
    uint32_t kind = AR0;
    AR0 = AR2;
    F2 = 0.14f;
    F2 = random_float(0.03f) + F2;
    vector_long();
    if (kind == SPARK) {
        if (object_from_script(c, 0x000CA078u)) OBJECT(AR0)->spin.z = random_around(0.38f);
    } else {
        AR1 = 0x00162C49;
        port_call(c, 0x8C0685E0u);                 /* an object from the model AR1; an enhancement looks on */
    }
    if (LEAVE) return;
    if (FLAGS & ZERO) {
        AR0 = kind;
        return;
    }
    struct object *drop = OBJECT(AR0);
    drop->kind = R0 = kind;
    drop->position = *VIEW(struct vector, AR5);
    drop->velocity = *VIEW(struct vector, AR2);
    AR0 += offsetof(struct object, velocity) / 4;
    F2 = 0.03f;
    vector_about();
    AR0 -= offsetof(struct object, velocity) / 4;
    AR6 = AR0;
    AR1 = AR2;
    R0 = drop->kind;
    if (R0 != SPARK) {
        ref ar0 = AR0;
        spend(ROUTINE);
        AR0 = AR6 + offsetof(struct object, angles) / 4;
        look_along();
        AR0 = ar0;
    }
    object_show_world(c, AR0);
    if (!LEAVE) R0 = 1;
}
PORT(8c10a460, 9000) { drop_flies(c); }
static void drop_times(kr_ctx *c, uint32_t kind, float times) {
    ref ar6 = AR6, ar0 = AR0;
    AR0 = kind;
    drop_flies(c);
    if (LEAVE) return;
    if (!(FLAGS & ZERO) && times != 1.0f) {
        struct vector *v = &OBJECT(AR6)->velocity;
        F0 = v->x * times;
        *v = (struct vector){F0, v->y * times, v->z * times};
        F0 = v->z;
    }
    AR0 = ar0;
    AR6 = ar6;
}
static void drop_slow(kr_ctx *c, uint32_t kind) { spend(2 * ROUTINE); drop_times(c, kind, 0.5f); }
static void drop_plain(kr_ctx *c, uint32_t kind) { spend(ROUTINE); drop_times(c, kind, 1.0f); }
static void drop_fast(kr_ctx *c) { spend(ROUTINE); drop_times(c, LOUD_DROP, 1.75f); }
PORT(8c10a0c0, 9300) { drop_slow(c, POOL_DROP); }
void drop_flies_slowly(kr_ctx *c) { drop_slow(c, LOUD_DROP); }
PORT(8c10a120, 9300) { drop_flies_slowly(c); }
PORT(8c10a180, 9300) { drop_slow(c, SMALL_DROP); }
PORT(8c10a280, 9300) { drop_fast(c); }
void loud_drop_flies(kr_ctx *c) { drop_plain(c, LOUD_DROP); }
PORT(8c10a360, 9300) { loud_drop_flies(c); }
void small_drop_flies(kr_ctx *c) { drop_plain(c, SMALL_DROP); }
PORT(8c10a3e0, 9300) { small_drop_flies(c); }
void small_drop_slowly_between(kr_ctx *c) { spend(ROUTINE); from_part_to_part(); drop_slow(c, SMALL_DROP); }
PORT(8c109ea0, 9600) { small_drop_slowly_between(c); }
void drop_slowly_between(kr_ctx *c) { spend(ROUTINE); from_part_to_part(); drop_slow(c, LOUD_DROP); }
PORT(8c109ee0, 9600) { drop_slowly_between(c); }
void pool_drop_between(kr_ctx *c) { spend(ROUTINE); from_part_to_part(); drop_slow(c, POOL_DROP); }
PORT(8c109f20, 9600) { pool_drop_between(c); }
void drop_between(kr_ctx *c) { spend(ROUTINE); from_part_to_part(); drop_plain(c, LOUD_DROP); }
PORT(8c109f60, 9600) { drop_between(c); }
void drop_fast_between(kr_ctx *c) { spend(ROUTINE); from_part_to_part(); drop_fast(c); }
PORT(8c109fa0, 9600) { drop_fast_between(c); }
PORT(8c109fe0, 9600) { spend(ROUTINE); from_part_to_part(); drop_plain(c, SMALL_DROP); }
void drop_falls(kr_ctx *c) {
    spend(ROUTINE);
    AR1 = 0x00163AC9;
    port_call(c, 0x8C0685E0u);
    if (LEAVE || FLAGS & ZERO) return;
    struct object *drop = OBJECT(AR0);
    PART(drop->parts)->flags |= CLOSE;
    drop->kind = 149;
    drop->position = *VIEW(struct vector, AR5);
    drop->velocity.y = random_float(0.01f) + 0.04f;
    F2 = 0.003f;
    AR0 += offsetof(struct object, velocity) / 4;
    vector_about();
    AR0 -= offsetof(struct object, velocity) / 4;
    object_show_world(c, AR0);
    if (!LEAVE) R0 = 1;
}
PORT(8c10aac0, 9000) { drop_falls(c); }

/* They fall, and a splash is where they reach the ground. */
static ref lands(kr_ctx *c, ref script) {          /* AR0 has landed; the next one */
    AR1 = after(AR0);
    float x = OBJECT(AR0)->position.x, z = OBJECT(AR0)->position.z;
    R0 = OBJECT(AR0)->kind;
    if (script == 0x000CA08A && R0 == POOL_DROP) {
        ref drop = AR0;
        uint32_t kind = R0;
        F0 = x;
        F1 = OBJECT(AR0)->position.z;
        pool_at(c);
        if (LEAVE) return 0;
        R0 = kind;
        AR0 = drop;
    }
    if (script == 0x000CA08A && R0 == LOUD_DROP) {
        lands_loudly(c);
        if (LEAVE) return 0;
    }
    object_free(AR0);
    if (object_from_script(c, script)) {
        struct object *splash = OBJECT(AR0);
        splash->kind = 119;
        object_show_world(c, AR0);
        if (LEAVE) return 0;
        splash->position = (struct vector){x, -0.03f, z};
        F0 = -0.03f;
    } else {
        F0 = x;
    }
    return AR1;
}
static void drops_fall(kr_ctx *c) {
    spend(ROUTINE);
    ref ar1 = AR1;
    for (AR0 = first_in_world; ; ) {
        set_flag(ZERO, !AR0);
        if (!AR0) break;
        struct object *drop = OBJECT(AR0);
        uint32_t kind = R1 = drop->kind;
        if (kind != SMALL_DROP && kind != POOL_DROP && kind != LOUD_DROP && kind != SPARK) {
            AR0 = after(AR0);
            spend(44);
            continue;
        }
        if (kind != SPARK) {
            ref here = AR0;
            R0 = drop->parts;
            if (R0) part_step_particles(AR0 = R0);
            AR0 = here;
        }
        drop->velocity.y = F1 = drop->velocity.y + 0.02f;
        if (kind != SPARK) {
            spend(ROUTINE);
            AR1 = AR0 + offsetof(struct object, velocity) / 4;
            AR0 = AR1 - 3;
            look_along();
            AR0 = AR0 - offsetof(struct object, angles) / 4;
        }
        F1 = drop->position.y;
        if (0.0f > F1) {
            AR0 = after(AR0);
            spend(144);
            continue;
        }
        AR0 = lands(c, 0x000CA08A);
        if (LEAVE) return;
        spend(313);
    }
    AR1 = ar1;
}
PORT(8c10a7a0, 200000) { drops_fall(c); }
PORT(8c10a720, 200000) { spend(ROUTINE); drops_fall(c); if (!LEAVE) process_sleep(1, 0x8C10A720u, 1); }

static void rain_goes_on(kr_ctx *c);
static void rain_falls(kr_ctx *c) {
    spend(ROUTINE);
    for (AR0 = after(first_in_world); ; ) {        /* the first one is left out */
        set_flag(ZERO, !AR0);
        if (!AR0) break;
        struct object *drop = OBJECT(AR0);
        R1 = drop->kind;
        if (R1 != 149) {
            AR0 = after(AR0);
            spend(45);
            continue;
        }
        F0 = 0.005f;
        drop->velocity.y = drop->velocity.y + 0.005f;
        F1 = drop->position.y;
        if (0.0f > F1) {
            AR0 = after(AR0);
            spend(62);
            continue;
        }
        AR0 = lands(c, 0x000CA095);
        if (LEAVE) return;
        spend(170);
    }
    rain_goes_on(c);
}
static void rain_goes_on(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) rain_falls(c);
    else process_sleep(1, 0x8C10AC20u, 1);
}
PORT(8c10ac80, 200000) { rain_falls(c); }
PORT(8c10ac20, 200000) { rain_goes_on(c); }
