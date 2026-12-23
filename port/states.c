/* What a fighter does by a plain button: the states the game has numbers for. Those of the air are in air.c.
 *
 * Most are a script (moves.c). The number put into "doing" tells the others what he is at: 1xxx after a blow, 2xxx for
 * a stance, 4xxx while he takes one, and the rest for blows themselves.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

static void script_as(kr_ctx *c, uint32_t what, uint32_t script) {
    spend(ROUTINE);
    doing(what);
    do_script(c, script);
}
static void script(kr_ctx *c, uint32_t address) { spend(ROUTINE); do_script(c, address); }

/* ---- blows from standing ------------------------------------------------------------------------------------------ */

PORT(8c0fa720, 100) { script_as(c, 1026, 0x8C32634Cu); }
PORT(8c0fa780, 100) { script_as(c, 1027, 0x8C326368u); }
PORT(8c0fa7e0, 100) { script_as(c, 0x1015, 0x8C326388u); }
PORT(8c0fa840, 100) { script_as(c, 256, 0x8C3263B8u); }
PORT(8c0faa40, 100) { script(c, 0x8C3264E8u); }
PORT(8c0fbda0, 100) { script_as(c, 260, 0x8C326888u); }
PORT(8c0fbfe0, 100) { script_as(c, 262, 0x8C326A2Cu); }
PORT(8c101100, 100) { script_as(c, 269, 0x8C327150u); }
PORT(8c0fce20, 100) { script(c, 0x8C326AB4u); }
PORT(8c0fce40, 100) { script(c, 0x8C326AC8u); }
PORT(8c0fce60, 100) { script(c, 0x8C326B28u); }
PORT(8c0fd700, 100) { script(c, 0x8C326BD4u); }
PORT(8c0ff060, 100) { script(c, 0x8C326CACu); }
PORT(8c0ff080, 100) { script(c, 0x8C326CD8u); }
PORT(8c0ff0a0, 100) { script(c, 0x8C326D20u); }
PORT(8c0ff800, 100) { script(c, 0x8C326E78u); }
PORT(8c0fff20, 100) { script(c, 0x8C326FB4u); }
PORT(8c103de0, 100) { script(c, 0x8C3272E8u); }
PORT(8c0f9640, 100) { script(c, 0x8C326300u); }

/* A blow back and forth: a list with the frames to show, and a routine that sees whether it lands. The list ends with a
 * negative number and the routine to go on with. R6 is 1 once it has landed. */
#define SHOW_LIST 0x8C103520u
static void see_if_lands(kr_ctx *c) {
    spend(ROUTINE);
    uint32_t ar1 = AR1, r6 = R6, r4 = R4;
    R0 = R4;
    SP += 3;                                       /* where the original keeps them; it leaves them there with LEAVE */
    port_call(c, AR1);
    if (LEAVE) return;
    SP -= 3;
    R4 = r4;
    R6 = r6;
    AR1 = ar1;
    if (FLAGS & CARRY) F6 = 1.0f;
}
PORT(8c1036a0, 200000) { see_if_lands(c); }

static void show_list(kr_ctx *c, uint32_t routine, int ducked_counts, unsigned back) {
    spend(ROUTINE);
    if (step_now()) {
        AR0 = --SELF->stack;
        AR1 = *VIEW(uint32_t, AR0);
        spend(back);
    } else if (routine != SHOW_LIST) {
        F6 = 0.0f;
        R4 = *VIEW(uint32_t, AR4++);
        AR1 = *VIEW(uint32_t, AR4++);
        R0 = R4;
    }
    R5 = *VIEW(uint32_t, AR4++);
    if ((int32_t)R5 < 0) {
        port_go_on(c, *VIEW(uint32_t, AR4));
        return;
    }
    frame_go(c, R5);
    if (LEAVE) return;
    int looks = F6 == 0.0f;
    if (!ducked_counts) {                          /* it goes over an opponent who ducks */
        AR0 = SELF->opponent_process;
        R0 = VIEW(struct process, AR0)->doing;
        if (R0 == 0x2001) looks = 0;
    }
    if (looks) {
        see_if_lands(c);
        if (LEAVE) return;
    }
    AR0 = SELF->stack;
    *EDIT(uint32_t, AR0) = AR1;
    SELF->stack = ++AR0;
    process_sleep(1, routine, 1);
}
PORT(8c103520, 210000) { show_list(c, SHOW_LIST, 0, 118); }
PORT(8c103320, 210000) { show_list(c, 0x8C103320u, 1, 91); }
void show_frames(kr_ctx *c, uint32_t list) { AR4 = HALVED(list); show_list(c, 0x8C103320u, 1, 91); }
static void blow_list(kr_ctx *c, uint32_t list) {
    spend(ROUTINE);
    AR4 = HALVED(list);
    F6 = 0.0f;
    R4 = *VIEW(uint32_t, AR4++);
    AR1 = *VIEW(uint32_t, AR4++);
    R0 = R4;
    show_list(c, SHOW_LIST, 0, 118);
}
PORT(8c1034a0, 210000) { blow_list(c, c->r[4]); }
PORT(8c0fa8a0, 210000) { spend(ROUTINE); blow_list(c, 0x8C326438u); }
PORT(8c0fa9c0, 210000) { spend(ROUTINE); blow_list(c, 0x8C326484u); }
PORT(8c0faa20, 210000) { spend(ROUTINE); blow_list(c, 0x8C3264CCu); }
PORT(8c0fa8c0, 150) { spend(ROUTINE); doing_1006(); do_script(c, 0x8C326454u); }
PORT(8c0fa9e0, 150) { spend(ROUTINE); doing_1006(); do_script(c, 0x8C3264A0u); }

/* The arm goes back the way it came, and the move is over. */
static void back_and_over(kr_ctx *c, uint32_t routine) {
    spend(ROUTINE);
    if (step_now()) move_over(c);
    else process_call(c, play_back_from_here, routine, 1);
}
PORT(8c0fa900, 100000) { back_and_over(c, 0x8C0FA900u); }
PORT(8c0fab80, 100000) { back_and_over(c, 0x8C0FAB80u); }
PORT(8c0fac40, 100000) { back_and_over(c, 0x8C0FAC40u); }

/* A knee, or a throw if he is near and the opponent is free. */
#define THROW 0x8C09CA40u
static void knee_script(kr_ctx *c) { do_script(c, 0x8C3264FCu); }
PORT(8c0faa60, 300000) {
    spend(ROUTINE);
    R0 = kodes;
    if (!(R0 & 1)) {
        opponent_in_air();
        if (FLAGS & CARRY) goto knee;
        test_opponent_open();
        if (FLAGS & CARRY) goto knee;
        opponent_holds_back(c);
        if (LEAVE) return;
        if (FLAGS & CARRY) goto knee;
        F0 = apart;
        if (0.7f > F0) {
            port_go_on(c, THROW);
            return;
        }
    }
knee:
    doing(258);
    port_hold(c, knee_script);
    if (!LEAVE) port_go_on(c, THROW);
}
PORT(8c0fab60, 300000) { spend(ROUTINE); port_go_on(c, THROW); }

/* ---- throws --------------------------------------------------------------------------------------------------------------- */

PORT(8c0fad00, 24) { (void)c; spend(ROUTINE); R0 = SELF->spare[3] = 0; }
PORT(8c0fad40, 24) { (void)c; spend(ROUTINE); R0 = SELF->spare[3] = 1; }

/* The opponent is taken hold of, the camera waits for the end, and the script has the rest. */
static void throw_begins(kr_ctx *c, uint32_t frames, uint32_t script) {
    R0 = 8;
    opponent_suffers(c);
    if (LEAVE) return;
    take_hold(c);
    if (LEAVE) return;
    R0 = finish_timer = frames;
    do_script(c, script);
}
PORT(8c0fad80, 65000) { spend(ROUTINE); doing(1282); throw_begins(c, 60, 0x8C326698u); }
PORT(8c0faf00, 65000) { spend(ROUTINE); doing(1282); throw_begins(c, 64, 0x8C3266E4u); }
PORT(8c104660, 65000) { spend(ROUTINE); doing(1282); throw_begins(c, 64, 0x8C32788Cu); }
static void throw_facing(kr_ctx *c, uint32_t frames, uint32_t script) {
    spend(ROUTINE);
    doing(1282);
    face_opponent();
    R0 = finish_timer = frames;
    R0 = 8;
    opponent_suffers(c);
    if (LEAVE) return;
    take_hold(c);
    if (!LEAVE) do_script(c, script);
}
PORT(8c0fb0c0, 65000) { throw_facing(c, 30, 0x8C326730u); }
PORT(8c0fb460, 65000) { throw_facing(c, 40, 0x8C326770u); }

static void hurt(kr_ctx *c, uint32_t reaction, float damage) {
    R0 = reaction;
    opponent_begins(c);
    if (LEAVE) return;
    F0 = damage;
    take_health(c);
}
PORT(8c0faea0, 62000) { spend(ROUTINE); hurt(c, 166, 0.13f); if (!LEAVE) do_script(c, 0x8C3266D8u); }
PORT(8c0fafa0, 62000) { spend(ROUTINE); hurt(c, 89, 0.13f); if (!LEAVE) do_script(c, 0x8C326708u); }
PORT(8c104700, 62000) { spend(ROUTINE); hurt(c, 196, 0.13f); if (!LEAVE) do_script(c, 0x8C3278B8u); }
PORT(8c0fae20, 100) {
    spend(ROUTINE);
    AR0 = SELF->opponent;
    F0 = OBJECT(AR0)->fall = OBJECT(AR6)->fall = 0.015f;
    do_script(c, 0x8C3266B8u);
}
PORT(8c0fb160, 100) {
    spend(ROUTINE);
    AR0 = SELF->opponent;
    OBJECT(AR6)->fall = OBJECT(AR0)->fall = 0.08f;
    F0 = OBJECT(AR6)->velocity.y = OBJECT(AR0)->velocity.y = -0.1f;
    do_script(c, 0x8C326758u);
}
PORT(8c0fb1e0, 100) { script(c, 0x8C326764u); }

#define THROWN 0x8C0FB240u
void jump_back_after(kr_ctx *c) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        R0 = GLOBAL(uint32_t, 0x8C316324u) = 20;
        R0 = 105;
        opponent_begins(c);
        if (LEAVE) return;
        R0 = SELF->doing = 0;
        leap(0.035f, -0.19f, 0.01f);
        process_call(c, play_from_here, THROWN, 1);
        return;
    case 1:
        R0 = finish_timer = 0;
        AR1 = SOMERSAULT;
        R0 = 0;
        object_animate(AR6, AR1, 0);
        show_last_of(c, SOMERSAULT);
        if (LEAVE) return;
        F7 = OBJECT(AR6)->spin.x = 0.3f;
        process_call(c, somersault, THROWN, 2);
        return;
    default:
        move_over(c);
    }
}
PORT(8c0fb240, 62000) { jump_back_after(c); }
PORT(8c0fb200, 63000) { spend(ROUTINE); F0 = 0.19f; take_health(c); if (!LEAVE) jump_back_after(c); }
PORT(8c0fb500, 100000) {
    spend(ROUTINE);
    if (!step_now()) {
        hurt(c, 85, 0.15f);
        if (!LEAVE) process_call(c, play_from_here, 0x8C0FB500u, 1);
        return;
    }
    F0 = 0.008f;
    F1 = -0.02f;
    hop_back(c);
}

/* ---- stances, as steps of others: these return -------------------------------------------------------------------------- */

/* He turns round. */
#define TURNING 0x8C0FB620u
PORT(8c0fb620, 30000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    switch (step) {
    case 0:
        state_clear(1);
        turn_over();
        doing(0x2003);
        AR4 = TURN;
        R1 = 0;
        F0 = 0.5f;
        object_blend();
        break;
    case 1:
        AR4 = OBJECT(AR6)->animation = TURN;
        R0 = 1;
        frame_go(c, 1);
        break;
    case 2:
        R0 = 2;
        frame_go(c, 2);
        break;
    case 3:
        R0 = OBJECT(AR6)->flags ^= MIRRORED;
        R0 = 1;
        frame_go(c, 1);
        break;
    case 4:
        AR4 = own_animations();
        R1 = 0;
        F0 = 0.6f;
        object_blend();
        break;
    default:
        process_return(c);
        return;
    }
    if (!LEAVE) process_sleep(1, TURNING, step + 1);
}
PORT(8c0fb820, 9800) { spend(ROUTINE); doing(0x2004); state_clear(1); AR1 = 0x0014D09C; play_new_back(c); }

static void block_animation(void) {                /* Goro has his own */
    spend(ROUTINE);
    AR1 = 0x0014D315;
    R0 = SELF->character;
    if (R0 != GORO) animation_for(0x0014D159, 0x0014D072);
}
PORT(8c0fba00, 72) { (void)c; block_animation(); }
PORT(8c0fb8a0, 31000) {
    spend(ROUTINE);
    if (step_now()) {
        show_block();
        process_return(c);
        return;
    }
    doing(0x2005);
    state_clear(1);
    block_animation();
    AR4 = AR1;
    R5 = *VIEW(uint32_t, AR4 + 1) - 1;
    F6 = F7 = 0.2f;
    AR5 = 0;
    process_call(c, blend_into, 0x8C0FB8A0u, 1);
}
PORT(8c0fba80, 9800) {
    spend(ROUTINE);
    if (step_now()) {
        process_return(c);
        return;
    }
    doing(0x2002);
    state_clear(1);
    OBJECT(AR6)->animation = animation_for(0x0014D096, 0x0014D027);
    process_call(c, play_from_first, 0x8C0FBA80u, 1);
}
void go_down(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        doing(0x2001);
        animation_for(0x0014D099, 0x0014D024);
        animation_run();
        process_return(c);
        return;
    }
    animation_of_three(0x0014D09C, 0x0014D01E, 0x0014D021);
    OBJECT(AR6)->animation = AR1;
    process_call(c, play_from_first, 0x8C0FBE80u, 1);
}
PORT(8c0fbe80, 9800) { go_down(c); }
PORT(8c0fbe20, 9900) { spend(ROUTINE); doing(0x2010); state_clear(1); go_down(c); }

/* ---- when a round begins or ends ------------------------------------------------------------------------------------------------ */

/* He stands in his own way until the fight begins. */
#define UNTIL_FIGHT 0x8C0FBC20u
static void until_fight(kr_ctx *c) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        AR4 = own_animations();
        F6 = 0.1f;
        R4 = 0;
        process_call(c, blend_to, UNTIL_FIGHT, 1);
        return;
    case 1:
        sway();
        break;
    default:
        R0 = game_phase;
        if (game_phase != 2) {
            R0 = GLOBAL(uint32_t, 0x8C316218u);
            if (!R0) {
                spend(36);
                break;
            }
        }
        next_move(c);
        return;
    }
    process_sleep(1, UNTIL_FIGHT, 2);
}
PORT(8c0fbc20, 30000) { until_fight(c); }
PORT(8c0fbba0, 31000) {
    spend(ROUTINE);
    fighter_ready();
    R0 = SELF->character;
    if (R0 == NOOB_SAIBOT) R0 = REIKO;
    if (R0 == GORO) until_fight(c);
    else do_script(c, 0x8C326794u);
}

/* The loser stands dizzy, until he falls or is finished. */
static void falls_down(kr_ctx *c) {
    spend(ROUTINE);
    fighter_stop(AR6);
    F0 = apart;
    if (F0 > 3.0f) {
        spend(2 * ROUTINE);
        AR0 = AR6;
        object_stop(AR0);
        do_script(c, 0x8C326330u);
        return;
    }
    do_script(c, 0x8C32631Cu);
}
PORT(8c0fa540, 250) { falls_down(c); }
PORT(8c0fa5c0, 200) { spend(2 * ROUTINE); AR0 = AR6; object_stop(AR0); do_script(c, 0x8C326330u); }
static void dizzy(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        process_sleep(3, DIZZY, 1);
        return;
    }
    spend(ROUTINE);
    R0 = no_blows;
    if (no_blows) falls_down(c);
    else dizzy(c);
}
PORT(8c0fa680, 400) { dizzy(c); }
PORT(8c0fa6e0, 400) {
    spend(ROUTINE);
    R0 = no_blows;
    if (no_blows) falls_down(c);
    else dizzy(c);
}
static void becomes_dizzy(kr_ctx *c) {
    spend(ROUTINE);
    F0 = 0.0f;
    SELF->damage = 0.0f;
    SELF->blows = 0;
    doing(0x1009);
    animation_runs(0x0014CDBA);
    dizzy(c);
}
PORT(8c0fa600, 400) { becomes_dizzy(c); }
PORT(8c0fa4c0, 700) {
    spend(ROUTINE);
    face_opponent();
    state_set(8);
    find_winner();
    if (R0 == GLOBAL(uint32_t, 0x8C3369A0u)) becomes_dizzy(c);
    else falls_down(c);
}

/* The winner: his weapon stays with him. */
#define WINS 0x8C0FA100u
PORT(8c0fa100, 200000) {
    spend(ROUTINE);
    if (!step_now()) {
        shinnok_again(c);
        if (LEAVE) return;
        R0 = kodes;
        if (R0 & 16) {
            sway();
            process_sleep(120, WINS, 1);
            return;
        }
    }
    spend(ROUTINE);
    OBJECT(AR6)->flags &= ~(uint32_t)HIDDEN;
    fighter_stop(AR6);
    GLOBAL(uint8_t, 0x8C33697Cu) = 1;
    script(c, 0x8C3272E8u);
}

/* ---- blows that can be followed up -------------------------------------------------------------------------------------------------- */

/* When one of these lands, a player can press another button for the next blow of a row, and the computer goes on by
 * itself. */
static void lands(kr_ctx *c, ref moves) {
    AR0 = moves;
    set_moves();
    state_set(0x200);
    after_move(c);
}
static void high_kick_lands(kr_ctx *c) { lands(c, 0x000C9DFB); }
#define HIGH_KICK 0x8C0FC4C0u
PORT(8c0fc4c0, 300000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        R0 = 38;
        try_blow(c, BLOWS_2);
        if (LEAVE) return;
        if (!(FLAGS & CARRY)) {
            process_call(c, play_from_next, HIGH_KICK, 5);
            return;
        }
        F0 = 0.4f;
        R1 = 40;
        empty_run_meter();
        port_hold(c, high_kick_lands);
        if (!LEAVE) process_call(c, play_from_next, HIGH_KICK, 1);
        return;
    case 1:
        process_sleep(2, HIGH_KICK, 2);
        return;
    case 2:
        if (!is_human(AR6)) {
            script_as(c, 256, 0x8C3263B8u);
            return;
        }
        process_call(c, play_back, HIGH_KICK, 3);
        return;
    case 3:
        fighter_free(c);
        if (LEAVE) return;
        AR4 = own_animations();
        F6 = 0.1f;
        R4 = 0;
        process_call(c, blend_to, HIGH_KICK, 4);
        return;
    case 4:
        next_move(c);
        return;
    default:
        do_script(c, 0x8C326A94u);
    }
}
static void high_punch_lands(kr_ctx *c) { lands(c, 0x000C9DEF); }
#define HIGH_PUNCH 0x8C0FC920u
PORT(8c0fc920, 300000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        opponent_doing();
        if (R0 != 0x2001 && R0 != 262 && R0 != 263) {
            R0 = 16;
            try_blow(c, BLOWS_1);
            if (LEAVE) return;
            if (FLAGS & CARRY) {
                port_hold(c, high_punch_lands);
                if (!LEAVE) process_call(c, play_from_next, HIGH_PUNCH, 1);
                return;
            }
        }
        break;
    case 1:
        process_sleep(2, HIGH_PUNCH, 2);
        return;
    case 2:
        if (!is_human(AR6)) script_as(c, 256, 0x8C3263B8u);
        else process_sleep(6, HIGH_PUNCH, 3);
        return;
    case 4:
        process_sleep(2, HIGH_PUNCH, 5);
        return;
    case 3:
    case 5:
        R0 = 8;
        OBJECT(AR6)->frame = 8;
        process_call(c, play_back_from_here, HIGH_PUNCH, 6);
        return;
    default:
        move_over(c);
        return;
    }
    play_from_list(c, SOUNDS_2, 111);
    if (!LEAVE) process_call(c, play_from_next, HIGH_PUNCH, 4);
}
static void punch_lands(kr_ctx *c) { lands(c, 0x000C9DF5); }
static void play_and_over(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) move_over(c);
    else process_call(c, play_from_next, 0x8C0FCF80u, 1);
}
PORT(8c0fcf80, 100000) { play_and_over(c); }
PORT(8c0fce80, 200000) {
    spend(ROUTINE);
    if (!step_now()) {
        R0 = 16;
        try_blow(c, BLOWS_1);
        if (LEAVE) return;
        if (FLAGS & CARRY) {
            port_hold(c, punch_lands);
            if (!LEAVE) process_sleep(3, 0x8C0FCE80u, 1);
            return;
        }
    }
    play_and_over(c);
}
static void near_high_punch(kr_ctx *c) {           /* each character has one of three */
    spend(ROUTINE);
    doing(264);
    R0 = SELF->character;
    AR0 = *VIEW(uint32_t, 0x000C9D4Cu + R0);
    OBJECT(AR6)->animation = AR0;
    R0 = 0;
    OBJECT(AR6)->frame = 0;
    test_opponent_open();
    if (!(FLAGS & CARRY)) OBJECT(AR6)->frame = (int32_t)(R0 = 4);
    do_script(c, 0x8C326AA0u);
}
PORT(8c0fc860, 150) { near_high_punch(c); }
PORT(8c0fcc80, 900) { spend(ROUTINE); R4 = 0x80002; do_move(c); }
PORT(8c0fccc0, 900) { spend(ROUTINE); R4 = 0x80003; do_move(c); }
PORT(8c0fcd00, 900) { spend(ROUTINE); R4 = 0x80000; do_move(c); }
PORT(8c0fcd40, 900) { spend(ROUTINE); R4 = 0x80001; do_move(c); }
PORT(8c103d20, 900) { spend(ROUTINE); R4 = 0x80004; do_move(c); }
PORT(8c103d60, 900) { spend(ROUTINE); R4 = 0x80000; do_move(c); }
PORT(8c103da0, 900) { spend(ROUTINE); R4 = 0x80001; do_move(c); }
PORT(8c0fa0c0, 900) { spend(ROUTINE); R4 = 0x20012; do_move(c); }

/* With a weapon he does what it can do instead: its data has a routine for each button. */
static void with_weapon(kr_ctx *c, unsigned button) {
    interrupt_opponent(c);
    if (LEAVE) return;
    AR0 = R4;
    AR0 = VIEW(uint32_t, AR0)[3];
    AR0 = VIEW(uint32_t, AR0)[button];
    port_go_on(c, AR0);
}
static void weapon_blow(kr_ctx *c) { spend(ROUTINE); with_weapon(c, 0); }
static int armed(void) { R4 = SELF->weapon; return R4 != 0; }
static void low_punch(kr_ctx *c);
PORT(8c0fd1e0, 63000) { weapon_blow(c); }
PORT(8c0fcd80, 63000) {
    spend(ROUTINE);
    fighter_stand(AR6);
    if (armed()) {
        weapon_blow(c);
        return;
    }
    R0 = SELF->character;
    AR0 = *VIEW(uint32_t, R0 + 0x000C9D64u);
    port_go_on(c, AR0);
}
PORT(8c0fd040, 63000) {
    spend(ROUTINE);
    fighter_stand(AR6);
    if (armed()) {
        weapon_blow(c);
        return;
    }
    opponent_in_air();
    if (!(FLAGS & CARRY)) {
        F0 = apart;
        if (!(F0 > 0.8f)) {
            near_high_punch(c);
            return;
        }
    }
    high_punch(c);
}
static void weapon_or_high_punch(kr_ctx *c) {
    if (armed()) weapon_blow(c);
    else high_punch(c);
}
PORT(8c0fd100, 63000) { spend(ROUTINE); fighter_stand(AR6); weapon_or_high_punch(c); }

/* The opponent takes a row of blows, he is on the ground, and down is held: an uppercut. In some arenas that ends the
 * fight, when the opponent stands dizzy: he flies into something. */
#define FATAL_1 0x8C0F78C0u
#define FATAL_2 0x8C0F7980u
static void uppercut(kr_ctx *c) {
    spend(ROUTINE);
    int may = (AR7 == fighter_1_process && character_1 != GORO) || (AR7 == fighter_2_process && character_2 != GORO);
    if (may && GLOBAL(uint32_t, 0x8C336228u)) {
        if (the_arena == 8) {
            may_finish();
            if (FLAGS & CARRY) {
                port_go_on(c, FATAL_1);
                return;
            }
        } else {
            may_finish();
            if (FLAGS & CARRY && 1.0f > apart) {
                port_go_on(c, FATAL_2);
                return;
            }
        }
    }
    doing(265);
    do_script(c, 0x8C326C28u);
}
PORT(8c0fdda0, 300) { uppercut(c); }
static int wants_uppercut(void) {
    opponent_blows();
    if ((int32_t)R0 <= 1) return 0;
    own_height();
    if (F0 > 0.5f) return 0;
    test_down_held();
    return FLAGS & CARRY;
}
static void maybe_uppercut(kr_ctx *c) {
    spend(ROUTINE);
    opponent_doing();
    if (R0 == 0x4004) {
        own_height();
        if (F0 > 0.5f) return;
        test_down_held();
        if (!(FLAGS & CARRY)) return;
    } else if (!wants_uppercut()) {
        return;
    }
    uppercut(c);
}
PORT(8c0fd240, 2000) { port_hold(c, maybe_uppercut); }
PORT(8c0fd160, 63000) {
    spend(ROUTINE);
    fighter_stand(AR6);
    port_hold(c, maybe_uppercut);
    if (!LEAVE) weapon_or_high_punch(c);
}
static void sweep_script(kr_ctx *c) { script(c, 0x8C3269DCu); }
PORT(8c0fbe00, 100) { sweep_script(c); }
static void maybe_low(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        move_over(c);
        return;
    }
    if (wants_uppercut()) process_call(c, sweep_script, 0x8C0FD2E0u, 1);
}
PORT(8c0fd2e0, 200000) { maybe_low(c); }
static void stands_and_kicks(kr_ctx *c) { spend(ROUTINE); fighter_stand(AR6); high_kick(c); }
PORT(8c0fd440, 1500) { stands_and_kicks(c); }
PORT(8c0fd400, 200000) { spend(ROUTINE); fighter_stand(AR6); port_hold(c, maybe_low); if (!LEAVE) stands_and_kicks(c); }
PORT(8c0fd480, 200000) {
    spend(ROUTINE);
    fighter_stand(AR6);
    port_hold(c, maybe_low);
    if (LEAVE) return;
    holds_back();
    if (FLAGS & CARRY) script_as(c, 269, 0x8C327150u);
    else go_into(c, 5);
}
PORT(8c0fd5a0, 1200) { spend(ROUTINE); fighter_stand(AR6); low_kick(c); }
static void test_followed(void) { spend(ROUTINE); R2 = OBJECT(AR6)->state; set_flag(CARRY, (R2 & 0x200) != 0); }
PORT(8c0fd5e0, 24) { (void)c; test_followed(); }
PORT(8c0fd500, 100000) {
    spend(ROUTINE);
    if (armed()) with_weapon(c, 1);
    else low_punch(c);
}

/* ---- throwing, from near ------------------------------------------------------------------------------------------------------------- */

/* Low punch throws an opponent who is near and free: he stands, does not hold the stick away, and is not at one of
 * several moves. One of the kodes forbids it. */
enum { NO_THROWS = 1 };
#define THROW_HIGH 0x8C09E1A0u
static void maybe_throw(kr_ctx *c) {
    spend(ROUTINE);
    F0 = apart;
    if (F0 > 0.7f) return;
    opponent_in_air();
    if (FLAGS & CARRY) return;
    opponent_holds_back(c);
    if (LEAVE || FLAGS & CARRY) return;
    R0 = kodes;
    if (R0 & NO_THROWS) return;
    R0 = OBJECT(AR6)->state;
    if (R0 & 0x200) return;
    test_opponent_open();
    if (FLAGS & CARRY) return;
    uint32_t does = opponent_doing();
    static const uint16_t not[] = {266, 267, 256, 258, 270, 273, 274, 275};
    for (unsigned i = 0; i < sizeof not / sizeof not[0]; i++)
        if (does == not[i]) return;
    port_go_on(c, THROW_HIGH);
}
void may_throw(kr_ctx *c) { port_hold(c, maybe_throw); }
PORT(8c0fee60, 100000) { may_throw(c); }
static void low_punch(kr_ctx *c) {
    spend(ROUTINE);
    if (GLOBAL(uint32_t, 0x8C336224u)) {
        may_finish();
        if (FLAGS & CARRY) {
            port_go_on(c, 0x8C0F7720u);
            return;
        }
    }
    state_clear(1);
    may_throw(c);
    if (LEAVE) return;
    doing(267);
    R0 = SELF->spare[6] = 257;
    do_script(c, 0x8C326C6Cu);
}
PORT(8c0fef80, 100000) { low_punch(c); }

/* ---- the high punch: up to four of them ---------------------------------------------------------------------------------------------------- */

/* A player presses the button again while one is on. Each side has a count of that. */
enum { AGAIN_1 = 0x000C8FB4, AGAIN_2 = 0x000C8FB6, LOW_AGAIN_1 = 0x000C8FB5, LOW_AGAIN_2 = 0x000C8FB7 };
static void again_at(ref first, ref second) { spend(ROUTINE); AR1 = second; AR2 = fighter_1; AR0 = AR6 == AR2 ? first : second; }
PORT(8c0fee00, 24) { (void)c; again_at(AGAIN_1, AGAIN_2); }
PORT(8c0ff300, 24) { (void)c; again_at(LOW_AGAIN_1, LOW_AGAIN_2); }
static void take_again(void) {                     /* zero is set if he did not */
    R1 = 0;
    R0 = *VIEW(uint32_t, AR0);
    *EDIT(uint32_t, AR0) = 0;
    set_flag(ZERO, !R0);
}
void pressed_again(kr_ctx *c) {
    spend(ROUTINE);
    if (round_is_over(c)) return;
    again_at(AGAIN_1, AGAIN_2);
    take_again();
}
PORT(8c0fed80, 2000) { pressed_again(c); }
static void not_again(void) { spend(ROUTINE); R0 = 0; set_flag(ZERO, 1); }
PORT(8c0ff360, 24) { (void)c; not_again(); }
PORT(8c0ff240, 2000) {
    spend(ROUTINE);
    if (round_is_over(c)) return;
    if (!looks_at_opponent()) {
        not_again();
        return;
    }
    again_at(LOW_AGAIN_1, LOW_AGAIN_2);
    take_again();
}

/* Does this one land? R4 is 1 if one has: each hits once. */
static void punch_once(kr_ctx *c) {
    spend(ROUTINE);
    if (R4) return;
    opponent_doing();
    AR0 = SELF->opponent_process;
    R0 = VIEW(struct process, AR0)->spare[3];
    if (R0 == 1) return;
    uint32_t r4 = R4;
    R0 = 0;
    try_blow(c, BLOWS_1);
    if (LEAVE) return;
    R4 = r4;
    if (FLAGS & CARRY) R4 = 1;
}
PORT(8c0ff0c0, 200000) { punch_once(c); }
PORT(8c0ff180, 200000) {
    spend(ROUTINE);
    uint32_t does = opponent_doing();
    if (does == 0x2001 || does == 262 || does == 263) return;
    if (does == 268) {
        AR0 = SELF->opponent;
        R0 = (uint32_t)OBJECT(AR0)->frame;
        if ((int32_t)R0 <= 4) return;
    } else if (does == 258) {
        AR0 = SELF->opponent_process;
        R0 = VIEW(struct process, AR0)->spare[3];
        if (R0 == 1) return;
    }
    R0 = 1;
    try_blow(c, BLOWS_1);
}

/* One arm, and then the other as long as he presses again. The pictures: up to 7, three that can hit, and back. */
#define HIGH_PUNCHES 0x8C0FE460u
enum { ONE_ARM = 0x0014D10B, BOTH_ARMS = 0x0014D10E };
static void punch_picture(kr_ctx *c, uint32_t frame, uint32_t next, int first) {
    if (first) R4 = 0;
    R5 = frame;
    frame_go(c, frame);
    if (LEAVE) return;
    punch_once(c);
    if (!LEAVE) process_sleep(1, HIGH_PUNCHES, next);
}
/* Another one, if he pressed again and still looks at the opponent. SPENT is what it costs when the round is over. */
static int another(kr_ctx *c, unsigned spent) {
    pressed_again(c);
    if (LEAVE) spend(spent);
    if (LEAVE || FLAGS & ZERO) return 0;
    looks_at_opponent();
    return FLAGS & CARRY;
}

static void high_punches(kr_ctx *c) {
    uint32_t step = step_now();
    uint32_t frames = 0;                           /* of what plays before the next step */
    switch (step) {
    case 0:
        doing(266);
        R0 = SELF->spare[6] = 256;
        state_clear(1);
        pressed_again(c);
        if (LEAVE) return;
        play_from_list(c, SOUNDS_1, 10);
        if (LEAVE) return;
        R0 = 0;
        OBJECT(AR6)->frame = 0;
        AR5 = OBJECT(AR6)->animation = ONE_ARM;
        R5 = 8;
        process_call(c, play_new_frames, HIGH_PUNCHES, 1);
        return;
    case 1: case 5: case 13:
        punch_picture(c, 8, step + 1, 1);
        return;
    case 2: case 6: case 14:
        punch_picture(c, 9, step + 1, 0);
        return;
    case 3: case 7: case 15:
        punch_picture(c, 10, step + 1, 0);
        return;
    case 9:
        punch_picture(c, 17, 10, 1);
        return;
    case 10:
        punch_picture(c, 18, 11, 0);
        return;
    case 11:
        punch_picture(c, 17, 12, 0);
        return;
    case 4: case 12:
        if (another(c, 0)) {
            play_from_list(c, SOUNDS_1, 10);
            if (LEAVE) return;
            R0 = step == 4 ? 1 : 2;
            OBJECT(AR6)->frame = (int32_t)R0;
            AR5 = OBJECT(AR6)->animation = BOTH_ARMS;
            R5 = 7;
            process_call(c, step == 4 ? play_new_frames : play_until, HIGH_PUNCHES, step + 1);
            return;
        }
        if (LEAVE) return;
        doing_1006();
        R0 = 11;
        OBJECT(AR6)->frame = 11;
        AR5 = OBJECT(AR6)->animation = ONE_ARM;
        frames = 5;
        break;
    case 8: case 16:
        if (another(c, 110)) {
            play_from_list(c, SOUNDS_1, 10);
            if (LEAVE) return;
            R5 = 16;
            process_call(c, play_until, HIGH_PUNCHES, 9);
            return;
        }
        if (LEAVE) return;
        doing_1006();
        frames = 3;
        break;
    case 17:
        opponent_in_air();
        if (FLAGS & CARRY) state_clear(1);
        process_call(c, play_from_here, HIGH_PUNCHES, 18);
        return;
    default:
        move_over(c);
        return;
    }
    R5 = frames;
    process_call(c, play_new_frames, HIGH_PUNCHES, frames == 5 ? 17 : 19);
}
PORT(8c0fe460, 400000) {
    spend(ROUTINE);
    if (GLOBAL(uint32_t, 0x8C336220u)) {
        may_finish();
        if (FLAGS & CARRY) {
            port_go_on(c, 0x8C0F7740u);
            return;
        }
    }
    high_punches(c);
}

/* ---- kicks and other blows from the ground ----------------------------------------------------------------------------------------------- */

#define DUCKED_LOW_PUNCH 0x8C0FC120u
PORT(8c0fc120, 200000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        R0 = SELF->spare[6] = 259;
        doing(263);
        OBJECT(AR6)->animation = animation_for(0x0014D09F, 0x0014D036);
        R0 = 2;
        OBJECT(AR6)->frame = 2;
        process_call(c, play_three, DUCKED_LOW_PUNCH, 1);
        return;
    case 1:
        play_from_list(c, SOUNDS_2, 27);
        if (!LEAVE) process_call(c, play_from_here, DUCKED_LOW_PUNCH, 2);
        return;
    case 2:
        opponent_doing();
        if (R0 != 0x2011) {
            R0 = 3;
            try_blow(c, BLOWS_1);
            if (LEAVE) return;
        }
        doing_1006();
        process_sleep(FLAGS & CARRY ? 4 : 1, DUCKED_LOW_PUNCH, 3);
        return;
    case 3:
        process_call(c, play_back, DUCKED_LOW_PUNCH, 4);
        return;
    default:
        process_return(c);
    }
}
PORT(8c0fc040, 200000) {
    spend(ROUTINE);
    if (step_now()) {
        do_script(c, 0x8C326A50u);
        return;
    }
    opponent_doing();
    if (R0 != 0x2011) {
        R0 = 23;
        try_blow(c, BLOWS_2);
        if (LEAVE) return;
    }
    doing_1006();
    process_sleep(FLAGS & CARRY ? 4 : 1, 0x8C0FC040u, 1);
}
#define NEAR_KICK 0x8C0FC3A0u
PORT(8c0fc3a0, 9800) {
    spend(ROUTINE);
    if (!step_now()) {
        doing(259);
        R0 = SELF->spare[6] = 38;
        test_opponent_open();
        if (FLAGS & CARRY) {
            animation_waits(0x0014D141);
            R5 = 4;
            process_call(c, play_from_first_until, NEAR_KICK, 1);
            return;
        }
    }
    do_script(c, 0x8C326A5Cu);
}

/* The knee: three pictures that can hit, and then a few times up and down again. */
#define KNEE 0x8C0FDEC0u
PORT(8c0fdec0, 300000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        process_sleep(1, KNEE, 1);
        return;
    case 1:
        R5 = 3;
        break;
    case 2:
        if (--R5) {
            spend(83);
            break;
        }
        doing_1006();
        R4 = 3;
        R5 = 6;
        process_call(c, play_back_until, KNEE, 3);
        return;
    case 3:
        R5 = 8;
        process_call(c, play_until, KNEE, 4);
        return;
    case 4:
        if (--R4) {
            spend(100);
            R5 = 6;
            process_call(c, play_back_until, KNEE, 3);
        } else {
            process_call(c, play_from_here, KNEE, 5);
        }
        return;
    case 6:
        R5 = 6;
        process_call(c, play_back_until, KNEE, 7);
        return;
    case 7:
        if (--R4) {
            spend(104);
            R5 = 8;
            process_call(c, play_until, KNEE, 6);
        } else {
            process_call(c, play_from_here, KNEE, 8);
        }
        return;
    default:
        move_over(c);
        return;
    }
    frame_go_next(c);
    if (LEAVE) return;
    uint32_t r5 = R5;
    opponent_doing();
    if (R0 != 0x2001) {
        R0 = 2;
        test_followed();
        if (FLAGS & CARRY) R0 = 6;
        try_blow(c, BLOWS_1);
        if (LEAVE) return;
    }
    R5 = r5;
    if (!(FLAGS & CARRY)) {
        process_sleep(1, KNEE, 2);
        return;
    }
    doing_1006();                                  /* it hit: he does it more often, if that was not blocked */
    R4 = R7 == 1 ? 2 : 8;
    test_followed();
    if (FLAGS & CARRY) R4 = 1;
    R5 = 8;
    process_call(c, play_until, KNEE, 6);
}

/* The sweep. A sound comes a little later, from a process of its own. */
PORT(8c100d40, 100200) {
    spend(ROUTINE);
    if (!step_now()) {
        process_sleep(14, 0x8C100D40u, 1);
        return;
    }
    play_from_list(c, SOUNDS_2, 28);
    if (!LEAVE) process_end();
}
PORT(8c100dc0, 8100) { spend(ROUTINE); doing(268); process_start(0x8C100D40u, 38); do_script(c, 0x8C3270A4u); }

/* Several pictures in a row can hit; the first that does is the end of it. */
static int hits_now(kr_ctx *c, uint32_t blow) {
    frame_go_next(c);
    if (LEAVE) return 0;
    R0 = blow;
    try_blow(c, BLOWS_2);
    return !LEAVE && FLAGS & CARRY;
}
static void after_sweep(kr_ctx *c) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        doing_1006();
        process_sleep(1, 0x8C100FE0u, 1);
        return;
    case 1:
        process_call(c, play_from_next, 0x8C100FE0u, 2);
        return;
    default:
        move_over(c);
    }
}
PORT(8c100fe0, 100000) { after_sweep(c); }
static void two_chances(kr_ctx *c, uint32_t blow, uint32_t routine) {
    spend(ROUTINE);
    uint32_t step = step_now();
    int hit = hits_now(c, blow);
    if (LEAVE) return;
    if (!hit && !step) process_sleep(1, routine, 1);
    else after_sweep(c);
}
PORT(8c100e20, 200000) { two_chances(c, 36, 0x8C100E20u); }
PORT(8c100f00, 200000) { two_chances(c, 35, 0x8C100F00u); }

/* The roundhouse. R7 says how the last blow landed (blows.c). */
#define AFTER_ROUNDHOUSE 0x8C101520u
static void after_roundhouse(kr_ctx *c) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        doing_1006();
        AR0 = SELF->stack;
        *EDIT(uint32_t, AR0) = R7;
        SELF->stack = ++AR0;
        process_call(c, play_from_here, AFTER_ROUNDHOUSE, 1);
        return;
    case 1:
        AR0 = --SELF->stack;
        R7 = *VIEW(uint32_t, AR0);
        if ((int32_t)R7 <= 1) {
            move_over(c);
            return;
        }
        sway();
        process_sleep(28, AFTER_ROUNDHOUSE, 2);
        return;
    default:
        next_move(c);
    }
}
PORT(8c101520, 100000) { after_roundhouse(c); }
static void three_chances(kr_ctx *c, uint32_t blow, uint32_t routine) {
    spend(ROUTINE);
    uint32_t step = step_now();
    int hit = hits_now(c, blow);
    if (LEAVE) return;
    if (!hit && step < 2) process_sleep(1, routine, step + 1);
    else after_roundhouse(c);
}
PORT(8c101200, 200000) { three_chances(c, 33, 0x8C101200u); }
PORT(8c1013e0, 200000) { three_chances(c, 34, 0x8C1013E0u); }
/* In a row of blows the script comes back, for the pictures that can hit. */
static void script_a(kr_ctx *c) { do_script(c, 0x8C3271CCu); }
static void script_b(kr_ctx *c) { do_script(c, 0x8C32720Cu); }
PORT(8c101160, 200000) {
    spend(ROUTINE);
    R0 = OBJECT(AR6)->state;
    if (!(R0 & 0x200)) {
        do_script(c, 0x8C3271E0u);
        return;
    }
    port_hold(c, script_a);
    if (!LEAVE) three_chances(c, 33, 0x8C101200u);
}
PORT(8c101340, 200000) {
    spend(ROUTINE);
    R0 = OBJECT(AR6)->state;
    if (!(R0 & 0x200)) {
        do_script(c, 0x8C327220u);
        return;
    }
    port_hold(c, script_b);
    if (!LEAVE) three_chances(c, 34, 0x8C1013E0u);
}

/* The low punch with a weapon, and what only a weapon can do. */
PORT(8c0fe320, 700000) {
    spend(ROUTINE);
    R0 = SELF->weapon;
    if (R0) {
        R4 = 0x2000D;
        do_move(c);
        return;
    }
    happens_now(14);
    R0 = OBJECT(AR6)->state;
    if (R0 & 0x200) {
        port_go_on(c, 0x8C13DA40u);
        return;
    }
    doing(0x1004);
    do_script(c, 0x8C326C44u);
}
PORT(8c0fe400, 600000) {
    spend(ROUTINE);
    arm(c);
    if (LEAVE) return;
    no_moves();
    do_script(c, 0x8C326C58u);
}
PORT(8c0f9580, 100000) {
    spend(ROUTINE);
    state_set(0x20);
    state_set(0x40);
    fighter_stop(AR6);
    shake(6);
    play_from_list(c, SOUNDS_2, 25);
    if (LEAVE) return;
    process_start(0x8C081AE0u, 134);
    EDIT(struct process, AR0)->ar6 = AR6;
    wait_forever();
}

/* ---- the end of a move ----------------------------------------------------------------------------------------------------------------------------- */

/* He goes over into standing, and may begin something else before he is there. */
#define GOES_OVER 0x8C101820u
static void go_over(kr_ctx *c) {
    spend(ROUTINE);
    R0 = R7;
    R1 = 0;
    object_blend();
    if (is_human(AR6)) {
        port_go_on(c, GOES_OVER);
    } else {
        stack_push(GOES_OVER);
        look_and_go_on(c);
    }
}
PORT(8c101780, 29000) { go_over(c); }
PORT(8c101820, 300000) {
    spend(ROUTINE);
    if (!step_now()) {
        test_block_held();
        if (FLAGS & CARRY) {
            port_go_on(c, 0x8C0E6560u);
            return;
        }
        by_stick(c, 0x8C327234u);
        if (!LEAVE) process_sleep(1, GOES_OVER, 1);
        return;
    }
    F7 = F7 + 0.2f;
    if (F7 > 1.0f) next_move(c);
    else go_over(c);
}
void move_over(kr_ctx *c) {
    spend(ROUTINE);
    doing(0x200B);
    fighter_stand(AR6);
    if (round_is_over(c)) return;
    fighter_free(c);
    if (LEAVE) return;
    if (!is_human(AR6)) forget_seen();
    AR4 = own_animations();
    F7 = 0.2f;
    go_over(c);
}
PORT(8c1016a0, 300000) { move_over(c); }

/* The computer thinks of something, a player stands. Whoever is none of the two is only there to fall. */
void next_move(kr_ctx *c) {
    spend(ROUTINE);
    fighter_free(c);
    if (LEAVE) return;
    if (AR6 != fighter_1 && AR6 != fighter_2) {
        falls_down(c);
        return;
    }
    AR2 = REF(0x8C3361A0u);
    AR1 = AR6 == fighter_1 ? REF(0x8C33619Cu) : AR2;
    R0 = *VIEW(uint32_t, AR1);
    if (R0) stand_anew(c);
    else drone_begins(c);
}
PORT(8c1029a0, 300000) { next_move(c); }

/* Hit in the air, or after a throw: he hops back, R0 is how fast he falls and R1 how he goes up. */
#define HOP_BACK 0x8C11A580u
enum { HOPS = 0x0014D135 };
void hop_back(kr_ctx *c) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        OBJECT(AR6)->fall = F0;
        doing(0x1005);
        OBJECT(AR6)->velocity.y = F1;
        face_opponent();
        AR5 = OBJECT(AR6)->animation = HOPS;
        R0 = 7;
        OBJECT(AR6)->frame = 7;
        break;
    case 1:
        he_in_air();
        if (!(FLAGS & CARRY)) {
            R0 = 18;
            OBJECT(AR6)->frame = 18;
            AR5 = OBJECT(AR6)->animation = HOPS;
            process_call(c, play_from_here, HOP_BACK, 2);
            return;
        }
        spend(54);
        break;
    default:
        move_over(c);
        return;
    }
    R0 = (uint32_t)OBJECT(AR6)->frame;
    if ((int32_t)R0 <= 17) frame_run(c);
    if (!LEAVE) process_sleep(1, HOP_BACK, 1);
}
PORT(8c11a580, 100000) { hop_back(c); }
