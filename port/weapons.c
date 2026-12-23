/* Weapons: taking one out, losing it, and the blows with each.
 *
 * Once in a round a fighter takes out his weapon. From then on it is a part of his hand, and what his buttons do comes
 * from the weapon's own list. If he loses it, it is an object of its own, lies on the ground, and anybody may take it up
 * (stances.c). There are 22, by the kind of that object: 208 to 230.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

/* ---- what there is to know about each ----------------------------------------------------------------------------- */

struct weapon {
    uint32_t kind;
    ref model;
    ref poses;                                     /* an animation: the second picture is how it is held */
    ref buttons;                                   /* what five buttons do, and 0 */
    ref animations[3];                             /* how he stands with it, and two for walking */
    float centre;                                  /* where along it it turns when it flies */
};
enum { FIRST_KIND = 208 };
#define WHEEL 0x000CBBC8u                           /* two of them have a motor: Sonya's, kind 210, */
#define SAW   0x000CBC58u                           /* and Cyrax's, 229 */

static void weapon_of_kind(uint32_t kind) {        /* AR1 */
    spend(ROUTINE);
    ref at = 0x000CBCCAu;
    while (VIEW(struct weapon, *VIEW(ref, at))->kind != kind) {
        at++;
        spend(18);
    }
    AR1 = *VIEW(ref, at);
}
PORT(8c13cbe0, 600) { (void)c; weapon_of_kind(R0); }

/* The motor of Sonya's: a part of it spins, and it can be heard. */
static void wheel_spins(kr_ctx *c) {
    spend(ROUTINE);
    ref ar0 = AR0, ar1 = AR1;
    AR0 = part_with(AR6, R0 = 1);
    AR0 = PART(AR0)->children.last;
    part_add_motion(AR0);
    if (!(FLAGS & ZERO)) {
        R0 = MOTION(AR1)->flags |= TURNS;
        F0 = MOTION(AR1)->spin.z = 0.35f;
        AR0 = part_with(AR6, R0 = 1);
        AR1 = PART(AR0)->motion;
        R0 = MOTION(AR1)->draw = 0x8C13D340u;
        motor_on(c);
    }
    AR1 = ar1;
    AR0 = ar0;
}
PORT(8c13d200, 200000) { wheel_spins(c); }
PORT(8c13d340, 6100) {                             /* and what draws it steps that part's motion too */
    (void)c;
    spend(ROUTINE);
    struct pointers kept = POINTERS;
    AR0 = PART(AR0)->children.last;
    AR1 = PART(AR0)->motion;
    if (!paused_by) motion_step(c, AR0, AR1);
    kept.ar[5] = AR5;
    kept.ar[6] = AR6;
    kept.ar[7] = AR7;
    POINTERS = kept;
}
static void saw_runs(kr_ctx *c) {
    spend(ROUTINE);
    AR1 = HALVED(0x8C32E454u);
    AR0 = AR6;
    object_set_scripts();
    R2 = 0x1EC3;
    play_numbered(c);
    motor_on(c);
}
PORT(8c13d0e0, 200000) { saw_runs(c); }
PORT(8c13d0a0, 24) { (void)c; spend(ROUTINE); MOTION(AR1)->script = 0; }
static void motor_of(kr_ctx *c) {                  /* the one that R0 tells about */
    spend(ROUTINE);
    TESTED = WHEEL;
    if (R0 == WHEEL) wheel_spins(c);
    if (LEAVE) return;
    TESTED = SAW;
    if (R0 == SAW) saw_runs(c);
}
PORT(8c13d180, 400000) { motor_of(c); }
static void own_motor(kr_ctx *c) { spend(ROUTINE); R0 = SELF->weapon; motor_of(c); }
PORT(8c13d060, 400000) { own_motor(c); }
static void motor_of_object(kr_ctx *c) {
    spend(ROUTINE);
    ref ar1 = AR1;
    weapon_of_kind(R0 = OBJECT(AR6)->kind);
    R0 = AR1;
    AR1 = ar1;
    motor_of(c);
}
PORT(8c13cfc0, 400000) { motor_of_object(c); }

/* ---- in his hand ------------------------------------------------------------------------------------------------------ */

/* The parts of AR0, a weapon in his hand, as it is held. */
static void hand_places(void) {
    spend(ROUTINE);
    ref part = AR0, ar1 = AR1;
    own_table(2);
    const struct animation *poses = VIEW(struct animation, AR0);
    R0 = poses->words;
    AR1 = HALVED(poses->frames) + poses->words;
    AR0 = part;
    part_unpack_places();
    AR1 = ar1;
}
PORT(8c13c8c0, 12100) { (void)c; hand_places(); }

/* He has number R0 of the list AR0 in his hand from now on. */
enum { HAND = 10, ARMED = 2 };
static void has_weapon(kr_ctx *c) {
    spend(ROUTINE);
    AR0 = R0 + AR0;
    AR0 = SELF->weapon = *VIEW(ref, AR0);
    AR1 = own_table(R0 = 1);
    AR2 = own_table(R0 = 2);
    ref ar0 = AR0, ar1 = AR1, ar2 = AR2, ar3 = AR3;
    parts_from_model();
    if (AR0) {
        ref part = AR3 = AR0;
        part_add_motion(part);
        if (FLAGS & ZERO) {
            spend(ROUTINE);
            part_free(AR0, part_object(AR0));
        } else {
            AR1 = OBJECT(AR6)->numbered;
            part_enter();
            AR0 = part;
            hand_places();
            AR1 = AR0 = part_with(AR6, R0 = HAND);
            AR0 = part;
            list_prepend(AR1, AR0);
            own_motor(c);
            if (LEAVE) return;
            R1 = OBJECT(AR6)->state |= ARMED;
        }
    }
    AR3 = ar3;
    AR2 = ar2;
    AR1 = ar1;
    AR0 = ar0;
}
PORT(8c13c380, 600000) { has_weapon(c); }

/* Which one: his character's, or anybody's with a kode, or what was chosen for him. */
static void any_weapon(void) {
    spend(ROUTINE);
    R1 = finishing_move;
    if (!finishing_move) random_below(R0 = 14);
}
PORT(8c13c580, 100) { (void)c; any_weapon(); }
static void weapon_by_character(kr_ctx *c) {
    enum { ANY_WEAPON = 32, BY_CHARACTER = 0x000CBC81 };
    spend(ROUTINE);
    R1 = kodes;
    if (R1 & ANY_WEAPON) any_weapon();
    AR0 = BY_CHARACTER;
    has_weapon(c);
}
PORT(8c13c320, 600000) { weapon_by_character(c); }
void arm(kr_ctx *c) {
    enum { TO_CHOOSE = 0x000CBCE0 };
    spend(ROUTINE);
    R0 = SELF->character;
    if (R0 == GORO) return;
    if (AR6 == fighter_1 && GLOBAL(uint32_t, 0x8C3361F0u)) R0 = GLOBAL(uint32_t, 0x8C335764u);
    else if (AR6 == fighter_2 && GLOBAL(uint32_t, 0x8C3361F4u)) R0 = GLOBAL(uint32_t, 0x8C335768u);
    else {
        weapon_by_character(c);
        return;
    }
    AR0 = TO_CHOOSE;
    has_weapon(c);
}
PORT(8c13c260, 600000) { arm(c); }

/* ---- and out of it ------------------------------------------------------------------------------------------------------ */

/* The weapon is an object of its own now: AR0, or 0 if he had none. */
enum { LIT_ALONE = 0x80000 };
void lose_weapon(kr_ctx *c) {
    spend(ROUTINE);
    AR0 = 0;
    R0 = SELF->weapon;
    if (!R0) return;
    ref ar1 = AR1, ar2 = AR2;
    object_create();
    if (AR0) {
        ref object = AR0;
        struct object *it = OBJECT(object);
        R0 = it->light = effect_light;
        it->flags |= LIT_ALONE;
        AR1 = the_camera;
        F0 = -VIEW(struct object, AR1)->angles.y;
        it->angles.y = angle_wrap_r0(F0);
        AR1 = object;
        own_table(R0 = 0);
        R0 = it->kind = AR0;
        if (it->kind == FIRST_KIND + 2) motor_off();
        AR0 = part_with(AR6, R0 = 1);
        AR2 = PART(AR0)->siblings.list;
        AR2 = PART(AR2)->motion;                   /* that of his hand knows where it was drawn */
        part_detach(AR0, AR6);
        it->parts = AR0;
        PART(AR0)->siblings.next = AR1;
        motions_start_over();
        port_call(c, 0x8C166D40u);
        if (LEAVE) return;
        const float *was = VIEW(struct motion, AR2)->unknown30;
        F0 = it->position.x = was[3];
        F0 = it->position.y = was[4];
        F0 = it->position.z = was[5];
        struct part *whole = PART(AR0);
        whole->angles = whole->position = (struct vector){0, 0, 0};
        R0 = SELF->weapon = 0;
        object_show_world(c, AR1);
        if (LEAVE) return;
        set_flag(ZERO, !AR0);
    }
    AR2 = ar2;
    AR1 = ar1;
}
PORT(8c13c5c0, 300000) { lose_weapon(c); }

/* He takes the weapon AR0 into his hand, the part R0. */
void take_into_hand(kr_ctx *c) {
    spend(ROUTINE);
    ref ar1 = AR1, ar2 = AR2, ar6 = AR6;
    R5 = OBJECT(AR0)->kind;
    if (R5 == FIRST_KIND + 2) {
        uint32_t r0 = R0, r1 = R1, r2 = R2;
        motor_on(c);
        R2 = r2;
        R1 = r1;
        R0 = r0;
    }
    AR2 = AR0;
    ref hand = AR0 = part_with(AR6, R0);
    AR0 = OBJECT(AR2)->parts;
    AR1 = OBJECT(AR6)->numbered;
    part_enter();
    AR6 = AR2;
    AR0 = OBJECT(AR6)->parts;
    part_detach(AR0, AR6);
    AR1 = hand;
    list_prepend(AR1, AR0);
    weapon_of_kind(R0 = R5);
    SELF->weapon = AR1;
    hand_places();
    AR0 = AR6;
    object_free(AR0);
    AR6 = ar6;
    AR2 = ar2;
    AR1 = ar1;
}
PORT(8c13c9a0, 300000) { take_into_hand(c); }

/* ---- in the air and on the ground ------------------------------------------------------------------------------------------ */

/* A weapon that flies turns about its middle: it gets a first part there. */
enum { MIDDLE = -10 };
void begins_to_turn(void) {
    spend(ROUTINE);
    ref ar0 = AR0, ar1 = AR1, ar6 = AR6;
    AR6 = AR0;
    F0 = OBJECT(AR6)->fall = -0.4f;                /* how fast */
    part_create();
    if (AR0) {
        ref turning = AR0;
        PART(turning)->number = (uint32_t)MIDDLE;
        PART(turning)->flags = R0 = 4;
        weapon_of_kind(R0 = OBJECT(AR6)->kind);
        F0 = PART(turning)->position.y = VIEW(struct weapon, AR1)->centre;
        AR1 = turning;
        AR0 = OBJECT(AR6)->parts;
        F0 = PART(AR0)->position.y -= PART(turning)->position.y;
        PART(AR0)->siblings.next = R0 = 0;
        spend(ROUTINE);
        list_prepend(AR1, AR0);
        OBJECT(AR6)->parts = AR1;
        PART(AR1)->siblings.next = AR6;
    }
    AR6 = ar6;
    AR1 = ar1;
    AR0 = ar0;
}
PORT(8c13cc80, 900) { (void)c; begins_to_turn(); }
void turns_on(void) {
    spend(ROUTINE);
    ref ar0 = AR0;
    AR0 = OBJECT(AR6)->parts;
    F0 = OBJECT(AR6)->fall + PART(AR0)->angles.z;
    PART(AR0)->angles.z = angle_wrap_r0(F0);
    AR0 = ar0;
}
PORT(8c13ce00, 72) { (void)c; turns_on(); }
void turns_no_more(void) {
    spend(ROUTINE);
    ref ar0 = AR0, ar1 = AR1;
    AR0 = OBJECT(AR6)->parts;
    F0 = PART(AR0)->angles.z = 0.0f;
    R0 = PART(AR0)->number;
    if (R0 == (uint32_t)MIDDLE) {
        ref whole = AR0 = PART(AR0)->children.last;
        list_remove(whole, PART_SIBLINGS);
        AR1 = whole;
        AR0 = OBJECT(AR6)->parts;
        F0 = PART(AR1)->position.y += PART(AR0)->position.y;
        part_free(AR0, AR6);
        OBJECT(AR6)->parts = AR1;
        PART(AR1)->siblings.next = AR6;
    }
    AR1 = ar1;
    AR0 = ar0;
}
PORT(8c13cea0, 15000) { (void)c; turns_no_more(); }

/* One lies somewhere: AR1 its model, R0 its kind, F6 and F7 the place. */
PORT(8c13c140, 500000) {
    spend(ROUTINE);
    R2 = R0;
    object_from_model_numbered(c);
    if (LEAVE || FLAGS & ZERO) return;
    weapon_of_kind(R0 = OBJECT(AR6)->kind = R2);
    AR2 = AR1;
    struct object *it = OBJECT(AR6);
    it->position.x = F6;
    it->position.z = F7;
    motor_of_object(c);
    if (LEAVE) return;
    R0 = it->light = effect_light;
    it->flags |= LIT_ALONE;
    port_call(c, 0x8C067720u);                     /* onto the world's list */
    if (!LEAVE) set_flag(ZERO, !AR6);
}

/* It falls (for process_call): on a list for each kind there is the ground's height for it and, for each bounce, its spin,
 * its speed upwards and how it lies then. Between them are routines to call, each after a -2. At the end is a -1. */
static void bounce(kr_ctx *c) {
    spend(ROUTINE);
    struct object *it = OBJECT(AR6);
    if (!step_now()) {
        it->spin.z = F2;
        it->velocity.y = F3;
        F0 = random_around(0.04f);
        F1 = towards[0].x * F0;
        F2 = F0 * towards[0].z;
        it->velocity.x = F1;
        it->velocity.z = F2;
    } else {
        F0 = it->velocity.y += 0.01f;
        if (0.0f > F0) {
            spend(31);
        } else {
            F0 = it->position.y;
            if (!(F6 > F0)) {
                it->position.y = F6;
                F0 = it->spin.z = 0.0f;
                it->angles.z = F7;
                fighter_stop(AR6);
                process_return(c);
                return;
            }
            spend(39);
        }
    }
    process_sleep(1, 0x8C13D740u, 1);
}
PORT(8c13d740, 300) { bounce(c); }
static void bounces(kr_ctx *c) {
    enum { SOUND_BY_KIND = 0x000CB917 };
    spend(ROUTINE);
    if (step_now()) {
        R0 = OBJECT(AR6)->kind - FIRST_KIND;
        AR0 = R0 + SOUND_BY_KIND;
        play_from_list(c, SOUNDS_2, R0 = *VIEW(uint32_t, AR0));
        if (LEAVE) return;
        spend(151);
    }
    for (;;) {
        F2 = *VIEW(float, AR4++);
        if (F2 == -1.0f) {
            process_return(c);
            return;
        }
        if (F2 != -2.0f) break;
        AR0 = *VIEW(uint32_t, AR4++);
        port_call(c, AR0);
        if (LEAVE) return;
        spend(39);
    }
    F3 = *VIEW(float, AR4++);
    F7 = *VIEW(float, AR4++);
    process_call(c, bounce, 0x8C13D500u, 1);
}
PORT(8c13d500, 300000) { bounces(c); }
PORT(8c13d6e0, 400000) {
    spend(ROUTINE);
    AR0 = *VIEW(uint32_t, AR4++);
    port_call(c, AR0);
    if (!LEAVE) bounces(c);
}
PORT(8c13d8c0, 9000) { (void)c; spend(ROUTINE); shake(R4 = 0); }            /* from such a list */
void weapon_comes_down(kr_ctx *c) {                       /* the weapon AR4 */
    enum { FALLS_BY_KIND = 0x000CBC68 };
    spend(ROUTINE);
    AR6 = AR4;
    struct object *it = OBJECT(AR6);
    F0 = 0.0f;
    it->angles = (struct vector){0, 0, 0};
    R0 = it->kind - FIRST_KIND;
    AR0 = R0 + FALLS_BY_KIND;
    AR4 = *VIEW(ref, AR0);
    F6 = *VIEW(float, AR4++);
    bounces(c);
}
PORT(8c13d460, 300000) { weapon_comes_down(c); }
void weapon_falls(kr_ctx *c) {                     /* its process */
    spend(ROUTINE);
    if (step_now()) process_end();
    else process_call(c, weapon_comes_down, WEAPON_FALLS, 1);
}
PORT(8c13d980, 300000) { weapon_falls(c); }

/* ---- a blow with it --------------------------------------------------------------------------------------------------------- */

/* A hook: a list has said when he begins to move, how fast, and for how long. */
PORT(8c13dd20, 200) {
    (void)c;
    spend(ROUTINE);
    own_process();
    struct process *his = EDIT(struct process, AR1);
    R0 = --his->spare[3];
    if (R0) return;
    F0 = OBJECT(AR6)->velocity.x;
    F1 = OBJECT(AR6)->velocity.z;
    if (0.0f > F0) F0 = -F0;
    if (0.0f > F1) F1 = -F1;
    F1 = F0 + F1;
    if (F1 != 0.0f) {
        fighter_stop(AR6);
        clear_hook();
        return;
    }
    ref ar7 = AR7;
    AR7 = AR1;
    go_towards(F0 = SELF->number[12]);
    R0 = his->spare[3] = his->spare[5];
    AR7 = ar7;
}

void hook_with(uint32_t list) {
    spend(ROUTINE);
    AR0 = OBJECT(AR6)->hook = 0x8C13DD20u;
    AR0 = HALVED(list);
    R0 = SELF->spare[3] = *VIEW(uint32_t, AR0++);
    R0 = SELF->spare[4] = *VIEW(uint32_t, AR0++);
    R0 = SELF->spare[5] = *VIEW(uint32_t, AR0++);
}
PORT(8c13dc80, 24) { hook_with(c->r[4]); }

/* What is written about such a blow. */
struct weapon_blow {
    ref animation;
    uint8_t after, tries, second, first;           /* pictures until the noise and until it can hit; then how many can */
    uint8_t blow, begin;                           /* the first picture */
    uint16_t noise;
    uint32_t next[2];                              /* routines: see below */
};
#define BLOW 0x8C13DF60u
#define AFTER_BY_NUMBER 0x000CB976u

static void misses(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        next_move(c);
        return;
    }
    doing_1006();
    R5 = (uint32_t)++OBJECT(AR6)->frame;
    process_call(c, play_from_here, 0x8C13E280u, 1);
}
PORT(8c13e280, 300000) { misses(c); }
static void after_blow(kr_ctx *c) {
    spend(ROUTINE);
    doing_1006();
    R0 = VIEW(struct weapon_blow, AR4)->after;
    AR0 = R0 + AFTER_BY_NUMBER;
    AR0 = *VIEW(uint32_t, AR0);
    port_go_on(c, AR0);
}
PORT(8c13e380, 300000) { after_blow(c); }
static void blow(kr_ctx *c) {
    spend(ROUTINE);
    const struct weapon_blow *its = VIEW(struct weapon_blow, AR4);
    switch (step_now()) {
    case 0:
        R0 = SELF->spare[6] = its->blow + 768u;
        R1 = 270;
        R0 = SELF->doing;
        if (R0 == 275 || R0 == 273 || R0 == 274 || R0 == 530) R1 = R0;
        SELF->doing = R1;
        OBJECT(AR6)->frame = (int32_t)(R0 = its->begin);
        OBJECT(AR6)->animation = AR0 = its->animation;
        R5 = its->first;
        process_call(c, play_until, BLOW, 1);
        return;
    case 1:
        play_from_list(c, SOUNDS_2, R0 = its->noise);
        if (LEAVE) return;
        R5 = (uint32_t)++OBJECT(AR6)->frame;
        R5 = its->second;
        process_call(c, play_until, BLOW, 2);
        return;
    case 2:
        R5 = its->tries;
        break;
    default:
        if (!--R5) {
            misses(c);
            return;
        }
        spend(75);
    }
    frame_go_next(c);
    if (LEAVE) return;
    uint32_t r5 = R5;
    R0 = its->blow;
    try_blow(c, BLOWS_3);
    if (LEAVE) return;
    R5 = r5;
    if (R7) after_blow(c);
    else process_sleep(1, BLOW, 3);
}
PORT(8c13df60, 400000) { blow(c); }

/* The list has one routine more: what follows if the blow has hit and the list says so. */
static void blow_and(kr_ctx *c, uint32_t list) {
    spend(ROUTINE);
    AR4 = HALVED(list);
    AR3 = AR4 + 3;
    SELF->otherwise = VIEW(struct weapon_blow, AR4)->next[0];
    AR3 = 0;
    blow(c);
}
PORT(8c13de60, 400000) { blow_and(c, c->r[4]); }
/* Or two: the first one is what he does instead if he holds the stick away from the opponent. */
static void blow_or(kr_ctx *c, uint32_t list) {
    spend(ROUTINE);
    AR4 = HALVED(list);
    AR0 = AR4 + 4;
    SELF->otherwise = VIEW(struct weapon_blow, AR4)->next[1];
    AR3 = VIEW(struct weapon_blow, AR4)->next[0];
    if (AR3) {
        holds_back();
        if (FLAGS & CARRY) {
            port_go_on(c, AR3);
            return;
        }
    }
    blow(c);
}
PORT(8c13dec0, 400000) { blow_or(c, c->r[4]); }

/* What follows a hit, by its number in the list. */
PORT(8c13e760, 300000) {                           /* 1 */
    spend(ROUTINE);
    if (step_now()) {
        state_clear(1);
        move_over(c);
    } else {
        process_call(c, play_from_next, 0x8C13E760u, 1);
    }
}
static void on_until(kr_ctx *c) {                  /* 2 and 3 */
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        doing_1006();
        process_call(c, play_until, 0x8C13EBC0u, 1);
        break;
    case 1:
        state_clear(1);
        process_call(c, play_from_here, 0x8C13EBC0u, 2);
        break;
    default:
        move_over(c);
    }
}
PORT(8c13ebc0, 300000) { on_until(c); }
PORT(8c13e840, 300000) { spend(ROUTINE); R5 = 23; on_until(c); }
PORT(8c13e860, 300000) { spend(ROUTINE); AR4 = SELF->otherwise; port_go_on(c, AR4); }   /* 4: the next blow */
static void to_the_end(kr_ctx *c) {                /* 5 */
    spend(ROUTINE);
    if (step_now()) move_over(c);
    else process_call(c, play_from_here, 0x8C13E980u, 1);
}
PORT(8c13e980, 300000) { to_the_end(c); }
PORT(8c13e8a0, 300000) {                           /* 6 */
    spend(ROUTINE);
    if (step_now()) {
        fighter_free(c);
        if (!LEAVE) to_the_end(c);
    } else {
        R5 = 10;
        process_call(c, play_frames, 0x8C13E8A0u, 1);
    }
}
PORT(8c13e560, 400000) {                           /* 7: the opponent is on it, and is thrown over */
    spend(ROUTINE);
    uint32_t step = step_now();
    switch (step) {
    case 0:
        F0 = 1.8f;
        F1 = 0.0f;
        opponent_in_front();
        R5 = 11;
        frame_go(c, R5);
        break;
    case 1: case 2:
        frame_go_next(c);
        break;
    case 3: {
        frame_go_next(c);
        if (LEAVE) return;
        uint32_t was = struck;
        R0 = 27;
        try_blow(c, BLOWS_3);
        if (LEAVE) return;
        R0 = struck = was;
        process_call(c, play_from_next, 0x8C13E560u, 4);
        return;
    }
    default:
        move_over(c);
        return;
    }
    if (!LEAVE) process_sleep(2, 0x8C13E560u, step + 1);
}
PORT(8c13e400, 300000) {                           /* 8 */
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        doing(0x100E);
        process_call(c, play_from_here, 0x8C13E400u, 1);
        break;
    case 1:
        F6 = 0.1f;
        R4 = 0;
        AR4 = 0x0014D0EDu;
        process_call(c, blend_to, 0x8C13E400u, 2);
        break;
    default:
        next_move(c);
    }
}
PORT(8c13ea40, 300000) {                           /* 9 */
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        process_call(c, play_from_here, 0x8C13EA40u, 1);
        break;
    case 1:
        AR4 = own_animations();
        F6 = 0.1f;
        R4 = 0;
        process_call(c, blend_to, 0x8C13EA40u, 2);
        break;
    default:
        next_move(c);
    }
}

/* The blow for one who comes near, or from further away, whatever is in his hand. */
static void by_kind(kr_ctx *c) {
    spend(ROUTINE);
    AR0 = SELF->weapon;
    R0 = VIEW(struct weapon, AR0)->kind - FIRST_KIND;
    AR1 = R0 + AR1;
    AR0 = *VIEW(uint32_t, AR1);
    port_go_on(c, AR0);
}
PORT(8c13eda0, 400000) { by_kind(c); }
PORT(8c13ed20, 400000) { spend(ROUTINE); AR1 = 0x000CBB12u; by_kind(c); }
PORT(8c13ed60, 400000) { spend(ROUTINE); AR1 = 0x000CBB29u; by_kind(c); }

/* He takes it out and strikes with it. Whoever has lost his is told, and if the opponent has just taken more than three
 * blows in a row, this one takes less off him. */
PORT(8c13da40, 700000) {
    enum { FIRST_BY_KIND = 0x000CB95E };
    spend(ROUTINE);
    arm(c);
    if (LEAVE) return;
    interrupt_opponent(c);
    if (LEAVE) return;
    AR0 = 0x000C5883u;
    AR1 = 0x000C5884u;
    if (AR6 != fighter_1) AR1 = AR0;
    F0 = *VIEW(float, AR1);
    AR0 = SELF->opponent_process;
    R1 = VIEW(struct process, AR0)->blows;
    if ((int32_t)R1 > 3) F0 = 0.3f;
    *EDIT(float, AR1) = F0;
    AR0 = SELF->weapon;
    R0 = VIEW(struct weapon, AR0)->kind - FIRST_KIND;
    AR0 = R0 + FIRST_BY_KIND;
    AR0 = *VIEW(uint32_t, AR0);
    port_go_on(c, AR0);
}

/* ---- the blows with each --------------------------------------------------------------------------------------------------------- */

/* 208 is Scorpion's, 209 Raiden's, 210 Sonya's, 211 Kai's, 212 Shinnok's, 214 Liu Kang's, 215 Reptile's, 216 Fujin's,
 * 217 Jax's, 218 Jarek's, 219 Sub-Zero's, 221 Tanya's, 222 Cage's, 223 Quan Chi's, 224 Reiko's and Noob Saibot's,
 * 225 Sektor's, 226 Kitana's, 227 Baraka's, 228 Kung Lao's, 229 Cyrax's and 230 Mileena's. A blow has a list for each
 * of four occasions: the high punch, the low punch, the one with which he takes the weapon out, and what the computer
 * does from nearby or from further away. Many weapons share theirs. */
typedef void blow_with(kr_ctx *c, uint32_t list);
enum { NO_THROW, MAY_THROW };                      /* a low punch near the opponent throws him instead */
static void strikes(kr_ctx *c, int throws, uint32_t what, uint32_t moves, blow_with *with, uint32_t list) {
    spend(ROUTINE);
    if (throws) may_throw(c);
    if (LEAVE) return;
    if (what) doing(what);
    if (moves) hook_with(moves);
    with(c, list);
}
static void scripted(kr_ctx *c, uint32_t blow, uint32_t what, uint32_t moves, uint32_t script) {
    spend(ROUTINE);
    R0 = SELF->spare[6] = blow;
    doing(what);
    if (moves) hook_with(moves);
    do_script(c, script);
}
static void scripted_too(kr_ctx *c, uint32_t blow, uint32_t what, uint32_t moves, uint32_t script) {
    spend(ROUTINE);
    doing(what);
    R0 = SELF->spare[6] = blow;
    if (moves) hook_with(moves);
    do_script(c, script);
}
static void shoots(kr_ctx *c, uint32_t what, uint32_t shot) {              /* shots.c has them */
    spend(ROUTINE);
    if (what) doing(what);
    R4 = shot;
    do_move(c);
}
static void goes_on(kr_ctx *c, uint32_t routine) {                         /* it did not hit, or that is all */
    spend(ROUTINE);
    if (step_now()) {
        move_over(c);
        return;
    }
    doing_1006();
    process_call(c, play_from_here, routine, 1);
}
static void blow_over(kr_ctx *c) { goes_on(c, 0x8C140FE0u); }
PORT(8c140fe0, 300000) { blow_over(c); }
static void tries(kr_ctx *c, uint32_t blow, uint32_t pictures, uint32_t routine, void (*hits)(kr_ctx *c)) {
    spend(ROUTINE);
    if (!step_now()) {
        R5 = pictures;
    } else {
        if (!--R5) {
            blow_over(c);
            return;
        }
        spend(62);
    }
    uint32_t r5 = R5;
    R0 = blow;
    try_blow(c, BLOWS_3);
    if (LEAVE) return;
    R5 = r5;
    if (FLAGS & CARRY) {
        hits(c);
        return;
    }
    frame_go_next(c);
    if (!LEAVE) process_sleep(1, routine, 1);
}

/* Scorpion, with Mileena */
PORT(8c1415c0, 400000) { strikes(c, NO_THROW, 0, 0, blow_or, 0x8C32EB04u); }
PORT(8c1415e0, 400000) { strikes(c, MAY_THROW, 0, 0, blow_or, 0x8C32EB18u); }
PORT(8c141620, 1000) { scripted(c, 770, 274, 0, 0x8C32EB2Cu); }
PORT(8c141680, 1000) { scripted_too(c, 771, 274, 0, 0x8C32EB90u); }

/* Raiden's hammer shakes the ground */
static void hammers(kr_ctx *c) {
    spend(ROUTINE);
    doing(274);
    AR4 = AR7;
    process_start(0x8C1413C0u, 38);
    hook_with(0x8C32EAB8u);
    blow_and(c, 0x8C32EAC4u);
}
PORT(8c141340, 400000) { hammers(c); }
PORT(8c1413c0, 200000) {                           /* a process that waits until it lands, if he is still at it */
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        process_sleep(24, 0x8C1413C0u, 1);
        break;
    case 1:
        R0 = VIEW(struct process, AR4)->doing;
        if (R0 == 270) process_sleep(7, 0x8C1413C0u, 2);
        else {
            spend(ROUTINE);
            process_end_self();
        }
        break;
    default:
        shake(R4 = 0);
        play_from_list(c, SOUNDS_3, R0 = 3);
        if (!LEAVE) process_end();
    }
}
PORT(8c1412e0, 400000) { strikes(c, NO_THROW, 274, 0, blow_or, 0x8C32EAA4u); }
PORT(8c1414e0, 400000) {
    spend(ROUTINE);
    doing(274);
    may_throw(c);
    if (!LEAVE) blow_or(c, 0x8C32EAD4u);
}
PORT(8c141540, 400000) { strikes(c, NO_THROW, 274, 0x8C32EAE8u, blow_and, 0x8C32EAF4u); }

/* Quan Chi, who has the hammer's blow too, and Cage */
static void overhead(kr_ctx *c) { scripted(c, 801, 275, 0x8C32E6CCu, 0x8C32E6D8u); }
PORT(8c13f2e0, 1000) { overhead(c); }
PORT(8c13f360, 400000) { tries(c, 33, 2, 0x8C13F360u, blow_over); }
PORT(8c13f100, 400000) {
    spend(ROUTINE);
    holds_back();
    if (FLAGS & CARRY) blow_and(c, 0x8C32E690u);
    else hammers(c);
}
PORT(8c13f180, 400000) {
    spend(ROUTINE);
    holds_back();
    if (!(FLAGS & CARRY)) {
        overhead(c);
        return;
    }
    doing(273);
    blow_and(c, 0x8C32E69Cu);
}
PORT(8c13f220, 400000) { strikes(c, NO_THROW, 273, 0, blow_or, 0x8C32E6A8u); }

/* Jarek, Reiko and Noob Saibot */
PORT(8c13f280, 400000) { strikes(c, NO_THROW, 273, 0, blow_or, 0x8C32E6B8u); }
PORT(8c13f460, 400000) { strikes(c, MAY_THROW, 273, 0, blow_or, 0x8C32E6F8u); }

/* Sonya */
PORT(8c140da0, 400000) { strikes(c, NO_THROW, 273, 0, blow_or, 0x8C32EA08u); }
PORT(8c140e00, 400000) { strikes(c, MAY_THROW, 273, 0, blow_or, 0x8C32EA1Cu); }
PORT(8c140e60, 1000) { scripted_too(c, 778, 274, 0x8C32EA30u, 0x8C32EA3Cu); }
static void cut_blocked(kr_ctx *c) { spend(ROUTINE); doing_1006(); do_script(c, 0x8C32EA70u); }
PORT(8c141120, 1000) { cut_blocked(c); }
static void cuts(kr_ctx *c) {
    spend(ROUTINE);
    if (R7 == 1) cut_blocked(c);
    else do_script(c, 0x8C32EA58u);
}
PORT(8c1410e0, 1000) { cuts(c); }
PORT(8c140ee0, 400000) { tries(c, 10, 7, 0x8C140EE0u, cuts); }
PORT(8c141160, 1000) { scripted(c, 779, 274, 0x8C32EA78u, 0x8C32EA84u); }
PORT(8c1411e0, 400000) { tries(c, 11, 2, 0x8C1411E0u, blow_over); }

/* Kai */
PORT(8c13f4c0, 400000) { strikes(c, NO_THROW, 0, 0x8C32E70Cu, blow_and, 0x8C32E718u); }
PORT(8c13f500, 400000) { strikes(c, NO_THROW, 0, 0x8C32E728u, blow_and, 0x8C32E734u); }
PORT(8c13f540, 400000) { strikes(c, NO_THROW, 0, 0x8C32E740u, blow_or, 0x8C32E74Cu); }
PORT(8c13f580, 400000) { strikes(c, MAY_THROW, 0, 0x8C32E760u, blow_or, 0x8C32E76Cu); }
PORT(8c13f5e0, 1000) { scripted(c, 801, 270, 0x8C32E780u, 0x8C32E78Cu); }
PORT(8c13f660, 400000) { tries(c, 33, 2, 0x8C13F660u, blow_over); }

/* Shinnok */
PORT(8c13f760, 400000) { strikes(c, NO_THROW, 0, 0x8C32E7ACu, blow_or, 0x8C32E7B8u); }
PORT(8c13f7a0, 400000) { strikes(c, MAY_THROW, 0, 0x8C32E7CCu, blow_or, 0x8C32E7D8u); }
PORT(8c13f800, 400000) { strikes(c, NO_THROW, 0, 0, blow_and, 0x8C32E7ECu); }

/* Liu Kang and Cyrax: two blows after one another, if the button is pressed again in time */
static void again_into(kr_ctx *c, uint32_t moves, uint32_t blow, uint32_t routine, uint32_t over) {
    spend(ROUTINE);
    if (!step_now()) {
        pressed_again(c);
        if (LEAVE) return;
        if (FLAGS & ZERO) goes_on(c, over);
        else process_call(c, play_from_here_fast, routine, 1);
        return;
    }
    hook_with(moves);
    blow_and(c, blow);
}
static void back_to_stand(kr_ctx *c, uint32_t routine) {
    spend(ROUTINE);
    if (step_now()) {
        next_move(c);
        return;
    }
    F6 = 0.15f;
    R4 = 0;
    AR4 = 0x0014D0EDu;
    process_call(c, blend_to, routine, 1);
}
static void two_blows(kr_ctx *c, void (*other)(kr_ctx *c), uint32_t script) {
    spend(ROUTINE);
    doing(540);
    holds_back();
    if (FLAGS & CARRY) {
        other(c);
        return;
    }
    pressed_again(c);
    if (!LEAVE) do_script(c, script);
}
static void first_of_two(kr_ctx *c, uint32_t blow) {
    spend(ROUTINE);
    may_throw(c);
    if (LEAVE) return;
    pressed_again(c);
    if (!LEAVE) blow_or(c, blow);
}
static void liu_kang_wide(kr_ctx *c) { strikes(c, NO_THROW, 530, 0x8C32E9ECu, blow_and, 0x8C32E9F8u); }
PORT(8c140d20, 400000) { liu_kang_wide(c); }
PORT(8c1408e0, 100000) { two_blows(c, liu_kang_wide, 0x8C32E92Cu); }
PORT(8c140980, 200000) { back_to_stand(c, 0x8C140980u); }
PORT(8c140a80, 400000) { first_of_two(c, 0x8C32E9BCu); }
PORT(8c140ae0, 400000) { again_into(c, 0x8C32E9D0u, 0x8C32E9DCu, 0x8C140AE0u, 0x8C140C20u); }
PORT(8c140c20, 300000) { goes_on(c, 0x8C140C20u); }
static void cyrax_wide(kr_ctx *c) { strikes(c, NO_THROW, 530, 0x8C32E8BCu, blow_and, 0x8C32E8C8u); }
PORT(8c140020, 400000) { cyrax_wide(c); }
PORT(8c13fbe0, 100000) { two_blows(c, cyrax_wide, 0x8C32E808u); }
PORT(8c13fc80, 200000) { back_to_stand(c, 0x8C13FC80u); }
PORT(8c13fd80, 400000) { first_of_two(c, 0x8C32E88Cu); }
PORT(8c13fde0, 400000) { again_into(c, 0x8C32E8A0u, 0x8C32E8ACu, 0x8C13FDE0u, 0x8C13FF20u); }
PORT(8c13ff20, 300000) { goes_on(c, 0x8C13FF20u); }

/* Reptile, Baraka and Kung Lao: one of theirs keeps him running at the opponent for as long as the button is held */
static void swings(kr_ctx *c) { spend(ROUTINE); blow_or(c, 0x8C32E8E4u); }
PORT(8c140120, 400000) { swings(c); }
static void swings_first(kr_ctx *c) { spend(ROUTINE); doing(273); swings(c); }
PORT(8c1400e0, 400000) { swings_first(c); }
PORT(8c1400a0, 800000) {
    spend(ROUTINE);
    blow_and(c, 0x8C32E8D8u);
    if (!LEAVE) swings_first(c);
}
PORT(8c140140, 1000) { scripted_too(c, 788, 1028, 0, 0x8C32E8F8u); }
#define DRIVES 0x8C1401A0u
PORT(8c1401a0, 400000) {
    enum { FIRST_BUTTON = 0x10, SECOND_BUTTON = 0x1000 };
    spend(ROUTINE);
    int blocked = 0;
    switch (step_now()) {
    case 0:
        R0 = 20;
        try_blow(c, BLOWS_3);
        if (LEAVE) return;
        blocked = R7 == 1;
        break;
    case 1:
        play_from_list(c, SOUNDS_2, R0 = 31);
        if (LEAVE) return;
        animation_waits(0x0014D07Eu);
        R5 = 6;
        process_call(c, play_from_first_until, DRIVES, 2);
        return;
    case 2:
        R0 = 20;
        try_blow(c, BLOWS_3);
        if (LEAVE) return;
        blocked = R7 == 1;
        if ((int32_t)R7 > 1) blocked = opponent_blows() > 2;
        if (blocked) break;
        speed_up(F0 = 0.9f);
        F7 = 1.0f;
        steered();
        both_ports();
        R2 = AR6 == fighter_1 ? FIRST_BUTTON : SECOND_BUTTON;
        if (!(R2 & R0)) {
            doing_1006();
            move_over(c);
            return;
        }
        spend(194);
        break;
    }
    if (blocked) {
        go_backwards(0.2f);
        R5 = 8;
        process_call(c, slows_down, DRIVES, 3);
        return;
    }
    if (round_is_over(c)) return;
    frame_next();
    process_call(c, play_from_here, DRIVES, 1);
}
PORT(8c140580, 400000) {
    spend(ROUTINE);
    doing(273);
    may_throw(c);
    if (!LEAVE) blow_or(c, 0x8C32E90Cu);
}
PORT(8c1405e0, 400000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        R0 = SELF->spare[6] = 787;
        doing(270);
        hook_with(0x8C32E920u);
        animation_waits(0x0014D04Eu);
        R5 = 4;
        process_call(c, play_from_first_until, 0x8C1405E0u, 1);
        return;
    case 1:
        play_from_list(c, SOUNDS_2, R0 = 31);
        if (LEAVE) return;
        R5 = 13;
        process_call(c, play_until_fast, 0x8C1405E0u, 2);
        return;
    case 2:
        R5 = 16;
        process_call(c, play_until, 0x8C1405E0u, 3);
        return;
    case 3:
        R5 = 4;
        break;
    default:
        if (!--R5) {
            blow_over(c);
            return;
        }
        spend(67);
    }
    uint32_t r5 = R5;
    R0 = 19;
    try_blow(c, BLOWS_3);
    if (LEAVE) return;
    R5 = r5;
    if (FLAGS & CARRY) {
        blow_over(c);
        return;
    }
    frame_go_next(c);
    if (!LEAVE) process_sleep(1, 0x8C1405E0u, 4);
}

/* Jax */
PORT(8c1416e0, 400000) { strikes(c, NO_THROW, 0, 0, blow_or, 0x8C32EC00u); }
PORT(8c141700, 400000) { strikes(c, NO_THROW, 0, 0, blow_and, 0x8C32EC14u); }
PORT(8c141720, 400000) { strikes(c, MAY_THROW, 0, 0, blow_or, 0x8C32EC24u); }
PORT(8c141760, 400000) { strikes(c, NO_THROW, 0, 0, blow_and, 0x8C32EC38u); }

/* Sub-Zero */
static void stabs(kr_ctx *c) { spend(ROUTINE); blow_and(c, 0x8C32E650u); }
PORT(8c13f020, 400000) { stabs(c); }
PORT(8c13ef80, 400000) { strikes(c, NO_THROW, 273, 0, blow_or, 0x8C32E630u); }
PORT(8c13efe0, 400000) { spend(ROUTINE); hook_with(0x8C32E644u); stabs(c); }
PORT(8c13f040, 400000) { strikes(c, MAY_THROW, 0, 0, blow_or, 0x8C32E660u); }
PORT(8c13f080, 400000) { strikes(c, NO_THROW, 275, 0x8C32E674u, blow_and, 0x8C32E680u); }

/* Tanya and Kitana, who throw theirs */
PORT(8c13ee20, 400000) { strikes(c, NO_THROW, 273, 0, blow_or, 0x8C32E600u); }
PORT(8c13ee80, 400000) { strikes(c, NO_THROW, 0, 0x8C32E614u, blow_and, 0x8C32E620u); }
PORT(8c13eec0, 200000) {
    enum { HIGH = 0x20016, LOW = 0x20017 };
    spend(ROUTINE);
    may_throw(c);
    if (LEAVE) return;
    holds_back();
    R5 = LOW;
    R4 = FLAGS & CARRY ? LOW : HIGH;
    do_move(c);
}
PORT(8c141820, 200000) { shoots(c, 0, 0x2000D); }                         /* anybody can */

/* Fujin's and Sektor's shoot: at the opponent, up or down */
PORT(8c13f820, 200000) { shoots(c, 769, 0x20010); }
static void crossbow_ahead(kr_ctx *c) { shoots(c, 771, 0x2000F); }
static void crossbow_up(kr_ctx *c) { shoots(c, 770, 0x20011); }
PORT(8c13f8e0, 200000) { crossbow_ahead(c); }
PORT(8c13f940, 200000) { crossbow_up(c); }
PORT(8c13f9a0, 200000) { shoots(c, 771, 0x20019); }
static void two_ways(kr_ctx *c, void (*one)(kr_ctx *c), void (*back)(kr_ctx *c)) {
    spend(ROUTINE);
    may_throw(c);
    if (LEAVE) return;
    holds_back();
    if (FLAGS & CARRY) back(c);
    else one(c);
}
PORT(8c13f880, 200000) { two_ways(c, crossbow_ahead, crossbow_up); }
PORT(8c13fa00, 200000) { shoots(c, 802, 0x20025); }
static void pulse_ahead(kr_ctx *c) { shoots(c, 800, 0x20024); }
static void pulse_up(kr_ctx *c) { shoots(c, 801, 0x20026); }
PORT(8c13fac0, 200000) { pulse_ahead(c); }
PORT(8c13fb20, 200000) { pulse_up(c); }
PORT(8c13fb80, 200000) { shoots(c, 800, 0x20027); }
PORT(8c13fa60, 200000) { two_ways(c, pulse_ahead, pulse_up); }
