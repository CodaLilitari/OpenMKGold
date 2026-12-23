/* The second fatalities of Fujin and Liu Kang: a storm, and the dragon. What they share with the others is in
 * second_fatalities.c and scenes.c, and seconds1.c says how a scene is made.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "effects.h"
#include "scenes.h"

enum { NECK = 3 };

/* What the camera does until a curve is over. */
static void once_along(kr_ctx *c, ref curve, float by, uint32_t routine) {
    spend(ROUTINE);
    if (step_now()) ends();
    else camera_along(c, curve, by, routine, 1);
}

/* ---- Fujin ---------------------------------------------------------------------------------------------------------------- */

/* A storm takes him up, and a shot lets him burst. That is shown three times, each time from somewhere else. */
enum { STORM = 147, OF_CAMERA = 145, OF_PIECES = 146 };    /* STORM is a kind of object too */

PORT(8c0d0680, 60000) {                            /* the camera rises with him, */
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        director_begins();
        arrow_between(c);
        if (LEAVE) return;
        arrow_goes(1.3f, -1.7f);
        process_start_as_this(0x8C0D0800u);
        process_sleep(115, 0x8C0D0680u, 1);
        return;
    case 1:
        AR4 = 49;
        AR5 = look_at;
        break;
    default:
        if ((int32_t)--AR4 < 0) {
            ends();
            return;
        }
        spend(48);
    }
    F0 = 0.012f;
    OBJECT(AR5)->position.y = F1 = OBJECT(AR5)->position.y - 0.012f;
    process_sleep(1, 0x8C0D0680u, 2);
}
PORT(8c0d0800, 60000) { once_along(c, 0x000C81BD, 0.021f, 0x8C0D0800u); }
static void once_from(kr_ctx *c, ref curve, uint32_t routine) {
    spend(ROUTINE);
    if (step_now()) {
        ends();
        return;
    }
    AR5 = curve;
    AR4 = look_at;
    F6 = 3.5f;
    process_call(c, curve_at_point, routine, 1);
}
PORT(8c0d0900, 60000) { once_from(c, 0x000C81D6, 0x8C0D0900u); }
PORT(8c0d0a00, 60000) { once_from(c, 0x000C81E3, 0x8C0D0A00u); }

/* The storm: 57 pictures, a new one every frame. All of them turn about the same place. */
#define storm_place (&GLOBAL(struct vector, 0x8C3213C0u))
static void storm_begins(void) {
    spend(ROUTINE);
    *storm_place = (struct vector){F0, F1, F2};
    process_start(0x8C0D0C40u, STORM);
}
PORT(8c0d0b00, 11000) { (void)c; storm_begins(); }
static void storm_goes_with_him(void) {
    spend(ROUTINE);
    const struct object *he = OBJECT(AR4);
    storm_place->y = he->position.y - he->ground;
    storm_place->x = he->position.x;
    storm_place->z = F0 = he->position.z;
    for (AR0 = 0;; spend(33)) {
        R0 = STORM;
        next_in_7174();
        if (FLAGS & ZERO) return;
        goes_to(AR0, storm_place);
    }
}
PORT(8c0d0b60, 20000) { (void)c; storm_goes_with_him(); }
PORT(8c0d0c40, 60000) {
    enum { PLACES = 0x000C8244, PICTURES = 0x000C81F0 };       /* how many, and three numbers for each. Six pictures */
    spend(ROUTINE);
    if (!step_now()) {
        AR4 = PLACES;
        AR5 = *VIEW(uint32_t, AR4++);
        AR5--;
    } else {
        if ((int32_t)--AR5 < 0) {
            ends();
            return;
        }
        spend(159);
    }
    R0 = random_below(R0 = 6);
    AR0 = PICTURES + R0;
    if (!object_from_script(c, *VIEW(ref, AR0))) {
        if (!LEAVE) ends();
        return;
    }
    object_show(list_7174, AR0);
    struct object *it = OBJECT(AR0);
    it->kind = STORM;
    AR1 = it->parts;
    struct part *picture_of = PART(AR1);
    picture_of->position.x = *VIEW(float, AR4++);
    picture_of->position.z = *VIEW(float, AR4++);
    picture_of->position.y = *VIEW(float, AR4++);
    it->position = *storm_place;
    it->spin.y = random_float(0.02f) + 0.02f;
    picture_of->flags = R0 = picture_of->flags | 0x1000;
    process_sleep(1, 0x8C0D0C40u, 1);
}

PORT(8c0cf620, 90000) {
    spend(ROUTINE);
    if (!step_now()) {
        process_start_as_this(0x8C0D0120u);
        process_start(0x8C0D0680u, OF_CAMERA);
        AR6 = AR5;
        hangings_rise(c);
        if (LEAVE) return;
        AR4 = 0x0014D198;
        process_call(c, changes_to, 0x8C0CF620u, 1);
        return;
    }
    hangings_back(c);
    if (!LEAVE) do_script(c, 0x8C320654u);
}
static void raises_storm(kr_ctx *c) { script(c, 0x8C320664u); }
PORT(8c0cf7a0, 90000) { raises_storm(c); }
PORT(8c0cf760, 90000) {
    spend(ROUTINE);
    process_start(0x8C0D0040u, OF_CAMERA);
    AR4 = 13;
    raises_storm(c);
}
PORT(8c0cf7c0, 90000) {
    spend(ROUTINE);
    if (step_now()) {
        do_script(c, 0x8C320678u);
        return;
    }
    if ((int32_t)--AR4 >= 0) {
        raises_storm(c);
        return;
    }
    second_goes_on(0x8C320674u);
    AR4 = 0x0014D009;
    process_call(c, changes_to, 0x8C0CF7C0u, 1);
}
static void storm_howls(kr_ctx *c) {               /* once a second */
    spend(ROUTINE);
    step_now();
    R0 = 38;
    scene_sound(c);
    if (!LEAVE) process_sleep(60, 0x8C0D00A0u, 1);
}
PORT(8c0d00a0, 100000) { storm_howls(c); }
PORT(8c0d0040, 100000) {
    spend(ROUTINE);
    if (step_now()) storm_howls(c);
    else process_sleep(25, 0x8C0D0040u, 1);
}

/* The one it takes up. */
PORT(8c0d0120, 100000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        director_begins();
        process_sleep(80, 0x8C0D0120u, 1);
        return;
    case 1:
        process_start_as_this(0x8C0D0220u);
        process_start_as_this(0x8C0D0340u);
        process_start_as_this(0x8C0D03C0u);
        process_sleep(60, 0x8C0D0120u, 2);
        return;
    default:
        R0 = 5;
        first_speaks(c);
        if (!LEAVE) ends();
    }
}
PORT(8c0d0220, 1000) {                             /* he turns, faster and faster */
    spend(ROUTINE);
    if (!step_now()) {
        controller_shakes(c, 2);
        if (LEAVE) return;
        director_begins();
        AR5 = 60;
        F7 = 0.02f;
        F6 = 1.0655f;
        R0 = OBJECT(AR4)->flags;
        REGISTER(0x8C2F3100u) = R0 & MIRRORED;     /* what the original puts it in; nothing else uses it */
        if (R0 & MIRRORED) F7 = -F7;
    } else {
        F7 = F6 * F7;
        if ((int32_t)--AR5 < 0) {
            ends();
            return;
        }
        spend(35);
    }
    OBJECT(AR4)->spin.y = F7;
    process_sleep(1, 0x8C0D0220u, 1);
}
PORT(8c0d0340, 11000) {
    (void)c;
    spend(ROUTINE);
    director_begins();
    F0 = OBJECT(AR4)->position.x;
    F2 = OBJECT(AR4)->position.z;
    F1 = 0.0f;
    storm_begins();
    ends();
}
PORT(8c0d03c0, 60000) {                            /* and rises */
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        director_begins();
        process_sleep(10, 0x8C0D03C0u, 1);
        return;
    case 1:
        AR0 = AR5;
        F3 = 2.3f;
        F4 = 0.0f;
        place_from(c);
        if (LEAVE) return;
        F6 = F3;
        F7 = F4;
        process_start_as_this(0x8C0D0560u);
        processes_stop(R0 = 16);
        first_let_go();
        AR5 = 215;
        break;
    default:
        if ((int32_t)--AR5 < 0) {
            ends();
            return;
        }
        spend(42);
    }
    OBJECT(AR4)->position.y = F0 = OBJECT(AR4)->position.y - 0.01f;
    storm_goes_with_him();
    process_sleep(1, 0x8C0D03C0u, 2);
}
PORT(8c0d0560, 1000) {                             /* to a place before the other one */
    (void)c;
    spend(ROUTINE);
    struct object *he;
    if (step_now()) {
        he = OBJECT(AR4);
        he->velocity.x = he->velocity.z = F0 = 0.0f;
        ends();
        return;
    }
    director_begins();
    he = OBJECT(AR4);
    F6 = F6 - he->position.x;
    F7 = F7 - he->position.z;
    F0 = 0.005f;
    he->velocity.x = F6 = F6 * 0.005f;
    he->velocity.z = F7 = F7 * 0.005f;
    process_sleep(200, 0x8C0D0560u, 1);
}

/* The shot. */
static void as_before_the_shot(kr_ctx *c) {
    enum { KINDS = 0x000C81AC, PROCESSES = 0x000C81B9 };       /* lists that end with 0 */
    spend(ROUTINE);
    for (AR4 = KINDS; (R0 = *VIEW(uint32_t, AR4++)); spend(20)) {
        kind_goes(c);
        if (LEAVE) return;
    }
    for (AR4 = PROCESSES; (R0 = *VIEW(uint32_t, AR4++)); spend(20)) processes_stop(R0);
    for (AR0 = 0;; spend(22)) {
        R0 = STORM;
        next_in_7174();
        if (FLAGS & ZERO) break;
        OBJECT(AR0)->flags &= ~(uint32_t)HIDDEN;
    }
    AR6 = SELF->local[FIRST];
    OBJECT(AR6)->flags &= ~(uint32_t)HIDDEN;
    process_start(0x8C0D00A0u, OF_CAMERA);
}
PORT(8c0cfae0, 300000) { as_before_the_shot(c); }
PORT(8c0cf900, 300000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step) {
        process_start_as_this(step == 1 ? 0x8C0D0900u : 0x8C0D0A00u);
        as_before_the_shot(c);
        if (LEAVE) return;
    }
    director_again();
    process_start_as_this(0x8C0CFA60u);
    if (step < 2) {
        process_sleep(step ? 45 : 40, 0x8C0CF900u, step + 1);
        return;
    }
    AR6 = AR5;
    ends();
}
PORT(8c0cfa60, 100000) {
    spend(ROUTINE);
    director_begins();
    AR6 = AR5;
    play_from_list(c, SOUNDS_2, R0 = 41);
    if (LEAVE) return;
    process_start_as_this(0x8C0CFCC0u);
    AR6 = AR5;
    do_script(c, 0x8C320690u);
}
PORT(8c0cfc40, 600000) {
    spend(ROUTINE);
    if (!step_now()) {
        R0 = 5;
        weapon_by_character(c);
    }
    process_sleep(60, 0x8C0CFC40u, 1);
}
PORT(8c0cfcc0, 300000) {
    spend(ROUTINE);
    if (!step_now()) {
        director_begins();
        AR1 = 0x0015C10B;
        port_call(c, 0x8C0685E0u);                 /* an object from a model */
        if (LEAVE) return;
        if (FLAGS & ZERO) {
            ends();
            return;
        }
        object_show(list_7174, AR0);
        struct object *bolt = OBJECT(AR0);
        const struct object *his = OBJECT(AR5);
        R1 = his->flags & MIRRORED;
        bolt->flags = (bolt->flags & ~(uint32_t)MIRRORED) | R1;
        bolt->angles.y = within_turn(quarter_turn + his->angles.y);
        bolt->angles.x = 0.0f;
        bolt->angles.z = F0 = 1.0f;
        AR6 = AR0;
        AR0 = AR5;
        F3 = 0.05f;
        F4 = 0.0f;
        place_from(c);
        if (LEAVE) return;
        bolt->position.x = F3;
        bolt->position.z = F4;
        bolt->position.y = F0 = -1.5f;
        F3 = 0.0f;                                 /* from the same place a fifth of a metre ahead every frame */
        F4 = 0.0f;
        place_from(c);
        if (LEAVE) return;
        stack_push(R4);
        stack_push(R3);
        F3 = 0.2f;
        F4 = 0.0f;
        place_from(c);
        if (LEAVE) return;
        R0 = stack_pop();
        F3 = F3 - F0;
        R0 = stack_pop();
        F4 = F4 - F0;
        bolt->velocity.x = F3;
        bolt->velocity.z = F4;
        bolt->velocity.y = F0 = -0.18f;
        AR0 = AR6;
        process_sleep(10, 0x8C0CFCC0u, 1);
        return;
    }
    R0 = 1;
    first_speaks(c);
    if (LEAVE) return;
    object_free_quietly(AR6);
    play_from_list(c, SOUNDS_2, R0 = 67);
    if (LEAVE) return;
    controller_shakes(c, 4);
    if (LEAVE) return;
    director_again();
    AR6 = AR4;
    static const uint32_t bursting[] = {0x8C0CD500u, 0x8C0CD740u, 0x8C0CD980u, 0x8C0CD860u, 0x8C0CE120u, 0x8C0CE2C0u};
    for (unsigned i = 0; i < 6; i++) process_start(bursting[i], OF_PIECES);        /* as with Kitana's (seconds5.c) */
    processes_stop(R0 = OF_CAMERA);
    for (AR0 = 0;; spend(23)) {
        R0 = STORM;
        next_in_7174();
        if (FLAGS & ZERO) break;
        OBJECT(AR0)->flags = R0 = OBJECT(AR0)->flags | HIDDEN;
    }
    ends();
}

/* ---- Liu Kang -------------------------------------------------------------------------------------------------------------- */

/* He goes up in flames, and the dragon stands there. It takes the other one up and bites him in two. */
static void looks_higher(kr_ctx *c) {              /* for process_call: by R7 a frame */
    spend(ROUTINE);
    if (step_now()) {
        if ((int32_t)--AR4 < 0) {
            process_return(c);
            return;
        }
        spend(37);
    }
    AR6 = look_at;
    OBJECT(AR6)->position.y = F0 = F7 + OBJECT(AR6)->position.y;
    process_sleep(1, 0x8C0D2C40u, 1);
}
PORT(8c0d2c40, 200) { looks_higher(c); }
#define SEES_DRAGON 0x8C0D28C0u
static void looks_on(kr_ctx *c, uint32_t frames, float by, uint32_t step) {
    AR4 = frames;
    F7 = by;
    process_call(c, looks_higher, SEES_DRAGON, step);
}
PORT(8c0d28c0, 60000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        process_start_as_this(0x8C0D2F20u);
        director_begins();
        arrow_between(c);
        if (LEAVE) return;
        arrow_goes(0.9f, -1.55f);
        process_sleep(40, SEES_DRAGON, 1);
        return;
    case 1: looks_on(c, 79, -0.005f, 2); return;
    case 2: process_sleep(80, SEES_DRAGON, 3); return;
    case 3:
        process_start_as_this(0x8C0D3020u);
        looks_on(c, 34, -0.005f, 4);
        return;
    case 4: process_sleep(200, SEES_DRAGON, 5); return;
    case 5: looks_on(c, 30, -0.01f, 6); return;
    case 6: process_sleep(30, SEES_DRAGON, 7); return;
    case 7:
        director_again();
        process_start_as_this(0x8C0D2D00u);
        looks_on(c, 75, 0.01f, 8);
        return;
    default: ends();
    }
}
PORT(8c0d2f20, 60000) { once_along(c, 0x000C847C, 0.025f, 0x8C0D2F20u); }
PORT(8c0d3020, 60000) { once_along(c, 0x000C8492, 0.014f, 0x8C0D3020u); }
PORT(8c0d2d00, 100000) {                           /* and in the end it looks at the one who has fallen */
    spend(ROUTINE);
    switch (step_now()) {
    case 0: process_sleep(34, 0x8C0D2D00u, 1); return;
    case 1:
        director_begins();
        AR1 = 0x000CA01E;
        port_call(c, 0x8C0685E0u);                 /* an object from a model */
        if (LEAVE) return;
        if (!(FLAGS & ZERO)) {
            look_at = AR0;
            AR1 = curve_from;
            goes_to(look_at, &OBJECT(AR1)->position);
            object_show_world(c, AR0);
            if (LEAVE) return;
        }
        AR6 = AR4;
        AR4 = look_at;
        if (!places(c)) return;
        motion_with(R0 = NECK);
        OBJECT(AR4)->velocity.x = MOTION(AR1)->place.x - OBJECT(AR4)->position.x;
        OBJECT(AR4)->velocity.z = MOTION(AR1)->place.z - OBJECT(AR4)->position.z;
        OBJECT(AR4)->velocity.y = F0 = 0.0f;
        AR0 = AR4 + offsetof(struct object, velocity) / 4;
        F2 = 0.015f;
        vector_long();
        process_sleep(48, 0x8C0D2D00u, 2);
        return;
    default:
        OBJECT(AR4)->velocity = (struct vector){0.0f, 0.0f, 0.0f};
        F0 = 0.0f;
        ends();
    }
}

#define DRAGON 0x8C0D0E60u
static void dragon_goes_on(kr_ctx *c, uint32_t frame) {
    OBJECT(AR6)->frame = (int32_t)(R0 = frame);
    R5 = 518;
    process_call(c, play_until, DRAGON, 5);
}
PORT(8c0d0e60, 300000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        process_start_as_this(0x8C0D1800u);
        process_start_as_this(SEES_DRAGON);
        hangings_rise(c);
        if (LEAVE) return;
        F6 = 2.05f;
        AR6 = AR5;
        comes_near();
        process_sleep(16, DRAGON, 1);
        return;
    case 1:
        hangings_back(c);
        if (!LEAVE) process_sleep(85, DRAGON, 2);
        return;
    case 2: {
        AR1 = 0x0015B641;
        object_from_model_numbered(c);
        if (LEAVE) return;
        if (FLAGS & ZERO) {
            ends();
            return;
        }
        object_draw_solid();
        AR6 = AR0;
        process_start_as_this(0x8C0D1360u);
        struct object *dragon = OBJECT(AR6);
        const struct object *winner = OBJECT(AR5);
        dragon->position = (struct vector){winner->position.x, -1.173f, winner->position.z};
        dragon->angles = winner->angles;
        dragon->light = winner->light;
        R1 = winner->flags & MIRRORED;
        dragon->flags = (dragon->flags & ~(uint32_t)MIRRORED) | R1;
        R0 = 36;
        scene_sound(c);
        if (!LEAVE) process_sleep(20, DRAGON, 3);
        return;
    }
    case 3:
        R0 = 46;
        scene_sound(c);
        if (LEAVE) return;
        process_start_as_this(0x8C0D12A0u);
        show_in_world(c);
        if (LEAVE) return;
        processes_stop(R0 = 16);
        is_gone(AR5);
        OBJECT(AR6)->frame = 0;
        OBJECT(AR6)->animation = R0 = 0x0014D1D4;
        R5 = 159;
        process_call(c, play_until, DRAGON, 4);
        return;
    case 4:
        two_again();
        process_start_as_this(0x8C0D19C0u);
        process_start_as_this(0x8C0D2360u);
        dragon_goes_on(c, 160);
        return;
    default:                                       /* for ever */
        spend(63);
        dragon_goes_on(c, 446);
    }
}
PORT(8c0d12a0, 100000) {
    spend(ROUTINE);
    if (!step_now()) {
        process_sleep(137, 0x8C0D12A0u, 1);
        return;
    }
    R0 = 65;
    scene_sound(c);
    if (!LEAVE) ends();
}

/* The flames when he changes: a list says which kind of flame, where, how high, and how long until the next one. */
struct flame_at { int32_t which; float side, ahead, height; uint32_t wait; };
enum { IT = 7 };                                   /* the process's own word with the object */
static void flames_by_list(kr_ctx *c) {            /* R5: the routines for the kinds */
    spend(ROUTINE);
    if (!step_now()) {
        director_begins();
        SELF->local[IT] = AR6;
        AR5 = SELF->local[IT];
        AR4 = 0x000C8308;
    } else {
        AR4 += sizeof(struct flame_at) / 4;
    }
    for (;;) {
        R0 = (uint32_t)VIEW(struct flame_at, AR4)->which;
        if ((int32_t)R0 < 0) {
            ends();
            return;
        }
        AR0 = R5 + R0;
        AR0 = *VIEW(uint32_t, AR0);
        port_call(c, AR0);
        if (LEAVE) return;
        R0 = VIEW(struct flame_at, AR4)->wait;
        if (R0) break;
        spend(39);
        AR4 += sizeof(struct flame_at) / 4;
    }
    process_sleep(R0, 0x8C0D13A0u, 1);
}
PORT(8c0d13a0, 300000) { flames_by_list(c); }
static void flames_of(kr_ctx *c, ref kinds) {
    spend(ROUTINE);
    R5 = kinds;
    flames_by_list(c);
}
PORT(8c0d1320, 300000) { flames_of(c, 0x000C8305); }
PORT(8c0d1360, 300000) { flames_of(c, 0x000C8302); }
static void one_flame(kr_ctx *c, ref which) {      /* zero is set if there is none */
    spend(ROUTINE);
    if (!object_from_script(c, which)) return;
    object_show(list_7174, AR0);
    AR6 = AR0;
    AR0 = AR5;
    const struct flame_at *at = VIEW(struct flame_at, AR4);
    F3 = at->side;
    F4 = at->ahead;
    place_from(c);
    if (LEAVE) return;
    OBJECT(AR6)->position = (struct vector){F3, F0 = at->height, F4};
    AR0 = AR6 + offsetof(struct object, position) / 4;
    F2 = 0.1f;
    vector_about();
    set_flag(ZERO, !AR0);
}
static void more_of_it(void) {                     /* six of them, a bit apart from one another */
    enum { APART = 0x000C82F0 };
    spend(ROUTINE);
    if (FLAGS & ZERO) return;
    AR0 = AR6;
    AR0 = OBJECT(AR0)->parts;
    many(6);
    if (!R0) return;
    AR1 = R0 = R0 - 1;
    AR2 = APART;
    for (;;) {
        struct particle *one = EDIT(struct particle, AR0);
        one->position = *VIEW(struct vector, AR2);
        F0 = one->position.z;
        AR2 += 3;
        AR0 = one->next;
        if ((int32_t)--AR1 < 0) return;
        spend(45);
    }
}
PORT(8c0d1700, 36100) { (void)c; more_of_it(); }
PORT(8c0d1560, 60000) { one_flame(c, R0); }
static void flame_there(kr_ctx *c, ref which) {
    spend(ROUTINE);
    one_flame(c, which);
}
#define SMALL_FLAME 0x000C84DE
#define LARGE_FLAME 0x000C84CC
PORT(8c0d14e0, 60000) { flame_there(c, SMALL_FLAME); }
PORT(8c0d1520, 60000) { flame_there(c, LARGE_FLAME); }
static void flames_there(kr_ctx *c, ref which) {
    spend(ROUTINE);
    flame_there(c, which);
    if (!LEAVE) more_of_it();
}
PORT(8c0d1680, 60000) { flames_there(c, SMALL_FLAME); }
PORT(8c0d16c0, 60000) { flames_there(c, LARGE_FLAME); }

/* The one who is bitten. */
PORT(8c0d1800, 90000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        director_begins();
        process_sleep(269, 0x8C0D1800u, 1);
        return;
    case 1:
        AR6 = AR4;
        process_call(c, faces_him, 0x8C0D1800u, 2);
        return;
    case 2:
        AR4 = 0x0014D1D7;
        process_call(c, changes_on_ground, 0x8C0D1800u, 3);
        return;
    default:
        stands_like(AR4, AR5);
        do_script(c, 0x8C3206A0u);
    }
}
#define BITES 0x8C0D2360u
static void drops_from_him(kr_ctx *c);
PORT(8c0d2360, 300000) {                           /* what can be heard and felt */
    static const struct { uint8_t sound, shakes, second_sound, voice, frames; } steps[] = {
        {53, 1, 43, 0, 18}, {54, 1, 0, 0, 18}, {55, 1, 42, 0, 17}, {54, 1, 0, 0, 95}, {0, 0, 0, 8, 15}, {55, 0, 0, 0, 4}};
    spend(ROUTINE);
    uint32_t step = step_now();
    if (!step) {
        director_begins();
        shake(R4 = 6);
        process_sleep(85, BITES, 1);
        return;
    }
    if (step > 8) {
        R0 = 18;
        scene_sound(c);
        if (LEAVE) return;
        controller_shakes(c, 1);
        if (!LEAVE) ends();
        return;
    }
    if (step > 6) {                                /* he falls */
        first_in_dust(c);
        if (LEAVE) return;
        sound_1_or_2(c);
        if (LEAVE) return;
        if (step == 7) {
            controller_shakes(c, 4);
            if (LEAVE) return;
        }
        drops_from_him(c);
        if (LEAVE) return;
        shake(R4 = step == 7 ? 5 : 7);
        process_sleep(step == 7 ? 27 : 7, BITES, step + 1);
        return;
    }
    if (steps[step - 1].sound) {
        R0 = steps[step - 1].sound;
        scene_sound(c);
        if (LEAVE) return;
    }
    if (steps[step - 1].shakes) {
        controller_shakes(c, steps[step - 1].shakes);
        if (LEAVE) return;
    }
    if (steps[step - 1].second_sound) {
        R0 = steps[step - 1].second_sound;
        scene_sound(c);
        if (LEAVE) return;
    }
    if (steps[step - 1].voice) {
        R0 = steps[step - 1].voice;
        first_speaks(c);
        if (LEAVE) return;
    }
    process_sleep(steps[step - 1].frames, BITES, step + 1);
}

/* Drops from him, as many from each part as a list says. */
static void drops_as_listed(kr_ctx *c) {           /* AR4 */
    enum { DOWN = 0x000C8457 };
    spend(ROUTINE);
    while ((int32_t)(R0 = *VIEW(uint32_t, AR4++)) >= 0) {
        motion_with(R0);
        AR3 = *VIEW(uint32_t, AR4++);
        AR2 = DOWN;
        AR5 = AR1 + offsetof(struct motion, place) / 4;
        for (;;) {
            loud_drop_flies(c);
            if (LEAVE) return;
            if ((int32_t)--AR3 < 0) break;
            spend(10);
        }
        spend(58);
    }
}
PORT(8c0d27e0, 300000) { drops_as_listed(c); }
void drops_by_list(kr_ctx *c, ref list) {
    spend(ROUTINE);
    AR6 = SELF->local[FIRST];
    if (!places(c)) return;
    AR4 = list;
    drops_as_listed(c);
}
static void drops_from_him(kr_ctx *c) { drops_by_list(c, 0x000C845A); }
PORT(8c0d2760, 300000) { drops_from_him(c); }
PORT(8c0d26e0, 300000) { drops_by_list(c, 0x000C8475); }

/* And from the wound: between his head, neck and shoulders, another pair every frame, and later his hips. */
static void one_towards(kr_ctx *c, uint32_t to) {  /* from part number R0 */
    spend(ROUTINE);
    R3 = to;
    drop_slowly_between(c);
}
PORT(8c0d21c0, 10000) { one_towards(c, 6); }
PORT(8c0d2240, 10000) { one_towards(c, 5); }
PORT(8c0d22c0, 10000) { one_towards(c, 12); }
PORT(8c0d2340, 10000) { one_towards(c, 11); }
static void one_between(kr_ctx *c, uint32_t from, uint32_t to) {
    spend(ROUTINE);
    R0 = from;
    one_towards(c, to);
}
PORT(8c0d2160, 10000) { one_between(c, 5, 6); }
PORT(8c0d2180, 10000) { one_between(c, 2, 6); }
PORT(8c0d21a0, 10000) { one_between(c, 3, 6); }
PORT(8c0d21e0, 10000) { one_between(c, 6, 5); }
PORT(8c0d2200, 10000) { one_between(c, 2, 5); }
PORT(8c0d2220, 10000) { one_between(c, 3, 5); }
PORT(8c0d2260, 10000) { one_between(c, 5, 12); }
PORT(8c0d2280, 10000) { one_between(c, 2, 12); }
PORT(8c0d22a0, 10000) { one_between(c, 3, 12); }
PORT(8c0d22e0, 10000) { one_between(c, 6, 11); }
PORT(8c0d2300, 10000) { one_between(c, 2, 11); }
PORT(8c0d2320, 10000) { one_between(c, 3, 11); }
static const uint8_t pairs[12][2] = {{5, 6}, {6, 5}, {2, 6}, {2, 5}, {3, 6}, {3, 5}, {5, 12}, {6, 11}, {2, 12}, {2, 11}, {3, 12}, {3, 11}};
static void next_between(kr_ctx *c, unsigned which) { one_between(c, pairs[which][0], pairs[which][1]); }
static void bleeds_a_lot(kr_ctx *c) {              /* for process_call: four frames */
    static const uint8_t which[4][3] = {{0, 1, 2}, {3, 4, 5}, {6, 7, 8}, {9, 10, 11}};
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step > 3) {
        process_return(c);
        return;
    }
    if (!step && !places(c)) return;
    next_between(c, which[step][0]);
    if (LEAVE) return;
    not_busy();
    if (FLAGS & ZERO) {
        next_between(c, which[step][1]);
        if (LEAVE) return;
        next_between(c, which[step][2]);
        if (LEAVE) return;
    }
    process_sleep(1, 0x8C0D1C60u, step + 1);
}
PORT(8c0d1c60, 100000) { bleeds_a_lot(c); }
static void places_if_not_busy(kr_ctx *c) {        /* zero is set if not */
    spend(ROUTINE);
    not_busy();
    if (FLAGS & ZERO && places(c)) R0 = 0;
}
PORT(8c0d2100, 60000) { places_if_not_busy(c); }
static void bleeds_less(kr_ctx *c) {               /* the same: six frames */
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step > 5) {
        process_return(c);
        return;
    }
    places_if_not_busy(c);
    if (LEAVE) return;
    if (FLAGS & ZERO) {
        next_between(c, 2 * step);
        if (LEAVE) return;
        next_between(c, 2 * step + 1);
        if (LEAVE) return;
    }
    process_sleep(1, 0x8C0D1EA0u, step + 1);
}
PORT(8c0d1ea0, 100000) { bleeds_less(c); }
static void pool_at_part(kr_ctx *c, uint32_t part) {
    spend(ROUTINE);
    motion_with(R0 = part);
    pool_under(c);
}
PORT(8c0d1c20, 60000) { pool_at_part(c, R0); }
static void two_pools(kr_ctx *c) {
    spend(ROUTINE);
    if (!places(c)) return;
    pool_at_part(c, 5);
    if (!LEAVE) pool_at_part(c, 6);
}
PORT(8c0d1bc0, 100000) { two_pools(c); }
#define WOUND 0x8C0D19C0u
PORT(8c0d19c0, 100000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    switch (step) {
    case 0:
        director_begins();
        R0 = 37;
        scene_sound(c);
        if (LEAVE) return;
        controller_shakes(c, 3);
        if (!LEAVE) process_sleep(4, WOUND, 1);
        return;
    case 1:
        R0 = 12;
        first_speaks(c);
        if (LEAVE) return;
        process_start_as_this(0x8C10A720u);
        AR6 = AR4;
        AR4 = 22;
        process_call(c, bleeds_a_lot, WOUND, 2);
        return;
    case 2:
        if ((int32_t)--AR4 >= 0) {
            spend(51);
            process_call(c, bleeds_a_lot, WOUND, 2);
            return;
        }
        AR4 = 25;
        process_call(c, bleeds_less, WOUND, 3);
        return;
    case 3:
        if ((int32_t)--AR4 >= 0) {
            spend(46);
            process_call(c, bleeds_less, WOUND, 3);
            return;
        }
        process_sleep(8, WOUND, 4);
        return;
    default:
        two_pools(c);
        if (!LEAVE) ends();
    }
}
