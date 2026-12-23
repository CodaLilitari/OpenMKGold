/* A match: who fights, where, which round it is, and what is put back for the next one.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

#define alternate_1 GLOBAL(uint32_t, 0x8C3162B8u)      /* the other fighter of a pair, who takes turns with the first */
#define alternate_2 GLOBAL(uint32_t, 0x8C3162C0u)
#define in_pairs    GLOBAL(uint32_t, 0x8C21F044u)

/* What was chosen for the match, so that a round can begin with it again. */
struct chosen { uint32_t character[2], alternate[2]; };
#define the_choice GLOBAL(struct chosen, 0x8C3163E0u)
struct looks { uint32_t of[2]; };
#define the_looks    GLOBAL(struct looks, 0x8C315474u)
#define chosen_looks GLOBAL(struct looks, 0x8C31547Cu)

/* ---- the arena --------------------------------------------------------------------------------------------- */

enum { ARENAS = 13 };
void arena_next(void) {
    spend(ROUTINE);
    int32_t next = the_arena + 1;
    the_arena = next >= ARENAS ? 0 : next;
    R0 = (uint32_t)the_arena;
}
PORT(8c08b2e0, 24) { (void)c; arena_next(); }

/* Its music. */
void arena_music(kr_ctx *c) {
    spend(ROUTINE);
    R0 = (uint32_t)the_arena;
    AR0 = R0 + 0x000C585Du;
    R2 = *VIEW(uint32_t, AR0);
    R0 = game_phase;
    if (game_phase != 2) R1 = round_number - 1 > 1 ? 1 : (uint32_t)(round_number - 1);
    spend(ROUTINE);
    play_sound(c, (int16_t)R2);
}
PORT(8c08b320, 100000) { arena_music(c); }

/* ---- both fighters ------------------------------------------------------------------------------------------- */

/* Is anybody playing, or are both? Carry. */
void somebody_plays(void) {
    spend(ROUTINE);
    R0 = first_human ? first_human : second_human;
    set_flag(CARRY, R0 != 0);
}
PORT(8c0950c0, 24) { (void)c; somebody_plays(); }
void both_are_players(void) {
    spend(ROUTINE);
    R0 = first_human ? second_human : first_human;
    set_flag(CARRY, R0 != 0);
}
PORT(8c095540, 24) { (void)c; both_are_players(); }

/* The direction from the first to the second: (R4, R5), and R6 is the distance. */
PORT(8c08c9e0, 96) {
    (void)c;
    spend(ROUTINE);
    AR0 = fighter_1;
    AR1 = fighter_2;
    const struct vector *a = &OBJECT(AR0)->position, *b = &OBJECT(AR1)->position;
    F3 = a->x;
    F4 = b->x - a->x;
    F5 = b->z - a->z;
    F2 = F5 * F5 + F4 * F4;
    F6 = root_of(F2);
    F1 = F6;
    F4 = divide_of(F4, F6);
    F5 = divide_of(F5, F6);
}

/* Their run meters fill again, some time after they ran. */
static void meter_fill(ref meter, ref delay) {
    spend(ROUTINE);
    AR0 = meter;
    AR1 = delay;
    int32_t left = *VIEW(int32_t, delay) - 1;
    *EDIT(int32_t, delay) = left < 0 ? 0 : left;
    R0 = left < 0 ? 0 : (uint32_t)left;
    if (left > 0) return;
    float now = *VIEW(float, meter) + 0.05f;
    *EDIT(float, meter) = F0 = now > 1.0f ? 1.0f : now;
}
PORT(8c08bce0, 24) { (void)c; meter_fill(AR0, AR1); }
PORT(8c08bc40, 72) {
    (void)c;
    spend(ROUTINE);
    meter_fill(REF(0x8C316258u), REF(0x8C316230u));
    R1 = 64;
    meter_fill(REF(0x8C31625Cu), REF(0x8C316234u));
}

/* ---- between rounds and matches --------------------------------------------------------------------------------- */

#define MEAT 0x8C3162D4u                            /* for each player: he has the body of Meat (docs/meat.md) */
void nobody_is_meat(void) { spend(ROUTINE); R0 = GLOBAL(uint32_t, MEAT) = GLOBAL(uint32_t, MEAT + 4u) = 0; }
PORT(8c08ad20, 24) { (void)c; nobody_is_meat(); }
/* Which of the two AR6 is, from 0 on. */
static void which_player(void) { spend(ROUTINE); R0 = (OBJECT(AR6)->state & 0x3000) >> 12; }
PORT(8c132740, 24) { (void)c; which_player(); }
void is_meat(void) {
    spend(ROUTINE);
    ref ar0 = AR0;
    which_player();
    R0 = *VIEW(uint32_t, R0 + HALVED(MEAT));
    set_flag(ZERO, !R0);
    AR0 = ar0;
}
PORT(8c132780, 48) { (void)c; is_meat(); }
void is_fighter(void) { spend(ROUTINE); set_flag(ZERO, fighter_1 == R0 || fighter_2 == R0); }
PORT(8c166a60, 24) { (void)c; is_fighter(); }
void until_he_fights(kr_ctx *c) {
    spend(ROUTINE);
    if (AR6 == fighter_1 || AR6 == fighter_2) process_return(c);
    else process_sleep(10, 0x8C133EE0u, 1);
}
PORT(8c133ee0, 100) { until_he_fights(c); }

static void callbacks_reset(void) { spend(ROUTINE); R0 = GLOBAL(uint32_t, 0x8C21FD54u) = GLOBAL(uint32_t, 0x8C21FD50u) = 0; }
PORT(8c088ce0, 24) { (void)c; callbacks_reset(); }

/* Before the first match. */
PORT(8c08b5c0, 8000) {
    (void)c;
    spend(ROUTINE);
    R0 = GLOBAL(uint32_t, 0x8C32C180u) = 0;
    AR2 = 0x8C088D20u;
    R2 = 0x1000;
    spend(ROUTINE);
    process_create(AR2);
    the_arena = 8;
    fighter_1 = fighter_2 = 0;
    static const uint32_t none[] = {0x8C3162E8u, 0x8C3162E4u, 0x8C316320u, 0x8C316328u, 0x8C316314u, 0x8C316318u, 0x8C21FD5Cu,
                                    0x8C21FD58u, 0x8C316250u, 0x8C316254u, 0x8C31626Cu, 0x8C316270u, 0x8C316330u};
    for (unsigned i = 0; i < sizeof none / 4; i++) GLOBAL(uint32_t, none[i]) = 0;
    REGISTER(0x8C2F306Cu) = 8;
    REGISTER(0x8C2F3070u) = 12;
    callbacks_reset();
    GLOBAL(float, 0x8C31D834u) = 0.0f;
    middle = (struct flat){0.0f, 0.0f};
}

/* At the start of a match. */
void choice_is_kept(void) {
    spend(ROUTINE);
    GLOBAL(uint32_t, 0x8C3375B8u) = GLOBAL(uint32_t, 0x8C3375BCu) = 0;
    the_choice = (struct chosen){{character_1, character_2}, {alternate_1, alternate_2}};
    chosen_looks = the_looks;
    R0 = 1;
    round_number = 1;
}
PORT(8c08b6e0, 24) { (void)c; choice_is_kept(); }

/* In pairs the two take turns: the first of each in odd rounds. */
static void change_places(void) {
    spend(ROUTINE);
    const struct chosen now = the_choice;
    R0 = (uint32_t)round_number;
    int first = round_number & 1;
    character_1 = first ? now.character[0] : now.alternate[0];
    character_2 = first ? now.character[1] : now.alternate[1];
    alternate_1 = first ? now.alternate[0] : now.character[0];
    alternate_2 = R0 = first ? now.alternate[1] : now.character[1];
    the_looks = chosen_looks;
}
PORT(8c08b9e0, 24) { (void)c; change_places(); }

int plays_in_pairs(void) {
    spend(ROUTINE);
    R0 = game_phase;
    if (game_phase != 2) R0 = in_pairs;
    int pairs = game_phase != 2 && in_pairs;
    set_flag(CARRY, pairs);
    return pairs;
}
PORT(8c08d0c0, 24) { (void)c; plays_in_pairs(); }

/* A new game starts without kodes, unless they were kept on purpose. */
void kodes_reset(void) {
    spend(ROUTINE);
    R0 = 0;
    if (!GLOBAL(int8_t, 0x8C21F040u)) kodes = 0;
    GLOBAL(uint8_t, 0x8C21F040u) = 0;
    GLOBAL(uint32_t, 0x8C3161F4u) = GLOBAL(uint32_t, 0x8C316214u) = 0;
}
PORT(8c08d120, 24) { (void)c; kodes_reset(); }

/* Health and run meter, never above full. Who wins an endurance match goes into the next with what he has left. */
static void refill(float *health, float *meter) {
    spend(ROUTINE);
    if (*health > 1.0f) *health = 1.0f;
    F0 = *meter;
    if (*meter > 1.0f) F0 = 1.0f;
    *meter = F0;
}
PORT(8c08baa0, 24) { (void)c; refill(&health_1, &run_meter_1); }
PORT(8c08bb00, 24) { (void)c; refill(&health_2, &run_meter_2); }

#define endurance       GLOBAL(uint32_t, 0x8C3377A8u)
#define endurance_start GLOBAL(uint32_t, 0x8C3377ACu)
static void refill_both(void) {
    spend(ROUTINE);
    int goes_on = endurance == 1 && !endurance_start;
    if (!goes_on) {
        endurance_start = 0;
        F0 = 1.0f;
        health_1 = run_meter_1 = health_2 = run_meter_2 = 1.0f;
        return;
    }
    if (first_human) {
        refill(&health_1, &run_meter_1);
    } else {
        F0 = 1.0f;
        health_1 = run_meter_1 = 1.0f;
    }
    if (second_human) {
        refill(&health_2, &run_meter_2);
    } else {
        F0 = 1.0f;
        health_2 = run_meter_2 = 1.0f;
    }
}
PORT(8c08bb60, 72) { (void)c; refill_both(); }

/* At the start of a round. */
PORT(8c08b780, 300) {
    (void)c;
    spend(ROUTINE);
    if (plays_in_pairs()) change_places();
    R0 = game_phase;
    if (game_phase == 2) kodes_reset();
    GLOBAL(float, 0x8C31620Cu) = GLOBAL(float, 0x8C316210u) = 1.0f;
    if (round_number == 1) GLOBAL(uint32_t, 0x8C31626Cu) = GLOBAL(uint32_t, 0x8C316270u) = 0;
    static const uint32_t none[] = {
        0x8C3162DCu, 0x8C3162E0u, 0x8C316200u, 0x8C316230u, 0x8C316234u, 0x8C316218u, 0x8C316320u, 0x8C316324u, 0x8C316328u,
        0x8C31622Cu, 0x8C316238u, 0x8C31623Cu, 0x8C31632Cu, 0x8C316244u, 0x8C316240u, 0x8C3161F0u, 0x8C3162C4u, 0x8C3162C8u,
        0x8C3162CCu, 0x8C3162D0u, 0x8C316208u};
    for (unsigned i = 0; i < sizeof none / 4; i++) GLOBAL(uint32_t, none[i]) = 0;
    GLOBAL(uint8_t, 0x8C33697Cu) = 0;
    memset(port_edit(0x8C315484u, 0xB0), 0, 0xB0);      /* when things happened to each fighter last (frames_since) */
    refill_both();
    R0 = GLOBAL(uint32_t, 0x8C316208u) = frames_passed;
}

/* Which costume the fighter AR6 has on: R0, and zero is set for the first. */
void own_costume(void) {
    spend(ROUTINE);
    R0 = AR6 == fighter_1 ? GLOBAL(uint32_t, 0x8C315474u) : GLOBAL(uint32_t, 0x8C315478u);
    set_flag(ZERO, !R0);
}
PORT(8c166a00, 24) { (void)c; own_costume(); }
