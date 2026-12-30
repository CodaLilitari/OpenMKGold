/* The course of a match: its fighters are made, one round follows the other, and what comes when it is over.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

#define CONTROLLER_REMOVED 0x8C15BC80u             /* a process that looks whether both still have one */
#define NEXT_OF_PAIR       0x8C0F9280u             /* his partner takes over (own_moves.c) */
#define CLEAR_HOOK         0x8C13A1A0u

/* A word goes on the running process's own stack. */
static void keep(uint32_t value) {
    AR0 = SELF->stack;
    *EDIT(uint32_t, AR0) = value;
    SELF->stack = ++AR0;
}

enum {                                             /* routines that processes go on in */
    MATCH = 0x8C089000u, AFTER_ROUND = 0x8C08A160u, WAITS_FOR_END = 0x8C08AEC0u, WAITS_A_FRAME = 0x8C08B0A0u,
    WAITS_LONGER = 0x8C08B100u, CLOCK_RUNS = 0x8C08ABC0u, TIME_IS_UP = 0x8C08A900u, NEXT_ARENA = 0x8C088D60u,
    BEFORE_MATCH = 0x8C088E80u, SECOND_STANDS = 0x8C08CDE0u, WORDS_FOR_WINNER = 0x8C08B4E0u,
};
#define fights_go_on  GLOBAL(uint32_t, 0x8C316218u)
#define in_pairs      GLOBAL(uint32_t, 0x8C21F044u)
#define alternate_1   GLOBAL(uint32_t, 0x8C3162B8u)     /* the other fighter of a pair */
#define alternate_2   GLOBAL(uint32_t, 0x8C3162C0u)
#define second_of_1   GLOBAL(ref, 0x8C3162FCu)          /* and his body, */
#define second_of_2   GLOBAL(ref, 0x8C316300u)
#define second_of_1_process GLOBAL(ref, 0x8C31630Cu)    /* and process */
#define second_of_2_process GLOBAL(ref, 0x8C316310u)
#define look_1        GLOBAL(uint32_t, 0x8C315474u)
#define look_2        GLOBAL(uint32_t, 0x8C315478u)
#define place_whose   (&GLOBAL(ref, 0x8C2F21A4u))       /* the places for models (places.c) */
#define clock_left    GLOBAL(int32_t, 0x8C328920u)
#define endurance     GLOBAL(uint32_t, 0x8C3377A8u)
#define rounds_to_win GLOBAL(uint32_t, 0x8C3369A0u)
#define streak_1      GLOBAL(uint32_t, 0x8C316250u)
#define streak_2      GLOBAL(uint32_t, 0x8C316254u)

/* ---- the fighters are made -------------------------------------------------------------------------------------- */

/* A new body for place R1: character R0 in costume R2. */
void body_for_place(kr_ctx *c) {
    spend(ROUTINE);
    R4 = GLOBAL(uint32_t, 0x8C21FD54u);
    if (R4) {
        uint32_t costume = R2, character = R0;
        port_call(c, 0x8C132B20u);                 /* his textures are read again; an enhancement stands here */
        if (LEAVE) return;
        R0 = character;
        R2 = costume;
    }
    body_make(c);
}
PORT(8c08c8c0, 4000000) { body_for_place(c); }
PORT(8c08c960, 4000000) {
    spend(ROUTINE);
    uint32_t costume = R2, character = R0;
    port_call(c, 0x8C132B20u);
    if (LEAVE) return;
    R0 = character;
    R2 = costume;
    body_make(c);
}

/* One of the four that a match may have: where he stands, which way he looks and what lights him. */
enum { IN_FRONT = 0x1C0000 };                      /* flags of an object: the fighters are drawn in a way of their own (guess) */
static int read_and_make(kr_ctx *c, uint32_t place, uint32_t character, uint32_t look) {
    spend(ROUTINE);
    R0 = character;
    R1 = place;
    port_call(c, 0x8C1328E0u);                     /* his model is read; an enhancement stands here */
    if (LEAVE) return 0;
    R0 = character;
    R1 = place;
    R2 = look;
    body_for_place(c);
    return !LEAVE;
}
PORT(8c08c460, 4000000) {
    if (!read_and_make(c, 0, character_1, look_1)) return;
    place_whose[0] = fighter_1 = AR6;
    struct object *he = OBJECT(AR6);
    he->kind = 1;
    he->flags |= IN_FRONT;
    he->position.x = -1.3f;
    he->position.z = 0.0f;
    he->light = R0 = light_1;
}
PORT(8c08c540, 4000000) {
    if (!read_and_make(c, 1, character_2, look_2)) return;
    place_whose[1] = fighter_2 = AR6;
    struct object *he = OBJECT(AR6);
    he->kind = 2;
    he->position.x = 1.3f;
    he->position.z = 0.0f;
    he->flags |= IN_FRONT | MIRRORED;
    he->light = R0 = light_2;
}

/* Where the second one of a pair waits: behind his partner. */
static void second_waits(void) {
    spend(ROUTINE);
    AR0 = 0x000C5558;
    AR1 = 0x000C555C;
    if (plays_in_pairs()) AR0 = AR1;
    struct object *he = OBJECT(AR6);
    R0 = 2 * he->kind - 2;
    AR0 = AR0 + R0;
    he->position.x = VIEW(float, AR0)[0];
    he->position.z = VIEW(float, AR0)[1];
    he->angles.y = 4.71000003814697265625f;
}
PORT(8c08d000, 48) { (void)c; second_waits(); }
PORT(8c08c620, 4000000) {
    if (!read_and_make(c, 2, alternate_1, look_1)) return;
    ref ar0 = AR0;
    AR0 = AR6;
    object_unseen();
    AR0 = ar0;
    place_whose[2] = second_of_1 = AR6;
    OBJECT(AR6)->kind = R0 = 3;
    OBJECT(AR6)->flags |= IN_FRONT;
    second_waits();
    OBJECT(AR6)->light = R0 = light_1;
}
PORT(8c08c740, 4000000) {
    if (!read_and_make(c, 3, alternate_2, look_2)) return;
    ref ar0 = AR0;
    AR0 = AR6;
    object_unseen();
    AR0 = ar0;
    place_whose[3] = second_of_2 = AR6;
    OBJECT(AR6)->kind = R0 = 4;
    second_waits();
    OBJECT(AR6)->flags |= IN_FRONT | MIRRORED;
    OBJECT(AR6)->light = R0 = light_2;
}
PORT(8c08c860, 17000) {
    (void)c;
    spend(ROUTINE);
    process_start(0x8C08CC20u, 3);
    second_of_1_process = AR0;
    process_start(0x8C08CCC0u, 4);
    second_of_2_process = AR0;
}

/* Weapons that lie in the arena from the start: at AR5 there are a height, and for each a model, its kind and its place,
 * up to a -1. */
PORT(8c08c300, 4000000) {
    spend(ROUTINE);
    AR1 = *VIEW(uint32_t, AR5);
    AR5++;
    R2 = *VIEW(uint32_t, AR5);
    AR5++;
    for (;;) {
        R6 = *VIEW(uint32_t, AR5);
        AR5++;
        if (F6 == -1.0f) return;
        R7 = *VIEW(uint32_t, AR5);
        AR5++;
        uint32_t r2 = R2, r1 = R1, ar1 = AR1;
        R0 = 220;
        port_call(c, 0x8C13C140u);                 /* a weapon with the model AR1 at F6 and F7 */
        if (LEAVE) return;
        AR1 = ar1;
        R1 = r1;
        R2 = r2;
        if (F2 == 0.0f) {
            spend(80);
            continue;
        }
        OBJECT(AR6)->position.y = F2;
        spend(88);
    }
}

/* The first state of each: what his process keeps for him, and that he is as good as new. */
static void begins(kr_ctx *c) {
    spend(ROUTINE);
    struct process *self = SELF;
    self->damage = 0.0f;
    self->blows = 0;
    self->weapon = 0;
    self->on_landing = 0;
    R0 = OBJECT(AR6)->kind;
    if (R0 != 3 && R0 != 4) {
        fighter_free(c);
        if (LEAVE) return;
    }
    own_animations();
    OBJECT(AR6)->animation = R0;
    OBJECT(AR6)->frame = (int32_t)(R0 = 0);
}
PORT(8c08cf40, 301000) { begins(c); }
enum { STANDS_READY = 0x1002F };                   /* the number of a state */
static void first_begins(kr_ctx *c) {
    spend(ROUTINE);
    begins(c);
    if (LEAVE) return;
    R0 = kodes;
    if (kodes & KODE_ARMED) {
        arm(c);
        if (LEAVE) return;
    }
    R4 = STANDS_READY;
    do_move(c);
}
PORT(8c08cd60, 1500000) { first_begins(c); }
static void second_begins(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        port_go_on(c, 0x8C103940u);                /* he waits until it is his turn */
        return;
    }
    begins(c);
    if (LEAVE) return;
    sway();
    process_sleep(30, SECOND_STANDS, 1);
}
PORT(8c08cde0, 330000) { second_begins(c); }
static void is(ref he, uint32_t character, ref opponent, ref opponent_process, unsigned second) {
    spend(ROUTINE);
    AR6 = he;
    struct process *self = SELF;
    self->character = R0 = character;
    self->opponent = opponent;
    self->opponent_process = opponent_process;
    self->toward_x = second ? 0x000C58A7 : 0x000C58A5;
    self->toward_z = AR0 = self->toward_x + 1;
}
PORT(8c08cae0, 1500000) { is(fighter_1, character_1, fighter_2, fighter_2_process, 0); first_begins(c); }
PORT(8c08cb80, 1500000) { is(fighter_2, character_2, fighter_1, fighter_1_process, 1); first_begins(c); }
PORT(8c08cc20, 330000) { is(second_of_1, alternate_1, second_of_2, second_of_2_process, 0); second_begins(c); }
PORT(8c08ccc0, 330000) { is(second_of_2, alternate_2, second_of_1, second_of_1_process, 1); second_begins(c); }

/* The arena. Goro has his own. */
#define radius GLOBAL(float, 0x8C3161F8u)
#define ARENA_RADII REF(0x8C3161ACu)
PORT(8c08ce80, 4000000) {
    spend(ROUTINE);
    if (character_1 == GORO || character_2 == GORO || alternate_1 == GORO || alternate_2 == GORO) {
        the_arena = 0;
        R0 = 0;
        port_call_at(c, 0x8C099320u, 0x8C08CEBAu);
    }
    R1 = (uint32_t)the_arena;
    AR0 = R1 + ARENA_RADII;
    F1 = *VIEW(float, AR0);
    radius = F1;
    edge = F1 = radius * radius;
    port_go_on(c, 0x8C0990A0u);
}

/* ---- pairs ---------------------------------------------------------------------------------------------------------- */

/* The one whose turn it is steps in for his partner, if there are two to fight. */
static void steps_in(kr_ctx *c, ref other, ref other_process, ref he) {
    spend(ROUTINE);
    AR0 = other;
    AR1 = other_process;
    AR6 = he;
    if (!AR0 || !AR1 || !AR6) {
        process_end();
        return;
    }
    spend(ROUTINE);
    glow_add(0x806000);
    glow_from(AR6);
    struct process *self = SELF;
    self->opponent = AR0;
    self->opponent_process = AR1;
    self->damage = 0.0f;
    self->blows = 0;
    self->weapon = R0 = 0;
    is_hit(c);
    if (LEAVE) return;
    R4 = 0x1002E;
    do_move(c);
}
PORT(8c08a560, 1200000) { steps_in(c, fighter_2, fighter_2_process, fighter_1); }
PORT(8c08a5c0, 1200000) { steps_in(c, fighter_1, fighter_1_process, fighter_2); }
PORT(8c08a620, 1200000) {
    spend(ROUTINE);
    glow_add(0x806000);
    glow_from(AR6);
    struct process *self = SELF;
    self->opponent = AR0;
    self->opponent_process = AR1;
    self->damage = 0.0f;
    self->blows = 0;
    self->weapon = R0 = 0;
    is_hit(c);
    if (LEAVE) return;
    R4 = 0x1002E;
    do_move(c);
}

/* Whoever has lost and his partner: AR0 is his process, AR1 he, and AR6 the partner. Zero is set if he has none. */
static void partner_of_loser(void) {
    spend(ROUTINE);
    F0 = health_1;
    int first = F0 == 0.0f;
    AR0 = first ? fighter_1_process : fighter_2_process;
    AR1 = first ? fighter_1 : fighter_2;
    AR6 = first ? second_of_1 : second_of_2;
    set_flag(ZERO, !AR6);
}
PORT(8c08ade0, 24) { (void)c; partner_of_loser(); }

/* ---- the clock ---------------------------------------------------------------------------------------------------------- */

static void clock_goes_on(kr_ctx *c) {
    spend(ROUTINE);
    R5 = 40;
    clock_left = (int32_t)(R0 = (uint32_t)clock_left - 1);
    if ((int32_t)R0 <= 19) {
        play_from_list(c, SOUNDS_2, 50);
        if (LEAVE) return;
    }
    clock_show(c);
}
PORT(8c08acc0, 220000) { clock_goes_on(c); }
/* For process_call: until the round has a winner, and R1 is 1, or the time is up, and it is 0. */
static void clock_runs(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        spend(ROUTINE);
        SELF->tag = 0x1000;
        clock_left = (int32_t)(R0 = 99);
        R5 = 35;
    } else {
        if (!practising) R5--;
        if (!R5) {
            clock_goes_on(c);
            if (LEAVE) return;
        }
        uint32_t left = R0;
        if (!left || (R0 = round_winner)) {
            R1 = left != 0;
            process_return(c);
            return;
        }
        spend(45);
    }
    process_sleep(1, CLOCK_RUNS, 1);
}
PORT(8c08abc0, 220000) { clock_runs(c); }

/* Neither moves any more: this is where both processes go on then. */
enum { NEITHER_MOVES = 0x8C08A300u };
PORT(8c08a300, 60000) {
    (void)c;
    spend(ROUTINE);
    no_moves();
    spend(ROUTINE);
    AR0 = AR6;
    object_stop(AR0);
    clear_hook();
    fighter_stop(AR6);
    state_set(1);
    state_set(4);
    wait_forever();
}

static void goes_on_in(ref process, uint32_t routine) {        /* another process does */
    AR0 = process;
    AR1 = routine;
    spend(ROUTINE);
    process_restart();
}

/* The time is up: whoever has more health left has won, and chance decides if both have the same. For process_call. */
static uint32_t who_has_more(void) {
    F0 = health_1;
    F1 = health_2;
    if (F0 > F1) return 1;
    if (F1 > F0) return 2;
    if (F0 == 1.0f) return 0;                      /* neither has touched the other */
    random_word();
    return R0 & 1 ? 2 : 1;
}
static void time_is_up(kr_ctx *c) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step == 0) {
        R2 = 0;
        play_numbered(c);
        if (LEAVE) return;
        no_blows = R0 = 1;
        goes_on_in(fighter_1_process, NEITHER_MOVES);
        goes_on_in(fighter_2_process, NEITHER_MOVES);
        R0 = 587;
        R1 = 4;
        F3 = 0.0f;
        F4 = -55.0f;
        AR1 = 0x000C5554;                          /* TIME IS UP ! */
        port_call(c, 0x8C0DA140u);
        if (LEAVE) return;
        R2 = 72;
        play_numbered(c);
        if (!LEAVE) process_sleep(16, TIME_IS_UP, 1);
    } else if (step == 1) {
        play_from_list(c, SOUNDS_2, 45);
        if (!LEAVE) process_sleep(144, TIME_IS_UP, 2);
        else spend(13);
    } else if (step == 2) {
        object_free_kind(c, 587);
        process_sleep(8, TIME_IS_UP, 3);
    } else {
        uint32_t winner;
        if (!plays_in_pairs()) {
            winner = who_has_more();
        } else {                                   /* whoever still has a partner */
            R0 = second_of_1;
            if (R0) {
                R0 = second_of_2;
                if (R0) spend(64), winner = who_has_more();
                else spend(27), winner = 1;
            } else {
                R0 = second_of_2;
                if (R0) spend(49), winner = 2;
                else spend(71), winner = who_has_more();
            }
        }
        if (winner) round_winner = R0 = winner;
        process_return(c);
    }
}
PORT(8c08a900, 200000) { time_is_up(c); }

/* ---- after a round --------------------------------------------------------------------------------------------------------- */

static void one_more_round(kr_ctx *c) {
    spend(ROUTINE);
    find_winner();
    *EDIT(uint32_t, AR1) = ++R0;
    rounds_show(c);
}
PORT(8c08bd60, 400000) { one_more_round(c); }

/* Music for the arena: number R0 has three pieces in a row, and some have four. */
#define ARENA_MUSIC REF(0x8C316174u)
static void piece_of_music(int32_t which) {
    R0 = (uint32_t)the_arena;
    AR0 = R0 + ARENA_MUSIC;
    R2 = *VIEW(uint32_t, AR0) + (uint32_t)(the_arena > 9 ? which - 1 : which);
}
static void last_music(kr_ctx *c) {
    spend(ROUTINE);
    piece_of_music(3);
    play_numbered(c);
    if (LEAVE) return;
    uint32_t r0 = R0, r1 = R1, r2 = R2;
    motor_off();
    port_call(c, 0x8C130160u);
    if (LEAVE) return;
    R2 = r2;
    R1 = r1;
    R0 = r0;
    GLOBAL(uint32_t, 0x8C32C184u) = R0 = 0;
}
PORT(8c08b3c0, 100000) { last_music(c); }
PORT(8c08b4e0, 100000) {
    spend(ROUTINE);
    if (!step_now()) {
        process_sleep(40, WORDS_FOR_WINNER, 1);
        return;
    }
    R0 = kodes;
    if (!(kodes & KODE_SILENT)) {
        R0 = finishing_move;
        if (!finishing_move) {
            piece_of_music(2);
            play_numbered(c);
            if (LEAVE) return;
        }
    }
    process_end();
}
/* FINISH HIM! is announced. */
static void finish_him(void) {
    spend(ROUTINE);
    process_start(0x8C0D99E0u, 41);
    process_start(WORDS_FOR_WINNER, 44);
    set_flag(CARRY, 1);
}
PORT(8c08b2a0, 16100) { (void)c; finish_him(); }
/* May he be finished? Carry is set if so: the match is won, not by time, and it is not Goro. */
static void may_be_finished(void) {
    spend(ROUTINE);
    R0 = (uint32_t)clock_left;
    if (clock_left) {
        find_winner();
        if (R0 == rounds_to_win) {
            AR0 = fighter_1_process;
            if (AR3 == AR0) AR0 = fighter_2_process;
            R0 = VIEW(struct process, AR0)->character;
            if (R0 != GORO) {
                finish_him();
                return;
            }
        }
    }
    set_flag(CARRY, 0);
}
PORT(8c08b1e0, 16200) { (void)c; may_be_finished(); }

/* For process_call: as long as the scene goes on that somebody has begun. */
#define SCENE_FRAMES 0x000C582Bu                   /* how many frames each number stands for */
static void waits_longer(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        R0 = finishing_move;
        if (finishing_move) {
            R0 = (int32_t)finishing_move - 1 < 0 ? 0 : finishing_move - 1;
            AR0 = R0 + SCENE_FRAMES;
            process_sleep(*VIEW(uint32_t, AR0), WAITS_LONGER, 1);
            return;
        }
    } else {
        struck = R0 = 0;
        R5 = 1;
    }
    process_return(c);
}
PORT(8c08b100, 1000) { waits_longer(c); }
static void waits_a_frame(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) process_sleep(1, WAITS_A_FRAME, 1);
    else waits_longer(c);
}
PORT(8c08b0a0, 1000) { waits_a_frame(c); }

/* The winner has a second to begin his fatality and, once he has touched the other one, four more. Then the process goes on
 * in the routine that is on the arcade's stack. */
static void waits_for_end(kr_ctx *c) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step == 0) {
        AR1 = stack_pop();
        keep(AR1);
        struck = R0 = 0;
        R5 = 60;
        process_call(c, waits_a_frame, WAITS_FOR_END, 1);
        return;
    }
    if (step == 1) {
        if (--R5) {
            spend(57);
            process_call(c, waits_a_frame, WAITS_FOR_END, 1);
            return;
        }
        R0 = finishing_move;
        if (!finishing_move) {
            struck = 0;
            R5 = 240;
            process_call(c, waits_a_frame, WAITS_FOR_END, 2);
            return;
        }
    } else {
        R0 = struck;
        if (struck) {
            waits_longer(c);
            return;
        }
        if (--R5) {
            spend(63);
            process_call(c, waits_a_frame, WAITS_FOR_END, 2);
            return;
        }
    }
    process_return(c);
}
PORT(8c08aec0, 2000) { waits_for_end(c); }

static void match(kr_ctx *c);
static void after_round(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        no_blows = R0 = 1;
        R0 = kodes;
        if (!(kodes & KODE_SILENT)) {
            last_music(c);
            if (LEAVE) return;
        }
        process_call(c, winner_is_said, AFTER_ROUND, 1);
        return;
    }
    find_winner();
    if (R0 == rounds_to_win) {
        after_match(c);
        return;
    }
    round_number = (int32_t)(R0 = (uint32_t)round_number + 1);
    objects_reset();
    process_kill_others();
    match(c);
}
PORT(8c08a160, 4000000) { after_round(c); }

/* ---- the match ----------------------------------------------------------------------------------------------------------------- */

/* When a player has beaten everybody: the loser is let go, and the winner is no longer steered. */
enum { LOSER_AT_END = 0x8C08A760u, OTHER_AT_END = 0x8C08A8A0u, WINNER_AT_END = 0x8C08A6E0u };
PORT(8c08a6e0, 60000) {
    (void)c;
    spend(ROUTINE);
    first_human = second_human = R0 = 0;
    port_call(c, 0x8C138100u);
    state_set(1);
    no_moves();
    wait_forever();
}

static void lets_go(kr_ctx *c) {
    spend(ROUTINE);
    process_kill_id(20);
    is_hit(c);
}
PORT(8c08a840, 300000) { lets_go(c); if (!LEAVE) port_go_on(c, 0x8C11FF20u); }
PORT(8c08a8a0, 200000) { lets_go(c); if (!LEAVE) port_go_on(c, 0x8C11FE60u); }
PORT(8c08a760, 4000000) {
    spend(ROUTINE);
    goes_on_in(SELF->opponent_process, OTHER_AT_END);
    process_kill_id(67);
    R0 = 113;
    objects_free_kind(c);
    if (LEAVE) return;
    fighter_stop(AR6);
    clear_hook();
    opponent_calls(c, CLEAR_HOOK);
    if (!LEAVE) port_go_on(c, 0x8C07E800u);
}

RECOMPILED(arena_is_shown, 0x8C08BEC0u)            /* and everybody in it; an enhancement stands here */

/* Back to the title. */
static void game_over(kr_ctx *c) {
    spend(ROUTINE);
    nobody_is_meat();
    port_go_on(c, 0x8C062260u);
}
PORT(8c088d20, 500000) { game_over(c); }
/* If nobody has touched anybody, nobody is playing. */
static int abandoned(kr_ctx *c) {
    spend(ROUTINE);
    F0 = health_1;
    if (F0 != 1.0f) return 0;
    F0 = health_2;
    if (F0 != 1.0f) return 0;
    first_human = second_human = R0 = 0;
    port_hold(c, game_over);
    return 1;
}
PORT(8c08ad60, 500000) { c->r[0] = (uint32_t)abandoned(c); }
/* Both begin the last round with a hundredth of their health. */
static void one_blow(void) {
    spend(ROUTINE);
    health_1 = health_2 = 0.00999999977648258209228515625f;
    GLOBAL(uint32_t, 0x8C31626Cu) = GLOBAL(uint32_t, 0x8C316270u) = R0 = rounds_to_win - 1;
}
PORT(8c08ae60, 24) { (void)c; one_blow(); }
static void changelings_begin(void) { spend(ROUTINE); process_start(0x8C133760u, 113); }
PORT(8c08ad40, 8000) { (void)c; changelings_begin(); }

static void words(kr_ctx *c, ref text, float y) {
    AR1 = text;
    R0 = 10;
    R1 = 4;
    F3 = 0.0f;
    F4 = y;
    port_call(c, 0x8C0DA140u);                     /* a text with its middle there; an enhancement stands here */
    if (LEAVE) return;
    F0 = 1.0f;
    OBJECT(AR0)->position.z = F0;
}
static void round_begins(kr_ctx *c) {              /* the clock runs from now on */
    R0 = 6;
    picture_set_layer(6);
    fights_go_on = R0 = 1;
    R0 = kodes;
    if (kodes & KODE_CHANGELINGS) changelings_begin();
    R1 = 0;
    R0 = kodes;
    if (kodes & KODE_RED_RAIN) R1 = 1;
    GLOBAL(uint32_t, 0x8C31BBA8u) = R1;
    R0 = kodes;
    if (kodes & KODE_NO_POWER || GLOBAL(uint32_t, 0x8C336214u)) one_blow();
    process_call(c, clock_runs, MATCH, 5);
}
static void after_the_fight(kr_ctx *c) {
    plays_in_pairs();
    if (!(FLAGS & CARRY)) {
        R0 = kodes;
        if (kodes & KODE_EXPLOSIVE) {
            port_call(c, 0x8C08A400u);             /* an enhancement stands here */
            if (LEAVE) return;
        }
    }
    if (!endurance || GLOBAL(uint32_t, 0x8C3377BCu)) {
        may_be_finished();
        if (FLAGS & CARRY) {
            stack_push(AFTER_ROUND);
            waits_for_end(c);
            return;
        }
    }
    after_round(c);
}
/* Somebody has won the round. */
static void round_is_won(kr_ctx *c) {
    one_more_round(c);
    if (LEAVE) return;
    winner_has_one_more(c);
    if (LEAVE) return;
    both_are_players();
    if (FLAGS & CARRY) {
        find_winner();
        if (R0 == rounds_to_win) {
            int first = AR2 == fighter_1;
            AR0 = first ? 0x000C58B5 : 0x000C58B6;
            AR1 = 0x000C58B6;
            AR3 = first ? 0x000CD86A : 0x000CD86B;
            AR4 = 0x000CD86B;
            R0 = *VIEW(uint32_t, AR3);
            if (R0 == 20) *EDIT(uint32_t, AR0) = R0 = 1;       /* he is Meat from now on */
        }
    }
    GLOBAL(ref, 0x8C2F7150u) = round_winner == 1 ? fighter_1_process : fighter_2_process;
    both_are_players();
    if (!(FLAGS & CARRY)) {
        R1 = GLOBAL(uint32_t, 0x8C3249D4u);
        port_call(c, 0x8C0EB620u);
        if (LEAVE) return;
        if (GLOBAL(uint32_t, 0x8C33621Cu) || (int32_t)R1 >= (int32_t)R0) {
            find_winner();
            if (R0 == rounds_to_win) {
                R0 = AR2 == fighter_1 ? first_human : second_human;
                if (R0 == 1) {                     /* a player has beaten everybody */
                    nobody_is_meat();
                    game_phase = R0 = 10;
                    find_winner();
                    R5 = AR3 == fighter_1_process ? character_1 : character_2;
                    AR0 = fighter_1_process;
                    AR4 = fighter_2_process;
                    if (AR3 == AR0) {
                        AR0 = AR4;
                        AR4 = AR3;
                    }
                    GLOBAL(uint8_t, 0x8C33697Cu) = 1;
                    R2 = (uint32_t)-2;
                    play_numbered(c);
                    goes_on_in(AR0, LOSER_AT_END);
                    goes_on_in(AR4, WINNER_AT_END);
                    R2 = 62;
                    play_numbered(c);
                    process_sleep(540, MATCH, 7);
                    return;
                }
            }
        }
    }
    after_the_fight(c);
}
static void match(kr_ctx *c) {
    spend(ROUTINE);
    struct process *self = SELF;
    uint32_t step = step_now(), character[2];
    switch (step) {
    case 0:
    case 1:
        port_call(c, 0x8C0EC4E0u);
        scene_clear();
        game_phase = R0 = 0;
        character[0] = character_1;
        character[1] = character_2;
        if (in_pairs == 1) {
            const uint32_t *chosen = VIEW(uint32_t, REF(0x8C3163E0u));
            character_1 = character[0] = chosen[0];
            character_2 = character[1] = chosen[1];
            alternate_1 = chosen[2];
            alternate_2 = chosen[3];
            R0 = (uint32_t)round_number & 1;
            if (!R0) {                             /* they have changed places */
                character_1 = alternate_1;
                character_2 = alternate_2;
            }
        }
        c->r[4] = character_1;
        c->r[5] = character_2;
        port_call(c, 0x8C060220u);                 /* the sounds of the two are read (guess) */
        character_1 = character[0];
        character_2 = character[1];
        process_call(c, arena_is_shown, MATCH, 2);
        return;
    case 2:
        process_sleep(1, MATCH, 3);
        return;
    case 3:
        R0 = 4;
        R1 = GLOBAL(uint32_t, 0x8C21FD50u);
        if (R1) R0 = 6;
        game_phase = R0;
        R0 = kodes;
        if (!(kodes & KODE_SILENT)) {
            arena_music(c);
            if (LEAVE) {
                spend(36);
                return;
            }
        }
        if (!practising) process_start(0x8C0E0C80u, 29);
        process_sleep(150, MATCH, 4);
        return;
    case 4:
        if (practising && GLOBAL(int8_t, 0x8C336574u)) {
            int8_t who = GLOBAL(int8_t, 0x8C3378CFu);
            int both = GLOBAL(uint32_t, 0x8C336570u) == 2;
            if (both || who == 1) {
                AR4 = fighter_1_process;
                process_start(0x8C164E60u, 0);
            }
            if (both || who == 2) {
                AR4 = fighter_2_process;
                process_start(0x8C164E60u, 0);
            }
        }
        process_start(CONTROLLER_REMOVED, 0x4000);
        GLOBAL(uint32_t, 0x8C32FF18u) = 0;
        round_begins(c);
        return;
    case 5: {
        uint32_t r1 = R1;
        if (!r1) {
            process_call(c, time_is_up, MATCH, 6);
            return;
        }
        if (abandoned(c)) return;
        if (!plays_in_pairs()) {
            spend(28);
            break;
        }
        find_winner();
        R0 = *VIEW(uint32_t, AR1);
        if ((int32_t)R0 >= (int32_t)rounds_to_win - 1) {
            partner_of_loser();
            if (FLAGS & ZERO) {
                spend(61);
                break;
            }
        }
        R4 = R5 = 0;
        port_call(c, 0x8C08A400u);
        if (LEAVE) return;
        partner_of_loser();
        if (FLAGS & ZERO) {
            spend(82);
            break;
        }
        partner_of_loser();                        /* he steps in, where the other one lies */
        R6 = EDIT(uint32_t, AR1)[0x54 / 4];
        R7 = EDIT(uint32_t, AR1)[0x5C / 4];
        goes_on_in(AR0, NEXT_OF_PAIR);
        struct process *his = EDIT(struct process, AR0);
        /* US V1.006 8C08957C stores at process + 0x28. The incoming
         * fighter takes this from AR5 at 8C0F92E0 after the delay. */
        his->ar5 = AR6;
        his->doing = R0 = 0x2012;
        his->spare[3] = R6;
        his->spare[4] = R7;
        F1 = 1.0f;
        AR0 = 0x000C5892;
        AR1 = 0x000C5893;
        F0 = health_1;
        if (F0 != 0.0f) AR0 = AR1;
        *EDIT(float, AR0) = 1.0f;
        round_winner = fights_go_on = R0 = 0;
        spend(428);
        round_begins(c);
        return;
    }
    case 6:
        if (abandoned(c)) return;
        break;
    case 7:
        process_sleep(60, MATCH, 8);
        return;
    case 8:                                        /* the champion's end */
        keep(R5);
        scene_clear();
        R0 = 0;
        scene_is_plain();
        port_call(c, 0x8C0EC560u);
        process_sleep(2, MATCH, 9);
        return;
    case 9:
        first_human = second_human = R0 = 0;
        port_call(c, 0x8C0647E0u);
        if (LEAVE) {
            spend(111);
            return;
        }
        static const struct { ref text; float y; } lines[] = {
            {0x000C5564, -70.0f}, {0x000C556B, -20.0f}, {0x000C5570, 10.0f}, {0x000C5573, 40.0f}};
        for (unsigned i = 0; i < 4; i++) {
            words(c, lines[i].text, lines[i].y);
            if (LEAVE) return;
        }
        port_call(c, 0x8C163C20u);
        R2 = 62;
        play_numbered(c);
        if (!LEAVE) process_sleep(720, MATCH, 10);
        return;
    case 10:
        R1 = 4;
        process_call(c, screen_gets_dark, MATCH, 11);
        return;
    case 11:
        nobody_is_meat();
        scene_clear();
        AR0 = self->stack - 1;
        R4 = *VIEW(uint32_t, AR0);
        self->stack = AR0;
        c->r[4] = R4;
        port_call(c, 0x8C165A00u);                 /* what the film needs is read (guess) */
        process_call(c, film_of_end, MATCH, 12);
        return;
    case 12: {
        int first = round_winner == 1;
        R0 = first ? streak_1 : streak_2;
        is_among_best();
        if (FLAGS & CARRY && !endurance) {
            if (first) first_human = 1, streak_1++;
            else second_human = 1, streak_2++;
            R2 = !first;
            process_call(c, enters_initials, MATCH, first ? 13 : 14);
            return;
        }
        goto to_credits;
    }
    case 13:
        first_human = 0;
        goto to_credits;
    case 14:
        second_human = 0;
    to_credits:
        game_phase = 2;
        REGISTER(0x8C2F3068u) = 1;
        process_call(c, credits, MATCH, 15);
        return;
    case 15:
        process_call(c, more_credits, MATCH, 16);
        return;
    case 16:
        process_call(c, names_pass, MATCH, 17);
        return;
    case 17:
    case 18:
        R0 = first_human;
        if (!first_human) R0 = second_human;
        if (R0) {
            R1 = first_human;
            if (R1) R0 = streak_1, R2 = 0;
            R1 = second_human;
            if (R1) R0 = streak_2, R2 = 1;
            is_among_best();
            if (FLAGS & CARRY) {
                R0 = R2;
                process_call(c, enters_initials, MATCH, 19);
                return;
            }
        }
        game_over(c);
        return;
    default:
        game_over(c);
        return;
    }
    round_is_won(c);
}
PORT(8c089000, 4000000) { match(c); }

/* ---- before it ------------------------------------------------------------------------------------------------------------------- */

RECOMPILED(who_against_whom, 0x8C152200u)

/* For each arena 16 words: the models it is made of are the first two. */
#define ARENAS 0x8C31B828u
void arena_words(void) { spend(ROUTINE); AR5 = HALVED(ARENAS + R0 * 64); }
PORT(8c098fa0, 24) { (void)c; arena_words(); }
static void arena_read(kr_ctx *c) {
    struct pointers kept;
    spend(ROUTINE);
    kept = pointers_push();
    arena_words();
    AR0 = VIEW(uint32_t, AR5)[0];
    port_call(c, 0x8C0EC600u);                     /* a model is read */
    if (LEAVE) return;
    AR0 = VIEW(uint32_t, AR5)[1];
    port_call(c, 0x8C0EC600u);
    if (!LEAVE) pointers_pop(kept);
}
PORT(8c098fe0, 4000000) { arena_read(c); }

static void begins_match(kr_ctx *c) {
    uint32_t again = step_now();
    spend(ROUTINE);
    if (!again) {
        spend(ROUTINE);
        first_voice = 0;
    }
    glow_reset();
    choice_is_kept();
    match(c);
}
PORT(8c088f80, 4000000) { begins_match(c); }
static void before_match(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        kodes_reset();
        if (GLOBAL(uint32_t, 0x8C336780u)) {
            process_call(c, versus_if_two, BEFORE_MATCH, 1);
            return;
        }
    }
    scene_clear();
    begins_match(c);
}
PORT(8c088e80, 4000000) { before_match(c); }
PORT(8c088d60, 4000000) {
    spend(ROUTINE);
    if (step_now()) {
        before_match(c);
        return;
    }
    arena_next();
    R0 = (uint32_t)the_arena;
    arena_read(c);
    if (LEAVE) return;
    GLOBAL(uint32_t, 0x8C32C180u) = R0 = 0;
    process_call(c, who_against_whom, NEXT_ARENA, 1);
}

/* Meat is himself again. (The original takes the first player's word for either.) */
PORT(8c08a380, 4000000) {
    spend(ROUTINE);
    AR1 = 0x000C58B5;
    AR0 = 0x000C58B5;
    *EDIT(uint32_t, AR0) = R0 = 0;
    after_match(c);
}

/* When the console is switched on: no process runs yet, and memory is empty. */
static void processes_cleared(kr_ctx *c) {
    spend(ROUTINE);
    c->r[4] = 0x8C31546Cu;
    c->r[5] = 0;
    c->r[6] = 4;
    port_call(c, 0x8C175670u);                     /* memset */
    c->r[4] = 0x8C30CF6Cu;
    c->r[5] = 0;
    c->r[6] = 64 * sizeof(struct process);
    port_call(c, 0x8C175670u);
}
PORT(8c087e00, 200000) { processes_cleared(c); }
