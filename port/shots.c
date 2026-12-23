/* The characters' special moves that throw or shoot something: those that do_move finds in the list with bit 2.
 *
 * A missile is an object with a process of its own. The thrower's script (moves.c) starts that process at the right
 * moment, and it does not matter any more what he does then. A list of four words says what a missile does: the blow it
 * strikes, and three routines, for each frame it flies, for when it hits, and for when it has left the arena.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

/* ---- what they share ---------------------------------------------------------------------------------------------- */

enum { MISSILE = 67 };                             /* the kind of the object */
enum { AIM_X = 14, AIM_Z = 15 };                   /* of the thrower's numbers: the direction in which he throws */
enum { LEFT = 11, DIRECTION = 16, EVERY_THIRD = 17 };      /* of the missile's: frames, and where the opponent was */
struct flight { uint32_t blow, each_frame, hits, is_out; };

/* A move that begins with the aim, and a script for the rest. */
void aims(void) {
    spend(ROUTINE);
    F0 = towards[0].x;
    F1 = towards[0].z;
    if (AR6 != fighter_1) {
        F0 = towards[1].x;
        F1 = towards[1].z;
    }
    SELF->number[AIM_X] = F0;
    SELF->number[AIM_Z] = F1;
}
PORT(8c14a000, 24) { (void)c; aims(); }
static void throws(kr_ctx *c, uint32_t what, uint32_t script) {
    spend(ROUTINE);
    aims();
    if (what) doing(what);
    do_script(c, script);
}
static void throws_as(kr_ctx *c, uint32_t what, uint32_t script) {
    spend(ROUTINE);
    doing(what);
    aims();
    do_script(c, script);
}
static void move_goes_over(kr_ctx *c, uint32_t routine) {
    spend(ROUTINE);
    if (step_now()) {
        move_over(c);
        return;
    }
    doing(0x1016);
    process_call(c, play_from_here, routine, 1);
}

/* The missile's process begins: AR6 is who throws it. F6 and F7 say where to. */
void missile_begins(void) {
    spend(ROUTINE);
    AR1 = AR6 == fighter_1 ? fighter_1_process : fighter_2_process;
    F6 = VIEW(struct process, AR1)->number[AIM_X];
    F7 = VIEW(struct process, AR1)->number[AIM_Z];
    AR1 = fighter_2;
    AR2 = fighter_2_process;
    AR3 = GLOBAL(ref, 0x8C32B480u);                /* the direction to him is there */
    AR4 = GLOBAL(ref, 0x8C32B484u);
    if (AR1 == AR6) {
        AR1 = fighter_1;
        AR2 = fighter_1_process;
        AR3 = GLOBAL(ref, 0x8C32B488u);
        AR4 = GLOBAL(ref, 0x8C32B48Cu);
    }
    struct process *self = SELF;
    self->opponent = AR1;
    self->opponent_process = AR2;
    self->toward_x = AR3;
    self->toward_z = AR4;
}
PORT(8c149f20, 24) { (void)c; missile_begins(); }

/* The missile AR0 is put in front of the thrower. AR3: how far, how much higher, and what its parts show. */
static void set_off(void) {
    spend(ROUTINE);
    struct object *it = OBJECT(AR0);
    const struct object *he = VIEW(struct object, AR6);
    F3 = *VIEW(float, AR3++);
    F4 = F6 * F3;
    F5 = F3 * F7;
    F0 = F4 + he->position.x;
    F2 = F5 + he->position.z;
    F1 = *VIEW(float, AR3++) + he->position.y;
    it->position = (struct vector){F0, F1, F2};
    F0 = quarter_turn + he->angles.y;
    it->angles.y = angle_wrap_r0(F0);
    R0 = it->kind = MISSILE;
    R0 = 255;
    object_plain();
    object_show(list_7174, AR0);
    R0 = it->flags |= he->flags & MIRRORED;
    AR1 = HALVED(*VIEW(uint32_t, AR3));
    AR3++;
    if (AR1) object_set_scripts();
    set_flag(ZERO, !AR0);
}
PORT(8c149d60, 9000) { (void)c; set_off(); }
/* One from a model, which the list begins with: AR0, or 0 with zero set. */
static int missile_from(kr_ctx *c, uint32_t list) {
    spend(ROUTINE);
    AR3 = HALVED(list);
    AR1 = HALVED(*VIEW(uint32_t, AR3));
    AR3++;
    ref thrower = AR6;
    object_from_model_numbered(c);
    if (LEAVE) return 0;
    AR6 = thrower;
    if (FLAGS & ZERO) return 0;
    set_off();
    return 1;
}
PORT(8c149cc0, 300000) { missile_from(c, c->r[4]); }

/* So fast, from the direction. It is AR6 from now on. */
static void at_speed(float speed) {
    F6 = F6 * speed;
    F7 = F7 * speed;
    OBJECT(AR0)->velocity.x = F6;
    OBJECT(AR0)->velocity.z = F7;
    AR6 = AR0;
}
/* An object from a script or a whole model at the thrower's place. */
static void at_his_place(void) {
    struct object *it = OBJECT(AR0);
    const struct object *he = VIEW(struct object, AR6);
    R0 = it->kind = MISSILE;
    F0 = he->position.x;
    F1 = he->position.y;
    F2 = he->position.z;
    it->position = (struct vector){F0, F1, F2};
}
static void looks_as_he_does(void) {               /* a quarter turn on, because it was made that way */
    F0 = quarter_turn + VIEW(struct object, AR6)->angles.y;
    OBJECT(AR0)->angles.y = angle_wrap_r0(F0);
}
static void same_side(void) { R0 = OBJECT(AR0)->flags |= VIEW(struct object, AR6)->flags & MIRRORED; }

/* Where the opponent is from here. */
static void notes_direction(void) {
    spend(ROUTINE);
    uint32_t r5 = R5;
    AR0 = SELF->opponent;
    const struct object *me = VIEW(struct object, AR6), *him = VIEW(struct object, AR0);
    F0 = me->position.x;
    F1 = me->position.z;
    F2 = him->position.x - F0;
    F3 = him->position.z - F1;
    F0 = direction_of(F2, F3);
    SELF->number[DIRECTION] = angle_wrap_r0(F0);
    R5 = r5;
}
PORT(8c14a460, 100) { (void)c; notes_direction(); }

/* It flies. AR4 is its list. If R5 is 0, it goes over the head of an opponent who ducks. */
#define FLIES 0x8C14A100u
static int is_at_him(kr_ctx *c, uint32_t blow) {   /* and strikes; an enhancement stands here */
    R0 = blow;
    port_call(c, 0x8C14A2C0u);
    return !LEAVE && FLAGS & CARRY;
}
static void flying(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) notes_direction();
    const struct flight *its = VIEW(struct flight, AR4);
    if (R5 || opponent_doing() != 0x2001) {
        uint32_t r5 = R5;
        int hits = is_at_him(c, its->blow);
        if (LEAVE) return;
        R5 = r5;
        if (hits) {
            AR0 = its->hits;
            port_go_on(c, AR0);
            return;
        }
    }
    AR0 = its->each_frame;
    set_flag(ZERO, !AR0);
    if (AR0) port_call(c, AR0);
    if (!LEAVE) process_sleep(1, FLIES, 1);
}
PORT(8c14a100, 400000) { flying(c); }
static void flies(kr_ctx *c, uint32_t list) { spend(ROUTINE); AR4 = HALVED(list); R5 = 0; flying(c); }
static void flies_low(kr_ctx *c, uint32_t list) { spend(ROUTINE); AR4 = HALVED(list); R5 = 1; flying(c); }
PORT(8c14a0c0, 400000) { flies(c, c->r[4]); }
PORT(8c14a080, 400000) { flies_low(c, c->r[4]); }

/* And out of the arena. */
static void flown(kr_ctx *c) { spend(ROUTINE); AR0 = VIEW(struct flight, AR4)->is_out; port_go_on(c, AR0); }
PORT(8c14a280, 100000) { flown(c); }
static int is_out(void) {
    spend(ROUTINE);
    F0 = OBJECT(AR6)->position.x;
    F1 = OBJECT(AR6)->position.z;
    F0 = F0 * F0;
    F1 = F1 * F1 + F0;
    F2 = edge + 12.0f;
    return F1 > F2;
}
PORT(8c1492a0, 24) { (void)c; is_out(); }
static void flown_if_out(kr_ctx *c) { if (is_out()) flown(c); }
static void only_flies(kr_ctx *c) { spend(ROUTINE); flown_if_out(c); }

/* That was it. */
static void missile_ends(void) { spend(ROUTINE); object_free_quietly(AR6); process_end(); }
/* A number that goes 3, 2, 1, over and over: true once in three frames. */
static int third_frame(void) {
    uint32_t left = R0 = SELF->local[EVERY_THIRD] - 1;
    if (!left) R0 = 3;
    SELF->local[EVERY_THIRD] = R0;
    return !left;
}
static int time_is_up(void) { return !(R0 = --SELF->local[LEFT]); }
static void lives_for(uint32_t frames) { R0 = SELF->local[LEFT] = frames; }
/* The usual one: from a model, with a certain speed. */
static void thrown(kr_ctx *c, uint32_t model, float speed, uint32_t frames, uint32_t flight) {
    spend(ROUTINE);
    missile_begins();
    if (!missile_from(c, model)) {
        if (!LEAVE) process_end();
        return;
    }
    at_speed(speed);
    if (frames) lives_for(frames);
    flies(c, flight);
}
static void hits_with(kr_ctx *c, uint32_t effect) {        /* what else is to be seen or heard */
    port_call(c, effect);
}

/* ---- fireballs ------------------------------------------------------------------------------------------------------------ */

/* One from a script: AR0. A cloud flies out behind it. */
static void with_cloud(void) {
    AR2 = AR0;
    AR0 = OBJECT(AR0)->parts;
    spend(ROUTINE);
    part_add_particles(AR0, R0 = 1);
    if (!(FLAGS & ZERO)) {
        AR1 = scratch_a;
        F0 = VECTOR(AR1)->x = OBJECT(AR2)->velocity.x * -0.8f;
        F0 = VECTOR(AR1)->y = 0.0f;
        F0 = VECTOR(AR1)->z = OBJECT(AR2)->velocity.z * -0.8f;
        particle_place(AR0, AR1);
    }
    AR0 = OBJECT(AR2)->parts;
    AR0 = PART(AR0)->motion;
    R0 = MOTION(AR0)->flags |= SIZED;
    F0 = MOTION(AR0)->size = 0.75f;
    AR0 = AR2;
}
static void fifth_speed(void) { spend(ROUTINE); at_speed(0.2f); }
PORT(8c1458a0, 24) { (void)c; fifth_speed(); }
static int ball_from(kr_ctx *c, uint32_t script) {
    enum { IN_FRONT = 0x000CBD97 };
    ref thrower = AR6;
    object_from_script(c, script);
    if (LEAVE) return 0;
    AR0 = AR6;
    AR6 = thrower;
    if (FLAGS & ZERO) {
        process_end();
        return 0;
    }
    AR3 = IN_FRONT;
    set_off();
    fifth_speed();
    F0 = OBJECT(AR0)->angles.y = 0.0f;
    return 1;
}
static void ball(kr_ctx *c) { spend(ROUTINE); if (ball_from(c, 0x000C2A7Fu)) with_cloud(); }
PORT(8c1456c0, 300000) { ball(c); }

/* Tanya's, and Noob Saibot's (2000a). It leaves a trail (projectiles.c). */
PORT(8c145600, 1000) { throws(c, 777, 0x8C32F604u); }
PORT(8c145660, 700000) { spend(ROUTINE); missile_begins(); ball(c); if (!LEAVE) flies(c, 0x8C32F64Cu); }
static void trail(kr_ctx *c, uint32_t odd) { R0 = frames_passed; if ((R0 & 1) == odd) purple_trail(c); }   /* every other frame */
PORT(8c145900, 200000) { spend(ROUTINE); trail(c, 0); if (!LEAVE) flown_if_out(c); }
PORT(8c145980, 100000) { (void)c; spend(ROUTINE); purple_blast(); missile_ends(); }
PORT(8c1459c0, 20000) { (void)c; missile_ends(); }
/* From the air it flies down (2000b). */
PORT(8c145a00, 1000) { throws(c, 778, 0x8C32F668u); }
static void lands_after(kr_ctx *c) { spend(ROUTINE); F0 = 0.008f; F1 = 0.0f; hop_back(c); }
PORT(8c145a60, 200000) { lands_after(c); }
PORT(8c145aa0, 700000) {
    spend(ROUTINE);
    missile_begins();
    ball(c);
    if (LEAVE) return;
    F0 = OBJECT(AR6)->velocity.y = 0.14f;
    flies_low(c, 0x8C32F690u);
}
PORT(8c145b20, 300000) {
    spend(ROUTINE);
    trail(c, 1);
    F0 = OBJECT(AR6)->position.y;
    if (F0 > 0.0f) {                               /* onto the ground */
        shake(R4 = 0);
        play_from_list(c, SOUNDS_2, R0 = 26);
        if (LEAVE) return;
        purple_blast();
        object_free_quietly(AR6);
        process_end();
        return;
    }
    if (time_is_up()) flown(c);
}

/* Cage's, high (20014) or in an arc (20013) */
static void cage_throws(kr_ctx *c) {
    spend(ROUTINE);
    SELF->doing = R0;
    aims();
    port_call(c, 0x8C076380u);
    if (!LEAVE) do_script(c, 0x8C32F46Cu);
}
PORT(8c1436c0, 60000) { cage_throws(c); }
PORT(8c143640, 60000) { spend(ROUTINE); R0 = 786; cage_throws(c); }
PORT(8c143680, 60000) { spend(ROUTINE); R0 = 785; cage_throws(c); }
static int green_ball(kr_ctx *c) {
    spend(ROUTINE);
    SELF->number[LEFT] = F6;
    SELF->number[LEFT + 1] = F7;
    uint32_t r5 = R5;
    if (!ball_from(c, 0x000C2A99u)) return 0;
    R5 = r5;
    return 1;
}
PORT(8c143ae0, 300000) { green_ball(c); }
PORT(8c143740, 700000) {
    spend(ROUTINE);
    missile_begins();
    AR0 = AR6 == fighter_1 ? fighter_1_process : fighter_2_process;
    R5 = VIEW(struct process, AR0)->doing;
    if (!green_ball(c)) return;
    int high = R5 == 785;
    F2 = 0.01f;
    F1 = high ? 0.006f : F2;
    F0 = high ? -0.1f : -0.2f;
    OBJECT(AR0)->velocity.y = F0;
    OBJECT(AR0)->fall = F1;
    with_cloud();
    F6 = SELF->number[LEFT];
    F7 = SELF->number[LEFT + 1];
    F6 = F6 * 0.2f;
    F7 = F7 * 0.2f;
    OBJECT(AR0)->velocity.x = F6;
    OBJECT(AR0)->velocity.z = F7;
    glow_add(0x8000);
    glow_from(AR6);
    AR6 = AR0;
    lives_for(48);
    flies(c, 0x8C32F49Cu);
}
static void falls_faster(void) {
    F1 = OBJECT(AR6)->fall;
    F0 = OBJECT(AR6)->velocity.y += F1;
}
PORT(8c143980, 300000) {
    spend(ROUTINE);
    port_call(c, 0x8C076480u);
    if (LEAVE) return;
    falls_faster();
    flown_if_out(c);
}
PORT(8c143a20, 300000) {
    spend(ROUTINE);
    play_from_list(c, SOUNDS_2, R0 = R7 == 1 ? 97 : 96);
    if (LEAVE) return;
    hits_with(c, 0x8C06E360u);
    if (LEAVE) return;
    hits_with(c, 0x8C076BC0u);
    if (!LEAVE) missile_ends();
}
PORT(8c143aa0, 20000) { (void)c; missile_ends(); }

/* Liu Kang's: high (20001), and low (20002). From the air it is the high one. */
static void dragon(void) {                         /* it lives for 48 frames and glitters every third */
    spend(ROUTINE);
    at_speed(0.2f);
    lives_for(48);
    R0 = SELF->local[EVERY_THIRD] = 1;
}
PORT(8c149b20, 24) { (void)c; dragon(); }
static void dragon_flies(kr_ctx *c) { spend(ROUTINE); dragon(); flies(c, 0x8C32FB1Cu); }
PORT(8c149ae0, 400000) { dragon_flies(c); }
static void dragon_thrown(kr_ctx *c, uint32_t model) {
    spend(ROUTINE);
    missile_begins();
    if (missile_from(c, model)) dragon_flies(c);
    else if (!LEAVE) process_end();
}
static void dragon_low(kr_ctx *c, uint32_t model, uint32_t flight) {
    spend(ROUTINE);
    missile_begins();
    if (missile_from(c, model)) {
        dragon();
        flies_low(c, flight);
    } else if (!LEAVE) {
        process_end();
    }
}
static void from_the_air(kr_ctx *c) { spend(ROUTINE); doing(782); do_script(c, 0x8C32FAACu); }
PORT(8c149820, 300) { from_the_air(c); }
PORT(8c149780, 1000) {
    spend(ROUTINE);
    aims();
    he_in_air();
    if (FLAGS & CARRY) {
        from_the_air(c);
        return;
    }
    doing(780);
    do_script(c, 0x8C32FA74u);
}
PORT(8c149720, 1000) { throws_as(c, 781, 0x8C32FA2Cu); }
PORT(8c149980, 700000) { dragon_thrown(c, 0x8C32FADCu); }
PORT(8c149a80, 700000) { dragon_thrown(c, 0x8C32FB0Cu); }
PORT(8c1499e0, 700000) { dragon_low(c, 0x8C32FAFCu, 0x8C32FAECu); }
PORT(8c149880, 10000) { spend(ROUTINE); rise(0.0f, 0.008f); stack_push(0x8C1498C0u); wait_to_land(c); }
PORT(8c1498c0, 200000) {
    spend(ROUTINE);
    if (step_now()) move_over(c);
    else process_call(c, landing, 0x8C1498C0u, 1);
}
static void glitters_and_flies(kr_ctx *c) {
    spend(ROUTINE);
    TESTED = SELF->local[EVERY_THIRD] - 1;
    if (third_frame()) port_call(c, 0x8C06E8E0u);
    if (!LEAVE && time_is_up()) flown(c);
}
PORT(8c149ba0, 300000) { glitters_and_flies(c); }
PORT(8c149c40, 300000) {
    spend(ROUTINE);
    hits_with(c, 0x8C06E220u);
    if (LEAVE) return;
    hits_with(c, 0x8C06C7A0u);
    if (!LEAVE) missile_ends();
}
PORT(8c149c80, 20000) { (void)c; missile_ends(); }
/* Shinnok's, which nobody but the computer throws (20000 and 2001a) */
PORT(8c14a560, 1000) { throws(c, 0, 0x8C32FCC4u); }
PORT(8c14a5a0, 700000) { dragon_low(c, 0x8C32FD14u, 0x8C32FD04u); }

/* ---- other things that are thrown ---------------------------------------------------------------------------------------------- */

/* Reiko: six stars (20018) */
PORT(8c1432c0, 1000) {
    spend(ROUTINE);
    happens_now(18);
    aims();
    doing(789);
    do_script(c, 0x8C32F3D0u);
}
static void star(kr_ctx *c) {
    AR1 = 0x000C7367u;
    object_from_model(c);
    if (LEAVE) return;
    object_show_world(c, AR0);
    if (!LEAVE) at_his_place();
}
PORT(8c143340, 700000) {
    spend(ROUTINE);
    port_call(c, 0x8C07B880u);
    if (LEAVE) return;
    missile_begins();
    star(c);
    if (LEAVE) return;
    at_speed(0.19f);
    flies(c, 0x8C32F418u);
}
PORT(8c143460, 200000) { only_flies(c); }
PORT(8c1434a0, 100000) { spend(ROUTINE); play_from_list(c, SOUNDS_2, R0 = 101); if (!LEAVE) missile_ends(); }
PORT(8c1434e0, 20000) { (void)c; missile_ends(); }

/* Reptile: acid (2000c) */
PORT(8c145300, 1000) {
    spend(ROUTINE);
    happens_now(7);
    aims();
    doing(779);
    do_script(c, 0x8C32F588u);
}
PORT(8c145380, 700000) {
    spend(ROUTINE);
    play_from_list(c, SOUNDS_2, R0 = 71);
    if (LEAVE) return;
    missile_begins();
    star(c);
    if (LEAVE) return;
    same_side();
    at_speed(0.14f);
    flies(c, 0x8C32F5F4u);
}
PORT(8c1454c0, 200000) { only_flies(c); }
PORT(8c145500, 100000) {
    spend(ROUTINE);
    if (!step_now()) {
        object_free_quietly(AR6);
        play_from_list(c, SOUNDS_2, R0 = 72);
        if (!LEAVE) process_sleep(10, 0x8C145500u, 1);
        return;
    }
    play_from_list(c, SOUNDS_2, R0 = 73);
    if (!LEAVE) process_end();
}
PORT(8c1455c0, 20000) { (void)c; missile_ends(); }

/* Jax (20015) and Sonya (20005): rings, which glow */
PORT(8c143520, 1000) { throws(c, 788, 0x8C32F428u); }
PORT(8c143580, 700000) { thrown(c, 0x8C32F45Cu, 0.2f, 0, 0x8C32F44Cu); }
PORT(8c148f40, 1000) { throws_as(c, 787, 0x8C32F86Cu); }
PORT(8c148fa0, 400000) {                           /* a flash at the hands first */
    spend(ROUTINE);
    missile_begins();
    if (missile_from(c, 0x8C32F904u)) {
        AR6 = AR0;
        glow_add(0x11FFF2);
        glow_from(AR6);
        AR0 = OBJECT(AR6)->parts;
    }
    if (!LEAVE) process_end();
}
PORT(8c149040, 700000) { thrown(c, 0x8C32F924u, 0.2f, 0, 0x8C32F914u); }
PORT(8c149260, 200000) { only_flies(c); }
PORT(8c149100, 300000) {
    spend(ROUTINE);
    play_from_list(c, SOUNDS_2, R0 = 94);
    if (LEAVE) return;
    hits_with(c, 0x8C06FC80u);
    if (!LEAVE) missile_ends();
}
PORT(8c149160, 20000) { (void)c; missile_ends(); }
static void glows_and_flies(kr_ctx *c) { spend(ROUTINE); glow_add(0x41F04); glow_from(AR6); flown_if_out(c); }
PORT(8c1491a0, 200000) { glows_and_flies(c); }
PORT(8c149200, 200000) { spend(ROUTINE); glow_add_times(0x808, R0); glow_from(AR6); flown_if_out(c); }

/* Sub-Zero: ice (20004) */
PORT(8c149300, 150000) {
    spend(ROUTINE);
    aims();
    doing(772);
    port_call(c, 0x8C06F560u);
    if (!LEAVE) do_script(c, 0x8C32F940u);
}
PORT(8c149380, 700000) {
    spend(ROUTINE);
    missile_begins();
    if (!missile_from(c, 0x8C32F998u)) {
        if (!LEAVE) process_end();
        return;
    }
    AR1 = OBJECT(AR0)->parts;
    AR1 = PART(AR1)->motion;
    R0 = MOTION(AR1)->script = 0x000CBEF5u;
    at_speed(0.2f);
    flies(c, 0x8C32F988u);
}
PORT(8c149480, 100000) { spend(ROUTINE); play_from_list(c, SOUNDS_2, R0 = 14); if (!LEAVE) missile_ends(); }
PORT(8c1494c0, 20000) { (void)c; missile_ends(); }

/* Raiden: lightning (20003) */
PORT(8c149500, 1000) { throws_as(c, 773, 0x8C32F9A8u); }
PORT(8c149560, 700000) { thrown(c, 0x8C32FA1Cu, 0.2f, 48, 0x8C32FA0Cu); }
PORT(8c149640, 300000) {
    spend(ROUTINE);
    if (is_out()) flown(c);
    else port_go_on(c, 0x8C06EE80u);
}
PORT(8c1496a0, 300000) {
    spend(ROUTINE);
    hits_with(c, 0x8C06E6E0u);
    if (LEAVE) return;
    hits_with(c, 0x8C06DC20u);
    if (!LEAVE) missile_ends();
}
PORT(8c1496e0, 20000) { (void)c; missile_ends(); }

/* Quan Chi: a skull that lights up and burns (20007) */
PORT(8c146520, 1000) { throws(c, 774, 0x8C32F740u); }
PORT(8c146580, 3000) {
    spend(ROUTINE);
    for (;;) {
        process_start(0x8C146760u, 73);
        do_script(c, 0x8C32F75Cu);
        if (LEAVE) break;
        spend(12);
    }
}
/* These are for the scripts of its two jaws: they open and close. */
PORT(8c1465c0, 24) { (void)c; spend(ROUTINE); F0 = MOTION(AR1)->spin.y = -0.2f; }
PORT(8c146600, 24) { (void)c; spend(ROUTINE); F0 = MOTION(AR1)->spin.y = 0.2f; }
PORT(8c146640, 24) { (void)c; spend(ROUTINE); F0 = MOTION(AR1)->spin.x = -0.3f; }
PORT(8c146680, 24) { (void)c; spend(ROUTINE); F0 = MOTION(AR1)->spin.x = 0.3f; }
PORT(8c1466c0, 200) {                              /* and then it goes five times as fast */
    (void)c;
    spend(ROUTINE);
    ref ar6 = AR6;
    F0 = MOTION(AR1)->spin.x = 0.0f;
    AR6 = part_object(AR0);
    OBJECT(AR6)->velocity.x *= 5.0f;
    OBJECT(AR6)->velocity.z *= 5.0f;
    AR6 = ar6;
}
static void turns_by(uint32_t part, ref script) {
    part_and_motion_with(R0 = part);
    R0 = MOTION(AR1)->flags |= TURNS;
    R0 = script;
    motion_set_script(AR1, R0);
}
PORT(8c146760, 700000) {
    spend(ROUTINE);
    missile_begins();
    missile_from(c, 0x8C32F7A0u);
    if (LEAVE) return;
    same_side();
    ref thrower = AR6;
    AR6 = AR0;
    face_camera();
    F0 = OBJECT(AR6)->angles.y + 1.1f;
    OBJECT(AR6)->angles.y = angle_wrap_r0(F0);
    AR6 = thrower;
    at_speed(0.2f);
    turns_by(1, 0x000CBF11u);
    turns_by(2, 0x000CBF2Cu);
    R0 = SELF->local[EVERY_THIRD] = 1;
    flies(c, 0x8C32F790u);
}
PORT(8c146940, 300000) {
    spend(ROUTINE);
    if (is_out()) {
        flown(c);
        return;
    }
    TESTED = SELF->local[EVERY_THIRD] - 1;
    if (third_frame()) port_go_on(c, 0x8C06EBA0u);
}
PORT(8c1469e0, 300000) {                           /* it bites, and flies on */
    spend(ROUTINE);
    R0 = 7;
    if (R7 != 1) {
        bleed(c);
        if (LEAVE) return;
    }
    F0 = OBJECT(AR6)->velocity.x *= 0.4f;
    F0 = OBJECT(AR6)->velocity.z *= 0.4f;
    part_and_motion_with(R0 = 1);
    F0 = PART(AR0)->angles.y = 0.0f;
    R0 = 0x000CBF18u;
    motion_set_script(AR1, R0);
    process_end();
}
PORT(8c146ac0, 20000) { (void)c; missile_ends(); }

/* Jarek: a blade (2000e). When it has hit, it falls and lies there, or stays in the opponent for a moment. */
PORT(8c143c40, 1000) { throws(c, 784, 0x8C32F4C0u); }
PORT(8c143ca0, 700000) {
    spend(ROUTINE);
    missile_begins();
    if (!missile_from(c, 0x8C32F528u)) {
        if (!LEAVE) process_end();
        return;
    }
    glow_add(0x800000);
    glow_from(AR6);
    struct object *it = OBJECT(AR0);
    R1 = ~it->flags & MIRRORED;
    F2 = R1 ? -0.6f : 0.6f;
    R0 = it->flags = (it->flags & ~(uint32_t)MIRRORED) | R1;
    it->spin.z = F2;
    at_speed(0.2f);
    lives_for(48);
    R0 = SELF->local[EVERY_THIRD] = 1;
    flies(c, 0x8C32F518u);
}
PORT(8c143e00, 200000) {                           /* (it should glitter, but looks at the wrong number) */
    spend(ROUTINE);
    glow_add(0x100000);
    glow_from(AR6);
    third_frame();
    if (time_is_up()) flown(c);
}
#define BLADE_FALLS 0x8C143EC0u
static void blade_falls(kr_ctx *c) {
    spend(ROUTINE);
    struct object *it = OBJECT(AR6);
    if (!step_now()) {
        F0 = 0.1f;
        F0 = it->velocity.x = random_around(0.1f);
        F0 = 0.1f;
        F0 = it->velocity.z = random_around(0.1f);
        F0 = it->velocity.y = -0.14f;
        F0 = it->spin.z = 0.3f;
        F0 = it->spin.y = 0.01f;
        F0 = it->spin.x = it->spin.y;
        AR4 = 90;
    } else {
        AR0 = it->parts;
        R0 = PART(AR0)->flags;
        TESTED = R0 & 0x2000;
        if (TESTED) {
            missile_ends();
            return;
        }
        F0 = it->velocity.y += 0.0055f;
        F0 = it->position.y - 0.1f;
        AR4--;
        int in_air = 0.0f > F0;
        if (!in_air || (int32_t)AR4 < 0) {
            if (!in_air) {
                F0 = it->velocity.y = -0.06f;
                F0 = it->position.y = -0.1f;
                AR0 = AR6 + offsetof(struct object, position) / 4;
                AR1 = AR6 + offsetof(struct object, velocity) / 4;
                port_call(c, 0x8C06DE20u);
                if (LEAVE) return;
                play_some(c, 0x8C32C0D0u);
                if (LEAVE) return;
            }
            object_free_quietly(AR6);
            process_end();
            return;
        }
        spend(75);
    }
    process_sleep(1, BLADE_FALLS, 1);
}
PORT(8c143ec0, 300000) { blade_falls(c); }
static void behind_him(void) {
    struct object *it = OBJECT(AR6);
    const struct object *him = VIEW(struct object, AR5);
    F0 = it->position.x = him->position.x + it->velocity.x * -2.0f;
    F0 = it->position.z = him->position.z + it->velocity.z * -2.0f;
}
PORT(8c1440c0, 400000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0: {
        if (R7 == 1) {
            blade_falls(c);
            return;
        }
        play_from_list(c, SOUNDS_2, R0 = 8);
        if (LEAVE) return;
        ref blade = AR6;
        AR6 = SELF->opponent;
        R0 = 5;
        bleed(c);
        if (LEAVE) return;
        AR6 = blade;
        AR5 = SELF->opponent;
        AR4 = 10;
        break;
    }
    case 1:
        AR4--;
        if ((int32_t)AR4 < 0) {
            process_sleep(20, 0x8C1440C0u, 2);
            return;
        }
        spend(59);
        break;
    default:
        missile_ends();
        return;
    }
    behind_him();
    process_sleep(3, 0x8C1440C0u, 1);
}
PORT(8c144280, 20000) { (void)c; missile_ends(); }

/* Kai: a ball from the sky (20009), or out of the ground (20008), wherever the opponent is */
PORT(8c145c20, 1000) { throws(c, 776, 0x8C32F6A0u); }
PORT(8c145c80, 200000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        process_start(0x8C145DC0u, 74);
        process_sleep(20, 0x8C145C80u, 1);
        break;
    case 1:
        process_call(c, play_back, 0x8C145C80u, 2);
        break;
    default:
        he_in_air();
        if (FLAGS & CARRY) flight_over(c);
        else move_over(c);
    }
}
enum { UNDER_X = 13, UNDER_Z = 14 };               /* where the opponent was */
static int ball_of_light(kr_ctx *c, uint32_t model) {
    missile_begins();
    if (missile_from(c, model)) return 1;
    if (!LEAVE) process_end();
    return 0;
}
static void where_he_is(void) {
    AR0 = SELF->opponent;
    F0 = OBJECT(AR0)->position.x;
    F1 = OBJECT(AR0)->position.z;
    SELF->number[UNDER_X] = F0;
    SELF->number[UNDER_Z] = F1;
}
static void bursts(kr_ctx *c, uint32_t effect, float up) { /* where it meets him, or the ground */
    play_from_list(c, SOUNDS_2, R0 = 52);
    if (LEAVE) return;
    shake(R4 = 0);
    port_call(c, effect);
    if (LEAVE) return;
    port_call(c, 0x8C06E220u);
    if (LEAVE) return;
    F0 = EDIT(struct object, AR0)->velocity.y = up;
    object_free_quietly(AR6);
    process_end();
}
#define FROM_SKY 0x8C145DC0u
PORT(8c145dc0, 700000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        if (!ball_of_light(c, 0x8C32F6C4u)) return;
        glow_add(0x202020);
        glow_from(AR0);
        AR6 = AR0;
        F0 = OBJECT(AR6)->angles.z = 4.71f;
        where_he_is();
        F0 = OBJECT(AR6)->velocity.y = 0.2f;
        F6 = 1.0f;
        process_call(c, glow_until_lower, FROM_SKY, 1);
        return;
    case 1:
        F0 = SELF->number[UNDER_X];
        F1 = SELF->number[UNDER_Z];
        OBJECT(AR6)->position.x = F0;
        OBJECT(AR6)->position.z = F1;
        F0 = SELF->number[UNDER_Z + 2] = 0.0f;
        F0 = OBJECT(AR6)->velocity.y = -0.2f;
        F0 = OBJECT(AR6)->angles.z = 1.57f;
        F6 = 0.0f;
        process_call(c, glow_while_above, FROM_SKY, 2);
        return;
    case 2:
        break;
    default:
        glow_add(0x201000);
        glow_from(AR6);
        if (is_at_him(c, 9)) {
            bursts(c, 0x8C070300u, -0.07f);
            return;
        }
        if (LEAVE) return;
        F0 = OBJECT(AR6)->position.y;
        if (!(F0 > -4.0f)) {
            object_free_quietly(AR6);
            process_end();
            return;
        }
        spend(53);
    }
    process_sleep(1, FROM_SKY, 3);
}
PORT(8c146140, 1000) { throws(c, 775, 0x8C32F6D4u); }
PORT(8c1461a0, 3000) { spend(ROUTINE); process_start(0x8C146220u, 72); do_script(c, 0x8C32F6E8u); }
PORT(8c1461e0, 200000) { spend(ROUTINE); happens_now(3); move_over(c); }
#define FROM_GROUND 0x8C146220u
PORT(8c146220, 700000) {
    spend(ROUTINE);
    uint32_t next = 2;
    switch (step_now()) {
    case 0:
        if (!ball_of_light(c, 0x8C32F730u)) return;
        AR6 = AR0;
        F0 = OBJECT(AR6)->angles.z = 1.57f;
        glow_add(0x202020);
        glow_from(AR0);
        where_he_is();
        F0 = OBJECT(AR6)->velocity.y = -0.2f;
        next = 1;
        break;
    case 1:
        glow_add(0x201000);
        glow_from(AR6);
        F0 = OBJECT(AR6)->position.y;
        if (F0 > -4.0f) {
            spend(36);
            next = 1;
            break;
        }
        F0 = SELF->number[UNDER_X];
        F1 = SELF->number[UNDER_Z];
        OBJECT(AR6)->position.x = F0;
        OBJECT(AR6)->position.z = F1;
        F0 = SELF->number[DIRECTION] = 0.0f;
        F0 = OBJECT(AR6)->velocity.y = 0.2f;
        F0 = OBJECT(AR6)->angles.z = 4.71f;
        break;
    default: {
        glow_add(0x201000);
        glow_from(AR6);
        int hits = is_at_him(c, 8);
        if (LEAVE) return;
        if (!hits) {
            F0 = OBJECT(AR6)->position.y;
            hits = !(-0.4f > F0);
        }
        if (hits) {
            bursts(c, 0x8C070A80u, 0.07f);
            return;
        }
        spend(63);
    }
    }
    process_sleep(1, FROM_GROUND, next);
}

/* ---- a weapon that flies ------------------------------------------------------------------------------------------------------------ */

/* The weapon leaves his hand and turns: AR4. */
static void leaves_hand(kr_ctx *c) {
    spend(ROUTINE);
    lose_weapon(c);
    if (LEAVE) return;
    begins_to_turn();
    struct object *it = OBJECT(AR0);
    const struct object *he = VIEW(struct object, AR6);
    F0 = it->position.y = -1.2f;
    F0 = it->angles.z = 0.0f;
    F0 = it->angles.z = he->angles.y;
    AR4 = AR0;
    F2 = F6 * 0.75f;
    F3 = F7 * 0.75f;
    F0 = F2 + he->position.x;
    F1 = F3 + he->position.z;
    it->position.x = F0;
    it->position.z = F1;
}
PORT(8c144de0, 400000) { leaves_hand(c); }
static void weapon_begins(float speed) {           /* AR4, thrown by AR5 */
    ref weapon = AR4;
    missile_begins();
    AR6 = weapon;
    struct object *it = OBJECT(AR6);
    const struct object *he = VIEW(struct object, AR5);
    F2 = F6 * 0.6f;
    F3 = F7 * 0.6f;
    F0 = F2 + he->position.x;
    F1 = F3 + he->position.z;
    it->position.x = F0;
    it->position.z = F1;
    notes_direction();
    F6 = F6 * speed;
    F7 = F7 * speed;
    it->velocity.x = F6;
    it->velocity.z = F7;
}

/* Anybody can throw his (2000d), some of them well (20012). */
#define THROWS_IT 0x8C144B60u
static void throws_weapon(kr_ctx *c) {
    enum { KEEPS_IT = 1024 };                      /* a kode */
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        aims();
        doing(783);
        animation_waits(0x0014D003u);
        R5 = 10;
        process_call(c, play_from_first_until, THROWS_IT, 1);
        break;
    case 1:
        R5 = 20;
        process_call(c, play_until, THROWS_IT, 2);
        break;
    case 2:
        R0 = kodes;
        if (!(R0 & KEEPS_IT)) {
            leaves_hand(c);
            if (LEAVE) return;
            process_start(0x8C144EE0u, 77);
            EDIT(struct process, AR0)->ar5 = AR6;
        }
        process_call(c, play_from_next, THROWS_IT, 3);
        break;
    default:
        move_over(c);
    }
}
PORT(8c144b60, 500000) { throws_weapon(c); }
PORT(8c144ae0, 600000) { spend(ROUTINE); play_from_list(c, SOUNDS_2, R0 = 83); if (!LEAVE) throws_weapon(c); }
PORT(8c144b20, 600000) { spend(ROUTINE); play_from_list(c, SOUNDS_2, R0 = 77); if (!LEAVE) throws_weapon(c); }
PORT(8c144ee0, 400000) {
    enum { LIGHT_ONE = 220 };
    spend(ROUTINE);
    weapon_begins(0.2f);
    R0 = OBJECT(AR6)->kind;
    if (R0 == LIGHT_ONE) {
        spend(ROUTINE);
        flies(c, 0x8C32F578u);
    } else {
        flies(c, 0x8C32F568u);
    }
}
PORT(8c145040, 400000) { spend(ROUTINE); flies(c, 0x8C32F578u); }
PORT(8c145060, 200000) { spend(ROUTINE); turns_on(); flown_if_out(c); }
PORT(8c1450c0, 20000) { (void)c; missile_ends(); }
static void shatters(kr_ctx *c) { port_call(c, 0x8C074B80u); }
PORT(8c145100, 500000) {                           /* it breaks now and then, or falls down */
    spend(ROUTINE);
    if (step_now()) {
        turns_no_more();
        R0 = OBJECT(AR6)->kind;
        if (R0 == 210) motor_off();
        process_end();
        return;
    }
    AR4 = AR6;
    R0 = OBJECT(AR4)->kind;
    if (R0 != 220 && random_chance(R0 = 300)) process_call(c, shatters, 0x8C145100u, 1);
    else process_call(c, weapon_comes_down, 0x8C145100u, 2);
}

/* Tanya's and Kitana's fly low (20016) or high (20017), and come back to his hand. */
static void returning(kr_ctx *c) {
    spend(ROUTINE);
    doing(790);
    AR0 = SELF->stack;
    *EDIT(uint32_t, AR0) = R5;                     /* which of the two */
    SELF->stack = ++AR0;
    aims();
    do_script(c, 0x8C32F538u);
}
PORT(8c144300, 1000) { returning(c); }
PORT(8c1442c0, 1000) { spend(ROUTINE); R5 = 1; returning(c); }
PORT(8c1442e0, 1000) { spend(ROUTINE); R5 = 0; returning(c); }
PORT(8c1443a0, 500000) {
    spend(ROUTINE);
    if (step_now()) {
        move_over(c);
        return;
    }
    leaves_hand(c);
    if (LEAVE) return;
    AR0 = SELF->stack - 1;
    R5 = *VIEW(uint32_t, AR0);
    SELF->stack = AR0;
    process_start(0x8C1444E0u, 81);
    EDIT(struct process, AR0)->ar5 = AR6;
    process_call(c, play_from_next, 0x8C1443A0u, 1);
}
enum { UNTIL_NOISE = 14 };
PORT(8c1444e0, 400000) {
    enum { RISES = 0x000CBD57 };
    spend(ROUTINE);
    weapon_begins(0.24f);
    AR0 = R5 + RISES;
    F0 = OBJECT(AR6)->velocity.y = *VIEW(float, AR0);
    R0 = SELF->local[UNTIL_NOISE] = 1;
    flies(c, 0x8C32F54Cu);
}
static void whirrs(void) {                         /* (it should be heard every tenth frame, but never is) */
    spend(ROUTINE);
    R0 = 90;
    R1 = SELF->local[UNTIL_NOISE] - 1;
    if (!R1) R1 = 10;
    SELF->local[UNTIL_NOISE] = R1;
}
PORT(8c1446e0, 24) { (void)c; whirrs(); }
PORT(8c144660, 200000) { spend(ROUTINE); whirrs(); turns_on(); flown_if_out(c); }
#define COMES_BACK 0x8C144760u
static void comes_back(kr_ctx *c) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        speed_up(F0 = -0.2f);
        F0 = OBJECT(AR6)->velocity.y = -0.2f;
        R5 = 8;
        break;
    case 1:
        if (--R5) {
            spend(31);
            break;
        }
        AR5 = fighter_1;
        AR0 = SELF->opponent;
        if (AR0 == AR5) AR5 = fighter_2;
        process_sleep(1, COMES_BACK, 2);
        return;
    default: {
        whirrs();
        turns_on();
        F5 = 0.1f;
        towards_ar5();
        struct object *it = OBJECT(AR6);
        const struct vector *his = &VIEW(struct object, AR5)->position;
        F0 = 0.05f;
        F1 = it->position.y;
        if (F1 > -1.5f) F0 = 0.0f;
        it->velocity.y = F0;
        F0 = it->position.x;
        F1 = it->position.y;
        F2 = it->position.z;
        F3 = his->x - F0;
        F4 = his->y - F1;
        F5 = his->z - F2;
        F3 = F3 * F3;
        F4 = F3 + F4 * F4;
        F5 = F4 + F5 * F5;
        if (F5 > 0.5f) {
            spend(104);
            process_sleep(1, COMES_BACK, 2);
            return;
        }
        fighter_stop(AR6);
        AR1 = fighter_1_process;
        AR2 = fighter_1;
        if (AR5 != AR2) {
            AR1 = fighter_2_process;
            AR2 = fighter_2;
        }
        R0 = VIEW(struct process, AR1)->weapon;
        if (!R0) R0 = VIEW(struct object, AR2)->state & 0x85;
        int catches = !R0;
        if (catches) {
            test_in_air(AR0 = AR2);
            catches = !(FLAGS & CARRY);
        }
        if (catches) {
            ref he = AR0, process = AR1;
            AR0 = process;
            AR1 = NEXT_MOVE;
            spend(ROUTINE);
            process_restart();
            AR1 = process;
            AR0 = he;
            turns_no_more();
            ref own = AR7;
            AR0 = AR6;
            AR7 = AR1;
            AR6 = AR2;
            take_weapon(c);
            if (LEAVE) return;
            AR7 = own;
            process_end();
            return;
        }
        play_some(c, 0x8C32C0B4u);
        if (LEAVE) return;
        turns_no_more();
        AR4 = AR6;
        weapon_falls(c);
        return;
    }
    }
    turns_on();
    whirrs();
    process_sleep(1, COMES_BACK, 1);
}
PORT(8c144760, 600000) { port_keep_fr12(c, comes_back); }

/* ---- weapons that shoot ------------------------------------------------------------------------------------------------------------------------ */

/* Fujin's: straight on (2000f), three in a row (20019), or up (20011) and down (20010), and then it bounces */
static void twang(kr_ctx *c) { spend(ROUTINE); play_from_list(c, SOUNDS_2, R0 = 41); }
PORT(8c146b00, 100000) { twang(c); }
static int bolt_begins(kr_ctx *c) { spend(ROUTINE); missile_begins(); return missile_from(c, 0x8C32F7E8u); }
PORT(8c1478c0, 300000) { bolt_begins(c); }
PORT(8c147780, 700000) {
    spend(ROUTINE);
    bolt_begins(c);
    if (LEAVE) return;
    at_speed(0.2f);
    glow_add(0x23FB23);
    glow_from(AR6);
    flies(c, 0x8C32F7D8u);
}
static void bolt_ends(void) { missile_ends(); }
PORT(8c147880, 20000) { (void)c; bolt_ends(); }
static void bolt_hits(kr_ctx *c) {
    spend(ROUTINE);
    play_from_list(c, SOUNDS_2, R0 = 67);
    if (LEAVE) return;
    hits_with(c, 0x8C06E220u);
    if (!LEAVE) bolt_ends();
}
PORT(8c147820, 200000) { bolt_hits(c); }
static void after_shot(kr_ctx *c) { move_goes_over(c, 0x8C1476A0u); }
PORT(8c1476a0, 300000) { after_shot(c); }
static void shoots_on(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        R5 = 4;
        process_call(c, play_from_first_until, 0x8C1475A0u, 1);
        return;
    }
    process_start(0x8C147780u, 71);
    doing(0x1016);
    do_script(c, 0x8C32F7B8u);
}
PORT(8c1475a0, 100000) { shoots_on(c); }
PORT(8c147540, 200000) {
    spend(ROUTINE);
    aims();
    twang(c);
    if (LEAVE) return;
    animation_waits(0x0014D00Cu);
    shoots_on(c);
}
static void one_shot(kr_ctx *c) {                  /* for process_call */
    spend(ROUTINE);
    if (step_now()) {
        process_start(0x8C147780u, 71);
        do_script(c, 0x8C32F7B0u);
        return;
    }
    twang(c);
    if (LEAVE) return;
    animation_waits(0x0014D00Cu);
    R5 = 4;
    process_call(c, play_from_first_until, 0x8C147420u, 1);
}
PORT(8c147420, 200000) { one_shot(c); }
PORT(8c147240, 300000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step > 2) {
        shoots_on(c);
        return;
    }
    if (!step) aims();
    process_call(c, one_shot, 0x8C147240u, step + 1);
}
static void shoots_at_angle(kr_ctx *c, uint32_t routine, uint32_t what, ref first, ref second, uint32_t bolt) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        aims();
        doing(what);
        play_from_list(c, SOUNDS_2, R0 = 41);
        if (LEAVE) return;
        animation_waits(first);
        process_call(c, play_fast, routine, 1);
        break;
    case 1:
        animation_waits(second);
        R5 = 4;
        process_call(c, play_from_first_until, routine, 2);
        break;
    default:
        process_start(bolt, 71);
        after_shot(c);
    }
}
PORT(8c146b20, 300000) { shoots_at_angle(c, 0x8C146B20u, 770, 0x0014D015u, 0x0014D018u, 0x8C146EE0u); }
PORT(8c146d00, 300000) { shoots_at_angle(c, 0x8C146D00u, 769, 0x0014D00Fu, 0x0014D012u, 0x8C146F80u); }
static void at_an_angle(void) {
    spend(ROUTINE);
    struct object *it = OBJECT(AR6);
    it->angles.z = F0;
    F6 = F6 * 0.15f;
    F7 = F7 * 0.15f;
    it->velocity.x = F6;
    it->velocity.z = F7;
    glow_add(0x23FB23);
    glow_from(AR6);
}
PORT(8c147120, 100) { (void)c; at_an_angle(); }
static void bounces_off(kr_ctx *c) {               /* the ground, and as high up as the camera sees */
    spend(ROUTINE);
    struct object *it = OBJECT(AR6);
    F1 = -3.0f;
    F0 = it->position.y;
    if (!(F1 > F0)) {
        F1 = 0.0f;
        if (0.0f > F0) return;
    }
    glow_add(0x117D11);
    glow_from(AR6);
    it->position.y = F1;
    F0 = it->velocity.y = -it->velocity.y;
    F0 = it->angles.z = -it->angles.z;
    play_some(c, 0x8C32C0C0u);
}
PORT(8c1471a0, 200000) { bounces_off(c); }
static void bouncing(kr_ctx *c) {
    spend(ROUTINE);
    step_now();
    bounces_off(c);
    if (LEAVE) return;
    if (is_out()) {
        bolt_ends();
        return;
    }
    if (is_at_him(c, 16)) bolt_hits(c);
    else if (!LEAVE) process_sleep(1, 0x8C147020u, 1);
}
PORT(8c147020, 500000) { bouncing(c); }
static void bolt_at_angle(kr_ctx *c, float angle, float up) {
    spend(ROUTINE);
    bolt_begins(c);
    if (LEAVE) return;
    AR6 = AR0;
    notes_direction();
    F0 = angle;
    at_an_angle();
    F0 = OBJECT(AR6)->velocity.y = up;
    bouncing(c);
}
PORT(8c146ee0, 700000) { bolt_at_angle(c, -1.0f, 0.2f); }
PORT(8c146f80, 700000) { bolt_at_angle(c, 1.0f, -0.2f); }

/* Sektor's: one pulse (20024, 20025, 20026), or three (20027). They all fly straight on. */
static void pulse_sound(kr_ctx *c) { spend(ROUTINE); play_from_list(c, SOUNDS_2, R0 = 41); }
PORT(8c14ed00, 100000) { pulse_sound(c); }
static void pulse(kr_ctx *c, float speed) {
    spend(ROUTINE);
    spend(ROUTINE);
    missile_begins();
    missile_from(c, 0x8C32FF34u);
    if (LEAVE) return;
    at_speed(speed);
    glow_add(0x23FB23);
    glow_from(AR6);
    flies(c, 0x8C32FF24u);
}
PORT(8c14f4a0, 300000) { spend(ROUTINE); missile_begins(); missile_from(c, 0x8C32FF34u); }
PORT(8c14f220, 700000) { pulse(c, 0.2f); }
PORT(8c14f2c0, 700000) { pulse(c, 0.1f); }
PORT(8c14f360, 700000) { pulse(c, 0.3f); }
PORT(8c14f4e0, 200000) { glows_and_flies(c); }
PORT(8c14f400, 200000) {
    spend(ROUTINE);
    play_from_list(c, SOUNDS_2, R0 = 67);
    if (LEAVE) return;
    hits_with(c, 0x8C06E220u);
    if (!LEAVE) missile_ends();
}
PORT(8c14f460, 20000) { (void)c; missile_ends(); }
static void after_pulse(kr_ctx *c) { move_goes_over(c, 0x8C14F140u); }
PORT(8c14f140, 300000) { after_pulse(c); }
#define PULSES 0x8C14ED80u
static void pulses(kr_ctx *c, uint32_t missile) {
    spend(ROUTINE);
    if (!step_now()) {
        R5 = 4;
        process_call(c, play_from_first_until, PULSES, 1);
        return;
    }
    process_start(missile, 71);
    doing(0x1016);
    after_pulse(c);
}
PORT(8c14ed80, 100000) { pulses(c, 0x8C14F220u); }
PORT(8c14ee80, 100000) { pulses(c, 0x8C14F2C0u); }
PORT(8c14ef80, 100000) { pulses(c, 0x8C14F2C0u); }
static void one_pulse(kr_ctx *c) {
    spend(ROUTINE);
    aims();
    pulse_sound(c);
    if (LEAVE) return;
    animation_waits(0x0014D00Cu);
    pulses(c, 0x8C14F220u);
}
PORT(8c14ed20, 200000) { one_pulse(c); }
PORT(8c14f080, 200000) { one_pulse(c); }
PORT(8c14f0e0, 200000) { one_pulse(c); }
static void quick_pulse(kr_ctx *c) {               /* for process_call */
    spend(ROUTINE);
    if (step_now()) {
        process_start(0x8C14F220u, 71);
        do_script(c, 0x8C32FF1Cu);
        return;
    }
    pulse_sound(c);
    if (LEAVE) return;
    animation_waits(0x0014D00Cu);
    R5 = 4;
    process_call(c, play_from_first_until, 0x8C14EBE0u, 1);
}
PORT(8c14ebe0, 200000) { quick_pulse(c); }
PORT(8c14ea80, 300000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step > 1) {
        after_shot(c);
        return;
    }
    if (!step) aims();
    process_call(c, quick_pulse, 0x8C14EA80u, step + 1);
}

/* ---- Scorpion: a spear on a rope (20006) ------------------------------------------------------------------------------------------------------------- */

/* The rope is made of the spear's own parts. They are taken off it at first, and put back one after the other as it flies;
 * then more pieces come in between. When he pulls it in, they go away one by one. */
enum { TIP_OF_ROPE = 0, SPEED_X = 1, SPEED_Z = 2, ROPE_1 = 4, ROPE_2 = 5, ROPE_3 = 6 };       /* of the spare words */
#define ROPE_PIECE 0x0015C2FBu
#define SHORT_PIECE 0x0015C30Bu
PORT(8c147900, 1000) { throws_as(c, 768, 0x8C32F7F8u); }
#define PULLS 0x8C147960u
PORT(8c147960, 300) { spend(ROUTINE); do_script(c, 0x8C32F854u); }
PORT(8c147980, 200000) { spend(ROUTINE); happens_now(19); move_over(c); }

static void free_spear(void) { AR0 = AR6; object_free(AR0); }
static void pulled_in(kr_ctx *c) {                 /* the opponent stands in front of him now, and is dizzy */
    spend(ROUTINE);
    free_spear();
    AR4 = SELF->opponent;
    F3 = OBJECT(AR4)->velocity.x;
    F4 = OBJECT(AR4)->velocity.z;
    R0 = 72;
    opponent_begins(c);
    if (LEAVE) return;
    OBJECT(AR4)->velocity.x = F3;
    OBJECT(AR4)->velocity.z = F4;
    process_end();
}
PORT(8c148ba0, 200000) { pulled_in(c); }
static void rope_shorter(kr_ctx *c) {              /* the last piece goes */
    spend(ROUTINE);
    AR0 = SELF->spare[ROPE_1];
    for (;;) {
        R0 = PART(AR0)->children.last;
        if (!R0) break;
        AR0 = R0;
        spend(12);
    }
    part_free(AR0, AR6);
    if (AR0 == SELF->spare[ROPE_1]) pulled_in(c);
}
PORT(8c148b00, 200000) { rope_shorter(c); }
static void short_piece(void) {                    /* a piece at the end of the second part */
    spend(ROUTINE);
    AR1 = SHORT_PIECE;
    AR0 = part_from_mesh(AR1);
    AR1 = SELF->spare[ROPE_2];
    for (;;) {
        R0 = PART(AR1)->children.last;
        if (!R0) break;
        AR1 = R0;
        spend(12);
    }
    F1 = -0.3f;
    R0 = PART(AR1)->number;
    if (R0 == 4) F1 = -0.6f;
    PART(AR0)->position.z = F1;
    list_prepend(AR1, AR0);
}
PORT(8c148c80, 1000) { (void)c; short_piece(); }
static void piece_shortens(void) {
    spend(ROUTINE);
    R0 = PART(AR0)->children.last;
    if (!R0) return;
    AR0 = R0;
    F0 = -0.3f;
    F1 = PART(AR0)->position.z;
    PART(AR0)->position.z = F0;
    F0 = F0 - F1;
    if (F0 > 0.1f) short_piece();
}
PORT(8c148d60, 1000) { (void)c; piece_shortens(); }
static void piece_goes(void) {                     /* one from the third part. Zero is set when it has none left */
    spend(ROUTINE);
    R0 = SELF->spare[ROPE_3];
    if (R0) {
        AR0 = R0;
        AR1 = PART(AR0)->children.last;
    }
    if (!R0 || !AR1) {
        set_flag(ZERO, 1);
        return;
    }
    R0 = PART(AR1)->number;
    if (R0 != 3) AR1 = 0;
    SELF->spare[ROPE_3] = AR1;
    ref part = AR2 = AR0;
    AR1 = PART_SIBLINGS;
    AR0 = PART(part)->children.last;
    set_flag(ZERO, !AR0);
    if (AR0) list_remove(AR0, PART_SIBLINGS);
    AR3 = AR0;
    AR0 = part;
    part_free(AR0, AR6);
    AR0 = AR3;
    F0 = PART(AR0)->position.z = -0.58067799f;
    AR1 = SELF->spare[ROPE_2];
    if (AR3) list_prepend(AR1, AR0);
    short_piece();
    R0 = 1;
    set_flag(ZERO, 0);
}
PORT(8c148de0, 20000) { (void)c; piece_goes(); }

/* It was blocked, or did not hit him while he does something: it only jerks away from there, and back. */
#define JERKS 0x8C148520u
static void jerks(kr_ctx *c) {                     /* for process_call */
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        put_place_aside();
        F0 = OBJECT(AR6)->position.y = 50.0f;      /* out of sight */
        process_sleep(3, JERKS, 1);
        break;
    case 1:
        take_place_back();
        process_sleep(3, JERKS, 2);
        break;
    default:
        process_return(c);
    }
}
PORT(8c148520, 1000) { jerks(c); }
#define FLICKERS 0x8C148320u
static void flickers(kr_ctx *c) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step > 2) {
        free_spear();
        process_end();
        return;
    }
    if (!step) fighter_stop(AR6);
    process_call(c, jerks, FLICKERS, step + 1);
}
PORT(8c148320, 20000) { flickers(c); }
static void only_reacts(kr_ctx *c) { spend(ROUTINE); R0 = 124; opponent_reacts(c); if (!LEAVE) flickers(c); }
PORT(8c1482e0, 200000) { only_reacts(c); }

static int free_loose(uint32_t which) {            /* a part that was not put back yet: is there another? */
    ref part = AR0 = which == ROPE_3 + 1 ? SELF->otherwise : SELF->spare[which];
    R0 = PART(part)->siblings.list;
    if (R0) return 0;
    spend(ROUTINE);
    part_free(AR0, part_object(AR0));
    R0 = 0;
    if (which == ROPE_3 + 1) SELF->otherwise = 0;
    else SELF->spare[which] = 0;
    return 1;
}
#define SPEAR_HOLDS 0x8C148620u
static void spear_hits(kr_ctx *c) {
    spend(ROUTINE);
    uint32_t next;
    uint32_t step = step_now();
    switch (step) {
    case 0: {
        AR0 = SELF->stack - 1;
        R0 = *VIEW(uint32_t, AR0);
        SELF->stack = AR0;
        if (R7 == 1) {
            flickers(c);
            return;
        }
        AR0 = fighter_1_process;
        if (AR0 == SELF->opponent_process) AR0 = fighter_2_process;
        R0 = VIEW(struct process, AR0)->doing;
        if (R0 != 0x1007 && R0 != 768) {
            only_reacts(c);
            return;
        }
        AR0 = SELF->opponent_process;
        EDIT(struct process, AR0)->ar4 = AR6;
        object_stand_still(AR6);
        object_stop_turning(AR6);
        if (free_loose(TIP_OF_ROPE) && free_loose(ROPE_3 + 1) && free_loose(ROPE_3)) free_loose(ROPE_2);
    }
    /* fall through */
    case 1:
        piece_goes();
        if (!(FLAGS & ZERO)) {
            piece_goes();
            if (!(FLAGS & ZERO)) {
                next = 1;
                break;
            }
        }
        AR0 = SELF->otherwise;
        set_flag(ZERO, !AR0);
        if (AR0) {
            R0 = PART(AR0)->mesh = SHORT_PIECE;
            piece_shortens();
            next = 2;
            break;
        }
    /* fall through */
    case 2:
        AR0 = SELF->spare[ROPE_2];
        set_flag(ZERO, !AR0);
        if (AR0) {
            R0 = PART(AR0)->mesh = SHORT_PIECE;
            piece_shortens();
            next = 3;
            break;
        }
    /* fall through */
    case 3:
        AR0 = fighter_1_process;
        if (AR0 == SELF->opponent_process) AR0 = fighter_2_process;
        R0 = VIEW(struct process, AR0)->doing;
        if (R0 == 0x1003) {
            pulled_in(c);
            return;
        }
        AR1 = PULLS;
        spend(ROUTINE);
        process_restart();
        process_sleep(20, SPEAR_HOLDS, 4);
        return;
    case 4: {
        F1 = F0 = -0.2f;
        F0 = SELF->number[8 + SPEED_X] * F1;
        F1 = SELF->number[8 + SPEED_Z] * F1;
        OBJECT(AR6)->velocity.x = F0;
        OBJECT(AR6)->velocity.z = F1;
        AR0 = SELF->opponent;
        OBJECT(AR0)->velocity.x = F0;
        OBJECT(AR0)->velocity.z = F1;
        rope_shorter(c);
        next = 5;
        break;
    }
    case 5:
        rope_shorter(c);
        if (!LEAVE) process_sleep(2, SPEAR_HOLDS, 6);
        return;
    default:
        rope_shorter(c);
        next = 5;
    }
    if (!LEAVE) process_sleep(1, SPEAR_HOLDS, next);
}
PORT(8c148620, 500000) { spear_hits(c); }

/* It flies for R4 frames (for process_call). */
#define SPEAR_FLIES 0x8C1481E0u
static void spear_flies(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        uint32_t r4 = R4, r5 = R5;
        int hits = is_at_him(c, 6);
        if (LEAVE) return;
        R5 = r5;
        R4 = r4;
        if (hits) {
            spear_hits(c);
            return;
        }
        if (!--R4) {
            process_return(c);
            return;
        }
        spend(60);
    }
    process_sleep(1, SPEAR_FLIES, 1);
}
PORT(8c1481e0, 600000) { spear_flies(c); }

static ref part_off(uint32_t number) {
    AR0 = part_with(AR6, R0 = number);
    ref part = AR0;
    return part;
}
static void detach_own(void) { spend(ROUTINE); part_detach(AR0, part_object(AR0)); }
static int spear_begins(kr_ctx *c) {
    missile_begins();
    SELF->number[8 + SPEED_X] = F6;
    SELF->number[8 + SPEED_Z] = F7;
    AR1 = 0x0015C2EBu;
    ref thrower = AR6;
    object_from_model_numbered(c);
    if (LEAVE) return 0;
    AR6 = thrower;
    if (FLAGS & ZERO) {
        process_end();
        return 0;
    }
    struct object *it = OBJECT(AR0);
    const struct object *he = VIEW(struct object, AR6);
    R0 = it->light = effect_light;
    F0 = it->angles.y = he->angles.y;
    same_side();
    F0 = it->position.x = he->position.x + SELF->number[8 + SPEED_X] * 0.75f;
    F0 = it->position.z = he->position.z + SELF->number[8 + SPEED_Z] * 0.75f;
    F0 = it->position.y = -1.4f;
    F0 = it->spin.z = 0.6f;
    F0 = it->velocity.x = SELF->number[8 + SPEED_X] * 0.2f;
    F0 = it->velocity.z = SELF->number[8 + SPEED_Z] * 0.2f;
    object_show_world(c, AR0);
    if (LEAVE) return 0;
    AR6 = AR0;
    R0 = it->kind = MISSILE;
    SELF->spare[TIP_OF_ROPE] = part_off(5);
    detach_own();
    SELF->otherwise = part_off(4);
    detach_own();
    SELF->spare[ROPE_3] = part_off(3);
    detach_own();
    SELF->spare[ROPE_2] = part_off(2);
    detach_own();
    SELF->spare[ROPE_1] = part_off(1);
    notes_direction();
    AR0 = SELF->stack;
    *EDIT(uint32_t, AR0) = R0;
    SELF->stack = ++AR0;
    int hits = is_at_him(c, 6);
    if (LEAVE) return 0;
    if (hits) {
        spear_hits(c);
        return 0;
    }
    AR0 = SELF->stack - 1;
    R0 = *VIEW(uint32_t, AR0);
    SELF->stack = AR0;
    return 1;
}
#define SPEAR 0x8C1479C0u
PORT(8c1479c0, 900000) {
    spend(ROUTINE);
    uint32_t step = step_now(), frames = 2;
    switch (step) {
    case 0:
        if (!spear_begins(c)) return;
        frames = 1;
        break;
    case 1:
        AR0 = SELF->spare[ROPE_2];
        AR1 = SELF->spare[ROPE_1];
        part_attach();
        break;
    case 2:
        AR0 = SELF->spare[ROPE_3];
        AR1 = SELF->spare[ROPE_2];
        part_attach();
        break;
    case 3:
        AR0 = SELF->otherwise;
        AR1 = SELF->spare[ROPE_3];
        part_attach();
        break;
    case 4: case 5:
        if (step == 4) {
            R5 = 13;
        } else {
            if (!--R5) {
                R4 = 1;
                process_call(c, spear_flies, SPEAR, 6);
                return;
            }
            spend(213);
        }
        AR1 = ROPE_PIECE;
        AR0 = part_from_mesh(AR1);
        if (!AR0) {
            free_spear();
            process_end();
            return;
        }
        F0 = PART(AR0)->position.z = -0.3f;
        AR3 = AR0;
        AR1 = SELF->spare[ROPE_3];
        AR0 = PART(AR1)->children.last;
        AR2 = AR0;
        AR1 = PART_SIBLINGS;
        list_remove(AR0, PART_SIBLINGS);
        AR1 = SELF->spare[ROPE_3];
        AR0 = AR3;
        part_attach();
        AR0 = AR2;
        AR1 = AR3;
        list_prepend(AR1, AR0);
        R4 = R5 & 1 ? 1 : 2;
        process_call(c, spear_flies, SPEAR, 5);
        return;
    case 6:
        AR0 = SELF->spare[TIP_OF_ROPE];
        AR1 = SELF->otherwise;
        part_attach();
        process_sleep(30, SPEAR, 7);
        return;
    default:
        free_spear();
        process_end();
        return;
    }
    R4 = frames;
    process_call(c, spear_flies, SPEAR, step + 1);
}

/* ---- those who are new in Gold ----------------------------------------------------------------------------------------------------------------------------------- */

/* Baraka: a spark from his blades (2001b), slow or fast */
PORT(8c14a640, 100000) {
    spend(ROUTINE);
    aims();
    doing(791);
    blades_out(c);
    do_script(c, 0x8C32FD4Cu);
}
static void double_speed(void) { spend(ROUTINE); at_speed(0.4f); }
PORT(8c14aa20, 24) { (void)c; double_speed(); }
PORT(8c14a9c0, 24) { (void)c; fifth_speed(); }
static int spark(kr_ctx *c, void (*speed)(void)) {
    enum { SPARK = 0x000CEA94, IN_FRONT = 0x000CBF64 };
    spend(ROUTINE);
    ref thrower = AR6;
    object_from_script(c, SPARK);
    if (LEAVE) return 0;
    AR0 = AR6;
    AR6 = thrower;
    if (FLAGS & ZERO) {
        process_end();
        return 0;
    }
    AR3 = IN_FRONT;
    set_off();
    speed();
    F0 = OBJECT(AR0)->angles.y = 0.0f;
    AR0 = AR2;
    return 1;
}
PORT(8c14a780, 300000) { spark(c, fifth_speed); }
PORT(8c14a8a0, 300000) { spark(c, double_speed); }
PORT(8c14a6c0, 700000) { spend(ROUTINE); missile_begins(); if (spark(c, fifth_speed)) flies(c, 0x8C32FD80u); }
PORT(8c14a720, 700000) { spend(ROUTINE); missile_begins(); if (spark(c, double_speed)) flies(c, 0x8C32FD80u); }
PORT(8c14aa80, 200000) { only_flies(c); }
static void one_of_two_sounds(kr_ctx *c, uint32_t hit, uint32_t blocked) {
    R2 = R7 == 1 ? blocked : hit;
    play_numbered(c);
}
PORT(8c14aac0, 300000) {
    spend(ROUTINE);
    one_of_two_sounds(c, 0x1C52, 0x1C57);
    hits_with(c, 0x8C06E6E0u);
    if (!LEAVE) missile_ends();
}
PORT(8c14ab20, 20000) { (void)c; missile_ends(); }

/* What some hold in their hands while they do it: a copy of the missile. */
enum { IN_HAND = -30, ON_HEAD = -20, RIGHT_HAND = 10, LEFT_HAND = 9 };
static int has_none(int32_t number) {
    R0 = (uint32_t)number;
    return !object_find_part(AR6, R0);
}
static void into_hand(uint32_t hand, int shown) {  /* the model AR1 */
    ref ar0 = AR0, ar1 = AR1, ar2 = AR2, ar3 = AR3;
    AR0 = part_with(AR6, R0 = hand);
    AR2 = AR0;
    parts_from_model();
    if (!(FLAGS & ZERO)) {
        PART(AR0)->number = (uint32_t)IN_HAND;
        AR1 = AR2;
        if (shown) {
            spend(ROUTINE);
            list_prepend(AR1, AR0);
        }
    }
    AR3 = ar3;
    AR2 = ar2;
    AR1 = ar1;
    AR0 = ar0;
}
PORT(8c14ab60, 200000) {                           /* (these are made, but nothing shows them) */
    (void)c;
    spend(ROUTINE);
    if (!has_none(IN_HAND)) return;
    AR1 = 0x0015C2CBu;
    AR2 = 0x0015C540u;
    into_hand(RIGHT_HAND, 0);
    into_hand(LEFT_HAND, 0);
}
PORT(8c14bd40, 200000) {
    (void)c;
    spend(ROUTINE);
    if (!has_none(IN_HAND)) return;
    AR1 = 0x0015C163u;
    AR2 = 0x0015C4EFu;
    into_hand(RIGHT_HAND, 1);
    into_hand(LEFT_HAND, 1);
}
static void holds_copy(ref model, ref poses) {
    AR1 = model;
    AR2 = poses;
    spend(ROUTINE);
    if (has_none(IN_HAND)) into_hand(RIGHT_HAND, 1);
}
PORT(8c14bf40, 100000) { (void)c; spend(ROUTINE); if (has_none(IN_HAND)) into_hand(RIGHT_HAND, 1); }
void lets_copies_go(void) {
    spend(ROUTINE);
    for (int i = 0; i < 2; i++)
        if (!has_none(IN_HAND)) part_free(AR0, AR6);
}
PORT(8c14c080, 40000) { (void)c; lets_copies_go(); }
PORT(8c14b0e0, 24) { (void)c; spend(ROUTINE); }
PORT(8c14b100, 24) { (void)c; spend(ROUTINE); }

/* Mileena: a sai (2001c), from the air as well */
PORT(8c14ad40, 1000) {
    spend(ROUTINE);
    aims();
    doing(792);
    he_in_air();
    do_script(c, FLAGS & CARRY ? 0x8C32FD9Cu : 0x8C32FDD4u);
}
PORT(8c14af80, 24) { (void)c; fifth_speed(); }
enum { SHINES = 0x600 };
static void shines(void) {                         /* the whole of it, whose first part is AR1 */
    PART(AR1)->number = R0 = 1;
    PART(AR1)->flags = R0 = PART(AR1)->flags | SHINES;
}
static int sai(kr_ctx *c) {
    enum { IN_FRONT = 0x000CBF8D };
    spend(ROUTINE);
    ref thrower = AR6;
    R2 = 0x1DFB;
    play_numbered(c);
    AR1 = 0x0015C2D3u;
    object_from_model(c);
    if (LEAVE) return 0;
    AR6 = thrower;
    if (FLAGS & ZERO) {
        process_end();
        return 0;
    }
    AR3 = IN_FRONT;
    set_off();
    fifth_speed();
    F0 = OBJECT(AR0)->angles.y = 0.0f;
    AR1 = OBJECT(AR0)->parts;
    shines();
    AR0 = AR2;
    return 1;
}
PORT(8c14ae40, 300000) { sai(c); }
PORT(8c14ade0, 700000) { spend(ROUTINE); missile_begins(); if (sai(c)) flies(c, 0x8C32FE24u); }
PORT(8c14afe0, 200000) { spend(ROUTINE); R0 = frames_passed; flown_if_out(c); }
PORT(8c14b040, 300000) {
    spend(ROUTINE);
    one_of_two_sounds(c, 0x1E00, 0x1E05);
    purple_blast();
    missile_ends();
}
PORT(8c14b0a0, 20000) { (void)c; missile_ends(); }

/* A missile from a whole model that spins: Kung Lao's hat and Kitana's fans. */
static int spinning(kr_ctx *c, uint32_t sound, ref model, float spin, uint32_t frames) {
    spend(ROUTINE);
    R2 = sound;
    play_numbered(c);
    missile_begins();
    AR1 = model;
    object_from_model(c);
    if (LEAVE) return 0;
    object_show_world(c, AR0);
    if (LEAVE) return 0;
    at_his_place();
    looks_as_he_does();
    F0 = OBJECT(AR0)->spin.z = spin;
    ref thrower = AR6;
    at_speed(0.15f);
    ref it = AR6;
    AR6 = thrower;
    if (model == 0x0015C2B3u) {
        F0 = OBJECT(AR0)->velocity.y = -0.025f;
        F0 = OBJECT(AR0)->fall = 0.002f;
    }
    same_side();
    AR6 = it;
    lives_for(frames);
    R0 = SELF->local[EVERY_THIRD] = 1;
    return 1;
}
static void sticks(kr_ctx *c, uint32_t routine, uint32_t hit, uint32_t blocked, unsigned turn) {   /* in the opponent */
    spend(ROUTINE);
    struct object *it = OBJECT(AR6);
    switch (step_now()) {
    case 0: {
        if (turn == 52) F0 = it->fall = it->velocity.y = 0.0f;
        if (R7 == 1) {
            R2 = blocked;
            play_numbered(c);
            leap(-0.25f, -0.25f, 0.0f);
            process_sleep(20, routine, 2);
            return;
        }
        R2 = hit;
        play_numbered(c);
        ref own = AR6;
        AR6 = SELF->opponent;
        R0 = 5;
        bleed(c);
        if (LEAVE) return;
        AR6 = own;
        AR5 = SELF->opponent;
        AR4 = 20;
        it->velocity.x = 0.0f;
        it->velocity.z = 0.0f;
        break;
    }
    case 1:
        AR4--;
        if ((int32_t)AR4 < 0) {
            leap(-0.25f, -0.25f, 0.0f);
            process_sleep(20, routine, 2);
            return;
        }
        spend(turn);
        break;
    default:
        missile_ends();
        return;
    }
    F0 = it->position.x = OBJECT(AR5)->position.x;
    F0 = it->position.z = OBJECT(AR5)->position.z;
    process_sleep(3, routine, 1);
}

/* Kung Lao: his hat (2001d). Without it he has a bare head. */
PORT(8c14b360, 1000) {
    spend(ROUTINE);
    happens_now(18);
    aims();
    doing(794);
    do_script(c, 0x8C32FE40u);
}
static void bare_head(kr_ctx *c) {
    enum { HEAD = 2 };
    spend(ROUTINE);
    port_call(c, 0x8C132780u);
    if (LEAVE || !(FLAGS & ZERO)) return;
    test_character(SHINNOK);
    if (FLAGS & ZERO) return;
    test_character(QUAN_CHI);
    if (FLAGS & ZERO) return;
    if (!has_none(ON_HEAD)) return;
    AR0 = part_with(AR6, R0 = HEAD);
    AR2 = AR0;
    own_costume();
    if (R0 < 4) AR1 = R0 & 1 ? 0x00159FDEu : 0x00159EC6u;
    parts_from_model();
    if (FLAGS & ZERO) return;
    PART(AR0)->number = R0 = (uint32_t)ON_HEAD;
    F0 = PART(AR0)->angles.y = 5.9f;
    R0 = PART(AR2)->flags |= 4;
    AR1 = AR2;
    spend(ROUTINE);
    list_prepend(AR1, AR0);
}
PORT(8c14b120, 100000) { bare_head(c); }
void hat_again(void) {
    spend(ROUTINE);
    test_character(SHINNOK);
    if (FLAGS & ZERO) return;
    test_character(QUAN_CHI);
    if (FLAGS & ZERO) return;
    AR0 = part_with(AR6, R0 = 2);
    if (!AR0) return;
    PART(AR0)->flags &= ~4u;
    if (!has_none(ON_HEAD)) part_free(AR0, AR6);
}
PORT(8c14b2a0, 20000) { (void)c; hat_again(); }
enum { HAT = 0x0015C2A3, HAT_POSES = 0x0015C534 };
static void hat_flies(void) {
    process_start(0x8C14B8A0u, 163);
    EDIT(struct process, AR0)->ar5 = AR6;
}
PORT(8c14b3e0, 300000) {
    spend(ROUTINE);
    uint32_t next = 1;
    switch (step_now()) {
    case 0:
        animation_waits(0x00156363u);
        R5 = 0;
        break;
    case 1:
        if (!((int32_t)R5 > 11)) {
            spend(46);
            break;
        }
        holds_copy(HAT, HAT_POSES);
        bare_head(c);
        next = 2;
        break;
    case 2:
        if (!((int32_t)R5 > 39)) {
            spend(47);
            next = 2;
            break;
        }
        lets_copies_go();
        hat_flies();
        process_call(c, play_from_here_fast, 0x8C14B3E0u, 3);
        return;
    default:
        hat_again();
        move_over(c);
        return;
    }
    R5 += 4;
    OBJECT(AR6)->frame = (int32_t)R5;
    pose(c);
    if (!LEAVE) process_sleep(1, 0x8C14B3E0u, next);
}
PORT(8c14b640, 300000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        animation_waits(0x00156363u);
        R5 = 10;
        process_call(c, play_until_fast, 0x8C14B640u, 1);
        break;
    case 1:
        holds_copy(HAT, HAT_POSES);
        bare_head(c);
        R5 = 40;
        process_call(c, play_until_fast, 0x8C14B640u, 2);
        break;
    case 2:
        lets_copies_go();
        hat_flies();
        process_call(c, play_from_next, 0x8C14B640u, 3);
        break;
    default:
        hat_again();
        move_over(c);
    }
}
PORT(8c14b8a0, 700000) { if (spinning(c, 0x1D92, 0x0015C2B3u, -0.4f, 48)) flies_low(c, 0x8C32FE58u); }
PORT(8c14ba60, 300000) {
    spend(ROUTINE);
    port_call(c, 0x8C076820u);
    if (LEAVE) return;
    falls_faster();
    flown_if_out(c);
}
PORT(8c14bb00, 400000) { sticks(c, 0x8C14BB00u, 0x1D97, 0x1D9C, 52); }
PORT(8c14bd00, 20000) { (void)c; missile_ends(); }

/* Kitana: a fan (2001e), from the air as well */
PORT(8c14c100, 300000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        happens_now(18);
        aims();
        doing(793);
        R2 = 0x1D3D;
        play_numbered(c);
        he_in_air();
        animation_waits(FLAGS & CARRY ? 0x0015635Du : 0x00156360u);
        R5 = 10;
        process_call(c, play_until_fast, 0x8C14C100u, 1);
        break;
    case 1:
        holds_copy(0x0015C163u, 0x0015C4EFu);
        R5 = 20;
        process_call(c, play_until_fast, 0x8C14C100u, 2);
        break;
    case 2:
        lets_copies_go();
        process_start(0x8C14C420u, 162);
        EDIT(struct process, AR0)->ar5 = AR6;
        process_call(c, play_from_here_fast, 0x8C14C100u, 3);
        break;
    default:
        he_in_air();
        if (FLAGS & CARRY) lands_after(c);
        else move_over(c);
    }
}
PORT(8c14c420, 700000) { if (spinning(c, 0x1D06, 0x0015C16Bu, 0.3f, 16)) flies(c, 0x8C32FE78u); }
PORT(8c14c5c0, 300000) {
    spend(ROUTINE);
    R0 = --SELF->local[LEFT];
    if ((int32_t)R0 <= 0) {
        R2 = 0x1D06;
        play_numbered(c);
        SELF->local[LEFT] = 16;
    }
    flown_if_out(c);
}
PORT(8c14c660, 400000) { sticks(c, 0x8C14C660u, 0x1D0B, 0x1D10, 47); }
PORT(8c14c840, 20000) { (void)c; missile_ends(); }

/* What comes out of the cyborgs' chests: the door opens, something flies out, and it closes. */
static void door_opens(void) { spend(ROUTINE); animation_waits(0x00156387u); }
PORT(8c14c880, 200) { (void)c; door_opens(); }
static void door_closes(kr_ctx *c) { spend(ROUTINE); do_script(c, 0x8C32FE88u); }
PORT(8c14c8c0, 300) { door_closes(c); }
static void from_chest(kr_ctx *c, uint32_t what, uint32_t frames, uint32_t routine) {
    doing(what);
    aims();
    door_opens();
    R5 = frames;
    process_call(c, play_until_fast, routine, 1);
}
static void one_out(kr_ctx *c, uint32_t what, uint32_t frames, uint32_t missile, uint32_t id, uint32_t routine) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        from_chest(c, what, frames, routine);
        break;
    case 1:
        if (id == 164) AR5 = AR7;
        process_start(missile, id);
        process_sleep(10, routine, 2);
        break;
    default:
        door_closes(c);
    }
}

/* Sektor: a rocket (2001f), one that turns after him (20020), or two (20028) */
#define ROCKET 0x8C14CCC0u
PORT(8c14c8e0, 300000) { one_out(c, 798, 19, ROCKET, 165, 0x8C14C8E0u); }
PORT(8c14cb80, 300000) { one_out(c, 798, 19, 0x8C14CE60u, 165, 0x8C14CB80u); }
PORT(8c14ca20, 300000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        from_chest(c, 798, 19, 0x8C14CA20u);
        break;
    case 1:
        process_start(ROCKET, 165);
        process_sleep(10, 0x8C14CA20u, 2);
        break;
    case 2:
        process_start(ROCKET, 165);
        process_sleep(20, 0x8C14CA20u, 3);
        break;
    default:
        door_closes(c);
    }
}
static int rocket(kr_ctx *c) {
    missile_begins();
    AR1 = 0x0015C28Bu;
    object_from_model(c);
    if (LEAVE) return 0;
    object_show_world(c, AR0);
    if (LEAVE) return 0;
    struct object *it = OBJECT(AR0);
    const struct object *he = VIEW(struct object, AR6);
    R0 = it->kind = MISSILE;
    F0 = he->position.x;
    F1 = he->position.y + -0.25f;
    F2 = he->position.z;
    it->position = (struct vector){F0, F1, F2};
    looks_as_he_does();
    ref thrower = AR6;
    at_speed(0.15f);
    ref own = AR6;
    AR6 = thrower;
    same_side();
    AR6 = own;
    return 1;
}
PORT(8c14ccc0, 700000) {
    spend(ROUTINE);
    if (!rocket(c)) return;
    lives_for(48);
    R0 = SELF->local[EVERY_THIRD] = 1;
    R2 = 0x1E78;
    play_numbered(c);
    flies(c, 0x8C32FE98u);
}
enum { MARK = 15, CLIMB_X = 12, CLIMB_Y = 13, CLIMB_Z = 14 };              /* of the homing one's numbers */
PORT(8c14ce60, 900000) {                           /* a mark on the opponent shows whom it is after */
    spend(ROUTINE);
    if (!rocket(c)) return;
    R0 = SELF->local[EVERY_THIRD] = 1;
    AR1 = 0x0015C283u;
    object_from_model(c);
    if (LEAVE) return;
    object_show_world(c, AR0);
    if (LEAVE) return;
    SELF->local[MARK] = AR0;
    AR1 = SELF->local[MARK];
    OBJECT(AR1)->position.y = OBJECT(AR6)->position.y;
    opponent_place();
    OBJECT(AR1)->position.x = F0;
    OBJECT(AR1)->position.z = F1;
    AR1 = OBJECT(AR0)->parts;                      /* (the opponent's by now) */
    shines();
    R2 = 0x1E78;
    play_numbered(c);
    R2 = 0x1E96;
    play_numbered(c);
    SELF->local[LEFT] = 0;
    opponent_calls(c, 0x8C138B40u);
    if (!LEAVE) flies_low(c, 0x8C32FEA8u);
}
PORT(8c14d0c0, 300000) {
    spend(ROUTINE);
    if (is_out()) {
        flown(c);
        return;
    }
    TESTED = SELF->local[EVERY_THIRD] - 1;
    if (third_frame()) port_call(c, 0x8C06E8E0u);
    if (!LEAVE) R0 = --SELF->local[LEFT];
}
static void straight_at_him(void) {                /* F0, F1 and F2: the direction, of length 1 */
    spend(ROUTINE);
    AR0 = SELF->opponent;
    const struct vector *his = &VIEW(struct object, AR0)->position, *my = &VIEW(struct object, AR6)->position;
    F0 = his->x - my->x;
    F1 = his->y - my->y;
    F2 = his->z - my->z;
    AR0 = scratch_a;
    *VECTOR(AR0) = (struct vector){F0, F1, F2};
    vector_normalize();
    F0 = VECTOR(AR0)->x;
    F1 = VECTOR(AR0)->y;
    F2 = VECTOR(AR0)->z;
}
PORT(8c14d1a0, 200) { (void)c; straight_at_him(); }
static void turns_after_him(kr_ctx *c) {
    spend(ROUTINE);
    struct process *self = SELF;
    struct object *it = OBJECT(AR6);
    R6 = ++self->local[LEFT];
    opponent_calls(c, (int32_t)R6 > 15 ? 0x8C138D60u : 0x8C138B40u);
    R6 = self->local[LEFT];
    if ((int32_t)R6 > 65) {
        F0 = 0.0f;
        it->velocity = (struct vector){0, 0, 0};
        straight_at_him();
        F0 = F0 + (self->number[CLIMB_X] - self->number[CLIMB_X] * 0.0625f);
        F1 = F1 + (self->number[CLIMB_Y] - self->number[CLIMB_Y] * 0.0625f);
        F2 = F2 + (self->number[CLIMB_Z] - self->number[CLIMB_Z] * 0.0625f);
        AR0 = scratch_a;
        *VECTOR(AR0) = (struct vector){F0, F1, F2};
        vector_normalize();
        F0 = VECTOR(AR0)->x * 0.075f;
        F1 = VECTOR(AR0)->y * 0.075f;
        F2 = VECTOR(AR0)->z * 0.075f;
        self->number[CLIMB_X] = F0;
        self->number[CLIMB_Y] = F1;
        self->number[CLIMB_Z] = F2;
        it->position.x = F0 + it->position.x;
        it->position.y = F1 + it->position.y;
        it->position.z = F2 + it->position.z;
        F0 = 0.0f;
        it->angles = (struct vector){0, 0, 0};
        F2 = self->number[CLIMB_X];
        F3 = self->number[CLIMB_Z];
        F2 = direction_of(F2, F3);
        cosine_of(F2);
        F0 = self->number[CLIMB_X] * F0;
        F3 = F0;
        sine_of(F2);
        F0 = self->number[CLIMB_Z] * F0;
        F3 = F3 + F0;
        F2 = F3;
        F3 = self->number[CLIMB_Y];
        F0 = direction_of(F2, F3) + HALF_TURN;
        it->angles.z = F0;
    } else {
        if (R6 == 1) {
            F0 = self->number[CLIMB_X] = 0.0f;
            it->velocity.x = it->velocity.x * 0.7f;
            it->velocity.y = it->velocity.y * 0.7f;
            it->velocity.z = it->velocity.z * 0.7f;
        }
        F0 = self->number[CLIMB_X] - 0.0025f;
        self->number[CLIMB_X] = F0;
        it->position.y = F0 + it->position.y;
        if (R6 == 65) {
            straight_at_him();
            F0 = F0 * 0.075f;
            F1 = F1 * 0.075f;
            F2 = F2 * 0.075f;
            self->number[CLIMB_X] = F0;
            F1 = self->number[CLIMB_Y] = 0.0f;
            self->number[CLIMB_Z] = F2;
        }
        it->angles.z = it->angles.z + 0.02f;
    }
    is_out();
    if ((int32_t)R6 > 249) flown(c);
}
PORT(8c14d280, 300000) { turns_after_him(c); }
PORT(8c14d600, 500000) {
    spend(ROUTINE);
    TESTED = SELF->local[EVERY_THIRD] - 1;
    if (third_frame()) port_call(c, 0x8C06E8E0u);
    if (LEAVE) return;
    AR1 = SELF->local[MARK];
    AR0 = SELF->opponent;
    F0 = OBJECT(AR0)->position.x;
    F1 = OBJECT(AR0)->position.z;
    F2 = OBJECT(AR0)->position.y;
    OBJECT(AR1)->position.x = F0;
    OBJECT(AR1)->position.z = F1;
    OBJECT(AR1)->position.y = F2;
    notes_direction();
    turns_after_him(c);
}
static int rocket_bursts(kr_ctx *c) {
    one_of_two_sounds(c, 0x1E82, 0x1E87);
    hits_with(c, 0x8C06E220u);
    if (LEAVE) return 0;
    hits_with(c, 0x8C06C7A0u);
    return !LEAVE;
}
PORT(8c14d700, 300000) { spend(ROUTINE); if (rocket_bursts(c)) missile_ends(); }
static void both_end(void) {
    spend(ROUTINE);
    object_free_quietly(AR6);
    AR6 = SELF->local[MARK];
    object_free_quietly(AR6);
    process_end();
}
PORT(8c14d780, 300000) { spend(ROUTINE); if (rocket_bursts(c)) both_end(); }
PORT(8c14d800, 20000) { (void)c; missile_ends(); }
PORT(8c14d840, 40000) { (void)c; both_end(); }

/* Cyrax: a net (20021) */
enum { NET = 167, NETTED = 0x1018 };               /* its process, and what he is doing who is in it */
PORT(8c14d8c0, 300000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        SELF->local[LEFT] = 26;
        from_chest(c, 797, 19, 0x8C14D8C0u);
        return;
    case 1:
        doing(0x1007);
        process_look_for(NET);
        if (!(FLAGS & CARRY)) process_start(0x8C14DA80u, NET);
        break;
    default:
        R0 = --SELF->local[LEFT];
        if ((int32_t)R0 <= 0) {
            door_closes(c);
            return;
        }
        spend(40);
    }
    pose(c);
    if (!LEAVE) process_sleep(1, 0x8C14D8C0u, 2);
}
PORT(8c14da80, 700000) {
    spend(ROUTINE);
    missile_begins();
    missile_from(c, 0x8C32FEC8u);
    if (LEAVE) return;
    ref it = AR0;
    F6 = F6 * 0.125f;
    F7 = F7 * 0.125f;
    OBJECT(AR0)->velocity.x = F6;
    OBJECT(AR0)->velocity.z = F7;
    AR1 = OBJECT(AR0)->parts;
    shines();
    AR6 = it;
    R2 = 0x1C98;
    play_numbered(c);
    flies(c, 0x8C32FEB8u);
}
PORT(8c14db60, 200000) { only_flies(c); }
static void net_over_him(void) {
    OBJECT(AR4)->position.x = OBJECT(AR6)->position.x;
    OBJECT(AR4)->position.z = OBJECT(AR6)->position.z;
}
PORT(8c14dba0, 400000) {                           /* the net round him, as long as he hangs in it */
    spend(ROUTINE);
    if (!step_now()) {
        missile_from(c, 0x8C32FED8u);
        if (LEAVE) return;
        OBJECT(AR0)->position = OBJECT(AR6)->position;
        AR1 = OBJECT(AR0)->parts;
        shines();
        AR4 = AR0;
    } else {
        net_over_him();
        if (VIEW(struct process, AR5)->doing != NETTED) {
            AR6 = AR4;
            object_free_quietly(AR6);
            process_end();
            return;
        }
        spend(41);
    }
    process_sleep(1, 0x8C14DBA0u, 1);
}
#define HANGS_ON GLOBAL(int32_t, 0x8C32FEE8u)       /* for so many frames */
#define SLIDES   GLOBAL(float, 0x8C32FEECu)         /* and so fast at first */
static void swings_net(kr_ctx *c, int32_t *at) {   /* he struggles: the pictures 9 to 18, up and down */
    (void)c;
    if (*at > 18) AR4 = (uint32_t)-1;
    if (*at <= 9) AR4 = 1;
}
PORT(8c14dd00, 600000) {                           /* what happens to him: a reaction (reactions.c) */
    spend(ROUTINE);
    uint32_t next = 1;
    uint32_t step = step_now();
    if (step > 2) {
        SELF->doing = R0 = 0;
        he_in_air();
        if (FLAGS & CARRY) {
            spend(ROUTINE);
            do_script(c, 0x8C32B318u);
            return;
        }
        face_opponent();
        next_move(c);
        return;
    }
    if (step == 0) {
        HANGS_ON = 32;
        drop_weapon(c);
        if (LEAVE) return;
        R0 = 5;
        play_voice(c);
        if (LEAVE) return;
        doing(NETTED);
        state_set(0x80);
        AR5 = AR7;
        process_start(0x8C14DBA0u, NET);
        animation_waits(0x0014CFB5u);
        AR5 = SELF->opponent;
        F0 = OBJECT(AR5)->position.x;
        F1 = OBJECT(AR5)->position.z;
        F2 = OBJECT(AR6)->position.x - F0;
        F3 = OBJECT(AR6)->position.z - F1;
        F0 = direction_of(F2, F3);
        F7 = F0;
        F6 = 0.5f;
        HANGS_ON = 8;
        go_towards(F0 = -0.1f);
        SLIDES = F0;
        HANGS_ON = 32;
        AR4 = 1;
    }
    if (step == 0 || (step == 1 && !(1.0f > apart))) {
        if (step) spend(147);
        SLIDES = SLIDES + 0.01f;
        go_towards(F0 = SLIDES);
        pose(c);
        if (LEAVE) return;
        int32_t at = OBJECT(AR6)->frame + (int32_t)AR4;
        R0 = (uint32_t)at;
        swings_net(c, &at);
        state_set(8);
        OBJECT(AR6)->frame = at;
        process_sleep(1, 0x8C14DD00u, next);
        return;
    }
    if (step == 1) {
        fighter_stop(AR6);
    } else {
        state_set(8);
        if (--HANGS_ON <= 0) {
            state_clear(0x80);
            process_sleep(1, 0x8C14DD00u, 3);
            return;
        }
        spend(61);
    }
    pose(c);
    if (LEAVE) return;
    int32_t at = OBJECT(AR6)->frame + (int32_t)AR4;
    R0 = (uint32_t)at;
    swings_net(c, &at);
    OBJECT(AR6)->frame = at;
    process_sleep(1, 0x8C14DD00u, 2);
}
PORT(8c14e0e0, 200000) {
    spend(ROUTINE);
    R0 = 1;
    if (R7 == 1) {
        R2 = 0x1CCA;
        play_numbered(c);
    }
    object_free_quietly(AR6);
    process_end();
}
PORT(8c14e140, 20000) { (void)c; missile_ends(); }

/* His bombs roll near (20022) or far (20023), and go off after a while. There are never more than two. */
#define BOMBS GLOBAL(int32_t, 0x8C32FF18u)
PORT(8c14e8e0, 300000) { one_out(c, 795, 12, 0x8C14E180u, 164, 0x8C14E8E0u); }
PORT(8c14e720, 300000) { one_out(c, 796, 12, 0x8C14E180u, 164, 0x8C14E720u); }
PORT(8c14ea40, 48) { (void)c; spend(ROUTINE); aims(); }
PORT(8c14ea60, 24) { (void)c; spend(ROUTINE); }
static void inverse_distance(void) {               /* nobody asks for it */
    spend(ROUTINE);
    AR1 = SELF->opponent;
    F6 = OBJECT(AR1)->position.x;
    F7 = OBJECT(AR6)->position.x - F6;
    F6 = 32.0f / F7;
}
PORT(8c14e6a0, 24) { (void)c; inverse_distance(); }
PORT(8c14e880, 100) { (void)c; spend(2 * ROUTINE); inverse_distance(); F6 = F6 * 0.5f; }
PORT(8c14e8c0, 100) { (void)c; spend(2 * ROUTINE); inverse_distance(); }
#define BOMB 0x8C14E180u
enum { WHOSE = 11, BOUNCES = 12, NOISES = 13, WHICH = 14 };
static void bomb(kr_ctx *c) {
    enum { FAR = 796, NEAR_BOUNCES = 0x000CBFC1, FAR_BOUNCES = 0x000CBFBC, TICKS = 24 };
    spend(ROUTINE);
    struct process *self = SELF;
    switch (step_now()) {
    case 0: {
        process_look_for(NET);
        if (FLAGS & CARRY || BOMBS > 1) {
            process_end();
            return;
        }
        missile_begins();
        R5 = VIEW(struct process, AR5)->doing;
        self->local[BOUNCES] = R5 == FAR ? FAR_BOUNCES : NEAR_BOUNCES;
        self->local[WHOSE] = AR6;
        self->local[WHICH] = R5;
        AR1 = 0x0015C293u;
        object_from_model(c);
        if (LEAVE) return;
        BOMBS++;
        object_show_world(c, AR0);
        if (LEAVE) return;
        at_his_place();
        AR6 = AR0;
        process_sleep(10, BOMB, 1);
        return;
    }
    case 1:
        F0 = 0.0f;
        OBJECT(AR6)->angles = (struct vector){0, 0, 0};
        AR4 = self->local[BOUNCES];
        F6 = *VIEW(float, AR4++);
        self->local[NOISES] = 0;
        break;
    case 2: {
        struct object *it = OBJECT(AR6);
        F0 = it->velocity.y += 0.01f;
        if (0.0f > F0) {
            spend(35);
            process_sleep(1, BOMB, 2);
            return;
        }
        F0 = it->position.y;
        if (-0.1f > F0) {
            spend(41);
            process_sleep(1, BOMB, 2);
            return;
        }
        it->position.y = -0.1f;
        F0 = it->spin.z = 0.0f;
        fighter_stop(AR6);
        R2 = self->local[NOISES];
        R0 = R2 ? 113 : 114;
        self->local[NOISES] = ++R2;
        play_from_list(c, SOUNDS_2, R0);
        if (LEAVE) return;
        spend(200);
        break;
    }
    default:
        if (time_is_up()) {
            notes_direction();
            is_at_him(c, TICKS);
            if (LEAVE) return;
            R2 = 0x1CBB;
            play_numbered(c);
            hits_with(c, 0x8C06E220u);
            if (LEAVE) return;
            hits_with(c, 0x8C06C7A0u);
            if (LEAVE) return;
            BOMBS--;
            object_free_quietly(AR6);
            process_end();
            return;
        }
        spend(79);
        process_sleep(1, BOMB, 3);
        return;
    }
    F3 = *VIEW(float, AR4++);
    if (F3 == -1.0f) {
        F0 = OBJECT(AR6)->spin.y = -0.2f;
        self->local[LEFT] = 64;
        process_sleep(1, BOMB, 3);
        return;
    }
    OBJECT(AR6)->spin.z = 0.0f;
    OBJECT(AR6)->velocity.y = F3;
    F0 = 0.1f;
    R5 = self->local[WHICH];
    if (R5 == FAR) F0 = 0.04f;
    ref own = AR6, list = AR4;
    AR6 = self->local[WHOSE];
    missile_begins();
    AR4 = list;
    AR6 = own;
    F6 = F6 * F0;
    F7 = F0 * F7;
    OBJECT(AR6)->velocity.x = F6;
    OBJECT(AR6)->velocity.z = F7;
    process_sleep(1, BOMB, 2);
}
PORT(8c14e180, 700000) { bomb(c); }

/* Noob Saibot: a cloud (20029) that stays with the other fighter for a while */
PORT(8c14f7a0, 1000) { throws(c, 803, 0x8C32FF50u); }
PORT(8c14f800, 200000) { only_flies(c); }
PORT(8c14f840, 700000) { thrown(c, 0x8C32FFA8u, 0.2f, 0, 0x8C32FF98u); }
PORT(8c14f900, 500000) {
    spend(ROUTINE);
    if (!step_now()) {
        object_free_quietly(AR6);
        missile_begins();                          /* (AR6 is no fighter: this takes it for the second one's) */
        missile_from(c, 0x8C32FFB8u);
        if (LEAVE) return;
        AR6 = AR0;
        AR0 = SELF->opponent;
        F0 = OBJECT(AR0)->position.x;
        F1 = OBJECT(AR0)->position.z;
        F2 = OBJECT(AR0)->position.y;
        OBJECT(AR6)->position.x = F0;
        OBJECT(AR6)->position.z = F1;
        OBJECT(AR6)->position.y = F2;
        OBJECT(AR6)->spin.y = 0.5f;
        AR4 = 128;
    } else {
        opponent_place();
        OBJECT(AR6)->position.x = F0;
        OBJECT(AR6)->position.z = F1;
        AR5 = AR6;
        AR6 = AR0;
        state_set(8);
        AR6 = AR5;
        AR4--;
        if ((int32_t)AR4 <= 0) {
            object_free_quietly(AR6);
            process_end();
            return;
        }
        spend(48);
    }
    process_sleep(1, 0x8C14F900u, 1);
}
PORT(8c14faa0, 20000) { (void)c; missile_ends(); }
