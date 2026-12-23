/* After a match. Whoever has lost may go on: he falls down a shaft while the seconds are counted, until somebody presses
 * Start or he has reached the ground.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

enum {                                             /* processes */
    AFTER_MATCH = 0x8C0A05E0u, TUMBLES = 0x8C0A1520u, COMES_NEARER = 0x8C0A1660u, CAMERA_SHAKES = 0x8C0A17E0u,
    LIGHTS_FADE = 0x8C0A24E0u, COLOUR_FADES = 0x8C0A25C0u, HURRIES = 0x8C0A33C0u,
};
enum {                                             /* kinds of objects */
    WORDS = 568, WALL, GROUND_1, SECONDS, FALLING, CREDITS_1 = 585, CREDITS_2, GROUND_2 = 616,
};

#define seconds_left  GLOBAL(int32_t, 0x8C31CBA4u)
#define goes_on       GLOBAL(uint32_t, 0x8C31CBA8u)    /* somebody has pressed Start */
#define near_the_end  GLOBAL(uint32_t, 0x8C31CBD8u)    /* walls that are out of sight don't come back */
#define in_a_hurry    GLOBAL(uint32_t, 0x8C31CBDCu)    /* a button takes a second away */
#define who_has_won  GLOBAL(uint32_t, 0x8C31CBE0u)    /* 1 or 2 */
#define time_is_over  GLOBAL(uint32_t, 0x8C31CBE4u)
#define more_seconds  GLOBAL(int32_t, 0x8C31CBE8u)
#define scene_colour  GLOBAL(uint32_t, 0x8C31CBECu)
#define credits_1     GLOBAL(int32_t, 0x8C337798u)     /* how often each may still go on in the arcade mode */
#define credits_2     GLOBAL(int32_t, 0x8C33779Cu)
#define faller        GLOBAL(ref, 0x8C31E3E0u)
#define opponents_beaten GLOBAL(int32_t, 0x8C3249D4u)  /* and where he is on the way to the last one (guess) */
#define look_1        GLOBAL(uint32_t, 0x8C315474u)
#define look_2        GLOBAL(uint32_t, 0x8C315478u)
#define meat          (&GLOBAL(uint32_t, 0x8C3162D4u))
#define streak_1      GLOBAL(uint32_t, 0x8C316250u)
#define streak_2      GLOBAL(uint32_t, 0x8C316254u)
#define endurance     GLOBAL(uint32_t, 0x8C3377A8u)

static int from_model(kr_ctx *c, ref model) {
    AR1 = model;
    port_call(c, 0x8C0685E0u);                     /* an enhancement stands here */
    return !LEAVE && !(FLAGS & ZERO);
}
static void put(ref object, float x, float y, float z) {
    struct object *it = OBJECT(object);
    it->position.x = x;
    it->position.y = y;
    it->position.z = z;
}

/* ---- the shaft ------------------------------------------------------------------------------------------------------- */

/* Two lists of its walls, one behind the other. They move past the camera, and those behind it go to the far end again. */
static const struct walls { uint32_t list; ref model; } the_walls[2] = {
    {0x8C31CB10u, REF(0x8C57A33Cu)}, {0x8C31CB14u, REF(0x8C57A35Cu)}};
enum { MOST_WALLS = 10, NO_DRAW = 0x8C0A2660u };
PORT(8c0a2660, 24) { (void)c; spend(ROUTINE); }
static void wall_make(kr_ctx *c, unsigned which) {
    spend(ROUTINE);
    uint32_t r1 = R1;
    ref ar0 = AR0, ar4 = AR4;
    int there = from_model(c, the_walls[which].model);
    if (LEAVE) return;
    if (there) {
        AR6 = AR0;
        spend(ROUTINE);
        if (object_number_parts(AR0)) object_add_motions(AR0);
        R0 = 1;
        motion_with(1);
        MOTION(AR1)->draw = R0 = NO_DRAW;
        put(AR0, 0.0f, 0.0f, F2);
        AR4 = effect_light;
        struct object *it = OBJECT(AR0);
        it->light = AR4;
        it->kind = WALL;
        it->velocity.z = F0 = -0.3333300054073333740234375f;
        spend(ROUTINE);
        list_prepend(list_7170, AR0);
        for (AR1 = GLOBAL(ref, the_walls[which].list);; spend(12)) {
            R0 = *VIEW(uint32_t, AR1);
            AR1++;
            if (!R0) break;
        }
        *EDIT(ref, AR1 - 1) = AR0;
    }
    AR4 = ar4;
    AR0 = ar0;
    R1 = r1;
}
PORT(8c0a1d60, 60000) { wall_make(c, 0); }
PORT(8c0a1f00, 60000) { wall_make(c, 1); }
static void walls_make(kr_ctx *c) {
    spend(ROUTINE);
    uint32_t r1 = R1, r2 = R2;
    F2 = 90.0f;
    for (R1 = MOST_WALLS;;) {
        wall_make(c, 0);
        if (LEAVE) return;
        wall_make(c, 1);
        if (LEAVE) return;
        F2 = F2 - 10.0f;
        if (!--R1) break;
        spend(20);
    }
    AR6 = the_camera;
    OBJECT(AR6)->velocity.z = F0 = -0.3333300054073333740234375f;
    R2 = r2;
    R1 = r1;
}
PORT(8c0a1c60, 1300000) { walls_make(c); }

/* The wall AR0 goes off its list. */
static void wall_off(unsigned which) {
    spend(ROUTINE);
    ref ar1 = AR1;
    for (AR1 = GLOBAL(ref, the_walls[which].list);; spend(15)) {
        R0 = *VIEW(uint32_t, AR1);
        AR1++;
        if (!R0 || R0 == AR0) break;
    }
    if (R0) {
        for (;; spend(20)) {
            R0 = *VIEW(uint32_t, AR1);
            AR1++;
            *EDIT(uint32_t, AR1 - 2) = R0;
            if (!R0) break;
        }
    }
    AR1 = ar1;
}
PORT(8c0a2180, 1000) { wall_off(0); c->r[0] = 0x8C2F3130u; }
PORT(8c0a2240, 1000) { (void)c; wall_off(1); }
static void walls_go_round(unsigned which) {
    spend(ROUTINE);
    uint32_t r0 = R0, r1 = R1;
    ref ar0 = AR0, ar1 = AR1, ar2 = AR2;
    AR2 = the_camera;
    AR0 = GLOBAL(ref, the_walls[which].list);
    for (;;) {
        AR1 = *VIEW(ref, AR0);
        AR0++;
        if (!AR1) break;
        struct object *wall = OBJECT(AR1);
        F1 = wall->position.z + 10.0f;
        if (F1 > VIEW(struct object, AR2)->position.z) {
            spend(31);
            continue;
        }
        R0 = near_the_end;
        if (near_the_end) {
            ref here = AR0;
            AR0 = AR1;
            wall_off(which);
            object_free(AR0);
            AR0 = here;
            spend(65);
        } else {
            wall->position.z = F1 = 90.0f + F1;
            spend(78);
        }
    }
    AR2 = ar2;
    AR1 = ar1;
    AR0 = ar0;
    R1 = r1;
    R0 = r0;
}
PORT(8c0a18e0, 200000) { (void)c; walls_go_round(0); }
PORT(8c0a1aa0, 200000) { (void)c; walls_go_round(1); }
static void second_walls_gone(void) {
    spend(ROUTINE);
    ref ar0 = AR0, ar1 = AR1, ar6 = AR6;
    for (AR1 = GLOBAL(ref, the_walls[1].list);; spend(21)) {
        AR6 = *VIEW(ref, AR1);
        AR1++;
        if (!AR6) break;
        object_free_quietly(AR6);
    }
    AR6 = ar6;
    AR1 = ar1;
    AR0 = ar0;
}
PORT(8c0a20a0, 200000) { (void)c; second_walls_gone(); }

/* The ground comes up to him, in two parts. */
static void ground_there(kr_ctx *c, uint32_t kind) {
    spend(ROUTINE);
    F0 = VIEW(struct object, AR4)->position.z + 4.0999999046325683594f;
    put(AR0, 0.0f, 0.0f, F0);
    struct object *it = OBJECT(AR0);
    it->angles.z = 6.16200017929077148438f;
    it->velocity.z = -0.3333300054073333740234375f;
    it->kind = R0 = kind;
    port_call(c, 0x8C067780u);                     /* object_show_world, for AR0 */
    if (LEAVE) return;
    AR2 = effect_light;
    put(AR2, 0.0f, -4.0f, 0.0f);
    F0 = 0.0f;
    it->light = AR2;
}
PORT(8c0a2300, 300) { ground_there(c, c->r[4]); }
static void ground_make(kr_ctx *c) {
    spend(ROUTINE);
    ref ar0 = AR0, ar4 = AR4;
    object_find_kind(c, FALLING);
    AR4 = AR0;
    if (from_model(c, REF(0x8C57A37Cu))) ground_there(c, GROUND_1);
    if (LEAVE) return;
    if (from_model(c, REF(0x8C57A5BCu))) ground_there(c, GROUND_2);
    if (LEAVE) return;
    AR4 = ar4;
    AR0 = ar0;
}
PORT(8c0a23e0, 100000) { ground_make(c); }

/* It gets darker. */
PORT(8c0a24e0, 100) {
    spend(ROUTINE);
    if (!step_now()) F6 = 0.89999997615814208984f;
    AR0 = light_1;
    OBJECT(AR0)->brightness = F6;
    AR0 = light_2;
    OBJECT(AR0)->brightness = F6;
    AR0 = effect_light;
    OBJECT(AR0)->brightness = F6;
    F0 = 0.00200000009499490261f;
    F6 = F6 - F0;
    if (0.1f > F6) F6 = 0.1f;
    process_sleep(1, LIGHTS_FADE, 1);
    c->r[0] = 0x8C0A259Cu;
}
PORT(8c0a25c0, 24) {
    (void)c;
    spend(ROUTINE);
    if (!step_now()) AR4 = 160;
    scene_colour = R0 = AR4 << 16 | AR4 << 8 | AR4;
    AR4--;
    if ((int32_t)AR4 <= 24) AR4 = 25;
    process_sleep(7, COLOUR_FADES, 1);
}

/* ---- whoever falls -------------------------------------------------------------------------------------------------------- */

static int goro_falls(void) {
    return (character_1 == GORO && round_winner == 2) || (character_2 == GORO && round_winner == 1);
}
static void faller_make(kr_ctx *c) {
    spend(ROUTINE);
    ref ar1 = AR1;
    uint32_t meat_1 = meat[0], meat_2 = meat[1];
    meat[0] = meat[1] = R0 = 0;                    /* he is himself here */
    int second = who_has_won == 1;
    R0 = second ? character_2 : character_1;
    R2 = second ? look_2 : look_1;
    R1 = 0;
    body_for_place(c);
    if (LEAVE) return;
    meat[0] = meat_1;
    meat[1] = meat_2;
    stops_572();
    struct object *he = OBJECT(AR6);
    he->flags |= 0x180000;
    he->kind = FALLING;
    he->position.x = he->position.y = he->angles.y = he->angles.z = 0.0f;
    he->position.z = -3.0f;
    he->angles.x = 4.69999980926513671875f;
    R0 = goro_falls() ? 0x0014D2FD : 0x0014CDAB;
    he->animation = R0;
    he->frame = (int32_t)R0;
    object_start(AR6);
    AR1 = light_1;
    put(AR1, 0.0f, 0.0f, -6.5f);
    F0 = -6.5f;
    he->light = AR1;
    AR1 = ar1;
}
PORT(8c0a2680, 4000000) { faller_make(c); }

/* He turns, now this way and now that, and gets nearer until he is three steps away. */
PORT(8c0a1520, 8200) {
    (void)c;
    spend(ROUTINE);
    struct object *he = OBJECT(AR6);
    if (!step_now()) {
        process_start(COMES_NEARER, 563);
    } else {
        R0 = time_is_over;
        if (time_is_over) {
            if (!goro_falls()) he->spin.x = he->spin.y = he->spin.z = F0 = 0.0f;
            process_end();
            return;
        }
        spend(47);
    }
    he->spin.x = he->spin.y = F0 = 0.04188790172338485718f;
    process_sleep(150, TUMBLES, 1);
}
PORT(8c0a1660, 200) {
    (void)c;
    spend(ROUTINE);
    struct object *he = OBJECT(AR6);
    if (!step_now()) {
        he->velocity.z = F0 = 2.0f;
    } else {
        R0 = time_is_over;
        if (!time_is_over) he->velocity.z = F0 = 0.02999999932944774628f;
        F0 = he->position.z;
        if (!(3.0f > F0)) {
            he->velocity.z = 0.0f;
            he->position.z = F0 = 3.0f;
            process_end();
            return;
        }
        spend(49);
    }
    process_sleep(1, COMES_NEARER, 1);
}

/* For process_call: he has hit the ground. */
#define SHAKES REF(0x8C31CB1Cu)
static void camera_shakes(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        AR6 = the_camera;
        AR5 = SHAKES;
        AR4 = 15;
    } else {
        if (!--AR4) {
            process_return(c);
            return;
        }
        spend(55);
    }
    struct object *camera = OBJECT(AR6);
    F0 = camera->position.z;
    R1 = *VIEW(uint32_t, AR5);
    AR5++;
    camera->position.z = F0 = F1 + F0;
    process_sleep(2, CAMERA_SHAKES, 1);
}
PORT(8c0a17e0, 200) { camera_shakes(c); }
/* The pool under him, in two parts. */
static void pool_makes(kr_ctx *c) {
    spend(ROUTINE);
    if (!blood_is_on) return;
    static const float at[2][3] = {{0.0f, 0.0f, 0.2f}, {0.69999998807907104492f, 0.2f, 0.2f}};
    for (unsigned i = 0; i < 2; i++) {
        if (!object_from_script(c, 0x00165758)) return;
        port_call(c, 0x8C067780u);
        if (LEAVE) return;
        put(AR0, at[i][0], at[i][1], at[i][2]);
        OBJECT(AR0)->angles.x = F0 = 0.79000002145767211914f;
    }
}
PORT(8c0a3480, 80000) { pool_makes(c); }

/* ---- the seconds and the words ----------------------------------------------------------------------------------------------- */

static void credits_gone(kr_ctx *c) {
    spend(ROUTINE);
    ref ar2 = AR2;
    object_free_kind(c, CREDITS_1);
    object_free_kind(c, CREDITS_2);
    AR2 = ar2;
}
PORT(8c0a3160, 80000) { credits_gone(c); }
static void words_gone(kr_ctx *c) {
    spend(ROUTINE);
    for (;;) {
        R0 = WORDS;
        object_free_of_kind(c);
        if (LEAVE) return;
        R0 = WORDS;
        find_kind(c);
        if (LEAVE) return;
        if (FLAGS & ZERO) break;
        spend(20);
    }
    object_free_kind(c, CREDITS_1);
    object_free_kind(c, CREDITS_2);
    object_free_kind(c, SECONDS);
}
PORT(8c0a1760, 400000) { words_gone(c); }
static void seconds_show(kr_ctx *c) {
    spend(ROUTINE);
    object_free_kind(c, SECONDS);
    if (first_human == 1 && !second_human && who_has_won == 2 && credits_1 < 0) return;
    if (!first_human && second_human == 1 && who_has_won == 1 && credits_2 < 0) return;
    int second = who_has_won == 1;
    R0 = (uint32_t)seconds_left;
    put_aside_for_text();
    R1 = 4;
    R2 = SECONDS;
    F3 = second ? 85.0f : -110.0f;
    F4 = 140.0f;
    R6 = 1;
    number_from_left(c);
    if (LEAVE) return;
    take_back_after_text();
    OBJECT(AR0)->position.z = F0 = 1.25f;
}
PORT(8c0a31c0, 120000) { seconds_show(c); }

static int words(kr_ctx *c, ref text, float x, float y) {
    put_aside_too();
    AR1 = text;
    R0 = WORDS;
    R1 = 4;
    F3 = x;
    F4 = y;
    port_call(c, 0x8C0DA140u);                     /* a text with its middle there; an enhancement stands here */
    if (LEAVE) return 0;
    take_back_too();
    OBJECT(AR0)->position.z = F6;
    return 1;
}
/* "3 continues remaining": the library writes the number, and adds the rest. */
#define REMAINING 0x8C3377D0u
static void append(kr_ctx *c, uint32_t text) {
    c->r[4] = REMAINING;
    c->r[5] = text;
    port_call(c, 0x8C175848u);                     /* strcat */
}
static int remaining(kr_ctx *c, int32_t *credits, float x) {
    int32_t before = *credits;
    if ((*credits = before - 1) < 0) return 0;
    c->r[4] = REMAINING;
    c->r[5] = 0x8C31B3A4u;                         /* %d */
    c->r[6] = (uint32_t)before;
    port_call(c, 0x8C061E60u);
    append(c, *credits > 0 ? 0x8C31CAECu : 0x8C31CAF8u);       /* " continues" or " continue" */
    append(c, 0x8C31CB04u);                        /* " remaining" */
    return words(c, REF(REMAINING), x, 55.0f);
}
static void words_make(kr_ctx *c) {
    spend(ROUTINE);
    credits_gone(c);
    F6 = 1.25f;
    int second = who_has_won == 1;
    R0 = who_has_won;
    if (!second) {
        if (first_human == 1 && !second_human && !remaining(c, &credits_1, -90.0f)) return;
    } else {
        if (!first_human && second_human == 1 && !remaining(c, &credits_2, 90.0f)) return;
    }
    if (words(c, second ? REF(0x8C31CB68u) : REF(0x8C31CB5Cu), second ? 90.0f : -90.0f, 80.0f) &&          /* PLAYER 1 or 2 */
        words(c, REF(0x8C31CB74u), second ? 97.0f : -97.0f, 100.0f) &&                                     /* PRESS START */
        words(c, REF(0x8C31CB98u), second ? 97.0f : -97.0f, 120.0f)) seconds_show(c);                      /* TO CONTINUE */
}
PORT(8c0a2d00, 500000) { words_make(c); }

/* ---- the buttons --------------------------------------------------------------------------------------------------------------- */

static void is_it_on(void) { spend(ROUTINE); R0 = game_phase; set_flag(CARRY, game_phase == 7); }
PORT(8c0a2aa0, 24) { (void)c; is_it_on(); }
/* Player R1 has pressed Start. AR0 is where it says whether he plays. */
static void start_pressed(void) {
    spend(ROUTINE);
    is_it_on();
    if (FLAGS & CARRY) {
        R0 = goes_on;
        if (!goes_on) {
            uint32_t *plays = EDIT(uint32_t, AR0);
            R0 = 1;
            if (*plays == 1) {
                R0 = who_has_won;
                if (R0 != R1) {
                    *plays = R1 = 2;
                    goes_on = R0 = 1;
                }
            }
        }
    }
    process_end();
}
PORT(8c0a29c0, 100) { (void)c; start_pressed(); }
static void start_of(unsigned player) {
    spend(ROUTINE);
    uint32_t his = player ? second_human : first_human, others = player ? first_human : second_human;
    if (his == 1 && !others && (player ? credits_2 : credits_1) < 0) {
        process_end();
        return;
    }
    AR0 = player ? REF(0x8C3361A0u) : REF(0x8C33619Cu);
    R1 = 1 + player;
    start_pressed();
}
PORT(8c0a28c0, 200) { (void)c; start_of(0); }
PORT(8c0a2940, 200) { (void)c; start_of(1); }
PORT(8c0a2a60, 24) {
    (void)c;
    spend(ROUTINE);
    R0 = (uint32_t)more_seconds - 1;
    if ((int32_t)R0 >= 0) {
        more_seconds = (int32_t)R0;
        seconds_left = (int32_t)(R0 = 10);
    }
}
/* Any other button takes a second away, and again every tenth frame while one is held. */
PORT(8c0a3360, 9900) {
    (void)c;
    spend(ROUTINE);
    is_it_on();
    if (FLAGS & CARRY) process_start_once(HURRIES, 549);
    process_end();
}
PORT(8c0a33c0, 1000) {
    spend(ROUTINE);
    if (step_now()) {
        R0 = game_phase;
        int held = R0 == 7 && (R0 = (uint32_t)seconds_left) != 0;
        if (held) {
            port_call(c, 0x8C092BA0u);             /* carry: one is held */
            if (LEAVE) return;
            held = FLAGS & CARRY;
        }
        if (!held) {
            process_end();
            return;
        }
        spend(38);
    }
    in_a_hurry = R0 = 1;
    process_sleep(10, HURRIES, 1);
}

/* ---- all of it ------------------------------------------------------------------------------------------------------------------- */

#define body_loads GLOBAL(uint8_t, 0x8C33620Cu)
static void both_read(kr_ctx *c) {                 /* the models of the two, for the next match */
    AR4 = 0x000CD86C;
    body_loads = 1;
    R0 = character_1;
    R1 = 0;
    port_call(c, 0x8C1328E0u);                     /* an enhancement stands here */
    if (LEAVE) return;
    R0 = character_2;
    R1 = 1;
    port_call(c, 0x8C1328E0u);
    if (!LEAVE) body_loads = 0;
}
static void shaft_begins(kr_ctx *c) {
    spend(ROUTINE);
    scene_clear();
    AR0 = the_camera;
    spend(ROUTINE);
    OBJECT(AR0)->angles = (struct vector){0, 0, 0};
    put(AR0, 0.0f, 0.0f, -4.0f);
    AR4 = effect_light;
    put(AR4, 0.0f, 0.0f, 1.0f);
    OBJECT(AR4)->flags = 0;
    near_the_end = in_a_hurry = 0;
    more_seconds = 2;
    for (unsigned which = 0; which < 2; which++) {
        AR0 = GLOBAL(ref, the_walls[which].list);
        R0 = 0;
        for (RC = MOST_WALLS;; spend(14)) {
            *EDIT(uint32_t, AR0) = 0;
            AR0++;
            if ((int32_t)--RC < 0) break;
        }
    }
    seconds_left = 10;
    R0 = 0;
    scene_is_plain();
    uint32_t r0 = R0, r1 = R1;
    both_read(c);
    if (LEAVE) return;
    R0 = r0;
    R1 = r1;
    AR0 = 0x0015E2BC;
    port_call(c, 0x8C0EC600u);                     /* a model is read */
    if (LEAVE) return;
    AR0 = 0x0015E2BC;
    port_call(c, 0x8C0EC600u);
}
PORT(8c0a2ae0, 4000000) { shaft_begins(c); }

RECOMPILED(first_opponent, 0x8C0E8F40u)            /* a new way to the last one is chosen (guess) */
#define winner_of_arena GLOBAL(int8_t, 0x8C3378CFu)     /* which player the endurance mode is about, 1 or 2 (guess) */
enum {                                             /* where else it can go from here */
    TITLE = 0x8C088D20u, NEXT_MATCH = 0x8C088D60u, THIS_ARENA = 0x8C088E80u, SAME_AGAIN = 0x8C088F80u,
    ENDURANCE_IS_OVER = 0x8C15B220u, ALL_BEATEN = 0x8C15AF80u,
};

/* The next man for somebody to beat. Goro and Noob Saibot are left out, and behind the last one there is nobody. */
static int next_in_line(uint32_t *character) {
    ++*character;
    if (*character == GORO) *character = GORO + 1;
    if (*character == NOOB_SAIBOT) *character = NOOB_SAIBOT + 1;
    return *character != SEKTOR;
}
static void next_match_begins(kr_ctx *c) {
    scene_clear();
    R0 = (uint32_t)the_arena;
    port_call(c, 0x8C099320u);                     /* the arena is read; an enhancement stands here */
    if (LEAVE) return;
    kodes_reset();
    both_read(c);
    if (!LEAVE) port_go_on(c, SAME_AGAIN);
}
static void clears_and_goes(kr_ctx *c, uint32_t where) {
    scene_clear();
    port_go_on(c, where);
}
static void next_frame(uint32_t step) { process_sleep(1, AFTER_MATCH, step); }

/* Somebody fights the next opponent, or against the computer from the beginning. */
static void next_one(kr_ctx *c) {
    scene_clear();
    both_are_players();
    if (!(FLAGS & CARRY)) {
        R0 = (uint32_t)opponents_beaten;
        if (!opponents_beaten) {
            process_call(c, first_opponent, AFTER_MATCH, 14);
            return;
        }
    }
    port_go_on(c, NEXT_MATCH);
}

/* The seconds are over, or he has gone on: what happens then. */
static void end_of_it(kr_ctx *c) {
    R2 = 0;
    play_numbered(c);                              /* silence */
    if (LEAVE) {
        spend(87);
        return;
    }
    R0 = goes_on;
    if (goes_on) {
        next_one(c);
        return;
    }
    R1 = 0;
    R0 = who_has_won;
    if (R0 == 1) {
        second_human = 0;
        R0 = first_human;
    } else {
        first_human = 0;
        R0 = second_human;
    }
    if (R0) {                                      /* the winner is a player, and has somebody else to fight */
        process_sleep(120, AFTER_MATCH, 13);
        return;
    }
    put_aside_too();
    AR1 = REF(0x8C31CB80u);                        /* GAME OVER */
    R0 = WORDS;
    R1 = 4;
    F3 = 0.0f;
    F4 = -60.0f;
    port_call(c, 0x8C0DA140u);
    if (LEAVE) return;
    take_back_too();
    process_sleep(60, AFTER_MATCH, 12);
}

/* He falls: from here on for one frame at a time, and with every new second. */
static void falls_on(kr_ctx *c, int new_second) {
    if (new_second) {
        AR5 = 60;
        seconds_show(c);
        if (LEAVE) return;
    }
    walls_go_round(0);
    walls_go_round(1);
    R0 = goes_on;
    if (goes_on) end_of_it(c);
    else next_frame(4);
}
static void shaft(kr_ctx *c) {
    game_phase = R0 = 7;
    shaft_begins(c);
    if (LEAVE) return;
    R2 = 79;
    play_numbered(c);
    if (LEAVE) return;
    process_start(LIGHTS_FADE, 0);
    process_start(COLOUR_FADES, 0);
    walls_make(c);
    if (LEAVE) return;
    words_make(c);
    if (LEAVE) return;
    faller_make(c);
    if (LEAVE) return;
    faller = AR6;
    process_replace(TUMBLES, 563);
    AR4 = the_camera;
    OBJECT(AR4)->velocity.z = F0 = 0.0f;
    falls_on(c, 1);
}
static void nobody_came(void) {
    time_is_over = R0 = 1;
    next_frame(5);
}
/* The camera goes round him for 72 frames. */
static void camera_round(kr_ctx *c) {
    port_call(c, 0x8C093260u);
    if (LEAVE) return;
    struct object *he = OBJECT(AR6);
    he->position.z = he->position.z - 0.03999999910593032837f;
    F4 = 0.00499999988824129105f;
    he->position.x = F0 = he->position.x + F4;
    if (!--AR4) {
        second_walls_gone();
        play_sound(c, (int16_t)GLOBAL(uint32_t, 0x8C31B640u));
        near_the_end = R0 = 1;
        words_gone(c);
        if (!LEAVE) next_frame(7);
        return;
    }
    R0 = goes_on;
    if (goes_on) {
        end_of_it(c);
        return;
    }
    registers_aside();
    process_sleep(1, AFTER_MATCH, 6);
}
static int picture_is_last(void) {                 /* of the animation of AR6 */
    R0 = (uint32_t)VIEW(struct object, AR6)->frame + 1;
    AR5 = VIEW(struct object, AR6)->animation;
    return (int32_t)R0 == VIEW(struct animation, AR5)->count;
}
static void hits_the_ground(kr_ctx *c) {
    for (unsigned which = 0; which < 2; which++) {
        AR0 = GLOBAL(ref, the_walls[which].list);
        for (;; spend(22)) {
            AR1 = *VIEW(ref, AR0);
            AR0++;
            if (!AR1) break;
            OBJECT(AR1)->velocity.z = F0 = 0.0f;
        }
    }
    object_find_kind(c, GROUND_1);
    if (!(FLAGS & ZERO)) {
        OBJECT(AR0)->velocity.z = F0 = 0.0f;
        object_find_kind(c, GROUND_2);
    }
    if (FLAGS & ZERO) {
        end_of_it(c);
        return;
    }
    OBJECT(AR0)->velocity.z = F0 = 0.0f;
    R2 = 0;
    play_numbered(c);
    if (LEAVE) return;
    if (goro_falls()) {
        AR6 = faller;
        struct object *he = OBJECT(AR6);
        he->spin.x = he->spin.y = he->spin.z = F0 = 0.0f;
        R2 = 0x18BF;
        play_numbered(c);
    }
    R0 = 2;
    AR0 = part_with(AR6, 2);
    AR0 = VIEW(struct part, AR0)->children.last;
    if (AR0) {
        spend(ROUTINE);
        part_free(AR0, part_object(AR0));
    }
    next_frame(9);
}

/* What comes first: who has won, and does a player have to go on? */
static void loser_may_go_on(kr_ctx *c, uint32_t winner) {
    R1 = winner;
    GLOBAL(uint32_t, winner == 1 ? 0x8C3361ACu : 0x8C3361A8u) = R0 = 0;
    if (winner == 1) streak_2 = 0;
    else streak_1 = 0;
    who_has_won = R1;
    R0 = first_human;
    int both = 0;
    if (R0) {
        R1 = second_human;
        both = R1 != 0;
    }
    if (!both) {
        R2 = who_has_won;
        if (R2 != 1) R0 = R1;
        if (R0) {                                  /* the player has won against the computer */
            R0 = (uint32_t)opponents_beaten + 1;
            GLOBAL(uint32_t, 0x8C3377A0u)++;
            if (GLOBAL(uint32_t, 0x8C3377BCu) && (int32_t)R0 > 7) R0 = 7;
            opponents_beaten = (int32_t)R0;
            port_go_on(c, NEXT_MATCH);
            return;
        }
    }
    game_phase = R0 = 11;
    uint32_t again = GLOBAL(uint32_t, 0x8C3377B0u);
    if (endurance && !again && ((winner_of_arena == 1 && round_winner == 2) || (winner_of_arena == 2 && round_winner == 1))) {
        port_go_on(c, ENDURANCE_IS_OVER);
        return;
    }
    if (!endurance || !again) {
        shaft(c);
        return;
    }
    arena_next();
    int more;
    if (round_winner == 1) {
        health_2 = run_meter_2 = 1.0f;
        more = next_in_line(&character_2);
    } else {
        health_1 = run_meter_1 = 1.0f;
        more = next_in_line(&character_1);
    }
    if (!more) {
        port_go_on(c, ALL_BEATEN);
        return;
    }
    R0 = 0;
    scene_is_plain();
    next_match_begins(c);
}
static void goes_to(kr_ctx *c, uint32_t where) {
    game_phase = 2;
    port_go_on(c, where);
}
static void match_is_over(kr_ctx *c) {
    if (round_winner == 2) meat[0] = 0;            /* Meat is himself again when he has lost */
    if (round_winner == 1) meat[1] = 0;
    const uint32_t *chosen = VIEW(uint32_t, REF(0x8C3163E0u));
    character_1 = chosen[0];
    character_2 = chosen[1];
    GLOBAL(uint32_t, 0x8C3162B8u) = chosen[2];
    GLOBAL(uint32_t, 0x8C3162C0u) = chosen[3];
    look_1 = GLOBAL(uint32_t, 0x8C31547Cu);
    look_2 = GLOBAL(uint32_t, 0x8C315480u);
    R2 = 0;
    play_numbered(c);                              /* silence */
    goes_on = time_is_over = R0 = 0;
    if (GLOBAL(uint32_t, 0x8C337560u)) {
        goes_to(c, 0x8C163B00u);
        return;
    }
    if (GLOBAL(uint32_t, 0x8C3377CCu)) {
        goes_to(c, 0x8C1634A0u);
        return;
    }
    if (GLOBAL(uint32_t, 0x8C3377C0u)) {
        goes_to(c, 0x8C160700u);
        return;
    }
    somebody_plays();
    if (!(FLAGS & CARRY)) {
        clears_and_goes(c, TITLE);
        return;
    }
    find_winner();
    R0 = fighter_1;
    int first = AR2 == R0;
    R0 = first ? streak_2 : streak_1;
    is_among_best();                               /* the loser */
    if (FLAGS & CARRY && !endurance) {
        R2 = first ? 1 : 0;
        process_call(c, enters_initials, AFTER_MATCH, first ? 1 : 2);
        return;
    }
    loser_may_go_on(c, first ? 1 : 2);
}

void after_match(kr_ctx *c) {
    spend(ROUTINE);
    switch (step_now()) {
    default:
        match_is_over(c);
        return;
    case 1:
        loser_may_go_on(c, 1);
        return;
    case 2:
        loser_may_go_on(c, 2);
        return;
    case 3:
        port_go_on(c, NEXT_MATCH);
        return;
    case 4:
        if (--AR5) {
            R0 = in_a_hurry;
            if (!in_a_hurry) {
                spend(42);
                falls_on(c, 0);
                return;
            }
        }
        in_a_hurry = 0;
        R0 = (uint32_t)seconds_left - 1;
        if ((int32_t)R0 >= 0) {
            seconds_left = (int32_t)R0;
            spend(63);
            falls_on(c, 1);
            return;
        }
        nobody_came();
        return;
    case 5:
        walls_go_round(0);
        walls_go_round(1);
        process_look_for(563);
        if (FLAGS & CARRY) {
            spend(123);
            nobody_came();
            return;
        }
        F0 = F1 = F7 = 0.0f;
        F3 = 4.0f;
        F2 = OBJECT(AR4)->position.z + F3;
        F6 = 0.01099999994039535522f;
        AR4 = 72;
        camera_round(c);
        return;
    case 6:
        registers_back();
        spend(66);
        camera_round(c);
        return;
    case 7:
        R0 = goes_on;
        if (goes_on) {
            end_of_it(c);
            return;
        }
        if (!picture_is_last()) {
            spend(100);
            next_frame(7);
            return;
        }
        spend(ROUTINE);
        AR0 = AR6;
        object_stop(AR0);
        ground_make(c);
        if (LEAVE) return;
        R0 = 0x0014CDAE;
        OBJECT(AR6)->animation = R0;
        OBJECT(AR6)->frame = (int32_t)R0;
        object_start(AR6);
        next_frame(8);
        return;
    case 8:
        if (!picture_is_last()) {
            spend(38);
            next_frame(8);
            return;
        }
        hits_the_ground(c);
        return;
    case 9:
        spend(ROUTINE);
        AR0 = AR6;
        object_stop(AR0);
        play_sound(c, (int16_t)GLOBAL(uint32_t, 0x8C31B648u));
        process_call(c, camera_shakes, AFTER_MATCH, 10);
        return;
    case 10:
        process_sleep(15, AFTER_MATCH, 11);
        return;
    case 11:
        pool_makes(c);
        if (LEAVE) {
            spend(77);
            return;
        }
        end_of_it(c);
        return;
    case 12:
        clears_and_goes(c, TITLE);
        return;
    case 13:                                       /* with somebody else, as if he had gone on */
        next_one(c);
        return;
    case 14:
        arena_next();
        R0 = (uint32_t)the_arena;
        port_call(c, 0x8C099320u);
        if (LEAVE) {
            spend(27);
            return;
        }
        port_go_on(c, THIS_ARENA);
        return;
    case 15:
        next_match_begins(c);
    }
}
PORT(8c0a05e0, 4000000) { after_match(c); }
