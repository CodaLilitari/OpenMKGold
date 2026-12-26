/* What is announced during a fight: which round it is, that somebody may be finished, and how many blows hit in a row.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

enum { ROUND_IS_SAID = 0x8C0E0C80u, FINISH_IS_SAID = 0x8C0D99E0u, ROW_IS_SHOWN = 0x8C0A7880u, WORDS_SLIDE = 0x8C0A7D00u };
enum { FIGHT = 47, ROUND = 48, FINISH = 588 };     /* kinds of objects */

/* A flat picture from the mesh AR1, as far in front of everything as these are: 0, with zero set, if there was no room. */
static int banner(kr_ctx *c, uint32_t kind, float x, float y, float nearer) {
    port_call(c, 0x8C0689E0u);                     /* an enhancement stands here */
    if (LEAVE || FLAGS & ZERO) return 0;
    struct object *it = OBJECT(AR0);
    it->kind = kind;
    it->position.x = x;
    it->position.y = F0 = y;
    show_flat(list_7178, AR0, 0xA2);
    it->position.z = 10.0f;
    it->velocity.z = F0 = nearer;
    return 1;
}
static void both_gone(kr_ctx *c, uint32_t kind) { object_free_kind(c, kind); object_free_kind(c, kind); }

/* ---- "Round 1", "Fight!" -------------------------------------------------------------------------------------- */

#define ROUND_NUMBERS REF(0x8C322448u)             /* a voice for each of the first three */
PORT(8c0e0c80, 300000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        put_aside_too();
        AR1 = REF(0x8C322454u);                    /* Round */
        R0 = ROUND;
        R1 = 4;
        F3 = -10.0f;
        F4 = -50.0f;
        port_call(c, 0x8C0DA140u);                 /* a text with its middle there; an enhancement stands here */
        if (LEAVE) return;
        take_back_too();
        if (FLAGS & ZERO) break;
        R0 = (uint32_t)round_number;
        put_aside_for_text();
        R1 = 4;
        R2 = ROUND;
        F3 = 35.0f;
        F4 = -50.0f;
        R6 = 1;
        number_from_left(c);
        if (LEAVE) return;
        take_back_after_text();
        if (!R0) break;
        AR0 = ROUND_NUMBERS;
        IR0 = (uint32_t)round_number - 1;
        if ((int32_t)IR0 <= 2) {
            R0 = VIEW(uint32_t, AR0)[(int32_t)IR0];
            play_at(c);
            if (LEAVE) return;
        }
        process_sleep(60, ROUND_IS_SAID, 1);
        return;
    case 1:
        AR1 = REF(0x8C57262Cu);
        if (!banner(c, FIGHT, 0.0f, -60.0f, -0.22499999403953552f)) {
            if (LEAVE) {
                spend(26);
                return;
            }
            break;
        }
        AR6 = AR0;
        process_sleep(20, ROUND_IS_SAID, 2);
        return;
    case 2:
        both_gone(c, ROUND);
        process_sleep(20, ROUND_IS_SAID, 3);
        return;
    case 3:
        play_sound(c, (int16_t)GLOBAL(uint32_t, 0x8C31B5A4u));
        OBJECT(AR6)->velocity.z = F0 = 0.0f;
        process_sleep(20, ROUND_IS_SAID, 4);
        return;
    case 4:
        OBJECT(AR6)->velocity.z = F0 = 0.22499999403953552f;
        process_sleep(40, ROUND_IS_SAID, 5);
        return;
    default:
        object_free_kind(c, FIGHT);
    }
    process_end();
}

/* ---- "Finish him!" ----------------------------------------------------------------------------------------------- */

static void finish_said(kr_ctx *c) {               /* there is no room, or it has been there long enough */
    both_gone(c, FINISH);
    process_sleep(60, FINISH_IS_SAID, 6);
}
PORT(8c0d99e0, 300000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    switch (step) {
    case 0:
        AR4 = 30;                                  /* how often it tries again */
        break;
    case 1:
        if ((int32_t)--AR4 >= 0) {
            spend(35);
            break;
        }
        finish_said(c);
        return;
    case 2:
        R0 = AR5;
        is_woman();
        R0 = FLAGS & CARRY ? 0x000C6D6B : 0x000C6D6A;
        play_at(c);
        if (!LEAVE) process_sleep(10, FINISH_IS_SAID, 3);
        return;
    case 3:
        OBJECT(AR4)->velocity.z = OBJECT(AR6)->velocity.z = F0 = 0.0f;
        process_sleep(90, FINISH_IS_SAID, 4);
        return;
    case 4:
        OBJECT(AR4)->velocity.z = OBJECT(AR6)->velocity.z = F0 = 0.449999988079071044921875f;
        process_sleep(20, FINISH_IS_SAID, 5);
        return;
    case 5:
        finish_said(c);
        return;
    default:
        process_end();
        return;
    }
    AR1 = REF(0x8C5725ACu);
    if (!banner(c, FINISH, -60.0f, -60.0f, -0.449999988079071044921875f)) {
        if (!LEAVE) process_sleep(2, FINISH_IS_SAID, 1);
        return;
    }
    AR6 = AR0;
    find_winner();
    R0 = fighter_1;
    R0 = AR2 == R0 ? character_2 : character_1;
    AR5 = R0;
    is_woman();
    AR1 = FLAGS & CARRY ? REF(0x8C5725ECu) : REF(0x8C5725CCu);         /* HER or HIM */
    if (!banner(c, FINISH, 85.0f, -60.0f, -0.449999988079071044921875f)) {
        if (LEAVE) return;
        spend(108);
        finish_said(c);
        return;
    }
    AR4 = AR0;
    process_sleep(10, FINISH_IS_SAID, 2);
}

/* ---- blows in a row -------------------------------------------------------------------------------------------------- */

/* Two lines of text come in from the side, stay a while and go out again. */
struct row {
    uint32_t number, hits, share, damage;          /* the kinds of the four texts */
    float in;                                      /* how fast they come, */
    uint32_t frames, later;                        /* for how long, and how much later the second line comes */
    float slower;                                  /* how much slower they get then, every frame */
    float out;
    uint32_t to_the_left;
};
#define THE_ROWS REF(0x8C31D890u)                  /* pointers to the one on the left and the one on the right */
enum { ROW_LEFT = 552, ROW_RIGHT, SLIDES = 558 };  /* processes */
#define rounded_up GLOBAL(float, 0x8C31D898u)

static void damage_counts(void) {                  /* carry: the share F6 is more than nothing and at most everything */
    spend(ROUTINE);
    set_flag(CARRY, !(F6 > 1.0f) && F6 > 0.0f);
}
PORT(8c0a7840, 24) { (void)c; damage_counts(); }

static int number_line(kr_ctx *c, void (*make)(kr_ctx *c), uint32_t kind, float x, float y) {
    put_aside_for_text();
    R1 = 4;
    R2 = kind;
    F3 = x;
    F4 = y;
    R6 = 1;
    make(c);
    if (LEAVE) return 0;
    take_back_after_text();
    if (FLAGS & ZERO) return 0;
    OBJECT(AR0)->position.z = F5 = 1.5f;
    return 1;
}
static int word_line(void (*make)(void), ref text, uint32_t kind, float x, float y) {
    put_aside_too();
    AR1 = text;
    R0 = kind;
    R1 = 4;
    F3 = x;
    F4 = y;
    make();
    take_back_too();
    if (FLAGS & ZERO) return 0;
    OBJECT(AR0)->position.z = F5;
    return 1;
}
/* R0 blows in a row have taken the share F6 of the health. When there is no room for a text, more comes off the stack than
 * was put there, so what is kept has to be there. */
static void row_begins(kr_ctx *c, int right) {
    spend(ROUTINE);
    stack_push(R6);
    stack_push(AR0);
    stack_push(AR2);
    stack_push(AR5);
    damage_counts();
    if (FLAGS & CARRY) {
        process_look_for(right ? ROW_RIGHT : ROW_LEFT);
        if (!(FLAGS & CARRY)) {
            void (*number)(kr_ctx *c) = right ? number_from_left : number_up_to;
            void (*word)(void) = right ? text_make : text_make_up_to;
            float x = right ? 305.0f : -355.0f;
            if (right) F5 = 1.5f;
            AR0 = REF(0x8C31D898u);
            F6 = rounded_up + F6;
            if (number_line(c, number, right ? 578 : 574, x, -100.0f) &&
                word_line(word, REF(0x8C31D89Cu), right ? 579 : 575, right ? R0 > 9 ? 333.0f : 323.0f : -305.0f, -100.0f)) {
                F6 = F6 * 100.0f;
                R0 = (uint32_t)(int32_t)F6;
                if (number_line(c, number, right ? 580 : 576, right ? 305.0f : -428.0f, -80.0f) &&
                    word_line(word, REF(0x8C31D8A4u), right ? 581 : 577, right ? R0 > 9 ? 330.0f : 320.0f : -305.0f, -80.0f)) {
                    AR5 = (uint32_t)right;
                    process_start(ROW_IS_SHOWN, right ? ROW_RIGHT : ROW_LEFT);
                }
            }
            if (LEAVE) return;
        }
    }
    AR5 = stack_pop();
    AR2 = stack_pop();
    AR0 = stack_pop();
    R6 = stack_pop();
}
PORT(8c0a6fc0, 400000) { row_begins(c, 0); }
PORT(8c0a7320, 400000) { row_begins(c, 1); }

/* The four texts of the row AR5: AR1 to AR4, and carry is set. */
static void row_texts(kr_ctx *c) {
    spend(ROUTINE);
    const uint32_t *kinds = VIEW(uint32_t, AR5);
    for (unsigned i = 0; i < 4; i++) {
        R0 = kinds[i];
        find_kind(c);
        if (LEAVE) return;
        if (FLAGS & ZERO) {
            set_flag(CARRY, 0);
            return;
        }
        switch (i) {
        case 0: AR1 = AR0; break;
        case 1: AR2 = AR0; break;
        case 2: AR3 = AR0; break;
        default: AR4 = AR0;
        }
    }
    set_flag(CARRY, 1);
}
PORT(8c0a7e60, 80200) { row_texts(c); }
static void line_goes(ref number, ref word) { OBJECT(number)->velocity.x = F0; OBJECT(word)->velocity.x = F0; }
static void row_waits(uint32_t frames, uint32_t step) {
    registers_aside();
    process_sleep(frames, ROW_IS_SHOWN, step);
}
static void line_stops(ref number, ref word) {     /* and another process sees to that */
    ref ar2 = AR2;
    process_start(WORDS_SLIDE, SLIDES);
    AR2 = ar2;
    struct process *it = EDIT(struct process, AR0);
    it->local[0] = number;
    it->local[1] = word;
}
PORT(8c0a7880, 200000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step) registers_back();
    const struct row *row;
    switch (step) {
    case 0:
        AR0 = AR5 + THE_ROWS;
        AR5 = *VIEW(uint32_t, AR0);
        AR6 = AR5;
        row_texts(c);
        if (LEAVE) return;
        if (FLAGS & ZERO) break;
        row = VIEW(struct row, AR5);
        F0 = row->in;
        line_goes(AR1, AR2);
        row_waits(row->frames, 1);
        return;
    case 1:
        line_goes(AR3, AR4);
        row_waits(VIEW(struct row, AR5)->later, 2);
        return;
    case 2:
        line_stops(AR1, AR2);
        row_waits(VIEW(struct row, AR5)->frames, 3);
        return;
    case 3:
        line_stops(AR3, AR4);
        row_waits(1, 4);
        return;
    case 4:
        process_look_for(SLIDES);
        if (FLAGS & CARRY) {
            spend(40);
            row_waits(1, 4);
        } else {
            row_waits(45, 5);
        }
        return;
    case 5:
        F0 = VIEW(struct row, AR5)->out;
        line_goes(AR1, AR2);
        row_waits(15, 6);
        return;
    case 6:
        line_goes(AR3, AR4);
        row_waits(40, 7);
        return;
    default:;
    }
    AR0 = AR1;
    object_free(AR0);
    AR0 = AR2;
    object_free(AR0);
    AR0 = AR3;
    object_free(AR0);
    AR0 = AR4;
    object_free(AR0);
    process_end();
}
/* A line gets slower until it stands still. */
PORT(8c0a7d00, 12000) {
    (void)c;
    spend(ROUTINE);
    struct process *self = SELF;
    if (!step_now()) {
        AR6 = AR5;
        F1 = VIEW(struct row, AR6)->slower;
        AR4 = self->local[0];
        AR5 = self->local[1];
    } else {
        F1 = self->number[0];
        F0 = OBJECT(AR4)->velocity.x - F1;
        line_goes(AR4, AR5);
        R2 = VIEW(struct row, AR6)->to_the_left;
        if (R2 ? 0.0f > F0 : F0 > 0.0f) {
            spend(67);
        } else {
            F0 = 0.0f;
            line_goes(AR4, AR5);
            process_end();
            return;
        }
    }
    self->number[0] = F1;
    process_sleep(1, WORDS_SLIDE, 1);
}

/* ---- "Scorpion wins" ---------------------------------------------------------------------------------------------------- */

enum { WINNER_IS_SAID = 0x8C09C300u, WINNER = 587, FATALITY = 651 };
#define rounds_to_win   GLOBAL(uint32_t, 0x8C3369A0u)
#define winners_health  GLOBAL(float, 0x8C31C170u)
#define one_player      GLOBAL(int8_t, 0x8C3378CFu)    /* 1 or 2: the one an endurance match is about (guess) */
#define flawless_or_so  GLOBAL(uint32_t, 0x8C3377B4u)  /* what he gets points for (guess) */
#define WHO_WINS REF(0x8C31C0ACu)                  /* for each character the address of the text and a voice, or -1 */
static void one_more_point(void) {
    if ((one_player == 1 && round_winner == 1) || (one_player == 2 && round_winner == 2)) flawless_or_so++;
}
static int in_middle(kr_ctx *c, float x, float y, uint32_t back) {
    R0 = WINNER;
    R1 = 4;
    F3 = x;
    F4 = y;
    port_call_at(c, 0x8C0DA140u, back);                     /* an enhancement stands here */
    return !LEAVE;
}
void winner_is_said(kr_ctx *c) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        find_winner();
        R0 = fighter_1;
        R1 = AR2 == R0 ? character_1 : character_2;
        F0 = winners_health = AR2 == fighter_1 ? health_1 : health_2;
        R1 = R1 + R1;
        AR5 = R1 + WHO_WINS;
        AR1 = *VIEW(uint32_t, AR5);
        AR5++;
        AR1 = HALVED(AR1);
        if (AR1 != 0xFFFFFFFFu) {
            if (!in_middle(c, -0.0f, -95.0f, 0x8C09C3FAu)) return;
            if (!(FLAGS & ZERO)) OBJECT(AR0)->position.z = F0 = 1.25f;
        }
        process_sleep(21, WINNER_IS_SAID, 1);
        return;
    case 1:
        R0 = *VIEW(uint32_t, AR5);
        if ((int32_t)R0 >= 0) {
            port_call_at(c, 0x8C12FEA0u, 0x8C09C45Cu);
            if (LEAVE) {
                spend(25);
                return;
            }
        }
        process_sleep(180, WINNER_IS_SAID, 2);
        return;
    case 2:
        find_winner();
        if (R0 == rounds_to_win && (R0 = finishing_move)) {
            AR1 = REF(0x8C57260Cu);
            port_call(c, 0x8C0689E0u);             /* an enhancement stands here */
            if (LEAVE) {
                spend(72);
                return;
            }
            if (!(FLAGS & ZERO)) {
                struct object *it = OBJECT(AR0);
                it->position.x = 0.0f;
                it->position.y = -60.0f;
                it->kind = R0 = FATALITY;
                show_flat(list_7178, AR0, 0xA2);
                play_sound(c, (int16_t)GLOBAL(uint32_t, 0x8C31B654u));
                it->position.z = F0 = 1.25f;
                if (winners_health == 1.0f) one_more_point();
            }
        } else {
            F0 = winners_health;
            if (1.0f > F0) break;
            one_more_point();
            play_sound(c, (int16_t)GLOBAL(uint32_t, 0x8C31B604u));
            put_aside_too();
            AR1 = REF(0x8C31BFE4u);                /* Flawless Victory */
            if (!in_middle(c, 0.0f, -65.0f, c->pr)) return;
            take_back_too();
            if (!(FLAGS & ZERO)) OBJECT(AR0)->position.z = F0 = 1.25f;
        }
        process_sleep(120, WINNER_IS_SAID, 3);
        return;
    default:;
    }
    both_gone(c, WINNER);
    object_free_kind(c, FATALITY);
    process_return(c);
}
PORT(8c09c300, 300000) { winner_is_said(c); }
