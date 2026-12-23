/* How the second fatalities begin, the pieces more than one of them uses, and the two that belong to an arena: the fan and
 * the spikes. Each is a scene with a director (scenes.c). The ones by character are in seconds1.c to seconds8.c.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "effects.h"
#include "scenes.h"

/* ---- how they begin -------------------------------------------------------------------------------------------------- */

#define the_loser  GLOBAL(ref, 0x8C2F7150u)        /* his process */
#define place_1    GLOBAL(uint32_t, 0x8C31F878u)   /* the two places for models that the scene has (places.c) */
#define place_2    GLOBAL(uint32_t, 0x8C31F87Cu)

static void waits_on(uint32_t routine) { process_sleep(100, routine, 1); }
static void no_place(void) {                       /* nothing comes of it */
    spend(ROUTINE);
    if (step_now()) {
        spend(ROUTINE);
        (void)step_now();
    }
    waits_on(0x8C0B7920u);
}
PORT(8c0b7920, 100) { (void)c; no_place(); }

PORT(8c0c2960, 60000) { spend(ROUTINE); drop_weapon(c); if (LEAVE) return; spend(ROUTINE); process_sleep(40, 0x8C0C29A0u, 1); }
PORT(8c0c29a0, 24) { (void)c; spend(ROUTINE); (void)step_now(); process_sleep(40, 0x8C0C29A0u, 1); }
static void others_stop(void) {                    /* the two lose their weapons and wait, and the camera is the scene's */
    camera_does(1, 0x8C0C2960u);
    camera_does(2, 0x8C0C2960u);
    camera_does(18, 0x8C0C29A0u);
}
static void no_more_fight(void) {
    R0 = game_phase;
    if (R0 != 2) R0 = game_phase = 11;
    R0 = finish_timer = 4095;
}
PORT(8c0c28a0, 48) {
    (void)c;
    spend(2 * ROUTINE);
    no_more_fight();
}
static void scene_is_on(void) {
    spend(ROUTINE);
    others_stop();
    spend(ROUTINE);
    no_more_fight();
}
PORT(8c0c28e0, 10000) { (void)c; scene_is_on(); }
static void scene_alone(kr_ctx *c) {
    spend(ROUTINE);
    others_stop();
    fighter_stop(AR6 = AR5);
    fighter_stop(AR6 = AR4);
    do_script(c, 0x8C31E9D4u);
}
PORT(8c0c2800, 10000) { scene_alone(c); }

/* The two come to the middle. Then what the character needs is read from the disc, and his scene begins. */
#define SCENE 0x8C0B76E0u
static void scene(kr_ctx *c) {
    enum { MODELS = 0x000C7A91, SCENES = 0x000C7A79 };     /* by character: two words, and one */
    spend(ROUTINE);
    if (!step_now()) {
        process_call(c, to_the_middle, SCENE, 1);
        return;
    }
    places_for_two();
    place_find();
    if ((int32_t)R0 < 0) {
        no_place();
        return;
    }
    place_1 = R1 = R0;
    place_keep();
    place_find();
    if ((int32_t)R0 < 0) {
        no_place();
        return;
    }
    place_2 = R1 = R0;
    place_keep();
    R1 = character_1;
    R0 = fighter_1;
    if (AR5 != R0) R1 = character_2;
    if ((int32_t)R1 > 22 || R1 == NOOB_SAIBOT || R1 == GORO) R1 = REIKO;
    uint32_t who = R1;
    AR1 = 2 * who + MODELS;
    AR0 = VIEW(ref, AR1)[1];
    set_flag(ZERO, !AR0);
    if (AR0) {
        R1 = place_1;
        model_read_into(c);
        if (LEAVE) return;
    }
    R1 = who;
    AR0 = R1 + SCENES;
    AR0 = *VIEW(uint32_t, AR0);
    the_loser = round_winner == 1 ? fighter_2_process : fighter_1_process;
    port_go_on(c, AR0);
}
PORT(8c0b76e0, 4000000) { scene(c); }
#define BEGINS_SCENE 0x8C0B7620u
PORT(8c0b7620, 4000000) {
    spend(ROUTINE);
    keep_two();
    bars_away();
    burns_no_more();
    AR6 = AR4;
    burns_no_more();
    processes_stop(R0 = 128);
    scene_is_on();
    scene(c);
}
PORT(8c0b7520, 110000) {                           /* the winner: which one it is, is in R0 */
    spend(ROUTINE);
    if (!step_now()) {
        if (game_phase == 2) film_over = 1;
        finishing_move = R0;
        sway();
        finish_music(c);
        if (LEAVE) return;
        AR5 = AR6;
        AR4 = SELF->opponent;
        process_start(BEGINS_SCENE, 144);
    }
    waits_on(0x8C0B7520u);
}
PORT(8c0f7740, 400000) {                           /* the state it begins with */
    spend(ROUTINE);
    uint32_t step = step_now();
    if (!step) {
        fatality_counts();
        R0 = SELF->character;
        if (SELF->character - BARAKA <= KUNG_LAO - BARAKA) {
            port_go_on(c, 0x8C0B5E20u);            /* these have one like a first fatality (fatalities.c) */
            return;
        }
        R0 = 172;
        opponent_reacts(c);
        if (LEAVE) return;
        drop_weapon(c);
        if (LEAVE) return;
        fighter_stand(AR6);
        sway();
        process_sleep(8, 0x8C0F7740u, 1);
        return;
    }
    if (step == 1) {
        spend(ROUTINE);
        object_stop(AR0 = AR6);
        R0 = SELF->character;
        if (R0 == NOOB_SAIBOT) R0 = REIKO;
        SELF->character = R0;
        R0 = R0 + 1;
    }
    port_go_on(c, 0x8C0B7520u);
}

/* Nothing in the game begins these two: they show such a scene by itself. */
PORT(8c0b7340, 60000) {
    (void)c;
    spend(ROUTINE);
    process_kill_like(144, 0xFFFFFFFCu);           /* and the three after it */
    process_start(0x8C0B73A0u, 144);
    process_end();
}
PORT(8c0b73a0, 4000000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (!step) {
        process_sleep(1, 0x8C0B73A0u, 1);
        return;
    }
    if (step == 1) {
        AR4 = fighter_1;
        AR5 = fighter_2;
        port_hold(c, scene_alone);
        process_sleep(40, 0x8C0B73A0u, 2);
        return;
    }
    R2 = 60;
    play_numbered(c);
    AR6 = AR4;
    SELF->local[FIRST] = AR6;
    SELF->local[SECOND] = AR5;
    bars_away();
    burns_no_more();
    AR6 = AR5;
    burns_no_more();
    stops_572();
    processes_stop(R0 = 128);
    scene(c);
}

/* ---- pieces that fly ------------------------------------------------------------------------------------------------- */

enum { PIECE = 116, PIECE_FALLS = 117, HEAD_OFF = 121 };       /* kinds of objects */

/* What hangs over the arena rises out of the picture, and comes back when the scene has begun, unseen. */
void hangings_rise(kr_ctx *c) {
    spend(ROUTINE);
    process_kill_id(131);
    for (;; spend(33)) {
        R0 = 69;
        find_kind(c);
        if (LEAVE || FLAGS & ZERO) return;
        struct object *it = OBJECT(AR0);
        it->kind = 122;
        it->velocity.y = -0.08f;
        it->velocity.x = F0 = 0.0f;
        it->velocity.z = 0.0f;
    }
}
PORT(8c0b81e0, 60000) { hangings_rise(c); }
void hangings_back(kr_ctx *c) {
    spend(ROUTINE);
    for (;; spend(37)) {
        R0 = 122;
        find_kind(c);
        if (LEAVE || FLAGS & ZERO) return;
        OBJECT(AR0)->kind = 69;
        OBJECT(AR0)->velocity.x = F0 = 0.0f;
        AR0 = OBJECT(AR0)->parts;
        part_hides();
    }
}
PORT(8c0b82a0, 60000) { hangings_back(c); }

void spin_times(float times) {                     /* the object AR0 */
    F1 = times;
    spend(ROUTINE);
    struct object *it = OBJECT(AR0);
    it->spin.x = F1 * it->spin.x;
    it->spin.y = F1 * it->spin.y;
    it->spin.z = F0 = F1 * it->spin.z;
}
PORT(8c0bb4e0, 24) { spin_times(F1); c->r[0] = 128; }
void falls_faster(void) {
    spend(ROUTINE);
    F0 = OBJECT(AR0)->velocity.y;
    F1 = OBJECT(AR0)->fall;
    OBJECT(AR0)->velocity.y = F0 = F1 + F0;
}
PORT(8c0bb540, 24) { (void)c; falls_faster(); }

/* A drop of blood from the piece AR0, R0 times in a thousand. The place is written over two parts of the velocity it was
 * to have: the drop flies off in a direction that comes from where the piece is. */
static void drips(kr_ctx *c) {
    spend(ROUTINE);
    random_chance(R0);
    if (!(FLAGS & CARRY)) return;
    ref ar0 = AR0, ar2 = AR2, ar5 = AR5;
    const struct object *it = VIEW(struct object, AR0);
    AR2 = REF(0x8C31F878u);
    AR5 = AR2 + 1;
    VECTOR(AR2)->x = it->velocity.x;
    *VECTOR(AR5) = it->position;
    F0 = it->position.z;
    drop_flies_slowly(c);
    if (LEAVE) return;
    AR5 = ar5;
    AR2 = ar2;
    AR0 = ar0;
}
PORT(8c0bb600, 20000) { drips(c); }
void drips_now_and_then(kr_ctx *c) { spend(ROUTINE); R0 = 45; drips(c); }
void drips_often(kr_ctx *c) { spend(ROUTINE); R0 = 500; drips(c); }
PORT(8c0bb5e0, 20000) { drips_now_and_then(c); }
PORT(8c0bb5a0, 20000) { drips_often(c); }

/* Part number R0 of AR6 as an object of its own: AR0. */
void part_flies(kr_ctx *c) {
    spend(ROUTINE);
    AR0 = part_with(AR6, R0);
    AR1 = PART(AR0)->mesh;
    AR5 = PART(AR0)->motion;
    port_call(c, R0 == 2 ? 0x8C0685E0u : 0x8C0689E0u);     /* a head is a model, everything else only a mesh (guess) */
}
PORT(8c0bb860, 60000) { part_flies(c); }
void piece_there(kr_ctx *c) {               /* where the part is whose motion is AR5 */
    spend(ROUTINE);
    motions_start_over();
    parts_find_places(c);
    if (LEAVE) return;
    takes_pose();
    struct object *it = OBJECT(AR0);
    it->position = MOTION(AR5)->place;
    it->kind = R0 = PIECE;
    object_show_world(c, AR0);
    if (LEAVE) return;
    object_draw_solid();
}
PORT(8c0bb8e0, 70000) { piece_there(c); }
void piece_thrown(kr_ctx *c) {              /* its part R0 is shifted by R1; as fast as the process says, more or less */
    spend(ROUTINE);
    AR2 = R0;
    PART(AR2)->position.x = 0.0f;
    PART(AR2)->position.z = 0.0f;
    PART(AR2)->position.y = F1;
    OBJECT(AR0)->spin.z = random_float(0.3f);
    OBJECT(AR0)->spin.y = random_around(0.01f);
    R3 = SELF->local[15];
    R4 = SELF->local[17];
    F2 = random_around(0.06f);
    turned_left(c);
    if (LEAVE) return;
    OBJECT(AR0)->velocity.x = F3;
    OBJECT(AR0)->velocity.z = F4;
}
PORT(8c0bb9a0, 5000) { piece_thrown(c); }
/* All that for number R0, shifted by R1. It falls by so much. 0 if there is no such piece. */
static int piece_comes_off(kr_ctx *c, float fall) {
    stack_push(R1);                                /* and there it stays if there is no room for the piece */
    part_flies(c);
    if (LEAVE || FLAGS & ZERO) return 0;
    OBJECT(AR0)->fall = F0 = fall;
    spend(ROUTINE);
    if (object_number_parts(AR0)) object_add_motions(AR0);
    if (FLAGS & ZERO) return 0;
    piece_there(c);
    if (LEAVE) return 0;
    R1 = stack_pop();
    R0 = OBJECT(AR0)->parts;
    if (!R0) return 0;
    piece_thrown(c);
    return !LEAVE;
}
static void piece_goes_up(float speed) {
    OBJECT(AR0)->velocity.y = F0 = speed;
    AR0 += offsetof(struct object, velocity) / 4;
    F2 = 0.2f;
    vector_long();
    AR0 -= offsetof(struct object, velocity) / 4;
}
static void piece_flies(kr_ctx *c) { spend(ROUTINE); if (piece_comes_off(c, 0.01f)) piece_goes_up(SELF->number[16]); }
void flesh_flies(kr_ctx *c) { spend(ROUTINE); if (piece_comes_off(c, 0.004f)) piece_goes_up(-0.139f); }
PORT(8c0bb720, 200000) { flesh_flies(c); }
PORT(8c0b9420, 200000) { piece_flies(c); }

/* ---- the arrow for a camera -------------------------------------------------------------------------------------------- */

/* The line from the winner to the loser, as a vector in the director's own words. */
#define LINE (AR7 + offsetof(struct process, local[3]) / 4)
void arrow_between(kr_ctx *c) {
    spend(ROUTINE);
    const struct vector *he = &VIEW(struct object, AR4)->position, *winner = &VIEW(struct object, AR5)->position;
    F1 = winner->z;
    *VECTOR(LINE) = (struct vector){he->x - winner->x, 0.0f, he->z - F1};
    AR0 = LINE;
    vector_normalize();
    arrow_there(c);
}
PORT(8c0cb700, 60000) { arrow_between(c); }
static void place_on_line(void) {                  /* R2 from AR5: x and z in R1 and R2. AR0 is the arrow */
    spend(ROUTINE);
    vector_long();
    AR0 = look_at;
    F1 = SELF->number[3] + VIEW(struct object, AR5)->position.x;
    F2 = SELF->number[5] + VIEW(struct object, AR5)->position.z;
}
PORT(8c0cb960, 200) { (void)c; place_on_line(); }
void place_on_line_too(void) {                     /* the line may have got longer */
    spend(ROUTINE);
    stack_push(R2);
    AR0 = LINE;
    vector_normalize();
    AR0 = LINE;
    R2 = stack_pop();
    place_on_line();
}
PORT(8c0cb880, 1000) { (void)c; place_on_line_too(); }
static void line_and_place(void) { spend(ROUTINE); AR0 = LINE; place_on_line(); }
PORT(8c0cb920, 200) { (void)c; line_and_place(); }
void arrow_goes(float away, float height) {
    F2 = away;
    spend(ROUTINE);
    uint32_t r1 = R1, r2 = R2;
    line_and_place();
    F0 = height;
    OBJECT(AR0)->position = (struct vector){F1, F0, F2};
    R1 = r1;
    R2 = r2;
}
PORT(8c0cb7c0, 300) { (void)c; arrow_goes(F2, F0); }

/* What many of the scenes do. */
void ready_from_1(kr_ctx *c, uint32_t routine, uint32_t step, ref animation) {     /* steps 1 and 2 */
    if (step == 1) {
        AR6 = AR4;
        process_call(c, faces_him, routine, 2);
    } else {
        AR4 = animation;
        process_call(c, changes_on_ground, routine, 3);
    }
}
int gets_ready(kr_ctx *c, uint32_t routine, ref animation) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (!step) {
        keep_two();
        process_sleep(11, routine, 1);
        return 0;
    }
    if (step < 3) {
        ready_from_1(c, routine, step, animation);
        return 0;
    }
    stands_like(AR4, AR5);
    AR6 = AR4;
    return 1;
}
void goes_to_point(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        OBJECT(AR6)->velocity = (struct vector){0.0f, 0.0f, 0.0f};
        F0 = 0.0f;
        process_return(c);
        return;
    }
    AR1 = AR7 + offsetof(struct process, local[15]) / 4;
    *VECTOR(AR1) = (struct vector){F6, F1, F7};
    F2 = 0.0f;
    F1 = 0.01f;
    thrown_to();
    R1 = (uint32_t)(int32_t)F1;
    process_sleep(R1, 0x8C0C75A0u, 1);
}
void camera_along(kr_ctx *c, ref curve, float by, uint32_t routine, uint32_t step) {
    AR5 = curve;
    AR4 = curve_from;
    F4 = 0.0f;
    F7 = by;
    process_call(c, curve_looking, routine, step);
}
void sound_then(kr_ctx *c, uint32_t frame, uint32_t sound, uint32_t shakes, uint32_t then) {
    spend(ROUTINE);
    if (frame) OBJECT(AR6)->frame = (int32_t)(R0 = frame);
    R0 = sound;
    scene_sound(c);
    if (LEAVE) return;
    if (shakes) {
        controller_shakes(c, shakes);
        if (LEAVE) return;
    }
    do_script(c, then);
}
void falls_down(kr_ctx *c, uint32_t shakes, uint32_t how, uint32_t then) {
    controller_shakes(c, shakes);
    if (LEAVE) return;
    shake(R4 = how);
    do_script(c, then);
}

/* ---- the fan ------------------------------------------------------------------------------------------------------------ */

/* The winner turns him over his head and throws him into it. It is behind the wall of one of the arenas. */
#define the_fan      GLOBAL(struct vector, 0x8C31F894u)        /* where it is */
#define towards_fan  GLOBAL(float, 0x8C31F88Cu)                /* the angle from the winner to it */
#define turns_left   GLOBAL(int32_t, 0x8C31F890u)
#define fan_arrow    GLOBAL(ref, 0x8C31F888u)                  /* the camera's curves are laid out from this object */
#define fan_itself   GLOBAL(ref, 0x8C309A64u)

static void one_of_two(kr_ctx *c, unsigned which, uint32_t address) {      /* a process for the first or the second */
    spend(ROUTINE);
    keep_two();
    AR6 = SELF->local[which];
    do_script(c, address);
}
float within_turn(float angle) {                   /* between none and a whole one */
    spend(ROUTINE);
    for (; angle > full_turn; spend(5)) angle = angle - full_turn;
    for (; 0.0f > angle; spend(5)) angle = full_turn + angle;
    return angle;
}
static float half_turned(float angle) {            /* between half a turn back and half a turn on */
    spend(ROUTINE);
    for (; angle > half_turn; spend(7)) angle = angle - full_turn;
    for (; !(angle > GLOBAL(float, 0x8C31641Cu)); spend(6)) angle = angle + FULL_TURN;
    return angle;
}
PORT(8c09b040, 300) { c->fr[0] = kr_f_bits(within_turn(kr_bits_f(c->fr[4]))); }
PORT(8c09afe0, 300) { c->fr[0] = kr_f_bits(half_turned(kr_bits_f(c->fr[4]))); }

#define FAN_SCENE 0x8C0B7A40u
static void fan_begins(kr_ctx *c) {
    (void)c;
    spend(ROUTINE);
    if (!step_now()) {
        the_loser = SELF->opponent_process;
        finishing_move = R0 = 49;
        sway();
        if (game_phase == 2) film_over = 1;
        process_start(FAN_SCENE, 144);
    }
    waits_on(0x8C0B7980u);
}
PORT(8c0b7980, 10000) { fan_begins(c); }
PORT(8c0f78c0, 110000) {                           /* the state it begins with */
    spend(ROUTINE);
    fatality_counts();
    if (game_phase == 2) film_over = 1;
    finish_music(c);
    if (LEAVE) return;
    AR5 = AR6;
    AR4 = SELF->opponent;
    fan_begins(c);
}
PORT(8c0b7a40, 300000) {                           /* the director */
    spend(ROUTINE);
    uint32_t step = step_now();
    if (!step) {
        keep_two();
        bars_away();
        AR6 = AR5;
        burns_no_more();
        AR6 = AR4;
        burns_no_more();
        processes_stop(R0 = 128);
        places_for_two();
        place_find();
        if ((int32_t)R0 < 0) {
            no_place();
            return;
        }
        R1 = R0;
        place_keep();
        scene_is_on();
        R5 = 31;
        the_fan = (struct vector){0.0f, -3.0f, 12.25f};
        F0 = 12.25f;
        turns_left = 31;
        process_start(0x8C0B9620u, 146);
        process_start(0x8C0B84A0u, 145);
        process_start(0x8C108920u, 147);
        hangings_rise(c);
        if (LEAVE) return;
        AR6 = AR5;
        F6 = 1.1f;
        comes_near();
        process_sleep(11, FAN_SCENE, 1);
        return;
    }
    if (step == 1) {
        hangings_back(c);
        if (LEAVE) return;
        AR2 = AR5 + offsetof(struct object, position) / 4;
        AR1 = REF(0x8C31F894u) + 2;
        F0 = VIEW(struct object, AR5)->position.x * 0.5f;
        F2 = the_fan.x - F0;
        F0 = VIEW(struct object, AR5)->position.z * 0.5f;
        F3 = the_fan.z - F0;
        direction_of(F2, F3);
        R2 = VIEW(struct object, AR5)->flags;
        TESTED = R2 & MIRRORED;
        if (R2 & MIRRORED) {
            F1 = half_turn;
            F0 = within_turn(F1 - F0);
        }
        towards_fan = F0;
        AR4 = 0x0014D1CB;
        process_call(c, changes_to, FAN_SCENE, 2);
        return;
    }
    R0 = 48;
    scene_sound(c);
    if (!LEAVE) do_script(c, 0x8C31E6DCu);
}

/* He turns him round until he looks at it. */
static void lifts(kr_ctx *c) { script(c, 0x8C31E6FCu); }
PORT(8c0b7f20, 100) { lifts(c); }
static void lifts_him(kr_ctx *c) {
    spend(ROUTINE);
    second_body();
    if (FLAGS & ZERO) {
        lifts(c);
        return;
    }
    OBJECT(AR6)->animation = 0x0014D1C8;
    OBJECT(AR6)->frame = (int32_t)(R0 = 0);
    do_script(c, 0x8C31E6ECu);
}
PORT(8c0b7e60, 200) { lifts_him(c); }
PORT(8c0b7de0, 100000) {
    spend(ROUTINE);
    R0 = 5;
    first_speaks(c);
    if (LEAVE) return;
    OBJECT(AR6)->spin.y = F0 = -0.22f;
    process_start(0x8C0B83A0u, 145);
    lifts_him(c);
}
#define LETS_GO 0x8C0B8020u
static void lets_go(kr_ctx *c) {                   /* when the angle R6 has gone by */
    spend(ROUTINE);
    uint32_t step = step_now();
    F0 = OBJECT(AR6)->angles.y;
    F0 = half_turned(F0 - F6);
    if (step < 2) {
        if (!(F0 > 0.0f)) {
            process_sleep(1, LETS_GO, 1);
            return;
        }
        F0 = OBJECT(AR6)->angles.y;
        F0 = half_turned(F0 - F6);
    }
    if (F0 > 0.0f) {
        process_sleep(1, LETS_GO, 2);
        return;
    }
    R0 = 10;
    second_speaks(c);
    if (LEAVE) return;
    process_kill_id(145);
    process_start(0x8C0B8660u, 145);
    do_script(c, 0x8C31E70Cu);
}
PORT(8c0b8020, 60000) { lets_go(c); }
static void one_more_turn(kr_ctx *c) {
    spend(ROUTINE);
    R0 = (uint32_t)--turns_left;
    if (R0) {
        lifts_him(c);
        return;
    }
    OBJECT(AR6)->animation = 0x0014D1CB;
    OBJECT(AR6)->frame = (int32_t)(R0 = 69);
    process_start(0x8C0B8340u, 145);
    F6 = towards_fan + 4.3f;
    F6 = within_turn(F6);
    lets_go(c);
}
PORT(8c0b7f60, 60000) { one_more_turn(c); }
PORT(8c0b7f40, 60000) { spend(ROUTINE); one_more_turn(c); }
PORT(8c0b7f00, 60000) { spend(ROUTINE); one_more_turn(c); }
PORT(8c0b8180, 100) { spend(ROUTINE); OBJECT(AR6)->spin.y = F0 = 0.0f; do_script(c, 0x8C31E71Cu); }

/* And the one he turns: the processes with number 145. */
PORT(8c0b84a0, 60000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (!step) {
        keep_two();
        process_sleep(6, 0x8C0B84A0u, 1);
    } else if (step == 1) {
        AR6 = AR4;
        process_call(c, faces_him, 0x8C0B84A0u, 2);
    } else if (step == 2) {
        AR4 = 0x0014D1CE;
        process_call(c, changes_on_ground, 0x8C0B84A0u, 3);
    } else {
        stands_like(AR4, AR5);
        AR6 = AR4;
        do_script(c, 0x8C31E748u);
    }
}
PORT(8c0b8340, 100) { one_of_two(c, SECOND, 0x8C31E738u); }
PORT(8c0b8660, 100) { one_of_two(c, FIRST, 0x8C31E760u); }
PORT(8c0b83a0, 100) {                              /* both turn, a little faster every frame */
    (void)c;
    spend(ROUTINE);
    if (!step_now()) {
        keep_two();
        AR6 = SELF->local[FIRST];
        AR4 = 60;
    } else if ((int32_t)--AR4 < 0) {
        ends();
        return;
    } else {
        spend(54);
    }
    F0 = OBJECT(AR5)->spin.y * 1.005f;
    OBJECT(AR5)->spin.y = F0;
    OBJECT(AR6)->spin.y = F0;
    process_sleep(1, 0x8C0B83A0u, 1);
}
PORT(8c0b86c0, 100000) {                            /* he flies */
    spend(ROUTINE);
    process_kill_id(146);
    process_start(0x8C0B9840u, 146);
    GLOBAL(uint32_t, 0x8C316328u) = R0 = 4095;
    OBJECT(AR6)->spin.y = F0 = -0.22f;
    motions_start_over();
    parts_find_places(c);
    if (LEAVE) return;
    motion_with(R0 = 3);
    OBJECT(AR6)->position = MOTION(AR1)->place;
    R0 = 1;
    first_speaks(c);
    if (LEAVE) return;
    process_kill_id(147);
    do_script(c, 0x8C31E770u);
}

/* He is in it. A list says which parts fly off and how far each is shifted; the head comes last, towards the camera. */
#define IN_PIECES 0x8C0B89E0u
static void head_flies(void) {
    spend(ROUTINE);
    ref ar6 = AR6;
    AR6 = AR0;
    AR4 = SELF->local[FIRST];
    neck_of();
    struct object *it = OBJECT(AR0);
    it->spin.x = it->spin.x * 0.6f;
    it->spin.y = it->spin.y * 0.6f;
    it->spin.z = it->spin.z * 0.6f;
    AR1 = the_camera + offsetof(struct object, position) / 4;
    F1 = 0.17f;
    F2 = 0.0005f;
    thrown_to();
    AR6 = ar6;
}
PORT(8c0b8e00, 60000) { (void)c; head_flies(); }
static void piece_falls(void) {
    spend(ROUTINE);
    OBJECT(AR0)->velocity.z = -0.2f;
    OBJECT(AR0)->velocity.y = F0 = -0.16f;
    AR0 += offsetof(struct object, velocity) / 4;
    F2 = 0.2f;
    vector_about();
    AR0 -= offsetof(struct object, velocity) / 4;
}
PORT(8c0b8d80, 300) { (void)c; piece_falls(); }
static void in_pieces(kr_ctx *c) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        for (;; spend(44)) {
            R0 = *VIEW(uint32_t, AR3++);
            if (!R0) break;
            R1 = *VIEW(uint32_t, AR3++);
            piece_flies(c);
            if (LEAVE) return;
            OBJECT(AR0)->spin.z = F0 = OBJECT(AR0)->spin.z * 1.73f;
        }
        is_gone(AR4);
        process_start_as_this(0x8C0B90A0u);
        process_start_as_this(0x8C0B9200u);
        process_start_as_this(0x8C0B9340u);
        process_start_as_this(0x8C10A720u);
        AR4 = 25;
        break;
    case 1:
        if ((int32_t)--AR4 >= 0) {
            spend(64);
            break;
        }
        R0 = PIECE;
        find_kind(c);
        if (LEAVE) return;
        if (FLAGS & ZERO) {
            ends();
            return;
        }
        OBJECT(AR0)->kind = R0 = HEAD_OFF;
        head_flies();
        AR6 = AR0;
        process_sleep(3, IN_PIECES, 2);
        return;
    case 2:
        AR2 = AR6 + offsetof(struct object, position) / 4;
        depth_of_place();
        if (-1.2f > F0) {
            spend(88);
            process_sleep(3, IN_PIECES, 2);
            return;
        }
        F0 = OBJECT(AR6)->position.x;              /* it hits the glass */
        F1 = OBJECT(AR6)->position.y;
        F2 = OBJECT(AR6)->position.z;
        ref head = AR6;
        blood_picture(c);
        if (LEAVE) return;
        R0 = 23;
        scene_sound(c);
        if (LEAVE) return;
        AR6 = head;
        struct object *it = OBJECT(AR6);
        it->velocity.x = it->velocity.x * -0.2f;
        it->velocity.z = it->velocity.z * -0.2f;
        it->velocity.y = it->velocity.y * 0.4f;
        AR0 = AR6;
        spin_times(-0.9f);
        process_sleep(40, IN_PIECES, 3);
        return;
    default:
        object_free(AR0 = AR6);
        ends();
        return;
    }
    R0 = PIECE;
    find_kind(c);
    if (LEAVE) return;
    if (FLAGS & ZERO) {
        ends();
        return;
    }
    OBJECT(AR0)->kind = R0 = PIECE_FALLS;
    piece_falls();
    process_sleep(1, IN_PIECES, 1);
}
PORT(8c0b89e0, 400000) { in_pieces(c); }
static void hits_fan(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        AR1 = REF(0x8C31F894u);
        F1 = 0.2f;
        F2 = 0.007f;
        thrown_to();
        R1 = (uint32_t)(int32_t)F1;
        AR2 = R1;
        process_sleep(AR2, 0x8C0B8800u, 1);
        return;
    }
    process_start_as_this(0x8C108800u);
    controller_shakes(c, 4);
    if (LEAVE) return;
    shake(R4 = 4);
    struct object *he = OBJECT(AR6);
    struct process *self = SELF;
    he->velocity = he->spin = (struct vector){0.0f, 0.0f, 0.0f};
    he->fall = 0.0f;
    he->position = the_fan;
    process_kill_id(146);
    self->number[15] = self->number[16] = self->number[17] = F0 = 0.0f;
    AR3 = 0x000C7ADA;
    in_pieces(c);
}
PORT(8c0b8800, 400000) { port_keep_fr12(c, hits_fan); }
PORT(8c0b90a0, 300000) {                           /* splashes from the fan, and the pieces go */
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step > 2) {
        R0 = HEAD_OFF;
        objects_free_kind(c);
        if (!LEAVE) ends();
        return;
    }
    if (step == 2) {
        R0 = PIECE;
        objects_free_kind(c);
        if (LEAVE) return;
        R0 = PIECE_FALLS;
        objects_free_kind(c);
        if (!LEAVE) process_sleep(200, 0x8C0B90A0u, 3);
        return;
    }
    if (!step) {
        AR5 = 30;
    } else if ((int32_t)--AR5 < 0) {
        process_sleep(40, 0x8C0B90A0u, 2);
        return;
    } else {
        spend(35);
    }
    not_busy();
    if (FLAGS & ZERO) fan_spatters();
    process_sleep(1, 0x8C0B90A0u, 1);
}
PORT(8c0b9200, 300000) {                           /* they fall, and drip */
    spend(ROUTINE);
    (void)step_now();
    AR0 = 0;
    for (;; spend(38)) {
        R0 = PIECE_FALLS;
        next_in_world();
        if (FLAGS & ZERO) break;
        OBJECT(AR0)->velocity.y = F0 = OBJECT(AR0)->velocity.y + 0.01f;
        drips_now_and_then(c);
        if (LEAVE) return;
    }
    AR0 = 0;
    R0 = HEAD_OFF;
    next_in_world();
    if (!(FLAGS & ZERO)) {
        F0 = OBJECT(AR0)->velocity.y;
        OBJECT(AR0)->velocity.y = F0 = OBJECT(AR0)->fall + F0;
        drips_now_and_then(c);
        if (LEAVE) return;
        AR2 = AR0 + offsetof(struct object, position) / 4;
    }
    process_sleep(1, 0x8C0B9200u, 1);
}
PORT(8c0b9340, 300000) {                           /* those below the ground go */
    (void)c;
    spend(ROUTINE);
    (void)step_now();
    AR0 = 0;
    for (;;) {
        R0 = PIECE_FALLS;
        next_in_world();
        if (FLAGS & ZERO) break;
        F0 = OBJECT(AR0)->position.y;
        if (1.0f > F0) {
            spend(24);
            continue;
        }
        object_free(AR0);
        AR0 = 0;
        spend(33);
    }
    process_sleep(1, 0x8C0B9340u, 1);
}

/* The camera, and the sound of the fan. */
static void fan_turns(void) {
    spend(ROUTINE);
    ref ar1 = AR1, ar6 = AR6;
    AR6 = fan_itself;
    motion_with(R0 = 1);
    MOTION(AR1)->spin.z = F0 = 0.342f;
    AR6 = ar6;
    AR1 = ar1;
}
PORT(8c0b9560, 100) { (void)c; fan_turns(); }
static void looks_from_fan(void) {
    spend(ROUTINE);
    ref ar0 = AR0;
    F0 = within_turn(towards_fan - half_turn);
    AR0 = fan_arrow;
    OBJECT(AR0)->angles.y = F0;
    fan_turns();
    AR0 = ar0;
}
PORT(8c0b9a40, 200) { (void)c; looks_from_fan(); }
static void arrow_for_fan(kr_ctx *c) {
    spend(ROUTINE);
    AR1 = 0x000CA01E;
    port_call(c, 0x8C0685E0u);
    if (LEAVE) return;
    if (FLAGS & ZERO) {
        fan_arrow = AR5;
        return;
    }
    OBJECT(AR0)->kind = R0 = 120;
    object_show_world(c, AR0);
    if (LEAVE) return;
    struct object *arrow = OBJECT(AR0);
    const struct object *he = VIEW(struct object, AR5);
    arrow->position = he->position;
    arrow->angles = (struct vector){0.0f, he->angles.y, 0.0f};
    fan_arrow = AR0;
    R1 = he->flags & MIRRORED;
    arrow->flags = R0 = (arrow->flags & ~(uint32_t)MIRRORED) | R1;
}
PORT(8c0b9920, 60000) { arrow_for_fan(c); }
#define CIRCLES_THEM 0x8C0B9AE0u
static void beside_them(kr_ctx *c) {               /* close to the winner, from a little to the side */
    spend(ROUTINE);
    const struct object *he = VIEW(struct object, AR5);
    float side = within_turn((half_turn + -he->angles.y) + 0.65f);
    F2 = side;
    port_call(c, 0x8C087DC0u);
    if (LEAVE) return;
    float across = F0;
    F2 = within_turn((half_turn + -he->angles.y) + 0.65f);
    port_call(c, 0x8C087D80u);
    if (LEAVE) return;
    F1 = 1.8f;
    OBJECT(AR6)->position.z = he->position.z + -F0 * 1.8f;
    F0 = F1 * across;
    R1 = he->flags;
    TESTED = R1 & MIRRORED;
    if (R1 & MIRRORED) F0 = -F0;
    OBJECT(AR6)->position.x = he->position.x + F0;
    F0 = (half_turn + -he->angles.y) - 0.95f;
    if (R1 & MIRRORED) F0 = -F0;
    OBJECT(AR6)->angles.y = F0 = within_turn(F0);
}
PORT(8c0b9de0, 2000) { beside_them(c); }
static void circles_them(kr_ctx *c) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (!step) {
        process_start(0x8C0B9CC0u, 144);
        F1 = -0.005f;
        OBJECT(AR5)->velocity.x = F0 = OBJECT(AR5)->position.x * F1;
        OBJECT(AR4)->velocity.x = F0;
        OBJECT(AR5)->velocity.z = F0 = F1 * OBJECT(AR5)->position.z;
        OBJECT(AR4)->velocity.z = F0;
        AR4 = 24;
        OBJECT(AR6)->angles.z = 0.0f;
        OBJECT(AR6)->position.y = -2.1f;
        OBJECT(AR6)->angles.x = F0 = -0.28f;
        step = 1;
    } else if (step == 1) {
        if ((int32_t)--AR4 >= 0) {
            spend(25);
        } else {
            AR4 = 76;
            step = 2;
        }
    } else {
        if ((int32_t)--AR4 < 0) {
            AR4 = SELF->local[FIRST];
            AR5 = SELF->local[SECOND];
            OBJECT(AR5)->velocity.x = OBJECT(AR4)->velocity.x = F0 = 0.0f;
            OBJECT(AR5)->velocity.z = OBJECT(AR4)->velocity.z = 0.0f;
            process_return(c);
            return;
        }
        spend(30);
        step = 2;
    }
    beside_them(c);
    if (!LEAVE) process_sleep(1, CIRCLES_THEM, step);
}
PORT(8c0b9ae0, 60000) { circles_them(c); }
static void curve_to_fan(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        two_again();
        process_return(c);
        return;
    }
    look_at = AR5;
    AR4 = fan_arrow;
    AR5 = 0x000C7B12;
    R4 = 0;
    F7 = 0.0215f;
    process_call(c, curve_looking, 0x8C0BA0C0u, 1);
}
PORT(8c0ba0c0, 60000) { curve_to_fan(c); }
static void curve_with_him(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        two_again();
        process_return(c);
        return;
    }
    look_at = AR5;
    AR4 = fan_arrow;
    AR5 = 0x000C7B28;
    R4 = 0;
    F7 = 0.03f;
    F6 = 3.15f;
    process_call(c, curve_from_point, 0x8C0B9F80u, 1);
}
PORT(8c0b9f80, 60000) { curve_with_him(c); }
#define FAN_CAMERA 0x8C0B9620u
PORT(8c0b9620, 90000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        keep_two();
        process_sleep(61, FAN_CAMERA, 1);
        return;
    case 1:
        arrow_for_fan(c);
        if (!LEAVE) process_call(c, curve_to_fan, FAN_CAMERA, 2);
        return;
    case 2:
        AR6 = the_camera;
        looks_from_fan();
        process_call(c, circles_them, FAN_CAMERA, 3);
        return;
    case 3: process_call(c, curve_with_him, FAN_CAMERA, 4); return;
    default: ends();
    }
}
PORT(8c0b9840, 2000) {                             /* it turns after him as he flies */
    spend(ROUTINE);
    if (!step_now()) {
        SELF->local[FIRST] = AR4;
        F6 = 0.1f;
        SELF->local[SECOND] = AR5;
        AR6 = the_camera;
    } else {
        F6 = F6 + 0.03f;
        spend(35);
    }
    AR1 = AR4;
    turns_towards(c);
    if (!LEAVE) process_sleep(1, 0x8C0B9840u, 1);
}
PORT(8c0b9cc0, 100000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    R0 = step ? 3 : 4;
    scene_sound(c);
    if (LEAVE) return;
    if (!step) process_sleep(157, 0x8C0B9CC0u, 1);
    else if (step < 3) process_sleep(60, 0x8C0B9CC0u, step + 1);
    else process_sleep(95, 0x8C0B9CC0u, 4);
}

/* ---- the spikes ------------------------------------------------------------------------------------------------------------ */

/* The uppercut throws him down on them: three rows of seven, one behind the other. */
#define FALLS_ON_SPIKES 0x8C0F7980u
PORT(8c0f7980, 110000) {                           /* the winner's state */
    spend(ROUTINE);
    uint32_t step = step_now();
    if (!step) {
        fatality_counts();
        drop_weapon(c);
        if (LEAVE) return;
        finishing_move = R0 = 32;
        finish_music(c);
        if (LEAVE) return;
        if (game_phase == 2) film_over = 1;
        process_start(0x8C0F7D60u, 0);
        process_sleep(30, FALLS_ON_SPIKES, 1);
        return;
    }
    if (step == 1) {
        process_call(c, go_down, FALLS_ON_SPIKES, 2);
        return;
    }
    all_unseen(list_7170);
    do_script(c, 0x8C326238u);
}
#define ON_SPIKES 0x8C0F7B40u
PORT(8c0f7b40, 100000) {                            /* he twitches three times */
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        R4 = 3;
        break;
    case 1:
        R5 = 8;
        process_call(c, play_until, ON_SPIKES, 2);
        return;
    case 2:
        if (--R4) {
            spend(108);
            break;
        }
        process_call(c, play_from_here, ON_SPIKES, 3);
        return;
    case 3:
        sway();
        process_sleep(30, ON_SPIKES, 4);
        return;
    default:
        R2 = 61;
        play_numbered(c);
        wait_forever();
        return;
    }
    R5 = 6;
    process_call(c, play_back_until, ON_SPIKES, 1);
}
static void one_spike(kr_ctx *c) {                 /* AR5 */
    spend(ROUTINE);
    AR1 = 0x0015C933;
    port_call(c, 0x8C0685E0u);
    if (LEAVE) return;
    OBJECT(AR0)->light = R0 = effect_light;
    AR5 = AR0;
    spend(ROUTINE);
    list_append(world_objects, AR0);
    OBJECT(AR5)->position.y = -6.0f;
    OBJECT(AR5)->kind = R0 = 16;
    OBJECT(AR5)->angles.y = F2 = -SELF->number[5];
}
PORT(8c0f80a0, 60000) { one_spike(c); }
static void row_of_spikes(kr_ctx *c) {             /* its middle is (R6, R7), and (R4, R5) is the way from one to the next */
    spend(ROUTINE);
    float x = F6, z = F7;
    one_spike(c);
    if (LEAVE) return;
    OBJECT(AR5)->position.x = F6;
    OBJECT(AR5)->position.z = F7;
    for (int side = 0; side < 2; side++) {
        F6 = x;
        F7 = z;
        for (R3 = 3;;) {
            one_spike(c);
            if (LEAVE) return;
            F6 = side ? F6 - F4 : F4 + F6;
            F7 = side ? F7 - F5 : F5 + F7;
            OBJECT(AR5)->position.x = F6;
            OBJECT(AR5)->position.z = F7;
            if (!--R3) break;
            spend(side ? 31 : 36);
        }
    }
}
PORT(8c0f7f40, 400000) { row_of_spikes(c); }
static void next_row(kr_ctx *c) {
    spend(ROUTINE);
    struct process *self = SELF;
    F6 = self->number[0] + self->number[2];
    F7 = self->number[1] + self->number[3];
    self->number[2] = F6;
    self->number[3] = F7;
    row_of_spikes(c);
}
PORT(8c0f7ee0, 400000) { next_row(c); }
PORT(8c0f7d60, 900000) {
    spend(ROUTINE);
    AR4 = AR6;
    F7 = 1.0f;
    R0 = VIEW(struct object, AR4)->flags;
    TESTED = R0 & MIRRORED;
    if (R0 & MIRRORED) F7 = -1.0f;
    R5 = 40;
    view_numbered();
    struct process *self = SELF;
    F2 = self->goal_angles.y;
    sine_and_cosine();
    F2 = 6.0f;
    F6 = F0 * F2;
    F7 = F1 * F2;
    F0 = F0 * 1.1f;
    F1 = F1 * 1.1f;
    F5 = F0;
    F4 = -F1;
    F6 = self->goal.x + F6;
    F7 = self->goal.z + F7;
    self->number[0] = F0 = F5 * 1.3f;
    self->number[1] = F1 = F1 * 1.3f;
    self->number[2] = F6;
    self->number[3] = F7;
    row_of_spikes(c);
    if (LEAVE) return;
    next_row(c);
    if (LEAVE) return;
    next_row(c);
    if (!LEAVE) do_script(c, 0x8C326254u);
}
