/* What a fighter does between his moves: he stands, ducks, blocks, walks and runs, as the stick and the buttons say. And
 * whether he may begin one of the moves that are made with a row of buttons.
 *
 * Each stance is a routine that runs once a frame and looks for a reason to go on in another.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

/* ---- may he? ------------------------------------------------------------------------------------------------- */

/* Before one of these moves begins, the game asks a routine, which answers with carry. */
static void allow(int so) { set_flag(CARRY, so); }

static uint32_t others_doing(void) {
    spend(ROUTINE);
    AR0 = AR6 == fighter_1 ? fighter_2_process : fighter_1_process;
    return R0 = VIEW(struct process, AR0)->doing;
}
static uint32_t others_blows(void) {               /* how many he has taken in a row */
    spend(ROUTINE);
    AR0 = AR6 == fighter_1 ? fighter_2_process : fighter_1_process;
    return R0 = VIEW(struct process, AR0)->blows;
}
PORT(8c0e55c0, 24) { (void)c; others_doing(); }
PORT(8c0e5620, 24) { (void)c; others_blows(); }

/* These answer no for the routine that asks, and then return 1: it is to return at once. */
static int only_while(uint32_t doing) {
    spend(ROUTINE);
    R1 = doing;
    allow(others_doing() == doing);
    return !(FLAGS & CARRY);
}
static int not_while(uint32_t doing) {
    spend(ROUTINE);
    R1 = doing;
    allow(others_doing() != doing);
    return !(FLAGS & CARRY);
}
PORT(8c0e5500, 48) { c->r[0] = (uint32_t)only_while(R1); }
PORT(8c0e5560, 48) { c->r[0] = (uint32_t)not_while(R1); }

static void few_blows(uint32_t most) {
    spend(ROUTINE);
    R1 = most;
    allow((int32_t)others_blows() <= (int32_t)most);
}
static void two_blows(void) { spend(ROUTINE); few_blows(2); }
static void one_blow(void) { spend(ROUTINE); few_blows(1); }
PORT(8c0e4960, 48) { (void)c; few_blows(R1); }
PORT(8c0e4920, 72) { (void)c; two_blows(); }
PORT(8c0e4940, 72) { (void)c; one_blow(); }
PORT(8c0e4860, 48) { (void)c; spend(ROUTINE); allow((int32_t)others_blows() <= 4); }
PORT(8c0e48c0, 48) { (void)c; spend(ROUTINE); allow((int32_t)others_blows() <= 3); }

/* The last time he did it is some frames ago. */
static int long_ago(uint32_t what, int32_t frames) {
    spend(ROUTINE);
    allow((int32_t)frames_since(what) > frames);
    return FLAGS & CARRY;
}
PORT(8c0e4180, 48) { (void)c; long_ago(18, 79); }
PORT(8c0e4300, 48) { (void)c; long_ago(15, 79); }
PORT(8c0e4480, 48) { (void)c; long_ago(12, 59); }
PORT(8c0e4540, 48) { (void)c; long_ago(9, 47); }
PORT(8c0e45a0, 48) { (void)c; long_ago(7, 79); }
PORT(8c0e4600, 48) { (void)c; long_ago(4, 31); }
PORT(8c0e47e0, 48) { (void)c; long_ago(3, 47); }
PORT(8c0e42a0, 100) { (void)c; if (long_ago(16, 89)) few_blows(4); }
PORT(8c0e4420, 100) { (void)c; if (long_ago(13, 59)) few_blows(4); }
PORT(8c0e44e0, 100) { (void)c; if (long_ago(11, 69)) few_blows(4); }
PORT(8c0e4680, 150) { (void)c; if (long_ago(19, 89) && !not_while(0x1008)) few_blows(3); }
PORT(8c0e4fe0, 72) {
    (void)c;
    spend(ROUTINE);
    if ((int32_t)others_blows() > 2) allow(0);
    else allow((int32_t)frames_since(1) > 68);
}

PORT(8c0e47a0, 200) { (void)c; spend(ROUTINE); if (!not_while(0x100A)) few_blows(3); }
PORT(8c0e49c0, 72) { (void)c; spend(ROUTINE); if (!only_while(0x1001)) allow(1); }
PORT(8c0e4a00, 220) {
    (void)c;
    spend(ROUTINE);
    if (!not_while(0x100D) && !not_while(0x1001) && !not_while(0x1002)) few_blows(2);
}
PORT(8c0e4a60, 250) {
    (void)c;
    spend(ROUTINE);
    two_blows();
    if (!(FLAGS & CARRY) || not_while(0x1001) || not_while(0x100D)) return;
    allow((int32_t)frames_since(8) > 89);
}

/* Something of his is on its way already, as a process with an id for each side. */
static void none_on_its_way(void) {
    of_player(69, 70);
    process_find_id(R0 = AR0);
    allow((FLAGS & ZERO) != 0);
}
PORT(8c0e4b00, 2700) {
    (void)c;
    spend(ROUTINE);
    if ((int32_t)frames_since(6) <= 179) allow(0);
    else if (!not_while(0x1003)) none_on_its_way();
}
PORT(8c0e5180, 2700) {
    (void)c;
    spend(ROUTINE);
    one_blow();
    if (FLAGS & CARRY) none_on_its_way();
}

/* When a button was pressed last. */
#define run_pressed_1        GLOBAL(uint32_t, 0x8C32405Cu)
#define run_pressed_2        GLOBAL(uint32_t, 0x8C324068u)
#define low_kick_pressed_1   GLOBAL(uint32_t, 0x8C324058u)
#define low_kick_pressed_2   GLOBAL(uint32_t, 0x8C324064u)
#define low_punch_pressed_1  GLOBAL(uint32_t, 0x8C323ED4u)
#define low_punch_pressed_2  GLOBAL(uint32_t, 0x8C323EDCu)
#define block_pressed_1      GLOBAL(uint32_t, 0x8C324054u)
#define block_pressed_2      GLOBAL(uint32_t, 0x8C324060u)
PORT(8c0e4360, 48) {
    (void)c;
    spend(ROUTINE);
    if ((int32_t)frames_since(10) <= 79) {
        allow(0);
        return;
    }
    R3 = AR6 == fighter_1 ? run_pressed_1 : run_pressed_2;
    uint32_t now = frames_passed;
    R0 = now - R3;
    allow((int32_t)R0 <= 8);
    if (!(FLAGS & CARRY)) return;
    if (AR6 == fighter_1) GLOBAL(uint32_t, 0x8C3375B8u) = now;
    else GLOBAL(uint32_t, 0x8C3375BCu) = now;
}
PORT(8c0e3a60, 150) { (void)c; if (long_ago(21, 31)) few_blows(4); }
PORT(8c0e3b60, 72) { (void)c; spend(ROUTINE); allow_if_held(0x8C323B58u); }
PORT(8c0e3ac0, 72) {                               /* high punch, held for one */
    (void)c;
    spend(ROUTINE);
    if (not_while(792)) return;
    R0 = AR6 == fighter_1 ? GLOBAL(uint32_t, 0x8C32406Cu) : GLOBAL(uint32_t, 0x8C324070u);
    R1 = frames_passed - R0;
    allow((int32_t)R1 > 59);
}
PORT(8c0e4700, 72) {                               /* held for two seconds */
    (void)c;
    spend(ROUTINE);
    if (not_while(0x100B)) return;
    R0 = AR6 == fighter_1 ? low_kick_pressed_1 : low_kick_pressed_2;
    R1 = frames_passed - R0;
    allow((int32_t)R1 > 119);
}

/* What is held down on both ports, against a list: what each has to have, and which bits count. The list begins with the
 * four words for the first player, and those for the second follow. */
struct held { uint32_t port[2], counts[2]; };
void both_ports(void) {
    spend(ROUTINE);
    R0 = ~REGISTER(0x8C2F3078u) & 0xFFFF;
    R1 = ~REGISTER(0x8C2F307Cu) & 0xFFFF;
}
PORT(8c0e53c0, 24) { (void)c; both_ports(); }
static void test_held(const struct held *held) {
    R2 = held->port[0];
    R3 = held->port[1];
    R4 = held->counts[0];
    R5 = held->counts[1];
    both_ports();
    R0 &= R4;
    R1 &= R5;
    allow(R2 == R0 && R3 == R1);
}
void allow_if_held(uint32_t list) {
    spend(ROUTINE);
    ref own = HALVED(list);
    AR0 = fighter_1;
    if (AR6 != AR0) own += 4;
    AR3 = own + 4;
    test_held(VIEW(struct held, own));
}
PORT(8c0e5280, 48) { allow_if_held(c->r[4]); }
static void allow_if_either_held(uint32_t address) {
    spend(ROUTINE);
    ref list = HALVED(address);
    AR0 = fighter_1;
    AR3 = list + 8;
    test_held(VIEW(struct held, AR6 == AR0 ? list : list + 4));
}
PORT(8c0e5400, 48) { allow_if_either_held(c->r[4]); }
PORT(8c0e4660, 72) { (void)c; spend(ROUTINE); allow_if_held(0x8C323E10u); }
PORT(8c0e4840, 72) { (void)c; spend(ROUTINE); allow_if_held(0x8C323E30u); }
PORT(8c0e5200, 72) { (void)c; spend(ROUTINE); allow_if_held(0x8C323E90u); }
PORT(8c0e5120, 100) { (void)c; if (long_ago(0, 63)) allow_if_held(0x8C323E70u); }
PORT(8c0e5220, 100) { (void)c; if (long_ago(2, 63)) allow_if_held(0x8C323EB0u); }
PORT(8c0e5060, 72) {                               /* low punch and block at the same time */
    (void)c;
    spend(ROUTINE);
    int first = AR6 == fighter_1;
    R2 = frames_passed;
    int32_t punch = (int32_t)((first ? low_punch_pressed_1 : low_punch_pressed_2) - R2);
    int32_t block = (int32_t)((first ? block_pressed_1 : block_pressed_2) - R2);
    R0 = (uint32_t)(punch < 0 ? -punch : punch);
    R1 = (uint32_t)(block < 0 ? -block : block);
    if ((int32_t)R0 > 4 || (int32_t)R1 > 4) allow(0);
    else allow_if_held(0x8C323E50u);
}

PORT(8c0e41e0, 200) {                              /* far away, and the opponent is not at the edge */
    (void)c;
    spend(ROUTINE);
    F0 = apart;
    if (1.3f > F0 || (int32_t)frames_since(17) <= 79) {
        allow(0);
        return;
    }
    test_opponent_at_edge();
    if (FLAGS & CARRY) allow(0);
    else if (!not_while(542)) allow(1);
}

/* High up. Heights are negative. */
static void high(ref fighter) {
    spend(ROUTINE);
    F0 = OBJECT(fighter)->position.y;
    allow(!(F0 > -2.2f));
}
static void both_high_and_near(void) {
    spend(ROUTINE);
    high(AR0 = fighter_1);
    if (!(FLAGS & CARRY)) return;
    high(AR0 = fighter_2);
    if (!(FLAGS & CARRY)) return;
    AR0 = fighter_1;
    AR1 = fighter_2;
    const struct vector *a = &OBJECT(AR0)->position, *b = &OBJECT(AR1)->position;
    F0 = a->x - b->x;
    float y = a->y - b->y, z = a->z - b->z;
    F0 = F0 * F0;
    F1 = F0 + y * y;
    F2 = F1 + z * z;
    allow(!(F2 > 2.0f));
}
PORT(8c0e4d60, 24) { (void)c; high(AR0); }
PORT(8c0e4be0, 72) { (void)c; both_high_and_near(); }
PORT(8c0e4bc0, 100) { (void)c; spend(ROUTINE); both_high_and_near(); }
PORT(8c0e4ce0, 72) {
    (void)c;
    spend(ROUTINE);
    F0 = OBJECT(AR6)->position.y;
    if (F0 > -1.8f) allow(0);
    else few_blows(4);
}
PORT(8c0e4dc0, 24) { (void)c; spend(ROUTINE); F0 = OBJECT(AR6)->fall; allow(F0 != 0.0f); }

PORT(8c0e4e20, 24) {
    (void)c;
    spend(ROUTINE);
    AR3 = AR6 == fighter_1 ? fighter_1_process : fighter_2_process;
    R2 = VIEW(struct process, AR3)->weapon;
    if (!R2) {
        R2 = OBJECT(AR6)->state;
        if (R2 & 2) {
            allow(0);
            return;
        }
    }
    allow(1);
}
PORT(8c0e4140, 24) { (void)c; spend(ROUTINE); R0 = round_winner; allow(!R0); }

/* The round is won, the loser stands there dizzy, and he is near enough. */
void may_finish(void) {
    spend(ROUTINE);
    R0 = round_winner;
    if (!R0) {
        allow(0);
        return;
    }
    R0 = struck;
    if (struck || !GLOBAL(int8_t, 0x8C3369A5u)) {
        allow(0);
        return;
    }
    find_winner();
    if (AR6 != AR2) {
        allow(0);
        return;
    }
    AR0 = VIEW(struct process, AR3)->opponent_process;
    AR0 = VIEW(struct process, AR0)->routine;
    AR1 = DIZZY;
    allow(AR0 == DIZZY);
}
PORT(8c0e4080, 48) { (void)c; may_finish(); }
PORT(8c0e4020, 72) {                               /* only in arena 8 */
    (void)c;
    spend(ROUTINE);
    R0 = (uint32_t)the_arena;
    if (the_arena == 8) {
        F0 = apart;
        if (!(F0 > 1.0f)) {
            may_finish();
            return;
        }
    }
    allow(0);
}

/* What goes with a character's buttons for a finishing move asks one of these: how far away the loser stands, and mostly what
 * else is held down. */
static void near_to_finish(void) {
    spend(ROUTINE);
    F0 = apart;
    if (F0 > 1.0f) allow(0);
    else may_finish();
}
static void further_to_finish(float least) {
    spend(ROUTINE);
    F0 = apart;
    if (least > F0 || F0 > 3.0f) allow(0);
    else may_finish();
}
static void near_and_held(uint32_t list) { spend(ROUTINE); near_to_finish(); if (FLAGS & CARRY) allow_if_held(list); }
PORT(8c0e3fe0, 100) { (void)c; near_to_finish(); }
PORT(8c0e3ec0, 100) { (void)c; further_to_finish(1.0f); }
PORT(8c0e3f80, 100) { (void)c; further_to_finish(1.8f); }
PORT(8c0e3f20, 100) {                              /* only in arena 0 */
    (void)c;
    spend(ROUTINE);
    R0 = (uint32_t)the_arena;
    if (!the_arena) {
        F0 = apart;
        if (!(F0 > 1.0f)) {
            may_finish();
            return;
        }
    }
    allow(0);
}
PORT(8c0e3c20, 200) { (void)c; near_and_held(0x8C323D30u); }
PORT(8c0e3c60, 200) { (void)c; near_and_held(0x8C323D50u); }
PORT(8c0e3ca0, 200) { (void)c; near_and_held(0x8C323D70u); }
PORT(8c0e3d80, 200) { (void)c; near_and_held(0x8C323D90u); }
PORT(8c0e3e80, 200) { (void)c; near_and_held(0x8C323DF0u); }
PORT(8c0e3e40, 200) { (void)c; spend(ROUTINE); further_to_finish(1.8f); if (FLAGS & CARRY) allow_if_held(0x8C323DD0u); }
PORT(8c0e3dc0, 200) {                              /* the fourteenth time it is asked, all of them held */
    (void)c;
    spend(ROUTINE);
    further_to_finish(1.8f);
    if (!(FLAGS & CARRY)) return;
    allow_if_either_held(0x8C323DB0u);
    if (!(FLAGS & CARRY)) return;
    R0 = ++GLOBAL(uint32_t, 0x8C316200u);
    allow(R0 == 14);
}
static void near_and_low_kick_held(void) {         /* for four seconds */
    spend(ROUTINE);
    near_to_finish();
    if (!(FLAGS & CARRY)) return;
    R0 = AR6 == fighter_1 ? low_kick_pressed_1 : low_kick_pressed_2;
    R1 = frames_passed - R0;
    allow((int32_t)R1 > 239);
}
PORT(8c0e3b80, 200) { (void)c; near_and_low_kick_held(); }
PORT(8c0e3ce0, 200) { (void)c; near_and_low_kick_held(); }

/* ---- a weapon on the ground ----------------------------------------------------------------------------------- */

/* One that lies still within a step of him: AR0, and carry. */
enum { WEAPONS = 208, WEAPONS_END = 230 };         /* their kinds */
void find_weapon(void) {
    spend(ROUTINE);
    AR0 = GLOBAL(ref, 0x8C309A7Cu);
    for (;;) {
        const struct object *o = VIEW(struct object, AR0);
        R1 = o->kind;
        if ((int32_t)R1 < WEAPONS) {
            spend(29);
        } else if ((int32_t)R1 > WEAPONS_END) {
            spend(33);
        } else {
            F0 = o->velocity.x;
            if (F0 != 0.0f) break;
            F0 = o->velocity.y;
            if (F0 != 0.0f) break;
            F0 = o->velocity.z;
            if (F0 != 0.0f) break;
            const struct vector *me = &VIEW(struct object, AR6)->position;
            float x = me->x - o->position.x, z = me->z - o->position.z;
            F0 = o->position.z;
            F2 = z * z;
            F1 = F2 + x * x;
            if (!(F1 > 1.0f)) {
                set_flag(CARRY, 1);
                return;
            }
            spend(84);
        }
        AR0 = o->shown.previous;
        set_flag(ZERO, !AR0);
        if (!AR0) break;
    }
    set_flag(CARRY, 0);
}
PORT(8c0e59e0, 8000) { (void)c; find_weapon(); }

/* He takes it up. */
void take_weapon(kr_ctx *c) {
    spend(ROUTINE);
    R0 = 10;
    take_into_hand(c);
    if (LEAVE) return;
    play_from_list(c, SOUNDS_2, AR6 == fighter_1 ? 38 : 39);
}
PORT(8c0fa060, 200000) { take_weapon(c); }
PORT(8c0e4ec0, 210000) {                           /* he ducks, and has none yet */
    spend(ROUTINE);
    AR3 = AR6 == fighter_1 ? fighter_1_process : fighter_2_process;
    AR1 = fighter_1;
    const struct process *p = VIEW(struct process, AR3);
    R1 = p->doing;
    if (R1 != 0x2001 || (R1 = p->weapon)) {
        allow(0);
        return;
    }
    find_weapon();
    if (!(FLAGS & CARRY)) return;
    stack_push(AR7);
    AR7 = AR6 == fighter_1 ? fighter_1_process : fighter_2_process;
    take_weapon(c);
    if (LEAVE) return;
    AR7 = stack_pop();
    allow(1);
}

/* ---- the stick and the buttons ------------------------------------------------------------------------------------ */

enum { UP = 1, DOWN = 2, LEFT = 4, RIGHT = 8 };
#define nobody_plays GLOBAL(uint32_t, 0x8C21FD50u) /* the players' buttons do nothing */
uint32_t stick(void) {                      /* those of fighter AR6: R0, with the punches and kicks */
    spend(ROUTINE);
    R0 = nobody_plays;
    if (R0) return R0 = 0;
    R0 = ~REGISTER(0x8C2F3078u);
    R1 = OBJECT(AR6)->kind;
    if (R1 != 1) R0 >>= 8;
    return R0;
}
PORT(8c0e75a0, 24) { (void)c; stick(); }

/* A routine for each way the stick can be held, or 0. The computer has none. */
void by_stick(kr_ctx *c, uint32_t list) {
    spend(ROUTINE);
    if (!is_human(AR6)) return;
    AR0 = HALVED(list);
    stick();
    R0 &= 15;
    AR3 = *VIEW(uint32_t, AR0 + R0);
    if (AR3) port_call(c, AR3);
}
PORT(8c0e76a0, 100000) { by_stick(c, c->r[4]); }

/* Zero is clear if he holds run. */
static void test_run(void) {
    spend(ROUTINE);
    AR0 = fighter_1;
    R1 = AR6 == AR0 ? 4 : 64;
    R0 = ~REGISTER(0x8C2F307Cu);
    set_flag(CARRY, 0);
    set_flag(ZERO, !(R1 & R0));
}
PORT(8c0e7740, 24) { (void)c; test_run(); }

/* Does he go on running? Carry says so: the meter is not empty, and the stick is held the way he runs. */
static void test_running(void) {
    spend(ROUTINE);
    AR2 = of_player(REF(0x8C316258u), REF(0x8C31625Cu));
    set_flag(CARRY, 0);
    F0 = *VIEW(float, AR2);
    if (F0 == 0.0f) return;
    AR1 = 0x8C136FA0u;                             /* the routines for the two ways */
    R0 = SELF->otherwise;
    AR0 = R0 ? 0x8C136F00u : 0x8C136FA0u;
    if (R0) test_right_held();
    else test_left_held();
}
PORT(8c0e77c0, 120) { (void)c; test_running(); }

/* The original has two sets of tables for how a fighter looks: with a weapon, he holds it. */
ref animation_for(ref plain, ref armed) { spend(ROUTINE); R0 = SELF->weapon; return AR1 = R0 ? armed : plain; }

/* ---- standing -------------------------------------------------------------------------------------------------------- */

#define STAND 0x8C0E5B40u
void sway(void) {                           /* his own way to stand, which goes on by itself */
    spend(ROUTINE);
    OBJECT(AR6)->animation = own_animations();
    AR0 = AR6;
    object_start(AR6);
}
PORT(8c0e7c20, 250) { (void)c; sway(); }

static void wait_for_players(void) {
    spend(ROUTINE);
    if (step_now()) {
        spend(ROUTINE);
        step_now();
    }
    R4 = 0;
    process_sleep(40, 0x8C0E7620u, 1);
}
PORT(8c0e7620, 48) { (void)c; wait_for_players(); }

static void block(kr_ctx *c);
static void duck(kr_ctx *c);
static void walk_right(kr_ctx *c);
static void walk_left(kr_ctx *c);
static void jump_up(kr_ctx *c);
void jump_right(kr_ctx *c);
void jump_left(kr_ctx *c);

/* He keeps facing the opponent, unless that one is just passing him. */
static void face_unless_passing(kr_ctx *c) {
    spend(ROUTINE);
    opponent_doing();
    if (R0 != 0x1010 && R0 != 0x1011 && R0 != 0x400) keep_facing(c);
}
PORT(8c0e6f00, 15100) { face_unless_passing(c); }

static void stand(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        if (round_is_over(c)) return;
        R1 = nobody_plays;
        if (R1) wait_for_players();
        else process_sleep(1, STAND, 1);
        return;
    }
    if (!is_human(AR6)) {
        next_move(c);
        return;
    }
    test_block_held();
    if (FLAGS & CARRY) {
        block(c);
        return;
    }
    uint32_t held = stick();
    R1 = held & (RIGHT | UP);
    if (R1 == (RIGHT | UP)) { jump_right(c); return; }
    R1 = held & (LEFT | UP);
    if (R1 == (LEFT | UP)) { jump_left(c); return; }
    R1 = held & UP;
    if (R1) { jump_up(c); return; }
    R1 = held & RIGHT;
    if (R1) { walk_right(c); return; }
    R1 = held & LEFT;
    if (R1) { walk_left(c); return; }
    if (held & DOWN) { duck(c); return; }
    F0 = 0.0f;
    OBJECT(AR6)->velocity = (struct vector){0, 0, 0};
    face_unless_passing(c);
    if (!LEAVE) stand(c);
}
PORT(8c0e5b40, 16000) { stand(c); }
void stand_anew(kr_ctx *c) {
    spend(ROUTINE);
    R0 = 0;
    OBJECT(AR6)->frame = 0;
    sway();
    stand(c);
}
PORT(8c0e5ae0, 16000) { stand_anew(c); }

/* ---- ducking ----------------------------------------------------------------------------------------------------------- */

#define DUCKED 0x8C0E5EA0u
#define DUCK_MOVES 0x000C9053u                     /* the moves he has there */
static void block_low(kr_ctx *c);

void show_ducked(void) { spend(ROUTINE); animation_for(0x0014D099, 0x0014D024); animation_run(); }
PORT(8c0e6860, 250) { (void)c; show_ducked(); }

/* He turns round without getting up. */
static void turn_ducked(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        AR5 = OBJECT(AR6)->animation;
        AR1 = 0x0014D08A;
        process_call(c, play_new, 0x8C0E60A0u, 1);
        return;
    }
    show_last_of(c, 0x0014D132);
    face_opponent();
    animation_for(0x0014D099, 0x0014D024);
    animation_run();
    OBJECT(AR6)->animation = AR5;
    process_return(c);
}
PORT(8c0e60a0, 10000) { turn_ducked(c); }

static void get_up(kr_ctx *c) { R0 = 1; stack_push(NEXT_MOVE); go_through(c, 1); }

static void ducked(kr_ctx *c) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        state_clear(1);
        AR0 = DUCK_MOVES;
        set_moves();
        show_ducked();
        process_sleep(1, DUCKED, 1);
        return;
    case 1:
        if (round_is_over(c)) return;
        test_block_held();
        if (FLAGS & CARRY) {
            block_low(c);
            return;
        }
        if (!looks_at_opponent()) {
            process_call(c, turn_ducked, DUCKED, 2);
            return;
        }
    }
    test_down_held();
    if (FLAGS & CARRY) {
        spend(114);
        process_sleep(1, DUCKED, 1);
        return;
    }
    state_set(1);
    get_up(c);
}
PORT(8c0e5ea0, 10500) { ducked(c); }
void ducked_at_once(kr_ctx *c) {
    spend(ROUTINE);
    fighter_free(c);
    if (LEAVE) return;
    R0 = SELF->doing = 0x2001;
    show_last_of(c, 0x0014D132);
    ducked(c);
}
PORT(8c0e5dc0, 200000) { ducked_at_once(c); }
static void duck(kr_ctx *c) {
    spend(ROUTINE);
    process_forget_callers();
    stack_push(DUCKED);
    go_through(c, 0);
}
PORT(8c0e5e40, 1000) { duck(c); }

/* ---- blocking ------------------------------------------------------------------------------------------------------------- */

/* The arms come down again. */
static void unblock_low(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        ducked_at_once(c);
        return;
    }
    R0 = SELF->doing = 0x2001;
    animation_for(0x0014D096, 0x0014D027);
    process_call(c, play_new_back, 0x8C0E6460u, 1);
}
PORT(8c0e6460, 200000) { unblock_low(c); }

#define BLOCKING_LOW 0x8C0E6260u
void blocking_low(kr_ctx *c) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        fighter_free(c);
        if (LEAVE) return;
        R0 = SELF->doing = 0x2002;
        no_moves();
        animation_for(0x0014D093, 0x0014D02A);
        animation_run();
        process_sleep(1, BLOCKING_LOW, 1);
        return;
    case 1:
        if (round_is_over(c)) return;
        if (!looks_at_opponent()) {
            process_call(c, turn_ducked, BLOCKING_LOW, 2);
            return;
        }
    }
    test_block_held();
    if (!(FLAGS & CARRY)) {
        unblock_low(c);
        return;
    }
    test_down_held();
    if (FLAGS & CARRY) {
        spend(99);
        process_sleep(1, BLOCKING_LOW, 1);
        return;
    }
    get_up(c);
}
PORT(8c0e6260, 200000) { blocking_low(c); }
static void block_low(kr_ctx *c) {
    spend(ROUTINE);
    no_moves();
    stack_push(BLOCKING_LOW);
    go_through(c, 9);
}
PORT(8c0e6200, 1000) { block_low(c); }

void show_block(void) {
    spend(ROUTINE);
    animation_for(0x0014D15C, 0x0014D075);
    OBJECT(AR6)->animation = AR1;
    R0 = 0;
    OBJECT(AR6)->frame = 0;
    object_start(AR6);
}
PORT(8c0e67e0, 200) { (void)c; show_block(); }

/* While he goes back to standing, the stick already counts. */
PORT(8c0e68a0, 100000) {
    spend(ROUTINE);
    if (!is_human(AR6)) return;
    AR3 = 0x000C901D;
    stick();
    R0 &= 15;
    AR3 = *VIEW(uint32_t, AR3 + R0);
    port_go_on(c, AR3);
}
void lower_block(kr_ctx *c) {
    spend(ROUTINE);
    F6 = F7 = 0.2f;
    AR5 = 0x8C0E68A0u;
    blend_into_stand(c);
}
PORT(8c0e67a0, 110000) { lower_block(c); }

#define BLOCKING 0x8C0E65E0u
static void blocking(kr_ctx *c) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        fighter_free(c);
        if (LEAVE) return;
        no_moves();
        show_block();
        process_sleep(1, BLOCKING, 1);
        return;
    case 1:
        if (round_is_over(c)) return;
        test_block_held();
        if (!(FLAGS & CARRY)) {
            fighter_free(c);
            if (!LEAVE) process_call(c, lower_block, BLOCKING, 2);
            return;
        }
        test_down_held();
        if (FLAGS & CARRY) {
            duck(c);
            return;
        }
        face_unless_passing(c);
        spend(50);
        if (!LEAVE) process_sleep(1, BLOCKING, 1);
        return;
    default:
        next_move(c);
    }
}
PORT(8c0e65e0, 200000) { blocking(c); }
static void block(kr_ctx *c) {
    spend(ROUTINE);
    fighter_stop(AR6);
    no_moves();
    stack_push(BLOCKING);
    go_through(c, 12);
}
PORT(8c0e6580, 1000) { block(c); }
PORT(8c0e6560, 1000) { spend(ROUTINE); block(c); }

/* ---- jumping ---------------------------------------------------------------------------------------------------------------- */

static void jump(kr_ctx *c, uint32_t state) {      /* 3 is towards the opponent, and 4 away from him */
    spend(ROUTINE);
    process_forget_callers();
    stack_push(NEXT_MOVE);
    go_through(c, state);
}
void jump_right(kr_ctx *c) { spend(ROUTINE); jump(c, opponent_on_right() ? 3 : 4); }
void jump_left(kr_ctx *c) { spend(ROUTINE); jump(c, opponent_on_right() ? 4 : 3); }
PORT(8c0e74e0, 1000) { jump(c, 3); }
PORT(8c0e7540, 1000) { jump(c, 4); }
PORT(8c0e7420, 1000) { jump_right(c); }
PORT(8c0e7480, 1000) { jump_left(c); }
static void jump_up(kr_ctx *c) {
    spend(ROUTINE);
    process_forget_callers();
    if (round_is_over(c)) return;
    stack_push(MOVE_OVER);
    go_through(c, 2);
}
PORT(8c0e73c0, 1200) { jump_up(c); }

/* ---- walking and running -------------------------------------------------------------------------------------------------------- */

static void walk_at(float speed) { spend(ROUTINE); go_right(F0 = speed); walks(); }
PORT(8c0e6ac0, 400) { (void)c; walk_at(F0); }
static void begin_run(kr_ctx *c, int right);

static void walking(kr_ctx *c, int right, uint32_t routine) {
    spend(ROUTINE);
    if (!step_now()) {
        walk_at(right ? 0.06f : -0.06f);
        process_sleep(1, routine, 1);
        return;
    }
    if (round_is_over(c)) {
        spend(11);
        return;
    }
    test_block_held();
    if (FLAGS & CARRY) {
        block(c);
        return;
    }
    if (opponent_on_right() == right) {            /* he can only run at the opponent */
        R0 = SELF->otherwise = (uint32_t)right;
        test_run();
        if (!(FLAGS & ZERO)) test_running();
        if (FLAGS & CARRY) {
            spend(ROUTINE);
            begin_run(c, right);
            return;
        }
    }
    uint32_t held = stick();
    R1 = held & (RIGHT | UP);
    if (R1 == (RIGHT | UP)) { jump_right(c); return; }
    R1 = held & (LEFT | UP);
    if (R1 == (LEFT | UP)) { jump_left(c); return; }
    face_unless_passing(c);
    if (LEAVE) return;
    test_down_held();
    if (FLAGS & CARRY) {
        duck(c);
        return;
    }
    if (right) test_right_held();
    else test_left_held();
    if (FLAGS & CARRY) {
        spend(138);
        process_sleep(1, routine, 1);
        return;
    }
    spend(ROUTINE);
    AR0 = AR6;
    object_stop(AR0);
    stand_anew(c);
}
static void walk_right(kr_ctx *c) { walking(c, 1, 0x8C0E6B00u); }
static void walk_left(kr_ctx *c) { walking(c, 0, 0x8C0E6D00u); }
PORT(8c0e6b00, 16500) { walk_right(c); }
PORT(8c0e6d00, 16500) { walk_left(c); }

static void run_sound(kr_ctx *c) { spend(ROUTINE); play_random_step(c); if (!LEAVE) R5 = 13; }
PORT(8c0e7c80, 100200) { run_sound(c); }
static void use_run(float share) { F0 = share; R1 = 40; empty_run_meter(); }

/* Two steps to begin with, and then on in a routine. The stick may end it at any time. */
#define STICK_AT_START 0x8C3240F4u
static void running_start(kr_ctx *c) {
    spend(ROUTINE);
    by_stick(c, STICK_AT_START);
    if (LEAVE) return;
    stack_push(0x8C0E7380u);
    show_one_new(c);
}
PORT(8c0e7320, 110000) { running_start(c); }
PORT(8c0e7380, 110000) {
    spend(ROUTINE);
    if (FLAGS & ZERO) process_return(c);
    else running_start(c);
}
static void start_with(kr_ctx *c, ref animation, uint32_t then) {
    spend(ROUTINE);
    spend(ROUTINE);
    AR0 = AR6;
    object_stop(AR0);
    AR5 = animation;
    struct process *self = SELF;
    AR0 = self->stack;
    *EDIT(uint32_t, AR0) = then;
    self->stack = ++AR0;
    OBJECT(AR6)->animation = AR5;
    R0 = 0;
    OBJECT(AR6)->frame = 0;
    running_start(c);
}
PORT(8c0e7280, 110000) { start_with(c, c->r[4], c->r[5]); }

#define RUNNING 0x8C0E7100u
static void begin_run(kr_ctx *c, int right) {
    spend(ROUTINE);
    R0 = SELF->otherwise = (uint32_t)right;
    go_towards(F0 = 0.13f);
    run_sound(c);
    use_run(0.02f);
    start_with(c, 0x0014D14A, RUNNING);
}
PORT(8c0e7040, 210000) { begin_run(c, (int)R0); }
PORT(8c0e7000, 210000) { spend(ROUTINE); begin_run(c, 0); }
PORT(8c0e7020, 210000) { spend(ROUTINE); begin_run(c, 1); }
PORT(8c0e7100, 210000) {
    spend(ROUTINE);
    if (!step_now()) {
        AR1 = 0x0014D12C;
        animation_run();
        R0 = 11;
        OBJECT(AR6)->frame = 11;
        R5 = 1;
        process_sleep(1, RUNNING, 1);
        return;
    }
    by_stick(c, 0x8C3240B4u);
    if (LEAVE) return;
    test_running();
    if (FLAGS & CARRY) {
        use_run(0.02f);
        if (F1 > 0.0f) {
            if (--R5) {
                spend(59);
            } else {
                run_sound(c);
                if (LEAVE) return;
                spend(67);
            }
            process_sleep(1, RUNNING, 1);
            return;
        }
    }
    stand_anew(c);
}

/* The stick while something else goes on: he drops that, and whoever called it. */
PORT(8c0e6940, 1300) { spend(ROUTINE); process_forget_callers(); jump_up(c); }
PORT(8c0e6980, 1100) { spend(ROUTINE); process_forget_callers(); duck(c); }
PORT(8c0e69c0, 16600) { spend(ROUTINE); process_forget_callers(); walk_left(c); }
PORT(8c0e6a00, 1100) { spend(ROUTINE); process_forget_callers(); jump_left(c); }
PORT(8c0e6a40, 16600) { spend(ROUTINE); process_forget_callers(); walk_right(c); }
PORT(8c0e6a80, 1100) { spend(ROUTINE); process_forget_callers(); jump_right(c); }

/* ---- the plain moves of the buttons ---------------------------------------------------------------------------------------------- */

static void plain(kr_ctx *c, uint32_t state) { R0 = state; go_into(c, state); }
void high_punch(kr_ctx *c) {
    spend(ROUTINE);
    R1 = 11;
    test_opponent_open();
    if (!(FLAGS & CARRY)) {
        F0 = apart;
        if (!(F0 > 0.8f)) R1 = 9;
        opponent_in_air();
        if (FLAGS & CARRY) R1 = 11;
    }
    plain(c, R1);
}
PORT(8c0e7880, 1000) { high_punch(c); }
PORT(8c0e7920, 1000) { spend(ROUTINE); plain(c, 8); }
void low_kick(kr_ctx *c) {                         /* with the stick held back a sweep */
    spend(ROUTINE);
    R1 = 4;
    holds_back();
    R1 = FLAGS & CARRY ? 6 : 4;
    plain(c, R1);
}
PORT(8c0e7940, 1100) { low_kick(c); }
void high_kick(kr_ctx *c) {                        /* and a roundhouse */
    spend(ROUTINE);
    holds_back();
    if (FLAGS & CARRY) {
        plain(c, 7);
        return;
    }
    F0 = apart;
    if (!(F0 > 0.8f)) {
        opponent_in_air();
        if (!(FLAGS & CARRY)) {
            opponent_doing();
            if (R0 != 0x4005 && R0 != 0x4001) {
                plain(c, 12);
                return;
            }
        }
    }
    plain(c, 5);
}
PORT(8c0e79c0, 1200) { high_kick(c); }

/* And of a fighter who ducks: he is ducked again afterwards, but for the uppercut. */
PORT(8c0e7aa0, 1000) { spend(ROUTINE); plain(c, 1); }
static void ducked_move(kr_ctx *c, uint32_t state) { stack_push(0x8C0E5DC0u); go_through(c, state); }
PORT(8c0e7ac0, 1100) {
    spend(ROUTINE);
    AR0 = SELF->weapon;
    if (AR0) {
        R0 = *VIEW(uint32_t, AR0);
        if (R0 == 208) {
            R4 = 0x40019;
            do_move(c);
            return;
        }
    }
    ducked_move(c, 8);
}
PORT(8c0e7b60, 1000) { spend(ROUTINE); ducked_move(c, 9); }
PORT(8c0e7ba0, 1000) { spend(ROUTINE); ducked_move(c, 6); }
PORT(8c0e7be0, 1000) { spend(ROUTINE); ducked_move(c, 7); }
