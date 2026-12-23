/* The fatalities: what each character does to a loser who can only sway. Their parts are in finish_parts.c.
 *
 * Every one begins as a process of the winner's. It brings the loser before him (other_comes), who goes on in a script
 * of his own, and becomes the script of the winner. Some addresses are only known to those scripts.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "effects.h"
#include "scenes.h"

enum { HEAD = 2, NECK = 3, WAIST = 4 };
enum { THINGS = 38 };                              /* the id of what belongs to a fatality */

static void begins(uint32_t routine, uint32_t id) {
    R2 = id;
    AR2 = routine;
    spend(ROUTINE);
    process_create(AR2);
}
static void missile_with(kr_ctx *c, ref model) {   /* AR0 is an object from it, on the world's list. 0 with zero set if not */
    AR1 = model;
    port_call(c, 0x8C0685E0u);
}

/* ---- which one ---------------------------------------------------------------------------------------------------- */

#define FIRST_ONES  0x8C31E3ECu                     /* by character */
#define SECOND_ONES 0x8C31E44Cu

void fatality_counts(void) {                       /* a player alone counts them */
    int8_t alone = GLOBAL(int8_t, 0x8C3378CFu);
    if (alone == 1 && round_winner == 1) GLOBAL(uint32_t, 0x8C3377B8u)++;
    if (alone == 2 && round_winner == 2) GLOBAL(uint32_t, 0x8C3377B8u)++;
}
static void finish_him(kr_ctx *c, uint32_t list) {
    spend(ROUTINE);
    fatality_counts();
    R0 = SELF->character;
    SELF->character = R0;
    R0 += 25;
    finishing_move = R0;
    sway();
    if (game_phase == 2) GLOBAL(int8_t, 0x8C31E6D8u) = 1;
    GLOBAL(ref, 0x8C2F7150u) = round_winner == 1 ? fighter_2_process : fighter_1_process;
    port_go_on(c, GLOBAL(uint32_t, list + 4 * SELF->character));
}
PORT(8c0b5d20, 400000) { finish_him(c, FIRST_ONES); }
PORT(8c0b5e20, 400000) { finish_him(c, SECOND_ONES); }
PORT(8c0f7720, 400000) { spend(ROUTINE); finish_him(c, FIRST_ONES); }
PORT(8c0b5f20, 400000) {                           /* Quan Chi's: the loser's own */
    spend(ROUTINE);
    AR0 = SELF->opponent_process;
    R0 = VIEW(struct process, AR0)->character;
    if (R0 == QUAN_CHI) {
        port_go_on(c, 0x8C0B7520u);
        return;
    }
    AR1 = HALVED(FIRST_ONES) + R0;
    AR1 = *VIEW(ref, AR1);
    port_go_on(c, AR1);
}

/* ---- how the two stand ---------------------------------------------------------------------------------------------- */

#define LOSER 0x8C0EF4A0u                          /* he goes through a script of his own */
PORT(8c0ef4a0, 60000) { spend(ROUTINE); AR6 = AR4; do_script(c, 0x8C324E38u); }
static void other_comes(float near) {
    AR4 = SELF->opponent;
    begins(LOSER, 0);
    AR4 = SELF->opponent;
    AR5 = AR6;
    F6 = near;
    comes_near();
}
/* R5 is 1 or -1: the side the opponent is on. */
static void which_side(void) {
    spend(ROUTINE);
    opponent_on_right();
    AR4 = SELF->opponent;
    F5 = FLAGS & CARRY ? 1.0f : -1.0f;
}
PORT(8c0b64e0, 60) { (void)c; which_side(); }
static void face_by_side(void) {
    spend(ROUTINE);
    int right = F5 == 1.0f;
    if (!right) R2 = 0;
    R0 = right ? 0 : 1;
    R1 = right ? 1 : R2;
    R0 |= 0x80000;
    R1 |= 0x80000;
    OBJECT(AR6)->flags = R0;
    OBJECT(AR4)->flags = R1;
}
PORT(8c0b6560, 24) { (void)c; face_by_side(); }
static void to_the_camera(void) {
    spend(ROUTINE);
    F0 = 4.71f;
    OBJECT(AR4)->angles.y = 4.71f;
    OBJECT(AR6)->angles.y = 4.71f;
}
PORT(8c0b6600, 24) { to_the_camera(); c->r[0] = 0x8C0B6638u; }

static void sounds(kr_ctx *c, ref which) {         /* AR0 stays */
    ref ar0 = AR0;
    R0 = which;
    play_at(c);
    if (!LEAVE) AR0 = ar0;
}
static void sound(kr_ctx *c, uint32_t number) { R2 = number; play_numbered(c); }

/* ---- Liu Kang, Fujin, Shinnok, Reptile, Kai ------------------------------------------------------------------------- */

PORT(8c0b5fa0, 400000) {
    spend(ROUTINE);
    if (!step_now()) {
        process_call(c, finish_in_middle, 0x8C0B5FA0u, 1);
        return;
    }
    sway();
    do_script(c, 0x8C31E4ACu);
}
PORT(8c0b6080, 400000) {
    spend(ROUTINE);
    if (!step_now()) process_call(c, finish_in_middle, 0x8C0B6080u, 1);
    else do_script(c, 0x8C31E4E4u);
}
PORT(8c0b6140, 400000) {
    spend(ROUTINE);
    if (!step_now()) {
        process_call(c, finish_in_middle, 0x8C0B6140u, 1);
        return;
    }
    which_side();
    struct object *he = OBJECT(AR6), *other = OBJECT(AR4);
    F0 = 0.0f;
    other->position.z = 0.0f;
    he->position.z = 0.0f;
    he->position.x = 0.0f;
    other->position.x = F5;
    GLOBAL(float, 0x8C31627Cu) = GLOBAL(float, 0x8C316274u) = 0.0f;
    GLOBAL(float, 0x8C316280u) = GLOBAL(float, 0x8C316278u) = -1.0f;
    to_the_camera();
    face_by_side();
    F5 = F5 * 5.0f;
    other->position.x = F5;
    R0 = 0;
    GLOBAL(uint32_t, 0x8C31632Cu) = 0;
    do_script(c, 0x8C31E564u);
}
PORT(8c0b62e0, 300000) {                            /* fire comes down on him */
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step > 1) {
        object_free_quietly(AR6);
        spend(ROUTINE);
        process_end_self();
        return;
    }
    if (!step) {
        missile_begins();
        missile_from(c, 0x8C31E5C0u);
        if (LEAVE) return;
        if (FLAGS & ZERO) {
            spend(ROUTINE);
            process_end_self();
            return;
        }
        AR6 = AR0;
        struct object *fire = OBJECT(AR6);
        fire->angles.z = 5.88f;
        AR4 = SELF->opponent;
        F4 = OBJECT(AR4)->position.x;
        F5 = OBJECT(AR4)->position.z;
        towards_place();
        F4 = F4 * 0.3f;
        fire->velocity.x = F4;
        fire->velocity.y = F0 = 0.08f;
    } else {
        F0 = OBJECT(AR4)->position.x;
        F1 = OBJECT(AR6)->position.x - F0;
        if (F1 < 0.0f) F1 = -F1;
        if (!(F1 > 1.3f)) {
            R0 = 178;
            opponent_reacts(c);
            if (!LEAVE) process_sleep(15, 0x8C0B62E0u, 2);
            return;
        }
        spend(50);
    }
    process_sleep(1, 0x8C0B62E0u, 1);
}

PORT(8c0b6660, 400000) {
    spend(ROUTINE);
    if (!step_now()) {
        process_call(c, finish_here, 0x8C0B6660u, 1);
        return;
    }
    which_side();
    OBJECT(AR4)->position.x = F5;
    OBJECT(AR6)->position.x = 0.0f;
    F0 = arena_radius - 1.0f;
    OBJECT(AR6)->position.z = F0;
    OBJECT(AR4)->position.z = F0;
    face_by_side();
    to_the_camera();
    sway();
    do_script(c, 0x8C31E5D0u);
}
PORT(8c0b67c0, 100000) {
    spend(ROUTINE);
    animation_hold();
    opponent_calls(c, 0x8C068140u);
    if (!LEAVE) do_script(c, 0x8C31E5F0u);
}
PORT(8c0b6800, 300000) {                            /* a fireball from far off, at the camera */
    spend(ROUTINE);
    if (!step_now()) {
        missile_begins();
        missile_from(c, 0x8C31E644u);
        if (LEAVE) return;
        AR6 = AR0;
        AR1 = the_camera;
        OBJECT(AR1)->position.y = F0 = OBJECT(AR1)->position.y - 0.5f;
        AR1 += offsetof(struct object, position) / 4;
        F1 = 1.0f;
        F2 = 0.0f;
        thrown_to();
        AR1 = the_camera;
        OBJECT(AR1)->position.y = OBJECT(AR1)->position.y + 0.5f;
        OBJECT(AR6)->angles.y = 4.71f;
        OBJECT(AR6)->angles.z = F0 = 0.5f;
    } else {
        F0 = OBJECT(AR6)->position.z;
        AR1 = the_camera;
        F1 = OBJECT(AR1)->position.z - F0;
        if (F1 < 0.0f) F1 = -F1;
        if (!(F1 > 2.5f)) {
            object_free_quietly(AR6);
            R0 = 177;
            opponent_reacts(c);
            if (!LEAVE) wait_forever();
            return;
        }
        spend(46);
    }
    process_sleep(1, 0x8C0B6800u, 1);
}

PORT(8c0b69c0, 4000000) {
    spend(ROUTINE);
    if (!step_now()) {
        process_call(c, finish_here, 0x8C0B69C0u, 1);
        return;
    }
    place_find();
    R1 = R0;
    AR0 = HALVED(0x8C56D158u);
    model_read_into(c);
    if (LEAVE) return;
    which_side();
    OBJECT(AR4)->position.x = F5;
    F0 = 0.0f;
    OBJECT(AR6)->position.x = 0.0f;
    OBJECT(AR6)->position.z = 0.0f;
    OBJECT(AR4)->position.z = 0.0f;
    face_by_side();
    to_the_camera();
    do_script(c, 0x8C31E654u);
}
/* Two huge hands come out of the ground and close on him. */
static void hands_open(kr_ctx *c) { port_go_on(c, 0x8C0D70A0u); }
PORT(8c0b6b40, 90000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (!step) {
        AR4 = AR6;
        director_begins();
        process_call(c, hands_open, 0x8C0B6B40u, 1);
        return;
    }
    if (step == 1) {
        GLOBAL(uint32_t, 0x8C3161F0u) = R0 = 1;
        AR4 = SELF->opponent;
        process_start(0x8C0B6D60u, THINGS);
        process_start(0x8C0B6DC0u, THINGS);
        process_sleep(300, 0x8C0B6B40u, 2);
        return;
    }
    R0 = 52;
    after_finish(0x8C0A59C0u);
    port_go_on(c, 0x8C0D6EC0u);
}
PORT(8c0b6cc0, 60000) {                            /* the hole in the ground */
    spend(ROUTINE);
    port_call(c, 0x8C0D84C0u);
    if (LEAVE) return;
    AR0 = OBJECT(AR6)->parts;
    many(2);
    OBJECT(AR6)->position.x = OBJECT(AR4)->position.x;
    OBJECT(AR6)->position.z = OBJECT(AR4)->position.z;
    spend(ROUTINE);
    process_end_self();
}
static void hand_there(kr_ctx *c) {
    spend(ROUTINE);
    AR1 = HALVED(0x8C56DAE4u);
    object_from_model_numbered(c);
    if (LEAVE) return;
    if (FLAGS & ZERO) {
        wait_forever();
        return;
    }
    AR6 = AR0;
    object_draw_solid();
    object_show_world(c, AR0);
    if (LEAVE) return;
    struct object *hand = OBJECT(AR6);
    F4 = 0.0f;
    hand->position.z = 0.0f;
    hand->angles.y = OBJECT(AR5)->angles.y;
    R1 = OBJECT(AR5)->flags & MIRRORED;
    R0 = (hand->flags & ~(uint32_t)MIRRORED) | R1 | 0x81000;
    hand->flags = R0;
    hand->light = effect_light;
    hand->position.x = F3 = OBJECT(AR4)->position.x;
}
PORT(8c0b6ec0, 60000) { hand_there(c); }
PORT(8c0b6d60, 60000) {
    spend(ROUTINE);
    process_start(0x8C0B6CC0u, THINGS);
    hand_there(c);
    if (!LEAVE) do_script(c, 0x8C31E680u);
}
PORT(8c0b6dc0, 60000) {
    spend(ROUTINE);
    hand_there(c);
    if (LEAVE) return;
    turn_over();
    do_script(c, 0x8C31E6A4u);
}
PORT(8c0b6e20, 60000) {
    spend(ROUTINE);
    controller_shakes(c, 4);
    ref ar6 = AR6;
    AR6 = AR4;
    spend(ROUTINE);
    R0 = OBJECT(AR6)->flags |= HIDDEN;
    blood_runs();
    AR6 = ar6;
    do_script(c, 0x8C31E6BCu);
}

/* ---- Raiden ---------------------------------------------------------------------------------------------------------- */

PORT(8c0ec680, 4000000) {
    spend(ROUTINE);
    if (!step_now()) {
        process_call(c, finish_in_middle, 0x8C0EC680u, 1);
        return;
    }
    place_find();
    R1 = R0;
    AR0 = 0x0015B43B;
    model_read_into(c);
    if (LEAVE) return;
    which_side();
    face_by_side();
    other_comes(1.25f);
    do_script(c, 0x8C324A04u);
}
PORT(8c0ec820, 60000) {
    spend(ROUTINE);
    if (!step_now()) {
        AR4 = 0x0014CF04;
        R5 = GLOBAL(uint32_t, 0x8C533C14u) - 1;
        AR5 = 0;
        F6 = 0.05f;
        F7 = 0.1f;
        process_call(c, blend_into, 0x8C0EC820u, 1);
        return;
    }
    OBJECT(AR6)->animation = AR4;
    OBJECT(AR6)->frame = (int32_t)R5;
    do_script(c, 0x8C324A10u);
}
PORT(8c0ec960, 600000) {
    spend(ROUTINE);
    R0 = 24;
    weapon_by_character(c);
    if (!LEAVE) do_script(c, 0x8C324A28u);
}
PORT(8c0ec9a0, 60000) { spend(ROUTINE); do_script(c, 0x8C324A60u); }
static int all_of_kind_go(kr_ctx *c, uint32_t kind, unsigned turn) {
    for (;; spend(turn)) {
        object_free_kind(c, kind);
        if (LEAVE) return 0;
        object_find_kind(c, kind);
        if (LEAVE) return 0;
        if (FLAGS & ZERO) return 1;
    }
}
PORT(8c0ec9c0, 200000) {                           /* the lightning stops */
    spend(ROUTINE);
    if (!all_of_kind_go(c, 145, 15) || !all_of_kind_go(c, 193, 9)) return;
    static const uint16_t stop[] = {621, 623, 193, 192, 622};
    for (unsigned i = 0; i < 5; i++) process_kill_all_of(stop[i]);
    begins(0x8C0ECC60u, 619);
    do_script(c, 0x8C324A78u);
}
PORT(8c0ecaa0, 60000) { spend(ROUTINE); do_script(c, 0x8C324A94u); if (!LEAVE) process_end(); }
PORT(8c0ecae0, 24) { (void)c; spend(ROUTINE); process_sleep(1, 0x8C0ECAE0u, 1); }
/* Is the character R0 a woman? Carry is set if so. */
static void is_woman(void) {
    spend(ROUTINE);
    ref ar0 = AR0;
    AR0 = 0x000C868A;
    for (;; spend(16)) {
        R1 = *VIEW(uint32_t, AR0++);
        if (!R1 || R1 == R0) break;
    }
    set_flag(CARRY, !!R1);
    AR0 = ar0;
}
PORT(8c0d9da0, 200) { (void)c; is_woman(); }
PORT(8c0ecb40, 55000) {
    spend(ROUTINE);
    if (!step_now()) {
        process_sleep(10, 0x8C0ECB40u, 1);
        return;
    }
    controller_shakes(c, 4);
    R0 = AR4;
    is_woman();
    sounds(c, FLAGS & CARRY ? REF(0x8C31B6C4u) : REF(0x8C31B6C0u));
    if (!LEAVE) process_end();
}
PORT(8c0ecc60, 200000) {                            /* he falls */
    spend(ROUTINE);
    uint32_t step = step_now();
    if (!step) {
        process_sleep(38, 0x8C0ECC60u, 1);
        return;
    }
    if (step == 1) {
        sounds(c, 0x000C6DA2);
        if (!LEAVE) process_sleep(15, 0x8C0ECC60u, 2);
        return;
    }
    sounds(c, 0x000C6DA7);
    if (LEAVE) return;
    controller_shakes(c, 2);
    fighter_lands(c);
    if (!LEAVE) process_end();
}
static void like_the_winner(void) {
    AR5 = SELF->opponent;
    AR4 = AR6;
    turned_like(AR4, AR5);
    stands_like(AR4, AR5);
}
PORT(8c0ecda0, 60000) {
    spend(ROUTINE);
    like_the_winner();
    begins(0x8C0ECB40u, 619);
    AR4 = SELF->character;
    EDIT(struct process, AR0)->ar4 = AR4;
    do_script(c, 0x8C324AA0u);
}
PORT(8c0ece80, 60000) {
    spend(ROUTINE);
    AR4 = AR6;
    AR5 = SELF->opponent;
    begins(0x8C0EF7E0u, 621);
    do_script(c, 0x8C324AB8u);
}
/* Lightning runs through him: four pictures of it on two of his parts, and sparks, more and more of them. */
enum { ON_WAIST_OTHER = 3, CHEST_AT = 4, WAIST_AT = 5, ON_CHEST = 6, ON_WAIST = 7, ON_CHEST_OTHER = 8 };   /* of the process's own words */
static void lightning_on(kr_ctx *c) {              /* a picture where the motion AR1 is */
    spend(ROUTINE);
    if (!object_from_script(c, R0) || LEAVE) return;
    struct object *it = OBJECT(AR0);
    it->kind = 145;
    object_show_world(c, AR0);
    if (LEAVE) return;
    it->position = MOTION(AR1)->place;
    F0 = it->position.z;
}
PORT(8c0eff40, 9000) { lightning_on(c); }
static void lightning_here(kr_ctx *c) { spend(ROUTINE); R0 = 0x000C7B60; lightning_on(c); }
PORT(8c0efec0, 9000) { lightning_here(c); }
PORT(8c0eff00, 9000) { lightning_here(c); }
static void other_way_round(void) { spend(ROUTINE); R0 = OBJECT(AR0)->flags |= MIRRORED; }
PORT(8c0efe80, 24) { other_way_round(); c->r[0] = R0; }
static void both_scripts(ref first, ref second, ref script, ref other) {
    AR6 = first;
    motion_with(R0 = 1);
    AR2 = AR1;
    AR6 = second;
    motion_with(R0 = 1);
    MOTION(AR1)->script = MOTION(AR1)->next = script;
    MOTION(AR2)->script = MOTION(AR2)->next = R0 = other;
}
static int lightning_begins(kr_ctx *c) {
    struct process *self = SELF;
    self->local[FIRST] = AR4;
    self->local[SECOND] = AR5;
    AR6 = AR4;
    motions_start_over();
    parts_find_places(c);
    if (LEAVE) return 0;
    motion_with(R0 = 3);
    self->local[CHEST_AT] = AR1;
    motion_with(R0 = 4);
    self->local[WAIST_AT] = AR1;
    static const uint8_t pictures[] = {ON_CHEST, ON_WAIST, ON_CHEST_OTHER, ON_WAIST_OTHER};
    for (unsigned i = 0; i < 4; i++) {
        if (i == 2) AR1 = self->local[CHEST_AT];
        lightning_here(c);
        if (LEAVE) return 0;
        if (FLAGS & ZERO) {
            spend(ROUTINE);
            process_end_self();
            return 0;
        }
        if (i > 1) other_way_round();
        self->local[pictures[i]] = AR0;
    }
    return 1;
}
PORT(8c0ef7e0, 90000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    struct process *self = SELF;
    if (!step) {
        if (lightning_begins(c)) process_sleep(5, 0x8C0EF7E0u, 1);
        return;
    }
    if (step == 1) {
        both_scripts(self->local[ON_CHEST], self->local[ON_CHEST_OTHER], 0x000C7B69, 0x000C7B6F);
        both_scripts(self->local[ON_WAIST], self->local[ON_WAIST_OTHER], 0x000C7B7F, 0x000C7B85);
        AR4 = self->local[FIRST];
        AR5 = self->local[SECOND];
        begins(0x8C0EFCA0u, 622);
        R4 = 4;
    } else {
        if (++R4 > 120) R4 = 120;
        spend(118);
    }
    R5 = R4 >> 2;
    AR1 = self->local[CHEST_AT] + offsetof(struct motion, place) / 4;
    not_busy();
    R1 = 0x000C9E69;
    bursts_if_few();
    R1 = 0x000C9E4A;
    bursts_if_few();
    AR1 = self->local[WAIST_AT] + offsetof(struct motion, place) / 4;
    R1 = 0x000C9E69;
    bursts_if_few();
    not_busy();
    R1 = 0x000C9E4A;
    bursts_if_few();
    process_sleep(3, 0x8C0EF7E0u, 2);
}
PORT(8c0efca0, 200000) {                            /* and what is heard */
    spend(ROUTINE);
    if (!step_now()) {
        SELF->local[FIRST] = AR4;
        SELF->local[SECOND] = AR5;
        R0 = 12;
        first_speaks(c);
        if (LEAVE) return;
        begins(0x8C0EFDC0u, 623);
        R0 = 44;
        scene_sound(c);
        if (LEAVE) return;
        GLOBAL(uint32_t, 0x8C32622Cu) = GLOBAL(uint32_t, 0x8C2E8958u);
        process_sleep(211, 0x8C0EFCA0u, 1);
        return;
    }
    R0 = 30;
    scene_sound(c);
    if (!LEAVE) process_sleep(47, 0x8C0EFCA0u, 2);
}
PORT(8c0efdc0, 100000) {
    spend(ROUTINE);
    R0 = random_below(3) + 31;
    scene_sound(c);
    if (LEAVE) return;
    R0 = random_below(15) + 15;
    process_sleep(R0, 0x8C0EFDC0u, 1);
}

/* ---- Tanya ------------------------------------------------------------------------------------------------------------ */

static void in_front(void) {                        /* the two are drawn before everything else */
    R0 = 0;
    picture_set_layer(R0);
    GLOBAL(uint32_t, 0x8C316324u) = R0 = 500;
}
PORT(8c0ecf00, 400000) {
    spend(ROUTINE);
    if (!step_now()) {
        process_call(c, finish_in_middle, 0x8C0ECF00u, 1);
        return;
    }
    in_front();
    which_side();
    face_by_side();
    other_comes(1.0f);
    OBJECT(AR6)->position.y = F0 = OBJECT(AR6)->position.y - 0.15f;
    sway();
    fighter_stand(AR6);
    do_script(c, 0x8C324AC8u);
}
PORT(8c0ed0c0, 60000) {
    spend(ROUTINE);
    AR4 = SELF->opponent;
    R0 = OBJECT(AR4)->moving.previous;
    if (R0 == 1) R0 = character_1;
    if (R0 != 1) R0 = character_2;
    is_woman();
    if (FLAGS & CARRY) OBJECT(AR6)->position.y = F0 = OBJECT(AR6)->position.y + 0.08f;
    do_script(c, 0x8C324AF0u);
}
PORT(8c0ed180, 60000) {
    spend(ROUTINE);
    if (!step_now()) {
        own_animations();
        AR1 = R0;
        R0 = 0;
        object_animate(AR6, AR1, 0);
        sway();
        face_opponent();
        process_sleep(120, 0x8C0ED180u, 1);
        return;
    }
    face_away();
    picture_set_layer(R0 = 6);
    spend(ROUTINE);
    do_script(c, 0x8C3272E8u);
}
PORT(8c0ed280, 60000) { spend(ROUTINE); like_the_winner(); do_script(c, 0x8C324B4Cu); }
PORT(8c0ed300, 60000) { spend(ROUTINE); do_script(c, 0x8C324B88u); if (!LEAVE) wait_forever(); }
PORT(8c0ed340, 55000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (!step) {
        process_sleep(33, 0x8C0ED340u, 1);
        return;
    }
    sounds(c, step == 1 ? 0x000C6DAB : 0x000C6DAA);
    if (LEAVE) return;
    controller_shakes(c, step == 1 ? 0 : 1);
    if (step == 1) process_sleep(20, 0x8C0ED340u, 2);
    else process_end();
}
PORT(8c0ed480, 100000) {                             /* two steps, and seven blows */
    spend(ROUTINE);
    static const struct { uint32_t sound; int8_t shakes; uint8_t wait; } blows[] = {
        {0x000C6DAC, 0, 20}, {0x000C6DAD, 1, 23}, {0x000C6DAE, 0, 13}, {0x000C6DA7, 2, 15}, {0x000C6DAC, -1, 20},
        {0x000C6DAC, -1, 33}, {0x000C6DA6, 1, 0}};
    uint32_t step = step_now();
    if (!step) {
        process_sleep(45, 0x8C0ED480u, 1);
        return;
    }
    if (step < 3) {
        play_random_step(c);
        if (!LEAVE) process_sleep(step == 1 ? 12 : 8, 0x8C0ED480u, step + 1);
        return;
    }
    uint32_t i = step > 9 ? 6 : step - 3;
    sounds(c, blows[i].sound);
    if (LEAVE) return;
    if (blows[i].shakes >= 0) controller_shakes(c, (uint32_t)blows[i].shakes);
    if (i == 6) process_end();
    else process_sleep(blows[i].wait, 0x8C0ED480u, step + 1);
}

/* ---- Johnny Cage (and Goro, who has none of his own) -------------------------------------------------------------------- */

PORT(8c0ed840, 400000) {
    spend(ROUTINE);
    if (!step_now()) {
        process_call(c, finish_in_middle, 0x8C0ED840u, 1);
        return;
    }
    other_comes(0.85f);
    do_script(c, 0x8C324B98u);
}
static void cage_ducks(kr_ctx *c) {
    spend(ROUTINE);
    show_ducked();
    do_script(c, 0x8C324BA8u);
}
PORT(8c0ed9c0, 60000) { cage_ducks(c); }
PORT(8c0ed980, 60000) {
    spend(ROUTINE);
    R0 = 0;
    stack_push(0x8C0ED9C0u);
    go_through(c, R0);
}
PORT(8c0eda00, 20000) {                            /* three blows from below, and one more */
    spend(ROUTINE);
    uint32_t step = step_now();
    switch (step) {
    case 0:
        R4 = 3;
        break;
    case 1:
        R5 = 8;
        process_call(c, play_until, 0x8C0EDA00u, 2);
        return;
    case 2:
        if (!--R4) {
            process_call(c, play_from_here, 0x8C0EDA00u, 3);
            return;
        }
        spend(98);
        break;
    default:
        do_script(c, 0x8C324C00u);
        return;
    }
    R5 = 6;
    process_call(c, play_back_until, 0x8C0EDA00u, 1);
}
PORT(8c0edbe0, 200000) {                           /* the head is off */
    spend(ROUTINE);
    controller_shakes(c, 4);
    part_hides_with(HEAD);
    begins(0x8C0EDDA0u, 619);
    R0 = 4;
    bleed(c);
    if (LEAVE) return;
    AR4 = AR6;
    begins(0x8C0D7E40u, 619);
    do_script(c, 0x8C324C24u);
    if (!LEAVE) controller_shakes(c, 1);
}
PORT(8c0edcc0, 60000) {
    spend(ROUTINE);
    if (step_now()) {
        wait_forever();
        return;
    }
    motions_start_over();
    parts_find_places(c);
    if (LEAVE) return;
    motion_with(R0 = HEAD);
    pool_under(c);
    if (!LEAVE) process_sleep(80, 0x8C0EDCC0u, 1);
}
/* What a character's neck looks like goes onto AR6: the first fighter's if AR4 is 0, or the second one's. */
void neck_of(void) {
    spend(ROUTINE);
    ref ar0 = AR0, ar1 = AR1, ar6 = AR6;
    R0 = AR4 ? character_2 : character_1;
    AR1 = *VIEW(ref, 0x000C7AC1 + R0);
    parts_from_model();
    if (!(FLAGS & ZERO)) {
        F0 = 0.0f;
        PART(AR0)->angles = PART(AR0)->position = (struct vector){0.0f, 0.0f, 0.0f};
        AR1 = OBJECT(AR6)->parts;
        part_attach();
        set_flag(ZERO, !AR0);
    }
    AR6 = ar6;
    AR1 = ar1;
    AR0 = ar0;
}
PORT(8c0b8f20, 20000) { (void)c; neck_of(); }
static void head_there(kr_ctx *c) {
    spend(ROUTINE);
    AR0 = part_with(AR6, R0 = HEAD);
    AR1 = PART(AR0)->mesh;
    object_from_model_numbered(c);
    if (LEAVE || FLAGS & ZERO) return;
    object_draw_solid();
    show_in_world(c);
    if (LEAVE) return;
    struct object *head = OBJECT(AR6);
    const struct object *his = VIEW(struct object, AR4);
    head->position = (struct vector){his->position.x, his->position.y - 0.6f, his->position.z};
    head->angles = his->angles;
    head->flags = R0 = his->flags ^ MIRRORED;
    head->light = his->light;
    AR0 = head->parts;
    PART(AR0)->position = (struct vector){0.0f, 0.0f, 0.0f};
    F0 = 0.0f;
    neck_of();
}
PORT(8c0ef520, 60000) { head_there(c); }
static void head_bounces(kr_ctx *c) {              /* three times. For process_call */
    spend(ROUTINE);
    if (!step_now()) {
        AR4 = 3;
        F6 = 0.01f;
    }
    struct object *head = OBJECT(AR6);
    for (;; spend(94)) {
        F0 = head->position.y;
        if (!(F0 > -0.05f)) {
            head->velocity.y = F0 = F6 + head->velocity.y;
            process_sleep(1, 0x8C0EF680u, 1);
            return;
        }
        head->velocity.y = 0.0f;
        head->position.y = -0.06f;
        F0 = head->spin.x;
        if (F0 > 0.0f) {
            F0 = F0 - 0.2f;
            if (!(F0 > 0.05f)) F0 = 0.0f;
        } else if (F0 != 0.0f) {
            F0 = 0.2f + F0;
            if (!(-0.05f > F0)) F0 = 0.0f;
        }
        head->spin.x = F0;
        if (!--AR4) break;
        head->velocity.y = F0 = -0.07f;
    }
    F0 = 0.0f;
    head->velocity.x = 0.0f;
    process_return(c);
}
PORT(8c0ef680, 1000) { head_bounces(c); }
PORT(8c0edda0, 100000) {
    spend(ROUTINE);
    if (!step_now()) {
        AR4 = AR6;
        head_there(c);
        if (LEAVE) return;
        OBJECT(AR6)->spin.x = 0.425f;
        OBJECT(AR6)->velocity.x = 0.03f;
        OBJECT(AR6)->velocity.y = F0 = -0.15f;
        process_call(c, head_bounces, 0x8C0EDDA0u, 1);
        return;
    }
    F0 = OBJECT(AR6)->position.x;
    F1 = OBJECT(AR6)->position.z;
    pool_at(c);
    if (!LEAVE) process_end();
}
PORT(8c0ef4e0, 200) { (void)c; spend(ROUTINE); object_start(AR6); process_end(); }

/* ---- Sonya ------------------------------------------------------------------------------------------------------------- */

#define turns_left GLOBAL(uint32_t, 0x8C326224u)    /* how often she still does it */
#define his_character GLOBAL(uint32_t, 0x8C326228u)

PORT(8c0edf00, 400000) {
    spend(ROUTINE);
    if (!step_now()) {
        process_call(c, finish_in_middle, 0x8C0EDF00u, 1);
        return;
    }
    in_front();
    which_side();
    face_by_side();
    other_comes(1.5f);
    sway();
    do_script(c, 0x8C324C50u);
}
PORT(8c0ee0a0, 60000) { spend(ROUTINE); sounds(c, 0x000C6DA3); if (!LEAVE) do_script(c, 0x8C324C60u); }
static void once_more(kr_ctx *c) { spend(ROUTINE); do_script(c, 0x8C324C80u); }
PORT(8c0ee160, 60000) { once_more(c); }
PORT(8c0ee120, 60000) { spend(ROUTINE); R0 = turns_left = 2; once_more(c); }
static uint32_t own_pop(void) {
    struct process *self = SELF;
    AR0 = --self->stack;
    return R0 = *VIEW(uint32_t, AR0);
}
static void own_push(uint32_t value) {
    struct process *self = SELF;
    AR0 = self->stack;
    *EDIT(uint32_t, AR0) = value;
    self->stack = ++AR0;
}
static void turn_begins(void) {                    /* the camera goes somewhere else each time */
    spend(ROUTINE);
    own_push(R0);
    R0--;
    if ((int32_t)R0 >= 0) {
        AR3 = R0 + 0x000C9391;
        R0 = *VIEW(uint32_t, AR3);
        after_finish(0x8C0A5900u);
    }
    own_pop();
}
PORT(8c0ee400, 9000) { (void)c; turn_begins(); }
static void turn_kick(kr_ctx *c) {
    spend(ROUTINE);
    turn_begins();
    own_push(R0);
    do_script(c, 0x8C324CACu);
}
PORT(8c0ee2c0, 60000) { turn_kick(c); }
PORT(8c0ee180, 60000) {
    spend(ROUTINE);
    R0 = turns_left;
    if (R0 == 1) turn_kick(c);
    else do_script(c, 0x8C324CA0u);
}
static void turn_over_or_again(kr_ctx *c) {
    spend(ROUTINE);
    R0 = turns_left = R0 - 1;
    if (R0) {
        once_more(c);
        return;
    }
    picture_set_layer(R0 = 6);
    do_script(c, 0x8C324CC4u);
}
PORT(8c0ee3a0, 60000) { turn_over_or_again(c); }
PORT(8c0ee340, 60000) { spend(ROUTINE); own_pop(); turn_over_or_again(c); }
PORT(8c0ee1e0, 60000) {
    spend(ROUTINE);
    if (!step_now()) {
        R0 = turns_left;
        turn_begins();
        own_push(R0);
        process_sleep(15, 0x8C0EE1E0u, 1);
        return;
    }
    own_pop();
    turn_over_or_again(c);
}
PORT(8c0ee4c0, 60000) {
    spend(ROUTINE);
    his_character = R0 = SELF->character;
    like_the_winner();
    do_script(c, 0x8C324CE4u);
}

/* He is cut in two: the lower half stands, and the upper one is a model of its own. Each has a process, which goes
 * through its script twice, and blood runs between the two. */
enum { TIMES = 0, LOWER = 1, HE = 2, HIMSELF = 3 };    /* of a half's own words */
static void lower_sways(kr_ctx *c) {
    spend(ROUTINE);
    AR4 = SELF->local[LOWER];
    AR5 = SELF->local[HE];
    AR6 = SELF->local[HIMSELF];
    AR4 = AR6;
    begins(0x8C0CE120u, 615);
    do_script(c, 0x8C324CF4u);
}
static void lower_falls(kr_ctx *c) { spend(ROUTINE); do_script(c, 0x8C324D30u); }
PORT(8c0ee660, 60000) { lower_sways(c); }
PORT(8c0ee940, 60000) { lower_falls(c); }
PORT(8c0ee560, 60000) {
    spend(ROUTINE);
    begins(0x8C0EE960u, 620);
    if (FLAGS & CARRY) {
        lower_falls(c);
        return;
    }
    EDIT(struct process, AR0)->ar4 = AR7;
    part_hides_with(11);
    part_hides_with(12);
    part_alone_hides_with(WAIST);
    struct process *self = SELF;
    self->local[TIMES] = AR2 = 2;
    self->local[LOWER] = AR4;
    self->local[HE] = AR5;
    self->local[HIMSELF] = AR6;
    lower_sways(c);
}
PORT(8c0ee700, 60000) {
    spend(ROUTINE);
    OBJECT(AR6)->animation = R0 = 0x0014D2AF;
    do_script(c, 0x8C324D08u);
}
static void lower_again(kr_ctx *c) {
    spend(ROUTINE);
    R0 = SELF->local[TIMES] - 1;
    if (!R0) {
        lower_falls(c);
        return;
    }
    SELF->local[TIMES] = R0;
    lower_sways(c);
}
PORT(8c0ee8e0, 60000) { lower_again(c); }
PORT(8c0ee760, 60000) {
    spend(ROUTINE);
    if (step_now()) {
        lower_again(c);
        return;
    }
    R0 = SELF->local[TIMES];
    int last = R0 == 1;
    process_kill_all_of(615);
    if (last) do_script(c, 0x8C324D14u);
    else process_sleep(15, 0x8C0EE760u, 1);
}
PORT(8c0ee840, 60000) {
    spend(ROUTINE);
    AR4 = SELF->local[LOWER];
    AR5 = SELF->local[HE];
    AR6 = SELF->local[HIMSELF];
    AR4 = AR6;
    begins(0x8C0CE120u, 615);
    do_script(c, 0x8C324D20u);
}

static void cut_sounds(kr_ctx *c) {
    spend(ROUTINE);
    controller_shakes(c, 2);
    R0 = 0;
    scene_sound(c);
    if (LEAVE) return;
    R0 = his_character;
    is_woman();
    sounds(c, FLAGS & CARRY ? REF(0x8C31B694u) : REF(0x8C31B690u));
}
PORT(8c0eede0, 200000) { cut_sounds(c); }
#define BLOOD_BETWEEN 0x8C0F0000u
static void upper_sways(kr_ctx *c) {
    spend(ROUTINE);
    AR2 = SELF->local[TIMES];
    AR4 = SELF->local[LOWER];
    AR5 = SELF->local[HE];
    AR6 = SELF->local[HIMSELF];
    begins(BLOOD_BETWEEN, 619);
    AR6 = AR4;
    part_withdraws_with(NECK);
    cut_sounds(c);
    if (!LEAVE) do_script(c, 0x8C324D38u);
}
static void upper_falls(kr_ctx *c) {
    spend(ROUTINE);
    F0 = OBJECT(AR6)->angles.y - 0.3f;
    OBJECT(AR4)->angles.y = F0;
    do_script(c, 0x8C324D74u);
}
PORT(8c0eea60, 200000) { upper_sways(c); }
PORT(8c0eed60, 60000) { upper_falls(c); }
PORT(8c0ee960, 200000) {
    spend(ROUTINE);
    double_of(c);
    if (LEAVE) return;
    if (FLAGS & ZERO) {
        upper_falls(c);
        return;
    }
    AR5 = VIEW(struct process, AR4)->opponent;
    struct object *half = OBJECT(AR0);
    half->position.y = OBJECT(AR6)->position.y;
    half->light = OBJECT(AR6)->light;
    half->angles.y = OBJECT(AR6)->angles.y;
    half->kind = 126;
    object_show_world(c, AR0);
    if (LEAVE) return;
    AR4 = AR0;
    struct process *self = SELF;
    AR2 = 2;
    self->local[LOWER] = AR4;
    self->local[TIMES] = 2;
    self->local[HE] = AR5;
    self->local[HIMSELF] = AR6;
    upper_sways(c);
}
PORT(8c0eeb40, 60000) { spend(ROUTINE); do_script(c, 0x8C324D4Cu); }
static void upper_again(kr_ctx *c) {
    spend(ROUTINE);
    R0 = SELF->local[TIMES] - 1;
    if (!R0) {
        upper_falls(c);
        return;
    }
    SELF->local[TIMES] = R0;
    upper_sways(c);
}
PORT(8c0eed00, 200000) { upper_again(c); }
static void blood_stops(kr_ctx *c) {
    spend(ROUTINE);
    static const struct { uint8_t kind, turn; } kinds[] = {{123, 14}, {124, 8}, {125, 8}, {119, 8}, {193, 9}};
    for (unsigned i = 0; i < 5; i++)
        if (!all_of_kind_go(c, kinds[i].kind, kinds[i].turn)) return;
    process_kill_all_of(192);
    process_kill_all_of(193);
    process_kill_all_of(194);
    process_kill_all_of(619);
}
PORT(8c0eeec0, 200000) { blood_stops(c); }
PORT(8c0eeb60, 200000) {
    spend(ROUTINE);
    if (step_now()) {
        upper_again(c);
        return;
    }
    R0 = SELF->local[TIMES];
    int last = R0 == 1;
    blood_stops(c);
    if (LEAVE) return;
    if (last) do_script(c, 0x8C324D58u);
    else process_sleep(15, 0x8C0EEB60u, 1);
}
PORT(8c0eec40, 200000) {
    spend(ROUTINE);
    AR5 = SELF->local[HE];
    AR6 = SELF->local[HIMSELF];
    begins(BLOOD_BETWEEN, 619);
    cut_sounds(c);
    if (LEAVE) return;
    AR6 = SELF->local[LOWER];
    do_script(c, 0x8C324D64u);
}
PORT(8c0eedc0, 100) { (void)c; spend(ROUTINE); process_end(); }

/* Drops fly from one half to the other: from the first, and from high above the second. */
enum { UPPER = 7 };                                /* of the own words of a process that has FIRST and SECOND as well */
static void from_upper(kr_ctx *c) {
    spend(ROUTINE);
    AR6 = SELF->local[UPPER];
    motions_start_over();
    parts_find_places(c);
    R0 = 2;
    R3 = 3;
}
static void from_lower(kr_ctx *c) {
    spend(ROUTINE);
    AR6 = SELF->local[FIRST];
    motions_start_over();
    motion_with(R0 = 2);
    MOTION(AR1)->flags |= PLACED;
    MOTION(AR1)->point.y = 10.0f;
    parts_find_places(c);
    R0 = 2;
    R3 = 3;
}
PORT(8c0f03c0, 60000) { from_upper(c); }
PORT(8c0ca2c0, 60000) { from_upper(c); }
PORT(8c0f0480, 60000) { from_lower(c); }
PORT(8c0ca380, 60000) { from_lower(c); }
static void drop_from_upper(kr_ctx *c) { spend(ROUTINE); from_upper(c); if (!LEAVE) drop_between(c); }
static void drop_from_lower(kr_ctx *c) { spend(ROUTINE); from_lower(c); if (!LEAVE) drop_between(c); }
PORT(8c0f0380, 60000) { drop_from_upper(c); }
PORT(8c0ca280, 60000) { drop_from_upper(c); }
PORT(8c0f0440, 60000) { drop_from_lower(c); }
PORT(8c0ca340, 60000) { drop_from_lower(c); }
static void blood_between(kr_ctx *c, uint32_t routine, uint32_t pools, uint32_t many_frames, uint32_t frames, unsigned turn) {
    spend(ROUTINE);
    uint32_t step = step_now();
    struct process *self = SELF;
    if (!step) {
        self->local[FIRST] = AR4;
        self->local[SECOND] = AR5;
        self->local[UPPER] = AR6;
        if (pools == 0x8C0F0200u) {
            begins(0x8C10A720u, 0);
            begins(pools, 0);
        } else {
            process_start_as_this(0x8C10A720u);
            process_start_as_this(pools);
        }
        AR4 = many_frames;
    } else if (step == 1) {
        if ((int32_t)--AR4 >= 0) {
            spend(turn);
        } else {
            AR4 = frames;
            step = 2;
        }
    } else {
        if ((int32_t)--AR4 < 0) {
            spend(ROUTINE);
            process_end_self();
            return;
        }
        spend(46);
    }
    ref ar4 = AR4;
    if (step < 2) not_busy();
    drop_from_upper(c);
    if (LEAVE) return;
    drop_from_lower(c);
    if (LEAVE) return;
    AR4 = ar4;
    if (step < 2) process_sleep(1, routine, 1);
    else process_sleep(2, routine, 2);
}
PORT(8c0f0000, 200000) { blood_between(c, 0x8C0F0000u, 0x8C0F0200u, 8, 15, 83); }
PORT(8c0c9f20, 200000) { blood_between(c, 0x8C0C9F20u, 0x8C0CA100u, 15, 110, 81); }
static void pool_of(kr_ctx *c, ref half) {
    AR6 = half;
    motions_start_over();
    parts_find_places(c);
    if (LEAVE) return;
    motion_with(R0 = 3);
    pool_under(c);
}
static void pools_of_both(kr_ctx *c, uint32_t routine, uint32_t after) {
    spend(ROUTINE);
    uint32_t step = step_now();
    struct process *self = SELF;
    if (!step) {
        self->local[FIRST] = AR4;
        self->local[SECOND] = AR5;
        self->local[UPPER] = AR6;
        process_sleep(after, routine, 1);
        return;
    }
    pool_of(c, step == 1 ? AR4 : self->local[UPPER]);
    if (LEAVE) return;
    if (step == 1) {
        process_sleep(4, routine, 2);
    } else {
        spend(ROUTINE);
        process_end_self();
    }
}
PORT(8c0f0200, 80000) { pools_of_both(c, 0x8C0F0200u, 120); }
PORT(8c0ca100, 80000) { pools_of_both(c, 0x8C0CA100u, 243); }

/* ---- Jax ------------------------------------------------------------------------------------------------------------------ */

PORT(8c0eef80, 400000) {
    spend(ROUTINE);
    if (!step_now()) {
        process_call(c, finish_in_middle, 0x8C0EEF80u, 1);
        return;
    }
    AR4 = SELF->opponent;
    begins(LOSER, 0);
    do_script(c, 0x8C324D80u);
}
PORT(8c0ef080, 60000) {
    spend(ROUTINE);
    if (!step_now()) {
        AR4 = SELF->opponent;
        AR5 = AR6;
        F6 = 0.85f;
        comes_near();
        process_sleep(15, 0x8C0EF080u, 1);
        return;
    }
    begins(0x8C0EF300u, 0);
    do_script(c, 0x8C324D98u);
}
PORT(8c0ef180, 200000) {
    spend(ROUTINE);
    part_hides_with(HEAD);
    R0 = 4;
    bleed(c);
    if (LEAVE) return;
    AR4 = AR6;
    begins(0x8C0D7E40u, 619);
    do_script(c, 0x8C324E10u);
}
PORT(8c0ef220, 60000) {
    spend(ROUTINE);
    if (step_now()) {
        process_kill_all_of(619);
        wait_forever();
        return;
    }
    motions_start_over();
    parts_find_places(c);
    if (LEAVE) return;
    motion_with(R0 = HEAD);
    pool_under(c);
    if (!LEAVE) process_sleep(20, 0x8C0EF220u, 1);
}
PORT(8c0ef300, 55000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    switch (step) {
    case 0: process_sleep(64, 0x8C0EF300u, 1); return;
    case 1: process_sleep(5, 0x8C0EF300u, 2); return;
    case 2:
        controller_shakes(c, 4);
        process_sleep(64, 0x8C0EF300u, 3);
        return;
    default:
        sounds(c, 0x000C6DA6);
        if (LEAVE) return;
        controller_shakes(c, step == 3 ? 2 : 1);
        if (step == 3) process_sleep(75, 0x8C0EF300u, 4);
        else process_end();
    }
}

/* ---- Kitana, Baraka ----------------------------------------------------------------------------------------------------- */

PORT(8c0f0540, 400000) {
    spend(ROUTINE);
    if (!step_now()) {
        process_call(c, finish_in_middle, 0x8C0F0540u, 1);
        return;
    }
    process_start(0x8C0BE4E0u, 145);
    other_comes(0.45f);
    ref ar2 = AR2, ar1 = AR1;
    AR1 = 0x0015C163;                              /* her fan */
    AR2 = 0x0015C4EF;
    into_right_hand();
    AR1 = ar1;
    AR2 = ar2;
    do_script(c, 0x8C324E50u);
}
PORT(8c0f0700, 60000) { spend(ROUTINE); do_script(c, 0x8C324E5Cu); }
PORT(8c0f0720, 400000) {
    spend(ROUTINE);
    if (!step_now()) {
        process_call(c, finish_in_middle, 0x8C0F0720u, 1);
        return;
    }
    other_comes(0.65f);
    blades_out(c);
    if (!LEAVE) do_script(c, 0x8C324E9Cu);
}
PORT(8c0f0880, 60000) { spend(ROUTINE); do_script(c, 0x8C324EB4u); }
PORT(8c0f2d80, 400000) {
    spend(ROUTINE);
    if (!step_now()) {
        process_call(c, finish_in_middle, 0x8C0F2D80u, 1);
        return;
    }
    other_comes(0.1f);
    blades_out(c);
    if (!LEAVE) do_script(c, 0x8C325068u);
}
PORT(8c0f2b20, 300000) { spend(ROUTINE); blades_out(c); if (!LEAVE) do_script(c, 0x8C325068u); }
PORT(8c0f2ee0, 100000) { spend(ROUTINE); sound(c, 0x1C07); }
PORT(8c0f2f20, 400000) {
    spend(ROUTINE);
    if (!step_now()) {
        process_call(c, finish_in_middle, 0x8C0F2F20u, 1);
        return;
    }
    which_side();
    face_by_side();
    AR4 = SELF->opponent;
    AR5 = AR6;
    F6 = 0.5f;
    comes_near();
    blades_out(c);
    if (!LEAVE) do_script(c, 0x8C325094u);
}
/* Every AR3 frames a sound from a list of three, and with AR1 other than 1 blood as well. */
void tears(kr_ctx *c) {
    spend(ROUTINE);
    if ((int32_t)--AR4 > 0) return;
    AR4 = AR3;
    AR0 = SELF->local[11] + 1;
    if ((int32_t)AR0 >= (int32_t)AR2) AR0 = 0;
    SELF->local[11] = AR0;
    if (AR1 == 1) {
        R2 = GLOBAL(uint32_t, 0x8C32785Cu + 4 * AR0);
        play_numbered(c);
        return;
    }
    R0 = 16;
    uint32_t which = AR0;
    bleed(c);
    if (LEAVE) return;
    R2 = GLOBAL(uint32_t, 0x8C327868u + 4 * which);
    play_numbered(c);
}
PORT(8c103e60, 100000) { tears(c); }
PORT(8c0f2b60, 200000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    struct process *self = SELF;
    if (!step) {
        self->local[12] = 128;
        self->local[11] = 0;
        AR4 = 1;
        AR1 = 1;
        AR2 = 2;
        AR3 = 7;
        tears(c);
        if (!LEAVE) process_sleep(1, 0x8C0F2B60u, 1);
        return;
    }
    struct object *he = OBJECT(AR6);
    if (step == 1) {
        port_call(c, 0x8C068F40u);                 /* the picture of his animation; an enhancement looks on */
        if (LEAVE) return;
        R0 = (uint32_t)he->frame + 1;
        if ((int32_t)R0 > 18) R0 = 0;
        he->frame = (int32_t)R0;
        self->local[12] = 32;
        ref ar6 = AR6;
        AR6 = self->opponent;
        R0 = 18;
        bleed(c);
        if (LEAVE) return;
        AR6 = ar6;
        AR4 = 7;
        F6 = 0.8f;
    } else {
        self->local[12] = R0 = self->local[12] - 1;
        if ((int32_t)R0 < 0) {
            blades_in();
            do_script(c, 0x8C325084u);
            return;
        }
        spend(74);
    }
    AR1 = 160;
    AR2 = 3;
    AR3 = 5;
    tears(c);
    if (LEAVE) return;
    port_call(c, 0x8C068F40u);
    if (LEAVE) return;
    R0 = (uint32_t)he->frame + 1;
    if ((int32_t)R0 > 18) R0 = 0;
    he->frame = (int32_t)R0;
    if (R0 == 9) {
        R0 = 16;
        bleed(c);
        if (LEAVE) return;
    }
    process_sleep(1, 0x8C0F2B60u, 2);
}

/* ---- Kung Lao: the hat ----------------------------------------------------------------------------------------------------- */

PORT(8c0f08a0, 400000) {
    spend(ROUTINE);
    if (!step_now()) process_call(c, finish_in_middle, 0x8C0F08A0u, 1);
    else do_script(c, 0x8C324EECu);
}
PORT(8c0f0e00, 60000) { spend(ROUTINE); do_script(c, 0x8C324F14u); }
/* He takes it off, and it flies from his hand. AR2 and AR1 wait on the arcade's stack until then. */
static void hat_comes_off(kr_ctx *c, uint32_t routine, uint32_t step, uint32_t flight, uint32_t script) {
    switch (step) {
    case 0:
        aims();
        other_comes(3.0f);
        stack_push(AR2);
        stack_push(AR1);
        animation_waits(0x00156363);
        R5 = 10;
        process_call(c, play_until, routine, routine == 0x8C0F0B60u ? 1 : 2);
        return;
    case 1:
        AR1 = 0x0015C2A3;
        AR2 = 0x0015C534;
        into_right_hand();
        bare_head();
        R5 = 40;
        process_call(c, play_until, routine, routine == 0x8C0F0B60u ? 2 : 3);
        return;
    default:
        lets_copies_go();
        AR5 = AR6;
        process_start(flight, 163);
        EDIT(struct process, AR0)->ar5 = AR6;
        AR1 = stack_pop();
        AR2 = stack_pop();
        do_script(c, script);
    }
}
PORT(8c0f0b60, 100000) { spend(ROUTINE); hat_comes_off(c, 0x8C0F0B60u, step_now(), 0x8C0F0960u, 0x8C324EFCu); }
PORT(8c0f32e0, 400000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step) hat_comes_off(c, 0x8C0F32E0u, step - 1, 0x8C0F3060u, 0x8C3250D0u);
    else process_call(c, finish_in_middle, 0x8C0F32E0u, 1);
}
static int hat_flies(kr_ctx *c) {
    sound(c, 0x1D92);
    if (LEAVE) return 0;
    missile_begins();
    missile_with(c, 0x0015C2BB);
    if (LEAVE) return 0;
    object_show_world(c, AR0);
    if (LEAVE) return 0;
    AR6 = AR5;
    struct object *hat = OBJECT(AR0), *he = OBJECT(AR6);
    hat->kind = 67;
    F0 = he->position.x;
    F1 = he->position.y;
    F2 = he->position.z;
    hat->position = (struct vector){F0, F1, F2};
    F0 = quarter_turn + he->angles.y;
    hat->angles.y = angle_wrap_r0(F0);
    F6 = F6 * 0.25f;
    F7 = F7 * 0.25f;
    hat->velocity = (struct vector){F6, -0.05f, F7};
    R0 = he->flags & MIRRORED;
    hat->flags = R0 = hat->flags | R0;
    AR6 = AR0;
    SELF->local[11] = 48;
    SELF->doing = R0 = 1;
    return 1;
}
PORT(8c0f0960, 100000) {
    spend(ROUTINE);
    if (step_now()) {
        object_free_quietly(AR6);
        process_end();
        return;
    }
    if (hat_flies(c)) process_sleep(80, 0x8C0F0960u, 1);
}
PORT(8c0f3060, 100000) {                            /* it comes back lower */
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step > 1) {
        object_free_quietly(AR6);
        process_end();
        return;
    }
    if (!step) {
        if (!hat_flies(c)) return;
        F6 = OBJECT(AR6)->position.y;
        process_sleep(60, 0x8C0F3060u, 1);
        return;
    }
    AR0 = AR6;
    struct object *hat = OBJECT(AR0);
    hat->position.y = F6;
    F6 = hat->velocity.x;
    F7 = hat->velocity.z;
    hat->velocity.y = 0.0f;
    F6 = -F6;
    F7 = -F7;
    hat->velocity.x = F6;
    hat->velocity.z = F7;
    process_sleep(80, 0x8C0F3060u, 2);
}
PORT(8c0f3620, 60000) { spend(ROUTINE); AR1 = 0x8C0F3660u; opponent_does(c); if (!LEAVE) do_script(c, 0x8C3250ECu); }
PORT(8c0f3660, 200000) {
    spend(ROUTINE);
    if (step_now()) {
        do_script(c, 0x8C325100u);
        return;
    }
    play_from_list(c, SOUNDS_3, R0 = 18);
    if (LEAVE) return;
    controller_shakes(c, 2);
    process_call(c, head_falls, 0x8C0F3660u, 1);
}

/* ---- Cyrax: bombs --------------------------------------------------------------------------------------------------------------- */

PORT(8c0f0e20, 4000000) {
    spend(ROUTINE);
    if (!step_now()) {
        process_call(c, finish_in_middle, 0x8C0F0E20u, 1);
        return;
    }
    place_find();
    R1 = R0;
    AR0 = 0x0015B238;
    model_read_into(c);
    if (LEAVE) return;
    other_comes(2.05f);
    do_script(c, 0x8C324F38u);
}
static void any_way(void) {
    F0 = random_around(0.04f);
    F1 = towards[0].x;
    F2 = towards[0].z;
    F1 = F1 * F0;
    F2 = F0 * F2;
    OBJECT(AR6)->velocity.x = F1;
    OBJECT(AR6)->velocity.z = F2;
}
/* One bounces by a list: how it has landed, how fast it goes up, and how it lies then. */
PORT(8c0f0fa0, 100000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (!step) {
        missile_begins();
        aims();
        missile_with(c, 0x0015C293);
        if (LEAVE) return;
        object_show_world(c, AR0);
        if (LEAVE) return;
        const struct object *he = VIEW(struct object, AR6);
        struct object *bomb = OBJECT(AR0);
        bomb->kind = 67;
        F6 = SELF->number[14];
        F7 = SELF->number[15];
        F4 = F6 * 0.3f;
        F5 = F7 * 0.3f;
        F0 = F4 + he->position.x;
        F2 = F5 + he->position.z;
        F1 = he->position.y + -0.2f;
        bomb->position = (struct vector){F0, F1, F2};
        AR6 = AR0;
        AR4 = AR6;
        process_sleep(1, 0x8C0F0FA0u, 1);
        return;
    }
    if (step == 1) {
        AR6 = AR4;
        OBJECT(AR6)->angles = (struct vector){0.0f, 0.0f, 0.0f};
        F6 = *VIEW(float, 0x000C93D2);
        AR4 = 0x000C93D3;
        any_way();
    } else {
        struct object *bomb = OBJECT(AR6);
        bomb->velocity.y = F0 = bomb->velocity.y + 0.01f;
        if (0.0f > F0) {
            spend(40);
            process_sleep(1, 0x8C0F0FA0u, 2);
            return;
        }
        F0 = bomb->position.y;
        if (F6 > F0) {
            spend(49);
            process_sleep(1, 0x8C0F0FA0u, 2);
            return;
        }
        bomb->position.y = F6;
        bomb->spin.z = 0.0f;
        bomb->angles.z = F7;
        fighter_stop(AR6);
        play_from_list(c, SOUNDS_2, R0 = F2 == 0.0f ? 113 : 114);
        if (LEAVE) return;
        spend(158);
    }
    F2 = *VIEW(float, AR4++);
    if (F2 == -1.0f) {
        process_end();
        return;
    }
    F3 = *VIEW(float, AR4++);
    F7 = *VIEW(float, AR4++);
    OBJECT(AR6)->spin.z = 0.0f;
    OBJECT(AR6)->velocity.y = F3;
    any_way();
    process_sleep(1, 0x8C0F0FA0u, 2);
}
PORT(8c0f1340, 700) {                              /* the earth trembles */
    (void)c;
    spend(ROUTINE);
    if (!step_now()) {
        controller_shakes(c, 2);
        F6 = -0.01f;
        AR4 = 16;
    } else {
        if ((int32_t)--AR4 <= 0) {
            OBJECT(AR6)->velocity.x = 0.0f;
            process_end();
            return;
        }
        spend(42);
    }
    OBJECT(AR6)->velocity.x = F6;
    F6 = -F6;
    process_sleep(4, 0x8C0F1340u, 1);
}
PORT(8c0f1420, 20000) {                            /* a ring on the ground (compare effects_moves.c) */
    spend(ROUTINE);
    uint32_t step = step_now();
    if (!step) {
        AR1 = 0x0015B26B;
        port_call(c, 0x8C0689E0u);
        if (LEAVE) return;
        if (FLAGS & ZERO) {
            process_end();
            return;
        }
        struct object *ring = OBJECT(AR6);
        ring->kind = 151;
        ring->position = (struct vector){F7, -0.05f, F6};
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
            OBJECT(AR6)->position.y = F0 = OBJECT(AR6)->position.y + 0.03f;
            if ((int32_t)--AR5 < 0) {
                object_free_quietly(AR6);
                process_end();
                return;
            }
            spend(56);
        }
    }
    process_sleep(1, 0x8C0F1420u, step);
}
PORT(8c0f1640, 60000) {                            /* the whole screen is white for a moment */
    spend(ROUTINE);
    if (step_now()) {
        OBJECT(AR4)->flags = R0 = OBJECT(AR4)->flags | HIDDEN;
        process_sleep(2, 0x8C0F1640u, 2);
        return;
    }
    missile_with(c, 0x0015C903);
    if (LEAVE) return;
    if (FLAGS & ZERO) {
        process_end();
        return;
    }
    struct object *white = OBJECT(AR0);
    white->kind = 629;
    white->position.x = -200.0f;
    white->position.y = F0 = -128.0f;
    show_flat(list_7178, AR0, 0xA2);
    AR4 = AR0;
    AR5 = 3;
    OBJECT(AR4)->flags &= ~(uint32_t)HIDDEN;
    process_sleep(2, 0x8C0F1640u, 1);
}
static void flash_there(kr_ctx *c) {
    spend(ROUTINE);
    glow(0x806000);
    ref ar1 = AR1, ar4 = AR4, ar6 = AR6;
    AR4 = AR6;
    if (object_from_script(c, 0x000C93DDu)) {
        OBJECT(AR6)->position = (struct vector){0.0f, 0.0f, -0.2f};
        AR0 = AR6;
        R0 = 255;
        object_show_world(c, AR0);
    }
    if (LEAVE) return;
    AR6 = ar6;
    AR4 = ar4;
    AR1 = ar1;
}
PORT(8c0f17a0, 9000) { flash_there(c); }
/* The self-destruction: the earth as it looks from space, and it goes up. */
static void fades_away(kr_ctx *c) { port_go_on(c, 0x8C092760u); }
static void fades_in(kr_ctx *c)   { port_go_on(c, 0x8C092880u); }
static int everything_goes(kr_ctx *c) {
    process_kill_id(164);
    process_kill_id(35);
    process_kill_id(196);
    R0 = 196;
    objects_free_kind(c);
    if (LEAVE) return 0;
    all_unseen(list_7170);
    all_unseen(world_objects);
    all_unseen(list_7178);
    all_unseen(list_7180);
    all_unseen(list_7174);
    camera_begin();
    R0 = 0;
    spend(ROUTINE);
    GLOBAL(uint32_t, 0x8C337B5Cu) = R0;
    return 1;
}
static int space(kr_ctx *c) {                      /* the earth, and eighty stars */
    missile_with(c, 0x0015B23B);
    if (LEAVE) return 0;
    object_show_world(c, AR0);
    if (LEAVE) return 0;
    struct object *earth = OBJECT(AR0);
    earth->kind = 67;
    earth->position = (struct vector){0.0f, 0.0f, 0.0f};
    earth->spin.y = -0.02f;
    AR6 = AR0;
    R5 = 80;
    for (;; spend(76)) {
        AR1 = 0x0015B243;
        port_call(c, 0x8C0689E0u);
        if (LEAVE) return 0;
        object_show_world(c, AR0);
        if (LEAVE) return 0;
        struct object *star = OBJECT(AR0);
        star->position.x = random_around(16.0f);
        star->position.y = random_around(16.0f);
        star->position.z = F0 = random_around(2.0f) + 20.0f;
        if ((int32_t)--R5 <= 0) return 1;
    }
}
PORT(8c0f18c0, 400000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    switch (step) {
    case 0:
        door_opens();
        R5 = 19;
        process_call(c, play_from_first_until, 0x8C0F18C0u, 1);
        return;
    case 1: process_sleep(10, 0x8C0F18C0u, 2); return;
    case 3:
        if ((int32_t)--R5 <= 0) {
            R1 = 2;
            process_call(c, fades_away, 0x8C0F18C0u, 4);
            return;
        }
        spend(19);
        /* fall through */
    case 2:
        if (step == 2) R5 = 25;
        process_start(0x8C0F0FA0u, 164);
        process_sleep(8, 0x8C0F18C0u, 3);
        return;
    case 4:
        if (everything_goes(c)) process_sleep(2, 0x8C0F18C0u, 5);
        return;
    case 5:
        if (!space(c)) return;
        R1 = 2;
        process_call(c, fades_in, 0x8C0F18C0u, 6);
        return;
    case 6:
        process_start(0x8C0F1340u, THINGS);
        play_from_list(c, SOUNDS_2, R0 = 23);
        if (!LEAVE) process_sleep(80, 0x8C0F18C0u, 7);
        return;
    case 7:
        sound(c, 0x1EBE);
        if (LEAVE) return;
        process_start(0x8C0F1640u, THINGS);
        flash_there(c);
        if (!LEAVE) process_sleep(10, 0x8C0F18C0u, 8);
        return;
    case 8:
        pieces_burn(c);
        if (LEAVE) return;
        object_free_quietly(AR6);
        process_sleep(20, 0x8C0F18C0u, 9);
        return;
    default:
        wait_forever();
    }
}
PORT(8c0f1e60, 400000) {
    spend(ROUTINE);
    if (!step_now()) {
        process_call(c, finish_in_middle, 0x8C0F1E60u, 1);
        return;
    }
    other_comes(0.65f);
    do_script(c, 0x8C324FB0u);
}
PORT(8c0f1fa0, 60000) { spend(ROUTINE); do_script(c, 0x8C324FC0u); }
PORT(8c0f1fc0, 60000) { spend(ROUTINE); do_script(c, 0x8C324FD8u); }
PORT(8c0f1fe0, 100000) { spend(ROUTINE); sound(c, 0x1EA5); if (!LEAVE) do_script(c, 0x8C324FECu); }
PORT(8c0f2020, 300000) {                           /* seven beeps, and a bang */
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step < 7) {
        sound(c, step & 1 ? 0x1EAA : 0x1EA0);
        if (!LEAVE) process_sleep(16, 0x8C0F2020u, step + 1);
        return;
    }
    sound(c, 0x1EBE);
    if (LEAVE) return;
    orange_flash(c);
    if (LEAVE) return;
    pieces_bounce(c);
    if (LEAVE) return;
    R2 = 38;
    AR2 = 0x8C08A560u;
    R4 = 1;
    spend(ROUTINE);
    process_create(AR2);
    AR2 = 0x8C08A5C0u;
    R5 = 1;
    spend(ROUTINE);
    process_create(AR2);
    wait_forever();
}

/* ---- Sektor ------------------------------------------------------------------------------------------------------------------------- */

PORT(8c0f2220, 300000) {                            /* a rocket */
    spend(ROUTINE);
    if (!step_now()) {
        missile_begins();
        missile_with(c, 0x0015C28B);
        if (LEAVE) return;
        object_show_world(c, AR0);
        if (LEAVE) return;
        struct object *rocket = OBJECT(AR0), *he = OBJECT(AR6);
        rocket->kind = 67;
        F0 = he->position.x;
        F1 = he->position.y;
        F2 = he->position.z;
        rocket->position = (struct vector){F0, F1, F2};
        F0 = quarter_turn + he->angles.y;
        rocket->angles.y = angle_wrap_r0(F0);
        F6 = F6 * 0.1f;
        F7 = F7 * 0.1f;
        rocket->velocity.x = F6;
        rocket->velocity.z = F7;
        R0 = he->flags & MIRRORED;
        rocket->flags = R0 = rocket->flags | R0;
        AR6 = AR0;
        SELF->local[11] = 48;
        SELF->doing = R0 = 1;
        sound(c, 0x1E78);
        if (!LEAVE) process_sleep(1, 0x8C0F2220u, 1);
        return;
    }
    struct process *self = SELF;
    TESTED = R0 = self->doing - 1;
    if (!R0) R0 = 3;
    self->doing = R0;
    if (!TESTED) {
        fire_trail(c);
        if (LEAVE) return;
    }
    self->local[11] = R0 = self->local[11] - 1;
    R0 = 29;
    port_call(c, 0x8C14A2C0u);                     /* does it hit? */
    if (LEAVE) return;
    if (!(FLAGS & CARRY)) {
        spend(64);
        process_sleep(1, 0x8C0F2220u, 1);
        return;
    }
    sound(c, 0x1E82);
    if (LEAVE) return;
    orange_flash(c);
    if (LEAVE) return;
    pieces_bounce(c);
    if (LEAVE) return;
    object_free_quietly(AR6);
    process_end();
}
PORT(8c0f24a0, 20000) {
    spend(ROUTINE);
    if (step_now()) {
        wait_forever();
        return;
    }
    animation_waits(0x0014D11A);
    process_call(c, play_from_first, 0x8C0F24A0u, 1);
}
PORT(8c0f25a0, 200000) {
    spend(ROUTINE);
    sound(c, 0x1EB4);
    if (LEAVE) return;
    R0 = 0;
    bleed(c);
    if (!LEAVE) port_go_on(c, 0x8C11EFA0u);
}
static void press_there(kr_ctx *c) {               /* what comes out of his chest */
    spend(ROUTINE);
    ref ar1 = AR1, ar4 = AR4, ar6 = AR6;
    AR4 = AR6;
    if (object_from_script(c, 0x000C9404u)) {
        AR0 = AR6;
        AR6 = AR4;
        struct object *press = OBJECT(AR0), *he = OBJECT(AR6);
        F6 = SELF->number[14];
        F7 = SELF->number[15];
        F4 = F6 * 0.4f;
        F5 = F7 * 0.4f;
        F0 = F4 + he->position.x;
        F2 = F5 + he->position.z;
        F1 = he->position.y + -0.25f;
        press->position = (struct vector){F0, F1, F2};
        R0 = he->flags & MIRRORED;
        press->flags = R0 = press->flags | R0;
        object_show_world(c, AR0);
    }
    if (LEAVE) return;
    AR6 = ar6;
    AR4 = ar4;
    AR1 = ar1;
}
PORT(8c0f2600, 9000) { press_there(c); }
PORT(8c0f27a0, 4000000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    switch (step) {
    case 0: process_call(c, finish_in_middle, 0x8C0F27A0u, 1); return;
    case 1:
        place_find();
        R1 = R0;
        AR0 = 0x0015B44A;
        model_read_into(c);
        if (LEAVE) return;
        other_comes(1.25f);
        process_sleep(16, 0x8C0F27A0u, 2);
        return;
    case 2:
        missile_begins();
        aims();
        door_opens();
        R5 = 19;
        process_call(c, play_from_first_until, 0x8C0F27A0u, 3);
        return;
    case 3: process_sleep(48, 0x8C0F27A0u, 4); return;
    case 4:
        sound(c, 0x1E64);
        if (LEAVE) return;
        press_there(c);
        if (!LEAVE) process_sleep(40, 0x8C0F27A0u, 5);
        return;
    case 5:
        sound(c, 0x1EB9);
        if (!LEAVE) process_sleep(16, 0x8C0F27A0u, 6);
        return;
    case 6:
        AR1 = 0x8C0F24A0u;
        opponent_does(c);
        if (!LEAVE) process_sleep(10, 0x8C0F27A0u, 7);
        return;
    case 7:
        AR1 = 0x8C0F25A0u;
        opponent_does(c);
        if (LEAVE) return;
        sound(c, 0x1E69);
        if (!LEAVE) process_sleep(10, 0x8C0F27A0u, 8);
        return;
    default:
        do_script(c, 0x8C324FFCu);
    }
}

/* ---- Mileena --------------------------------------------------------------------------------------------------------------------------- */

PORT(8c0f3b40, 97000) {                            /* the nails go into her hand */
    (void)c;
    spend(ROUTINE);
    ref ar0 = AR0, ar1 = 0x0015B589, ar2 = AR2, ar3 = AR3;
    AR1 = ar1;
    parts_from_model();
    if (!(FLAGS & ZERO)) {
        PART(AR0)->number = 255;
        AR3 = AR0;
        part_add_motion(AR0);
        if (FLAGS & ZERO) {
            spend(ROUTINE);
            part_free(AR0, part_object(AR0));
        } else {
            AR1 = OBJECT(AR6)->numbered;
            part_enter();
            AR0 = AR3;
            AR0 = part_with(AR6, R0 = 9);
            AR1 = AR0;
            AR0 = AR3;
            list_prepend(AR1, AR0);
        }
    }
    AR3 = ar3;
    AR2 = ar2;
    AR1 = ar1;
    AR0 = ar0;
}
PORT(8c0f63e0, 60000) {
    spend(ROUTINE);
    aims();
    doing(792);
    do_script(c, 0x8C3261C4u);
}
PORT(8c0f6440, 100000) {                            /* a sai, thrown */
    spend(ROUTINE);
    if (!step_now()) {
        missile_begins();
        ref ar6 = AR6;
        sound(c, 0x1DFB);
        if (LEAVE) return;
        missile_with(c, 0x0015C2D3);
        if (LEAVE) return;
        AR6 = ar6;
        if (FLAGS & ZERO) {
            process_end();
            return;
        }
        AR3 = 0x000C9885;
        set_off();
        F6 = F6 * 0.2f;
        F7 = F7 * 0.2f;
        struct object *sai = OBJECT(AR0);
        sai->velocity.x = F6;
        sai->velocity.z = F7;
        AR6 = AR0;
        sai->angles.y = F0 = 0.0f;
    } else {
        R0 = 29;
        port_call(c, 0x8C14A2C0u);
        if (LEAVE) return;
        if (FLAGS & CARRY) {
            sound(c, 0x1E00);
            if (LEAVE) return;
            purple_blast();
            object_free_quietly(AR6);
            process_end();
            return;
        }
        spend(37);
    }
    process_sleep(1, 0x8C0F6440u, 1);
}
