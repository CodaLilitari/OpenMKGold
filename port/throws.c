/* Throws. Low punch from near is one, and low kick another; every character has his own of each.
 *
 * The thrower's process runs both fighters: it takes hold of the opponent, whose own process then waits, and the script
 * plays an animation for each of the two. While a hook is on, the game's timer for the end of the round stands still.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

/* ---- before -------------------------------------------------------------------------------------------------- */

/* Who has his back to the edge of the arena changes places with the other one, or he would throw him out. */
static void change_places(kr_ctx *c) {
    spend(ROUTINE);
    uint32_t r0 = R0;
    AR0 = SELF->opponent;
    struct object *me = OBJECT(AR6), *him = OBJECT(AR0);
    struct flat mine = {me->position.x, me->position.z}, his = {him->position.x, him->position.z};
    F2 = mine.x;
    F3 = mine.z;
    him->position.x = mine.x;
    him->position.z = mine.z;
    me->position.x = his.x;
    me->position.z = his.z;
    face_opponent();
    opponent_calls(c, 0x8C139600u);
    if (LEAVE) return;
    struct flat first = towards[0];
    towards[0] = towards[1];
    towards[1] = first;
    F1 = first.z;
    F2 = towards[0].x;
    F3 = towards[0].z;
    R0 = r0;
}
PORT(8c09f0e0, 1000) { change_places(c); }
static void change_if_he_is(kr_ctx *c) {
    spend(ROUTINE);
    uint32_t r0 = R0;
    test_opponent_at_edge();
    R0 = r0;
    if (FLAGS & CARRY) change_places(c);
}
static void change_if_i_am(kr_ctx *c) {
    spend(ROUTINE);
    uint32_t r0 = R0;
    test_at_edge();
    R0 = r0;
    if (FLAGS & CARRY) change_places(c);
}
PORT(8c09efe0, 1200) { change_if_he_is(c); }
PORT(8c09f060, 1200) { change_if_i_am(c); }

static void hold_timer(void) { spend(ROUTINE); R0 = finish_timer = 2; }
PORT(8c09ddc0, 24) { (void)c; hold_timer(); }
void hook_timer(void) { spend(ROUTINE); OBJECT(AR6)->hook = AR0 = 0x8C09DDC0u; }
PORT(8c09dd80, 24) { (void)c; hook_timer(); }
static void opponent_held(kr_ctx *c) {
    spend(ROUTINE);
    doing(1281);
    R0 = 8;
    opponent_suffers(c);
}
PORT(8c09dd20, 62000) { opponent_held(c); }
static void holds(kr_ctx *c) {
    spend(ROUTINE);
    opponent_held(c);
    if (LEAVE) return;
    take_hold(c);
    if (!LEAVE) hook_timer();
}
PORT(8c09ca00, 63000) { holds(c); }
static void throws_him(kr_ctx *c, uint32_t script) {       /* most begin like this */
    spend(ROUTINE);
    change_if_he_is(c);
    if (LEAVE) return;
    holds(c);
    if (!LEAVE) do_script(c, script);
}
PORT(8c09cb00, 65000) { throws_him(c, 0x8C31C520u); }
PORT(8c09cbc0, 65000) { throws_him(c, 0x8C31C174u); }
PORT(8c09d0c0, 65000) { throws_him(c, 0x8C31C25Cu); }
PORT(8c09d1c0, 65000) { throws_him(c, 0x8C31C2A8u); }
PORT(8c09d380, 65000) { throws_him(c, 0x8C31C380u); }
PORT(8c09d4c0, 65000) { throws_him(c, 0x8C31C408u); }
PORT(8c09d6a0, 65000) { throws_him(c, 0x8C31C4B8u); }
PORT(8c09cfe0, 65000) {
    spend(ROUTINE);
    change_if_i_am(c);
    if (LEAVE) return;
    holds(c);
    if (!LEAVE) do_script(c, 0x8C31C200u);
}
static void holds_again(kr_ctx *c, uint32_t script) { spend(ROUTINE); holds(c); if (!LEAVE) do_script(c, script); }
PORT(8c09cc80, 64000) { holds_again(c, 0x8C31C1B4u); }
PORT(8c09d3e0, 64000) { holds_again(c, 0x8C31C3C0u); }
PORT(8c09d520, 64000) { holds_again(c, 0x8C31C45Cu); }

/* ---- which --------------------------------------------------------------------------------------------------------- */

/* The computer may have seen it coming. Then his is the throw, and the thrower's process waits. */
static void kick_throw(kr_ctx *c) {                /* each character's own */
    spend(ROUTINE);
    fighter_ready();
    uint32_t routine = *(const uint32_t *)port_view(0x8C31C88Cu + 4 * SELF->character);
    port_go_on(c, routine);
}
PORT(8c09caa0, 700) { kick_throw(c); }
static void turned_round(kr_ctx *c, uint32_t routine, uint32_t his) {
    spend(ROUTINE);
    if (step_now()) {
        next_move(c);
        return;
    }
    AR1 = his;
    opponent_does(c);
    if (!LEAVE) process_sleep(1, routine, 1);
}
PORT(8c09e0c0, 300000) { turned_round(c, 0x8C09E0C0u, 0x8C09CAA0u); }
PORT(8c09e020, 300000) { turned_round(c, 0x8C09E020u, 0x8C09E160u); }
PORT(8c09ca40, 300000) {
    spend(ROUTINE);
    drone_sees_through();
    if (FLAGS & CARRY) turned_round(c, 0x8C09E0C0u, 0x8C09CAA0u);
    else kick_throw(c);
}

/* The low punch's. */
static int has_back_to_edge(uint32_t character) {  /* those who throw over their shoulder */
    static const uint8_t those[] = {SCORPION, SONYA, LIU_KANG, SUB_ZERO, SHINNOK, TANYA, REPTILE, JAX,
                                    CAGE, KITANA, NOOB_SAIBOT, BARAKA, MILEENA, CYRAX, KUNG_LAO, SEKTOR};
    for (unsigned i = 0; i < sizeof those; i++)
        if (character == those[i]) return 1;
    return 0;
}
static void punch_throw(kr_ctx *c) {
    spend(ROUTINE);
    R0 = finish_timer = 64;
    doing(1280);
    R0 = 8;
    opponent_suffers(c);
    if (LEAVE) return;
    R0 = SELF->character;
    if (has_back_to_edge(R0)) {
        change_if_i_am(c);
        if (LEAVE) return;
    }
    if (R0 == GORO) {
        uint32_t r2 = R2;
        R2 = 1625;
        play_numbered(c);
        R2 = r2;
    }
    take_hold(c);
    if (!LEAVE) do_script(c, 0x8C31C988u);
}
PORT(8c09e560, 165000) { punch_throw(c); }
PORT(8c09e160, 165000) { spend(ROUTINE); fighter_ready(); punch_throw(c); }
PORT(8c09e1a0, 300000) {
    spend(ROUTINE);
    drone_sees_through();
    if (FLAGS & CARRY) turned_round(c, 0x8C09E020u, 0x8C09E160u);
    else punch_throw(c);
}

/* ---- parts of the kick's ------------------------------------------------------------------------------------------------ */

/* He stands as in the first picture of an animation: by default his own way to stand. */
static void stands_as(ref animation) { AR1 = animation; R0 = 0; object_animate(AR6, animation, 0); }
static void stands_over(kr_ctx *c) { spend(ROUTINE); stands_as(own_animations()); move_over(c); }
PORT(8c09cb60, 200000) { stands_over(c); }
PORT(8c09cc20, 200000) { stands_over(c); }
PORT(8c09cd20, 300000) {
    spend(ROUTINE);
    if (step_now()) {
        move_over(c);
        return;
    }
    stands_as(own_animations());
    process_sleep(1, 0x8C09CD20u, 1);
}
PORT(8c09eea0, 200000) { stands_over(c); }

static void away_from_edge(kr_ctx *c, uint32_t script) {
    test_opponent_at_edge();
    if (FLAGS & CARRY) both_move_in();
    do_script(c, script);
}
PORT(8c09ccc0, 8300) { spend(ROUTINE); away_from_edge(c, 0x8C31C1D8u); }
PORT(8c09d280, 73000) {
    spend(ROUTINE);
    change_if_he_is(c);
    if (LEAVE) return;
    holds(c);
    if (!LEAVE) away_from_edge(c, 0x8C31C31Cu);
}
PORT(8c09d040, 1500) {                             /* he jumps away from it */
    spend(ROUTINE);
    stands_as(SOMERSAULT);
    stack_push(MOVE_OVER);
    go_through(c, 4);
}
static void poses(kr_ctx *c, uint32_t frames, uint32_t routine) {
    spend(ROUTINE);
    if (step_now()) {
        move_over(c);
        return;
    }
    sway();
    process_sleep(frames, routine, 1);
}
PORT(8c09d120, 200000) { poses(c, 80, 0x8C09D120u); }
PORT(8c09d420, 300000) {
    spend(ROUTINE);
    if (step_now()) {
        move_over(c);
        return;
    }
    fighter_stop(AR6);
    sway();
    process_sleep(40, 0x8C09D420u, 1);
}
PORT(8c09d220, 100) { spend(ROUTINE); do_script(c, 0x8C31C2DCu); }
PORT(8c09d240, 100) { spend(ROUTINE); do_script(c, 0x8C31C2ECu); }
PORT(8c09d260, 100) { spend(ROUTINE); do_script(c, 0x8C31C2FCu); }
PORT(8c09d560, 100) { spend(ROUTINE); do_script(c, 0x8C31C47Cu); }
PORT(8c09d580, 100) { spend(ROUTINE); do_script(c, 0x8C31C488u); }
PORT(8c09da80, 100) { spend(ROUTINE); do_script(c, 0x8C31C5BCu); }

/* An animation, and then on in a routine: a list of the two. */
void play_then(kr_ctx *c, uint32_t list) {
    spend(ROUTINE);
    AR3 = HALVED(list);
    AR1 = *VIEW(uint32_t, AR3++);
    OBJECT(AR6)->animation = AR1;
    AR0 = SELF->stack;
    *EDIT(uint32_t, AR0) = *VIEW(uint32_t, AR3);
    SELF->stack = ++AR0;
    play_from_first(c);
}
PORT(8c096b00, 9500) { play_then(c, c->r[4]); }
static void rolls_off(kr_ctx *c) { play_then(c, 0x8C31C378u); }
PORT(8c09d300, 300000) {
    spend(ROUTINE);
    stands_as(0x0014CE08);
    port_hold(c, rolls_off);
    if (!LEAVE) move_over(c);
}
void go_backwards(float speed) { spend(ROUTINE); F0 = -speed; go_towards(F0); }
PORT(8c0a8380, 100) { go_backwards(kr_f(c, 4)); }
PORT(8c09d5a0, 300000) {
    spend(ROUTINE);
    if (step_now()) {
        move_over(c);
        return;
    }
    spend(ROUTINE);
    F0 = -0.2f;
    go_towards(F0);
    animation_waits(0x0014D0E1);
    process_call(c, play_from_first, 0x8C09D5A0u, 1);
}
PORT(8c09d700, 300000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        process_call(c, play_from_here, 0x8C09D700u, 1);
        return;
    case 1:
        stand_as_first(c);
        if (LEAVE) return;
        face_opponent();
        AR4 = own_animations();
        R4 = 0;
        F6 = 0.05f;
        process_call(c, blend_to, 0x8C09D700u, 2);
        return;
    default:
        next_move(c);
    }
}
static void blends_and_goes_on(kr_ctx *c, uint32_t routine) {
    spend(ROUTINE);
    if (step_now()) {
        next_move(c);
        return;
    }
    AR4 = own_animations();
    R4 = 0;
    F6 = 0.05f;
    process_call(c, blend_to, routine, 1);
}
PORT(8c09ebc0, 200000) { blends_and_goes_on(c, 0x8C09EBC0u); }

/* One who lifts the opponent. */
PORT(8c09d8c0, 63000) {
    spend(ROUTINE);
    R0 = finish_timer = 16;
    doing(1281);
    R0 = 1;
    opponent_suffers(c);
    if (LEAVE) return;
    opponent_same_way();
    F0 = 0.8f;
    F1 = 0.0f;
    opponent_in_front();
    do_script(c, 0x8C31C504u);
}
PORT(8c09d980, 100) { spend(ROUTINE); R0 = finish_timer = 96; do_script(c, 0x8C31C55Cu); }
static void lift_script(kr_ctx *c) { do_script(c, 0x8C31C570u); }
PORT(8c09d9c0, 130000) {
    spend(ROUTINE);
    F0 = 0.7f;
    F1 = 0.0f;
    opponent_in_front();
    F0 = 0.18f;
    take_health(c);
    if (LEAVE) return;
    port_hold(c, lift_script);
    if (LEAVE) return;
    state_clear(1);
    state_set(4);
    R0 = 3;
    opponent_suffers(c);
    if (!LEAVE) do_script(c, 0x8C31C5ACu);
}

/* One who jumps at him, and off him again. */
PORT(8c09daa0, 65000) {
    spend(ROUTINE);
    change_if_he_is(c);
    if (LEAVE) return;
    go_towards(F0 = -0.1f);
    put_velocity_aside();
    doing(1281);
    opponent_held(c);
    if (LEAVE) return;
    hook_timer();
    do_script(c, 0x8C31C5D4u);
}
PORT(8c09db60, 1500) { spend(ROUTINE); take_hold(c); if (!LEAVE) do_script(c, 0x8C31C5F8u); }
PORT(8c09dba0, 1500) {
    spend(ROUTINE);
    F0 = 0.18f;
    take_health(c);
    if (LEAVE) return;
    AR0 = SELF->opponent;
    struct vector v;
    memcpy(&v, &SELF->spare[3], sizeof v);
    OBJECT(AR6)->velocity = v;
    OBJECT(AR0)->velocity = (struct vector){-v.x, -v.y, -v.z};
    F0 = -v.z;
    do_script(c, 0x8C31C620u);
}
PORT(8c09dc60, 300000) {
    spend(ROUTINE);
    if (step_now()) {
        next_move(c);
        return;
    }
    GLOBAL(uint32_t, 0x8C3375ACu) = 1;             /* he need not be turned round */
    R0 = 7;
    opponent_suffers(c);
    if (LEAVE) return;
    sway();
    process_sleep(60, 0x8C09DC60u, 1);
}

/* A hook that stops him after some frames, and the speed that takes him to a place (R6, R7) in R5 of them. */
PORT(8c09dde0, 150) {
    (void)c;
    spend(ROUTINE);
    AR0 = fighter_1;
    AR1 = AR6 == AR0 ? fighter_1_process : fighter_2_process;
    R0 = --EDIT(struct process, AR1)->spare[3];
    if (R0) return;
    fighter_stop(AR6);
    clear_hook();
}
PORT(8c09de80, 72) {
    (void)c;
    spend(ROUTINE);
    F0 = OBJECT(AR6)->position.x;
    F1 = OBJECT(AR6)->position.z;
    F6 = F6 - F0;
    F7 = F7 - F1;
    F1 = F5;
    OBJECT(AR6)->velocity.x = divide_of(F0 = F6, F1);
    F1 = F5;
    OBJECT(AR6)->velocity.z = divide_of(F0 = F7, F1);
}

/* ---- parts of the punch's ----------------------------------------------------------------------------------------------- */

/* Goro and the opponent both leap, and meet the ground again. */
#define BOTH_UP   0x8C09E2E0u
#define BOTH_DOWN 0x8C09E460u
static int both_there(kr_ctx *c) {                 /* one of the two is at picture R5 */
    both_play(c, frame_play_fast);
    return (int32_t)R0 >= (int32_t)R5 || (int32_t)R1 >= (int32_t)R5;
}
PORT(8c09e2e0, 200000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step < 2) {
        if (!step) R5 = 26;
        int there = both_there(c);
        if (!LEAVE) process_sleep(1, BOTH_UP, there ? 2 : 1);
        return;
    }
    R2 = 7395;
    play_numbered(c);
    leap(-0.05f, -0.4f, 0.02f);
    AR5 = AR6;
    if (AR5 == fighter_1) AR6 = fighter_2;
    else if (AR5 == fighter_2) AR6 = fighter_1;
    leap(-0.05f, -0.4f, 0.02f);
    AR6 = AR5;
    stack_push(BOTH_DOWN);
    wait_to_fall(c);
}
PORT(8c09e460, 20000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step > 1) {
        do_script(c, 0x8C31C954u);
        return;
    }
    if (!step) R5 = 46;
    int there = both_there(c);
    if (!LEAVE) process_sleep(1, BOTH_DOWN, there ? 2 : 1);
}

/* Another who hits him a few times, or longer if the right buttons are held each time: the computer always does. */
PORT(8c09e7a0, 100200) { spend(ROUTINE); R2 = 1620; play_numbered(c); do_script(c, 0x8C31C7C0u); }
static void hits_again(kr_ctx *c) {
    spend(ROUTINE);
    SELF->spare[3] = R0;
    take_hold(c);
    if (!LEAVE) do_script(c, 0x8C31C838u);
}
PORT(8c09e800, 1500) { hits_again(c); }
PORT(8c09e7e0, 1600) { spend(ROUTINE); R0 = 5; hits_again(c); }
static void hits_last(kr_ctx *c) { spend(ROUTINE); take_hold(c); if (!LEAVE) do_script(c, 0x8C31C9F8u); }
PORT(8c09e8c0, 1500) { hits_last(c); }
PORT(8c09e860, 1600) { spend(ROUTINE); R0 = SELF->spare[3] - 1; if (R0) hits_again(c); else hits_last(c); }

PORT(8c09e900, 100) { spend(ROUTINE); R0 = SELF->spare[6] = 0; do_script(c, 0x8C31C62Cu); }
static void may_go_on(kr_ctx *c) {
    spend(ROUTINE);
    R0 = SELF->spare[6];
    if ((int32_t)R0 > 3) {
        set_flag(CARRY, 0);
        return;
    }
    R1 = SELF->spare[6] = R0 + 1;
    R3 = R0;
    if (!is_human(AR6)) {
        FLAGS |= CARRY;
        return;
    }
    FLAGS |= CARRY;
    AR0 = *VIEW(uint32_t, 0x000C7280u + R3);
    port_call(c, AR0);
}
PORT(8c09ecc0, 300) { may_go_on(c); }
PORT(8c09eda0, 100) { (void)c; spend(ROUTINE); allow_if_held(0x8C31CA10u); }
PORT(8c09edc0, 100) { (void)c; spend(ROUTINE); allow_if_held(0x8C31CA30u); }
PORT(8c09ede0, 100) { (void)c; spend(ROUTINE); allow_if_held(0x8C31CA50u); }
PORT(8c09ee00, 100) { (void)c; spend(ROUTINE); allow_if_held(0x8C31CA70u); }
static void beats_on(kr_ctx *c) { spend(ROUTINE); do_script(c, 0x8C31C654u); }
static void beats_no_more(kr_ctx *c) { spend(ROUTINE); do_script(c, 0x8C31C6A0u); }
PORT(8c09ea00, 100) { beats_on(c); }
PORT(8c09eba0, 100) { beats_no_more(c); }
PORT(8c09e960, 500) {
    spend(ROUTINE);
    may_go_on(c);
    if (LEAVE) return;
    if (!(FLAGS & CARRY)) {
        beats_no_more(c);
        return;
    }
    AR0 = SELF->opponent;
    const struct vector place = OBJECT(AR0)->position;
    memcpy(&SELF->spare[3], &place, sizeof place);
    F0 = place.x;
    F1 = place.y;
    F2 = place.z;
    beats_on(c);
}
static void beat_script(kr_ctx *c) { do_script(c, 0x8C31C694u); }
static void beats_and_stops(kr_ctx *c) {
    spend(ROUTINE);
    port_hold(c, beat_script);
    if (!LEAVE) set_flag(CARRY, 0);
}
PORT(8c09eb60, 200000) { beats_and_stops(c); }
PORT(8c09ea20, 200000) {
    spend(ROUTINE);
    may_go_on(c);
    if (LEAVE) return;
    if (FLAGS & CARRY) do_script(c, 0x8C31C674u);
    else beats_and_stops(c);
}
PORT(8c09eaa0, 500) {
    spend(ROUTINE);
    may_go_on(c);
    if (LEAVE) return;
    if (!(FLAGS & CARRY)) {
        beats_no_more(c);
        return;
    }
    AR0 = SELF->opponent;
    struct vector place;
    memcpy(&place, &SELF->spare[3], sizeof place);
    F0 = place.x;
    F1 = place.y;
    F2 = place.z;
    OBJECT(AR0)->position = place;
    R0 = 55;
    OBJECT(AR6)->frame = 55;
    OBJECT(AR0)->frame = 55;
    beats_on(c);
}

/* Is the opponent further out, and less than R6 from the edge? Then it goes differently. */
static void test_edge_near(void) {
    spend(ROUTINE);
    float first = from_centre_1, second = from_centre_2;
    F0 = AR6 == fighter_1 ? first : second;
    F1 = AR6 == fighter_1 ? second : first;
    if (!(F0 > F1)) {
        test_opponent_at_edge();
        if (F6 > F2) {
            set_flag(CARRY, 1);
            return;
        }
    }
    set_flag(CARRY, 0);
}
PORT(8c09f5a0, 100) { (void)c; test_edge_near(); }
static void near_edge(kr_ctx *c) { spend(ROUTINE); do_script(c, 0x8C31C75Cu); }
PORT(8c09f200, 100) { near_edge(c); }
static void by_room(kr_ctx *c, uint32_t script) {
    spend(ROUTINE);
    F6 = 40.0f;
    test_edge_near();
    if (FLAGS & CARRY) near_edge(c);
    else do_script(c, script);
}
PORT(8c09ee20, 300) { by_room(c, 0x8C31C6C0u); }
PORT(8c09ef00, 300) { by_room(c, 0x8C31C6F0u); }
static void leg_script(kr_ctx *c) { do_script(c, 0x8C31C714u); }
PORT(8c09ef80, 300000) {
    spend(ROUTINE);
    opponent_calls(c, 0x8C138E60u);
    if (LEAVE) return;
    port_hold(c, leg_script);
    if (!LEAVE) next_move(c);
}
PORT(8c09f220, 300000) { spend(ROUTINE); stand_as_first(c); if (!LEAVE) next_move(c); }

/* He is put on the line between the two, as far from where the throw began as he is now: R6 says on which side. */
void onto_line(float side) {
    F6 = side;
    spend(ROUTINE);
    F0 = OBJECT(AR6)->position.x;
    F1 = OBJECT(AR6)->position.z;
    struct flat from = GLOBAL(struct flat, 0x8C316224u);
    F2 = from.x - F0;
    F3 = from.z - F1;
    F2 = F2 * F2;
    F3 = F3 * F3;
    F2 = F3 + F2;
    F5 = side * root_of(F2);
    F2 = F5 * along_line.x;
    F3 = F5 * along_line.z;
    OBJECT(AR6)->position.x = F0 = F2 + from.x;
    OBJECT(AR6)->position.z = F1 = F3 + from.z;
    face_opponent();
}
PORT(8c09f480, 300) { (void)c; onto_line(F6); }
PORT(8c09f420, 400) { (void)c; spend(ROUTINE); onto_line(1.0f); }
static void onto_line_behind(void) { spend(ROUTINE); onto_line(-1.0f); }
PORT(8c09f440, 400) { (void)c; onto_line_behind(); }
PORT(8c09f260, 300000) {
    spend(ROUTINE);
    stand_as_first(c);
    if (LEAVE) return;
    onto_line_behind();
    next_move(c);
}
