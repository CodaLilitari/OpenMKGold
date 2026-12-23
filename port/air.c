/* Jumps, and the blows a fighter can do in the air.
 *
 * Heights are negative: up is less. While he is in the air a hook runs for him every frame, for the sounds and for the
 * computer's choice of what to do there.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

/* ---- blows from the air ---------------------------------------------------------------------------------------------------------------------- */

/* A list of six: how many frames, the blow, the routine that tries it, and where to go on when it lands, when he is on
 * the ground, and when neither has come. */
struct tries { uint32_t frames, blow, tries, landed, grounded, over; };
#define TRYING 0x8C102AC0u
#define lazy_blows GLOBAL(uint32_t, 0x8C21FD58u)   /* the number of frames is left to the routine */
static void try_from_air(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        R5 = VIEW(struct tries, AR4)->frames;
    } else {
        he_in_air();
        if (!(FLAGS & CARRY)) {
            doing_1006();
            AR0 = VIEW(struct tries, AR4)->grounded;
            port_go_on(c, AR0);
            return;
        }
        if (!--R5) {
            AR4 += 5;
            port_go_on(c, *VIEW(uint32_t, AR4));
            return;
        }
        spend(99);
    }
    R0 = VIEW(struct tries, AR4)->blow;
    AR0 = VIEW(struct tries, AR4)->tries;
    R3 = lazy_blows;
    if (!lazy_blows) stack_push(R5);
    stack_push(AR4);
    port_call(c, AR0);
    if (LEAVE) return;
    AR4 = stack_pop();
    R5 = stack_pop();
    if (FLAGS & CARRY) {
        doing_1006();
        AR0 = VIEW(struct tries, AR4)->landed;
        port_go_on(c, AR0);
        return;
    }
    process_sleep(1, TRYING, 1);
}
PORT(8c102ac0, 200000) { try_from_air(c); }
void tries_from_air(kr_ctx *c, uint32_t list) { AR4 = HALVED(list); try_from_air(c); }
PORT(8c0fd6c0, 200000) { spend(ROUTINE); tries_from_air(c, 0x8C326BBCu); }
PORT(8c0ff3e0, 200000) { spend(ROUTINE); tries_from_air(c, 0x8C326DC4u); }
PORT(8c0ff540, 200000) { spend(ROUTINE); tries_from_air(c, 0x8C326E08u); }
PORT(8c0ff6a0, 200000) { spend(ROUTINE); tries_from_air(c, 0x8C326E4Cu); }

/* He comes down: in a flight like this the hooks do the rest. */
#define LANDS 0x8C0FF820u
static void lands_here(kr_ctx *c, uint32_t routine) {      /* plays the landing, and the move is over */
    spend(ROUTINE);
    if (step_now()) move_over(c);
    else process_call(c, landing, routine, 1);
}
static void comes_down(kr_ctx *c) {
    spend(ROUTINE);
    if (is_human(AR6)) {
        lands_here(c, 0x8C0FF880u);
    } else {
        stack_push(0x8C0FF880u);
        look_and_go_on(c);
    }
}
PORT(8c0ff820, 120000) { comes_down(c); }
PORT(8c0ff880, 120000) { lands_here(c, 0x8C0FF880u); }
PORT(8c0fb000, 120000) { lands_here(c, 0x8C0FB000u); }
PORT(8c0fd7a0, 120000) { lands_here(c, 0x8C0FD7A0u); }
PORT(8c0fd860, 120000) { lands_here(c, 0x8C0FD860u); }
PORT(8c0ff480, 120000) { lands_here(c, 0x8C0FF480u); }
PORT(8c0ff5e0, 120000) { lands_here(c, 0x8C0FF5E0u); }
PORT(8c0ff740, 120000) { lands_here(c, 0x8C0FF740u); }
PORT(8c0ffb20, 120000) { lands_here(c, 0x8C0FFB20u); }
PORT(8c0ffcc0, 120000) { lands_here(c, 0x8C0FFCC0u); }
PORT(8c0ffe60, 120000) { lands_here(c, 0x8C0FFE60u); }

/* What the opponent's process begins again with when he lands on him. */
#define ON_HIM 0x8C0FF940u
PORT(8c0ff940, 200) {
    (void)c;
    spend(ROUTINE);
    ref ar0 = AR0, ar1 = AR1;
    AR0 = AR1;
    AR1 = LANDS;
    spend(ROUTINE);
    process_restart();
    AR1 = ar1;
    AR0 = ar0;
}
static void on_landing(void) { spend(ROUTINE); SELF->on_landing = ON_HIM; }
PORT(8c0a81a0, 24) { spend(ROUTINE); SELF->on_landing = c->r[4]; }
static void air_script(kr_ctx *c, uint32_t script) { on_landing(); do_script(c, script); }
PORT(8c0ff420, 200) { spend(ROUTINE); state_clear(1); air_script(c, 0x8C326DDCu); }
PORT(8c0ff580, 200) { spend(ROUTINE); state_clear(1); air_script(c, 0x8C326E20u); }
PORT(8c0ff6e0, 200) { spend(ROUTINE); state_clear(1); air_script(c, 0x8C326E64u); }
PORT(8c0ffae0, 200) { spend(ROUTINE); air_script(c, 0x8C326F28u); }
PORT(8c0ffc80, 200) { spend(ROUTINE); air_script(c, 0x8C326F64u); }
PORT(8c0ffe20, 200) { spend(ROUTINE); air_script(c, 0x8C326FA0u); }
PORT(8c1000a0, 200) { spend(ROUTINE); air_script(c, 0x8C327004u); }
PORT(8c100be0, 200) { spend(ROUTINE); air_script(c, 0x8C327074u); }

/* He straightens up out of a turn in the air. */
static void straighten(void) {
    spend(ROUTINE);
    object_stop_turning(AR6);
    look_ahead();
    face_opponent();
    settle_height();
}
PORT(8c102a60, 500) { (void)c; straighten(); }
static void air_blow(kr_ctx *c, uint32_t what, uint32_t script) {
    spend(ROUTINE);
    state_clear(1);
    doing(what);
    straighten();
    do_script(c, script);
}
PORT(8c0ff380, 600) { spend(ROUTINE); doing(1537); straighten(); do_script(c, 0x8C326D44u); }
PORT(8c0ff9c0, 700) { air_blow(c, 1538, 0x8C326E98u); }

/* An animation from its beginning, for so many frames or until he is on the ground: carry says which. */
#define FALLING 0x8C103140u
static void while_falling(kr_ctx *c, ref animation, uint32_t frames, uint32_t then) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        spend(ROUTINE);
        AR0 = AR6;
        object_stop(AR0);
        AR0 = OBJECT(AR6)->animation = animation;
        R0 = 0;
        OBJECT(AR6)->frame = 0;
        AR4 = then;
        R5 = frames;
        spend(ROUTINE);
        frame_go(c, R0 = 0);
        if (!LEAVE) process_sleep(1, FALLING, 1);
        return;
    case 1:
        he_in_air();
        if (!(FLAGS & CARRY)) {
            set_flag(CARRY, 1);
            port_go_on(c, AR4);
            return;
        }
        break;
    default:
        he_in_air();
        if (!(FLAGS & CARRY)) {
            set_flag(CARRY, 1);
            port_go_on(c, AR4);
            return;
        }
        R0 = (uint32_t)OBJECT(AR6)->frame;
        AR0 = OBJECT(AR6)->animation;
        R1 = *VIEW(uint32_t, AR0 + 1) - 1;
        if ((int32_t)R0 >= (int32_t)R1 || !--R5) {
            set_flag(CARRY, 0);
            port_go_on(c, AR4);
            return;
        }
        spend(59);
    }
    frame_go_next(c);
    if (!LEAVE) process_sleep(1, FALLING, 2);
}
PORT(8c103140, 10000) { while_falling(c, c->r[4], c->r[5], c->r[6]); }

static void lands_or_tries(kr_ctx *c, uint32_t list) {
    spend(ROUTINE);
    if (FLAGS & CARRY) comes_down(c);
    else tries_from_air(c, list);
}
PORT(8c0ffa40, 10000) { spend(ROUTINE); while_falling(c, 0x0014CE38, 0, 0x8C0FFA80u); }
PORT(8c0ffa80, 200000) {
    spend(ROUTINE);
    if (FLAGS & CARRY) {
        comes_down(c);
        return;
    }
    state_clear(1);
    tries_from_air(c, 0x8C326F10u);
}
PORT(8c0ffbe0, 10000) { spend(ROUTINE); while_falling(c, 0x0014CE3B, 0, 0x8C0FFC20u); }
PORT(8c0ffc20, 200000) { lands_or_tries(c, 0x8C326F4Cu); }
PORT(8c0ffd80, 10000) { spend(ROUTINE); while_falling(c, 0x0014CE3E, 0, 0x8C0FFDC0u); }
PORT(8c0ffdc0, 200000) { lands_or_tries(c, 0x8C326F88u); }
PORT(8c0fffe0, 10000) { spend(ROUTINE); while_falling(c, 0x0014CEB6, 5, 0x8C100020u); }
PORT(8c100020, 200000) {
    spend(ROUTINE);
    if (FLAGS & CARRY) {
        comes_down(c);
        return;
    }
    R0 = 9;
    frame_go(c, 9);
    if (!LEAVE) tries_from_air(c, 0x8C326FECu);
}
PORT(8c100b40, 10000) { spend(ROUTINE); while_falling(c, 0x0014CEB3, 9, 0x8C100B80u); }
PORT(8c100b80, 200000) { lands_or_tries(c, 0x8C32705Cu); }

/* A punch or kick from a jump. What he was at before is kept, since the opponent may answer it. */
static void keep_doing(void) { spend(ROUTINE); R0 = SELF->unknown70 = SELF->doing; }
PORT(8c100460, 24) { (void)c; keep_doing(); }
PORT(8c0fd640, 300) {
    spend(ROUTINE);
    keep_doing();
    doing(1536);
    state_clear(1);
    do_script(c, 0x8C326B3Cu);
}
static void jump_punch_script(kr_ctx *c) { air_blow(c, 1539, 0x8C327028u); }
static void jump_kick_script(kr_ctx *c) { air_blow(c, 1540, 0x8C327038u); }
PORT(8c1004a0, 700) { jump_punch_script(c); }
PORT(8c1006c0, 700) { jump_kick_script(c); }
PORT(8c0fff40, 800) {
    spend(ROUTINE);
    keep_doing();
    doing(1539);
    R0 = SELF->weapon;
    if (R0) {
        jump_punch_script(c);
        return;
    }
    state_clear(1);
    straighten();
    do_script(c, 0x8C326FD8u);
}
PORT(8c100aa0, 800) {
    spend(ROUTINE);
    keep_doing();
    doing(1540);
    R0 = SELF->weapon;
    if (R0) {
        jump_kick_script(c);
        return;
    }
    state_clear(1);
    straighten();
    do_script(c, 0x8C327048u);
}
PORT(8c0fd720, 100) {
    spend(ROUTINE);
    F1 = 0.02f;
    F0 = OBJECT(AR6)->fall;
    if (F0 == 0.0f) F0 = F1;
    OBJECT(AR6)->fall = F0;
    stack_push(0x8C0FD7A0u);
    wait_to_land(c);
}

/* It landed: he hangs in the air for a moment, and a player can go on. */
static void falls_slowly(kr_ctx *c) {
    F0 = OBJECT(AR6)->fall = 0.01f;
    stack_push(LANDS);
    wait_to_land(c);
}
static void was_blocked(kr_ctx *c) {               /* out of a jump away, into something that only he can do */
    spend(ROUTINE);
    if (R7 != 1) return;
    R0 = SELF->unknown70;
    if (R0 == 526) port_call(c, 0x8C1162A0u);
}
PORT(8c100400, 200000) { was_blocked(c); }
static void hang(uint32_t moves, uint32_t routine, uint32_t step) {
    AR0 = moves;
    set_moves();
    process_sleep(12, routine, step);
}
PORT(8c0fdb40, 200000) {
    spend(ROUTINE);
    if (step_now()) {
        falls_slowly(c);
        return;
    }
    was_blocked(c);
    if (LEAVE) return;
    fighter_stop(AR6);
    own_height();
    if (F0 > 0.8f) {
        do_script(c, 0x8C326C0Cu);
        return;
    }
    fighter_stand(AR6);
    state_set(0x200);
    hang(0x000C9E01, 0x8C0FDB40u, 1);
}
PORT(8c1000e0, 200000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        break;
    case 1:
        falls_slowly(c);
        return;
    default:
        do_script(c, 0x8C327014u);
        return;
    }
    was_blocked(c);
    if (LEAVE) return;
    fighter_stop(AR6);
    own_height();
    if (!(F0 > 0.8f)) {
        opponent_in_air();
        if (!(FLAGS & CARRY)) {
            fighter_stand(AR6);
            state_set(0x200);
            hang(0x000C9E01, 0x8C1000E0u, 1);
            return;
        }
    }
    state_clear(1);
    hang(0x000C9CAA, 0x8C1000E0u, 2);
}
PORT(8c100c20, 200000) { spend(ROUTINE); was_blocked(c); if (!LEAVE) do_script(c, 0x8C327084u); }
PORT(8c1009c0, 200) {
    spend(ROUTINE);
    if (step_now()) {
        falls_slowly(c);
        return;
    }
    fighter_stop(AR6);
    process_sleep(12, 0x8C1009C0u, 1);
}

/* Picture R5 with blow R4, and then on in the routine on top of the arcade's stack: carry says whether it landed. */
#define ONE_TRY 0x8C1002E0u
static void one_try(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        AR5 = stack_pop();
        uint32_t r0 = R0;
        frame_go(c, R5);
        if (LEAVE) return;
        R0 = r0;
        process_sleep(1, ONE_TRY, 1);
        return;
    }
    uint32_t blow = R4;
    he_in_air();
    if (!(FLAGS & CARRY)) {
        comes_down(c);
        return;
    }
    R0 = blow;
    try_blow(c, BLOWS_1);
    if (!LEAVE) port_go_on(c, AR5);
}
PORT(8c1002e0, 200000) { one_try(c); }
static void next_try(kr_ctx *c, uint32_t frame, uint32_t blow, uint32_t then) {
    R5 = frame;
    R4 = blow;
    stack_push(then);
    one_try(c);
}
static void falls_from_him(kr_ctx *c) { spend(ROUTINE); stack_push(0x8C1008C0u); wait_to_land(c); }
PORT(8c100880, 100) { falls_from_him(c); }
PORT(8c1008c0, 300000) {
    spend(ROUTINE);
    if (step_now()) {
        move_over(c);
        return;
    }
    on_landing();
    process_call(c, landing, 0x8C1008C0u, 1);
}
#define PUNCH_LANDED 0x8C1009C0u
#define KICK_LANDED  0x8C100C20u
static void go_on_at(kr_ctx *c, uint32_t routine) { port_go_on(c, routine); }
PORT(8c100520, 200000) { spend(ROUTINE); air_sound(c); if (!LEAVE) while_falling(c, 0x0014D087, 6, 0x8C100560u); }
PORT(8c100560, 200000) { spend(ROUTINE); if (FLAGS & CARRY) comes_down(c); else next_try(c, 7, 7, 0x8C1005C0u); }
PORT(8c1005c0, 200000) { spend(ROUTINE); if (FLAGS & CARRY) go_on_at(c, PUNCH_LANDED); else next_try(c, 8, 7, 0x8C100620u); }
PORT(8c100620, 200000) { spend(ROUTINE); if (FLAGS & CARRY) go_on_at(c, PUNCH_LANDED); else next_try(c, 9, 7, 0x8C100680u); }
PORT(8c100680, 200) { spend(ROUTINE); if (FLAGS & CARRY) go_on_at(c, PUNCH_LANDED); else falls_from_him(c); }
PORT(8c100740, 200000) { spend(ROUTINE); air_sound(c); if (!LEAVE) while_falling(c, 0x0014D084, 7, 0x8C100780u); }
PORT(8c100780, 200000) { spend(ROUTINE); if (FLAGS & CARRY) comes_down(c); else next_try(c, 8, 8, 0x8C1007E0u); }
PORT(8c1007e0, 200000) { spend(ROUTINE); if (FLAGS & CARRY) go_on_at(c, KICK_LANDED); else next_try(c, 9, 8, 0x8C100840u); }
PORT(8c100840, 200) { spend(ROUTINE); if (FLAGS & CARRY) go_on_at(c, KICK_LANDED); else falls_from_him(c); }

/* The jump straight up has its own. */
#define UP_KICK 0x8C0FD920u
static void up_kick_lands(kr_ctx *c) { port_go_on(c, 0x8C0FDB40u); }
static void after_up_kick(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        next_move(c);
        return;
    }
    play_random_step(c);
    if (LEAVE) return;
    R1 = 23;
    process_call(c, play_from_frame, 0x8C0FDCA0u, 1);
}
PORT(8c0fdca0, 120000) { after_up_kick(c); }
PORT(8c0fd920, 200000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        R5 = 3;
        break;
    case 1:
        if (--R5) {
            spend(67);
            break;
        }
        state_clear(1);
        doing_1006();
        process_sleep(1, UP_KICK, 2);
        return;
    default:
        he_in_air();
        if (!(FLAGS & CARRY)) {
            after_up_kick(c);
            return;
        }
        frame_play(c);
        if (LEAVE) return;
        F1 = 0.02f;
        F0 = OBJECT(AR6)->fall;
        if (F0 == 0.0f) F0 = F1;
        OBJECT(AR6)->fall = F0;
        spend(89);
        state_clear(1);
        doing_1006();
        process_sleep(1, UP_KICK, 2);
        return;
    }
    frame_go_next(c);
    if (LEAVE) return;
    uint32_t r5 = R5;
    R0 = 39;
    try_blow(c, BLOWS_2);
    if (LEAVE) return;
    R5 = r5;
    if (FLAGS & CARRY) {
        up_kick_lands(c);
        return;
    }
    he_in_air();
    if (FLAGS & CARRY) process_sleep(1, UP_KICK, 1);
    else after_up_kick(c);
}

/* ---- jumps --------------------------------------------------------------------------------------------------------------------------------- */

#define SOMERSAULTS 0x8C1024A0u
enum { JUMP_UP_MOVES = 0x000C9CA4, JUMP_MOVES = 0x000C9E07 };

/* Down on both feet, while the stick already counts for what comes next. */
void landing(kr_ctx *c) {
    spend(ROUTINE);
    doing(0x2008);
    fighter_free(c);
    if (LEAVE) return;
    play_random_step(c);
    if (LEAVE) return;
    animation_waits(JUMP);
    R1 = 18;
    play_unless_moved(c);
}
PORT(8c102060, 200000) { landing(c); }

/* The turn in the air: up, over, and the feet down again. */
void somersault(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        shift_height(F0 = 0.2f);
        process_call(c, play_from_here, SOMERSAULTS, 1);
        return;
    }
    stack_push(0x8C1025A0u);
    wait_to_fall(c);
}
PORT(8c1024a0, 9500) { somersault(c); }
PORT(8c1025a0, 200) { spend(ROUTINE); F6 = -2.3f; stack_push(0x8C1025E0u); wait_for_height(c); }
PORT(8c1025e0, 120000) {
    spend(ROUTINE);
    if (!step_now()) {
        object_stop_turning(AR6);
        look_straight();
        face_opponent();
        AR0 = OBJECT(AR6)->animation;
        R5 = *VIEW(uint32_t, AR0 + 1) - 2;
        OBJECT(AR6)->frame = (int32_t)R5;
    } else {
        he_in_air();
        if (!(FLAGS & CARRY)) no_moves();
        if (!--R5) {
            play_random_step(c);
            if (LEAVE) return;
            stack_push(0x8C102740u);
            wait_to_land(c);
            return;
        }
        spend(47);
    }
    frame_run_back(c);
    if (!LEAVE) process_sleep(1, 0x8C1025E0u, 1);
}
PORT(8c102740, 100) { spend(ROUTINE); clear_hook(); process_return(c); }

#define LEAPS 0x8C1022E0u
static void leaps(kr_ctx *c) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        animation_waits(SOMERSAULT);
        AR5 = SOMERSAULT;
        R5 = 2;
        process_call(c, play_new_frames, LEAPS, 1);
        return;
    case 1:
        AR0 = JUMP_MOVES;
        set_moves();
        R5 = 4;
        process_call(c, play_new_frames, LEAPS, 2);
        return;
    default:
        OBJECT(AR6)->spin.x = F7;
        somersault(c);
    }
}
PORT(8c1022e0, 9700) { leaps(c); }
static void leaps_with_voice(kr_ctx *c) { spend(ROUTINE); R0 = 4; play_voice(c); if (!LEAVE) leaps(c); }
PORT(8c1022a0, 120000) { leaps_with_voice(c); }

/* Where a jump towards the opponent will end: two places for each side. */
static void note_target(void) {
    spend(ROUTINE);
    AR0 = 0x000C78E3;
    AR1 = AR6 == fighter_1 ? 0x000C78DF : 0x000C78E3;
    F0 = OBJECT(AR6)->position.x;
    F1 = OBJECT(AR6)->position.z;
    struct flat *place = EDIT(struct flat, AR1);
    place[0] = (struct flat){F0, F1};
    direction_to_opponent();
    F4 = F4 * 2.45f;
    F5 = F5 * 2.45f;
    F0 = F0 + F4;
    F1 = F5 + F1;
    place[1] = (struct flat){F0, F1};
}
PORT(8c1028a0, 48) { (void)c; note_target(); }
PORT(8c102100, 120000) {
    spend(ROUTINE);
    note_target();
    R0 = SELF->spare[3] = 1;
    set_hook(0x8C102D80u);
    doing(0x2009);
    state_clear(1);
    leap(0.055f, -0.19f, 0.009f);
    F7 = 0.3f;
    leaps_with_voice(c);
}
PORT(8c1021e0, 120000) {
    spend(ROUTINE);
    R0 = SELF->spare[3] = 1;
    set_hook(0x8C102CA0u);
    doing(0x200A);
    state_clear(1);
    leap(-0.055f, -0.18f, 0.009f);
    F7 = -0.3f;
    leaps_with_voice(c);
}

/* Straight up. For three frames the stick can still make it a jump to one side. */
#define JUMPING 0x8C101900u
static void jump_becomes(kr_ctx *c, float speed) {
    spend(ROUTINE);
    go_towards(F0 = speed);
    F3 = speed;
    float down = 0.009f;
    R0 = SELF->doing = 0.0f > speed ? 0x200A : 0x2009;
    F0 = OBJECT(AR6)->fall = down;
    state_clear(1);
    set_hook(0x8C102EC0u);
    F7 = 0.3f;
    leaps(c);
}
PORT(8c101e00, 10000) { jump_becomes(c, F0); }
static void jump_to_right(kr_ctx *c) { spend(ROUTINE); F0 = opponent_on_right() ? 0.055f : -0.055f; jump_becomes(c, F0); }
static void jump_to_left(kr_ctx *c) { spend(ROUTINE); F0 = opponent_on_right() ? -0.055f : 0.055f; jump_becomes(c, F0); }
PORT(8c101d40, 10100) { jump_to_right(c); }
PORT(8c101da0, 10100) { jump_to_left(c); }
static void watch_from_above(void) {
    spend(ROUTINE);
    R0 = GLOBAL(uint32_t, 0x8C3249D4u);
    if ((int32_t)R0 > 1) set_hook(0x8C101F20u);
}
PORT(8c101ee0, 48) { (void)c; watch_from_above(); }
PORT(8c101900, 120000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step > 3) {
        stack_push(0x8C101C80u);
        wait_to_land(c);
        return;
    }
    if (!step) {
        doing(0x2007);
        state_clear(1);
        animation_waits(JUMP);
        rise(-0.19f, 0.01f);
        R0 = 4;
        play_voice(c);
        if (LEAVE) return;
        AR0 = JUMP_UP_MOVES;
        set_moves();
        if (!is_human(AR6)) watch_from_above();
        else step = 1;
    } else {
        test_left_held();
        if (FLAGS & CARRY) {
            jump_to_left(c);
            return;
        }
        test_right_held();
        if (FLAGS & CARRY) {
            jump_to_right(c);
            return;
        }
        step = step < 3 ? step + 1 : 0;
    }
    if (!step) {
        R5 = 17;
        process_call(c, play_until, JUMPING, 4);
        return;
    }
    R5 = step - 1;
    frame_go(c, R5);
    if (!LEAVE) process_sleep(1, JUMPING, step);
}
PORT(8c101c80, 120000) {
    spend(ROUTINE);
    if (step_now()) process_return(c);
    else process_call(c, landing, 0x8C101C80u, 1);
}

/* The hooks of a jump. Every twelve frames there is a sound, and the computer looks whether it should kick or punch. */
static void whoosh(kr_ctx *c) { spend(ROUTINE); R0 = AR1; EDIT(struct process, AR1)->spare[3] = R0 = 12; play_from_list(c, SOUNDS_2, 88); }
PORT(8c102f60, 100100) { whoosh(c); }
static void whoosh_now_and_then(kr_ctx *c) {
    spend(ROUTINE);
    AR0 = fighter_1;
    AR1 = AR6 == AR0 ? fighter_1_process : fighter_2_process;
    struct process *p = EDIT(struct process, AR1);
    int32_t left = (int32_t)p->spare[3] - 1;
    TESTED = (uint32_t)left;
    R0 = left < 0 ? 1 : (uint32_t)left;
    p->spare[3] = R0;
    if (!left) whoosh(c);
}
PORT(8c102ec0, 100200) { whoosh_now_and_then(c); }
void own_process(void) {
    spend(ROUTINE);
    int first = AR6 == fighter_1;
    AR0 = first ? fighter_1 : fighter_2;
    AR1 = first ? fighter_1_process : fighter_2_process;
}
PORT(8c1030c0, 24) { (void)c; own_process(); }
static void other_fighter(void) { spend(ROUTINE); AR0 = AR6 == fighter_1 ? fighter_2 : fighter_1; }
PORT(8c103100, 24) { (void)c; other_fighter(); }

/* Some characters have a blow for an opponent in the air: a list with the character and the state, up to -1. */
static int air_answer(void) {
    spend(ROUTINE);
    opponent_in_air();
    if (!(FLAGS & CARRY)) return 0;
    F0 = apart;
    if (F0 > 1.0f) return 0;
    own_process();
    AR0 = 0x000C9C9D;
    for (;;) {
        R2 = *VIEW(uint32_t, AR0++);
        if ((int32_t)R2 < 0) return 0;
        R1 = VIEW(struct process, AR1)->character;
        if (R1 == R2) break;
        R2 = *VIEW(uint32_t, AR0++);
        spend(36);
    }
    R0 = *VIEW(uint32_t, AR0++);
    put_into(R0);
    fighter_stop(AR6);
    return 1;
}
PORT(8c102fc0, 2500) { c->r[0] = (uint32_t)air_answer(); }
static void air_blow_now(void) {
    spend(ROUTINE);
    F0 = apart;
    uint32_t state = 17;
    if (!(0.8f > F0)) {
        other_fighter();
        F2 = OBJECT(AR0)->position.y;
        F1 = OBJECT(AR6)->position.y;
        F2 = F2 - F1;
        if (!(F2 > 0.4f)) state = 16;
    }
    put_into(R0 = state);
}
PORT(8c101fa0, 1000) { (void)c; air_blow_now(); }
PORT(8c101f20, 3500) {
    (void)c;
    spend(ROUTINE);
    own_height();
    if (0.8f > F0) return;
    if (air_answer()) return;
    F0 = apart;
    if (!(F0 > 1.5f)) air_blow_now();
}
static int drone_jumps(void) {                     /* and it is not the easiest game, and he is high enough */
    if (is_human(AR6)) return 0;
    R0 = GLOBAL(uint32_t, 0x8C3249D4u);
    if ((int32_t)R0 <= 1) return 0;
    own_height();
    return !(0.5f > F0);
}
PORT(8c102ca0, 103500) {
    spend(ROUTINE);
    if (drone_jumps()) {
        opponent_in_air();
        if (FLAGS & CARRY) {
            if (air_answer()) return;
            F0 = apart;
            if (!(F0 > 1.0f)) {
                air_blow_now();
                return;
            }
        }
    }
    whoosh_now_and_then(c);
}
PORT(8c102d80, 103500) {
    spend(ROUTINE);
    if (drone_jumps()) {
        opponent_in_air();
        int now;
        if (FLAGS & CARRY) {
            if (air_answer()) return;
            F0 = apart;
            now = !(F0 > 2.0f);
            if (now) {
                closing_in();
                now = !(0.0f > F0);
            }
        } else {
            F0 = OBJECT(AR6)->velocity.y;
            now = !(0.0f > F0);
            if (now) {
                F0 = apart;
                now = !(F0 > 2.0f);
            }
        }
        if (now) {
            air_blow_now();
            return;
        }
    }
    whoosh_now_and_then(c);
}

/* Jumps back out of the picture, and that process ends. */
PORT(8c103940, 120000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        leap(-0.055f, -0.18f, 0.009f);
        R0 = 4;
        play_voice(c);
        if (LEAVE) return;
        animation_waits(SOMERSAULT);
        process_call(c, play_from_first, 0x8C103940u, 1);
        return;
    case 1:
        F7 = OBJECT(AR6)->spin.x = -0.3f;
        shift_height(F0 = 0.2f);
        process_sleep(10, 0x8C103940u, 2);
        return;
    default:
        R0 = OBJECT(AR6)->flags |= HIDDEN;
        fighter_stop(AR6);
        settle_height();
        process_end();
    }
}
